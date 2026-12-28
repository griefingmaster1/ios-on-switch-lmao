// SPDX-License-Identifier: BSD-2-Clause-Patent
// TegraMinerva.h on the kernel: the mappings the cell needs, a copy of hekate's table, the checks before a switch, and
// every cell entry with interrupts masked (TegraMinervaCell.h).
#include <IOKit/IOBufferMemoryDescriptor.h>
#include <IOKit/IOLib.h>
#include <machine/machine_routines.h>
#include "../TegraI2C/TegraI2C.h"
#include "../../kits/SwitchMMIO/SwitchMMIOKernel.h"
#include "TegraMinerva.h"
#include "TegraMinervaCell.h"
#include "TegraMinervaOverclock.h"
#include "TegraMinervaTable.h"
#include "TegraMinervaWindows.h"

namespace {
constexpr unsigned kPmicBus = 5;
constexpr uint8_t kMax77620 = 0x3c, kMax77620Sd0 = 0x16;  // VDD_CORE: 600 mV + 12.5 mV a code (TegraBPMP.c)

alignas(64) uint8_t gTable[TEGRA_MINERVA_MAX_ROWS * TEGRA_MINERVA_ROW_BYTES];
tegra_minerva_row gRows[TEGRA_MINERVA_MAX_ROWS];
unsigned gCount = 0, gTicks = 0;
uint32_t gSc7HeldKhz = 0;
bool gMapped = false, gOverclockChecked = false;
uint8_t gBootSd1;  // VDD_DDR as the boot chain left it

bool mapBases()
{
    if (gMapped)
        return true;
    volatile unsigned char *window[TEGRA_MINERVA_EMC + 1];
    for (unsigned i = 0; i <= TEGRA_MINERVA_EMC; i++) {
        window[i] = switch_mmio_map(tegra_minerva_windows[i].pa, tegra_minerva_windows[i].size);
        if (!window[i])
            return false;
    }
    tegra_minerva_set_bases(tegra_minerva_base, window);
    gMapped = true;
    return true;
}

// Word by word out of the Device mapping (no memcpy: it may use unaligned or zeroing stores Device memory refuses).
bool copyTable()
{
    const auto *src = reinterpret_cast<const volatile uint32_t *>(
        ml_io_map(static_cast<uintptr_t>(TEGRA_MINERVA_TABLE_PA), sizeof(gTable)));
    if (!src)
        return false;
    auto *dst = reinterpret_cast<uint32_t *>(gTable);
    for (size_t i = 0; i < sizeof(gTable) / 4; i++)
        dst[i] = switch_mmio_read32(reinterpret_cast<const volatile uint8_t *>(src), static_cast<uint32_t>(i * 4));
    gCount = tegra_minerva_scan(gTable, sizeof(gTable), gRows, TEGRA_MINERVA_MAX_ROWS);
    return true;
}

uint32_t coreMv()
{
    uint8_t sd0 = 0;
    if (tegra_i2c_init(kPmicBus) || tegra_i2c_read(kPmicBus, kMax77620, kMax77620Sd0, &sd0, 1))
        return 0;
    return 600u + (sd0 & 0x7fu) * 25u / 2u;
}

int cellSwitch(uint32_t khz)
{
    const boolean_t was = ml_set_interrupts_enabled(FALSE);
    const int err = tegra_minerva_cell_switch(khz);
    ml_set_interrupts_enabled(was);
    return err;
}

bool writeSd1(uint8_t code)
{
    uint8_t sd1 = 0, now = 0;
    if (tegra_i2c_read(kPmicBus, kMax77620, TEGRA_MINERVA_SD1_REG, &sd1, 1))
        return false;
    sd1 = static_cast<uint8_t>((sd1 & ~TEGRA_MINERVA_SD1_MASK) | code);
    if (tegra_i2c_write(kPmicBus, kMax77620, TEGRA_MINERVA_SD1_REG, &sd1, 1) ||
        tegra_i2c_read(kPmicBus, kMax77620, TEGRA_MINERVA_SD1_REG, &now, 1) || now != sd1)
        return false;
    IOSleep(2);  // hekate waits 1 ms for the ramp
    return true;
}

bool raiseDdr(uint32_t mv)
{
    uint8_t sd1 = 0;
    if (tegra_i2c_read(kPmicBus, kMax77620, TEGRA_MINERVA_SD1_REG, &sd1, 1))
        return false;
    gBootSd1 = sd1 & TEGRA_MINERVA_SD1_MASK;
    const uint8_t code = tegra_minerva_sd1_code(mv);
    return gBootSd1 >= code || writeSd1(code);
}

// Append the step's row and train it as hekate trains its own: from 204 MHz, then back at the awake rate before the
// first switch to it (hekate's "FSP WAR"). NULL, or why the table still ends at 1600 MHz.
const char *addOverclock(const tegra_minerva_oc_step &step, int from, uint32_t core_mv)
{
    constexpr uint32_t kClkSourceEmc = 0x19c, kPllp = 2;
    if (from < 0 || gRows[from].khz > 1066000u || gRows[0].khz != TEGRA_MINERVA_SC7_KHZ ||
        gCount >= TEGRA_MINERVA_MAX_ROWS)
        return "hekate left the EMC at a rate an overclock is not trained from";
    if (core_mv < TEGRA_MINERVA_OC_CORE_MV)
        return "VDD_CORE is below the overclock's 1125 mV";
    uint8_t *row = gTable + gCount * TEGRA_MINERVA_ROW_BYTES;
    if (const char *no = tegra_minerva_oc_row(row - TEGRA_MINERVA_ROW_BYTES, step.khz, row))
        return no;
    if (!raiseDdr(step.ddr_mv))
        return "VDD_DDR did not take the overclock's voltage";
    if (tegra_minerva_cell_setup(gTable, gCount + 1, gRows[from].khz) ||
        (from != 0 && cellSwitch(TEGRA_MINERVA_SC7_KHZ)))
        return "the cell did not go to 204 MHz to train";
    int trained = -1;
    if (switch_mmio_read32(tegra_minerva_base[TEGRA_MINERVA_CAR], kClkSourceEmc) >> 29 == kPllp) {
        const boolean_t was = ml_set_interrupts_enabled(FALSE);
        trained = tegra_minerva_cell_train(step.khz);
        ml_set_interrupts_enabled(was);
    }
    if (from != 0)
        cellSwitch(gRows[from].khz);
    if (trained) {
        writeSd1(gBootSd1);
        return "the cell did not train the overclock";
    }
    gRows[gCount] = {step.khz, TEGRA_MINERVA_OC_CORE_MV, gRows[gCount - 1].clk_src, 1, gRows[gCount - 1].periodic};
    gCount++;
    return nullptr;
}

// Sixteen times the L2, so that what is read back comes from the DRAM.
bool memoryHolds()
{
    constexpr size_t kBytes = 32u << 20, kWords = kBytes / sizeof(uint64_t);
    IOBufferMemoryDescriptor *memory =
        IOBufferMemoryDescriptor::inTaskWithOptions(kernel_task, kIODirectionInOut, kBytes, PAGE_SIZE);
    if (!memory)
        return false;
    auto *words = static_cast<volatile uint64_t *>(memory->getBytesNoCopy());
    bool ok = true;
    static constexpr uint64_t kSeeds[] = {0x9e3779b97f4a7c15ull, 0x5555aaaa5555aaaaull, 0xffffffff00000000ull, 0};
    for (const uint64_t seed : kSeeds) {
        for (size_t i = 0; i < kWords; i++)
            words[i] = i & 1 ? ~(seed ^ i) : seed ^ i;
        for (size_t i = 0; i < kWords && ok; i++)
            ok = words[i] == (i & 1 ? ~(seed ^ i) : seed ^ i);
    }
    memory->release();
    return ok;
}

int fail(char *why, size_t len, int err, const char *what)
{
    if (why && len)
        snprintf(why, len, "%s", what);
    return err;
}
}  // namespace

extern "C" int tegra_minerva_switch(uint32_t now_khz, uint32_t want_khz, char *why, size_t len, char *rows,
                                    size_t rows_len)
{
    if (!mapBases())
        return fail(why, len, -12, "no mapping for the EMC, MC, CAR or timer");
    if ((switch_mmio_read32(tegra_minerva_base[TEGRA_MINERVA_EMC], 0x104) & 3) != 1)  // EMC_FBIO_CFG5 DRAM_TYPE: LPDDR4
        return fail(why, len, -19, "the DRAM is not LPDDR4");
    if (!gCount && !copyTable())
        return fail(why, len, -12, "no mapping for hekate's table at 0xFFE80000");
    if (rows && rows_len) {
        size_t n = 0;
        rows[0] = 0;
        for (unsigned i = 0; i < gCount && n < rows_len; i++)
            n += static_cast<size_t>(snprintf(rows + n, rows_len - n, i ? ",%u%s" : "%u%s", gRows[i].khz / 1000u,
                                              gRows[i].trained ? "" : "?"));
    }
    if (!gCount)
        return fail(why, len, -2, "no trained table at 0xFFE80000 (hekate's L4T launch leaves one there)");
    const int from = tegra_minerva_row_of(gRows, gCount, now_khz);
    const uint32_t mv = coreMv();
    if (want_khz > TEGRA_MINERVA_TIMED_MAX_KHZ / 100u * 101u && gRows[gCount - 1].khz <= TEGRA_MINERVA_TIMED_MAX_KHZ) {
        const tegra_minerva_oc_step *step = tegra_minerva_oc_named(want_khz);
        if (const char *no = step ? addOverclock(*step, from, mv) : "no overclock step has that rate")
            fail(why, len, 0, no);
    }
    const int to = tegra_minerva_pick(gRows, gCount, want_khz);
    if (const char *no = tegra_minerva_refusal(gRows, gCount, from, to, mv)) {
        if (why && len)
            snprintf(why, len, "%s (EMC %u kHz, asked %u kHz, VDD_CORE %u mV)", no, now_khz, want_khz, mv);
        return -22;
    }
    if (from == to)
        return 0;
    if (tegra_minerva_cell_setup(gTable, gCount, gRows[from].khz))
        return fail(why, len, -22, "the cell found no row for the EMC's rate");
    if (cellSwitch(gRows[to].khz))
        return fail(why, len, -5, "the cell did not switch");
    if (gRows[to].khz > TEGRA_MINERVA_TIMED_MAX_KHZ && !gOverclockChecked) {
        if (!memoryHolds()) {
            gCount--;
            if (cellSwitch(gRows[gCount - 1].khz))
                return fail(why, len, -5, "the DRAM lost data at the overclock and the cell did not leave it");
            writeSd1(gBootSd1);
            fail(why, len, 0, "the DRAM lost data at the overclock");
        }
        gOverclockChecked = true;
    }
    gTicks = 0;
    return 0;
}

extern "C" int tegra_minerva_sc7_enter(uint32_t now_khz, char *why, size_t len)
{
    gSc7HeldKhz = 0;
    if (const int err = tegra_minerva_switch(now_khz, TEGRA_MINERVA_SC7_KHZ, why, len, nullptr, 0))
        return err;
    gSc7HeldKhz = tegra_minerva_sc7_held(gRows, gCount, now_khz);
    return 0;
}

extern "C" int tegra_minerva_sc7_leave(uint32_t now_khz, char *why, size_t len)
{
    const uint32_t held = gSc7HeldKhz;
    gSc7HeldKhz = 0;
    return held ? tegra_minerva_switch(now_khz, held, why, len, nullptr, 0) : 0;
}

extern "C" uint32_t tegra_minerva_rate(void)
{
    return tegra_minerva_cell_rate();
}

extern "C" void tegra_minerva_tick(void)
{
    const boolean_t was = ml_set_interrupts_enabled(FALSE);
    tegra_minerva_cell_periodic();
    if (++gTicks % 10u == 0)
        tegra_minerva_cell_temp();
    ml_set_interrupts_enabled(was);
}
