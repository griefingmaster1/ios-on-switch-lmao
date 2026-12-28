// SPDX-License-Identifier: BSD-2-Clause-Patent
// hekate's Minerva cell switching between two rows over a register file: each of TegraMinervaWindows.h's windows with
// inaccessible pages on both sides, so an access outside the driver's mappings faults here instead of landing in
// whatever the kernel mapped next to them.
#include "drivers/TegraMinerva/TegraMinervaCell.h"
#include "drivers/TegraMinerva/TegraMinervaOverclock.h"
#include "drivers/TegraMinerva/TegraMinervaTable.h"
#include "drivers/TegraMinerva/TegraMinervaWindows.h"
#include "drivers/TegraMinerva/test/minerva_rows.h"

#include <gtest/gtest.h>
#include <sys/mman.h>
#include <unistd.h>

#include <atomic>
#include <thread>
#include <vector>

namespace {

constexpr uint32_t kTimerUs = 0x10;
constexpr uint32_t kPllmBase = 0x90, kPllmbBase = 0x5e8, kPllLock = 1u << 27;
constexpr uint32_t kEmcMrr = 0xec, kEmcCfgDigDll = 0x2bc, kEmcDigDllStatus = 0x2c4, kEmcFbioCfg5 = 0x104,
                   kEmcFbioCfg7 = 0x584;
constexpr uint32_t kMcEmemAdrCfg = 0x54;
constexpr size_t kGuard = 64 * 1024;

class Registers {
public:
    Registers()
    {
        volatile unsigned char *window[TEGRA_MINERVA_EMC + 1];
        const size_t page = static_cast<size_t>(sysconf(_SC_PAGESIZE));
        for (unsigned i = 0; i <= TEGRA_MINERVA_EMC; i++) {
            const size_t size = (tegra_minerva_windows[i].size + page - 1) / page * page;
            void *area = mmap(nullptr, size + 2 * kGuard, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
            EXPECT_NE(area, MAP_FAILED);
            auto *bytes = static_cast<unsigned char *>(area) + kGuard;
            EXPECT_EQ(mprotect(bytes, size, PROT_READ | PROT_WRITE), 0);
            window[i] = bytes;
            areas.push_back({area, size + 2 * kGuard});
        }
        tegra_minerva_set_bases(tegra_minerva_base, window);

        at(TEGRA_MINERVA_MC, kMcEmemAdrCfg) = 1;  // two ranks
        at(TEGRA_MINERVA_EMC, kEmcFbioCfg5) = 1;  // LPDDR4
        at(TEGRA_MINERVA_EMC, kEmcFbioCfg7) = 7;  // both channels
        at(TEGRA_MINERVA_EMC, kEmcDigDllStatus) = 1u << 17 | 1u << 15;
        hardware = std::thread([this] {
            while (!done.load(std::memory_order_relaxed)) {
                at(TEGRA_MINERVA_TMR, kTimerUs) = at(TEGRA_MINERVA_TMR, kTimerUs) + 1;
                for (const uint32_t pll : {kPllmBase, kPllmbBase}) {
                    const uint32_t base = at(TEGRA_MINERVA_CAR, pll);
                    if (base && !(base & kPllLock))
                        at(TEGRA_MINERVA_CAR, pll) = base | kPllLock;
                }
                at(TEGRA_MINERVA_EMC1, kEmcCfgDigDll) = at(TEGRA_MINERVA_EMC, kEmcCfgDigDll);
                // A mode register read's answer. EMC_STATUS never says it is there, so the cell waits its full 2000 us
                // of the timer above, which this loop runs.
                for (const unsigned channel : {TEGRA_MINERVA_EMC, TEGRA_MINERVA_EMC1})
                    at(channel, kEmcMrr) = at(channel, kEmcMrr) | 0x0101u;
            }
        });
    }

    Registers(const Registers &) = delete;
    Registers &operator=(const Registers &) = delete;

    ~Registers()
    {
        done = true;
        hardware.join();
        for (const auto &[area, size] : areas)
            munmap(area, size);
    }

    static volatile uint32_t &at(unsigned base, uint32_t offset)
    {
        return *reinterpret_cast<volatile uint32_t *>(tegra_minerva_base[base] + offset);
    }

private:
    std::vector<std::pair<void *, size_t>> areas;
    std::atomic<bool> done{false};
    std::thread hardware;
};

struct Table {
    alignas(64) uint8_t bytes[2 * TEGRA_MINERVA_ROW_BYTES] = {};

    Table()
    {
        minerva_row_fill(bytes, 800000, 0x80188000, 0);
        minerva_row_fill(bytes + TEGRA_MINERVA_ROW_BYTES, 1331200, 0x80188000, 0);
    }
};

TEST(TegraMinervaCell, ASwitchGivesEachChannelItsOwnTrimmers)
{
    const Registers registers;
    Table table;
    ASSERT_EQ(tegra_minerva_cell_setup(table.bytes, 2, 800000), 0);
    ASSERT_EQ(tegra_minerva_cell_switch(1331200), 0);
    EXPECT_EQ(tegra_minerva_cell_rate(), 1331200u);

    minerva_per_channel want[MINERVA_PER_CHANNEL];
    minerva_row_per_channel(table.bytes + TEGRA_MINERVA_ROW_BYTES, want);
    for (const auto &reg : want) {
        const bool second = reg.offset >= TEGRA_MINERVA_EMC1_OFFSET;
        EXPECT_EQ(Registers::at(second ? TEGRA_MINERVA_EMC1 : TEGRA_MINERVA_EMC0, reg.offset & 0xfffu), reg.value)
            << "EMC" << second << " register 0x" << std::hex << (reg.offset & 0xfffu);
    }
}

TEST(TegraMinervaCell, PeriodicTrainingAndTemperatureStayInsideTheWindows)
{
    const Registers registers;
    Table table;
    minerva_row_fill(table.bytes + TEGRA_MINERVA_ROW_BYTES, 1331200, 0x80188000, 1);
    ASSERT_EQ(tegra_minerva_cell_setup(table.bytes, 2, 800000), 0);
    ASSERT_EQ(tegra_minerva_cell_switch(1331200), 0);
    tegra_minerva_cell_periodic();
    tegra_minerva_cell_temp();
    EXPECT_EQ(tegra_minerva_cell_rate(), 1331200u);
}

// Around SC7: down to 204 MHz on PLLP, then, set up again after the warm boot, back to the awake row.
TEST(TegraMinervaCell, GoesTo204ForSc7AndComesBack)
{
    constexpr uint32_t kClkSourceEmc = 0x19c, kPllpOver2 = 0x40188002;
    const Registers registers;
    for (const uint32_t awake : {800000u, 1600000u}) {
        alignas(64) uint8_t rows[2 * TEGRA_MINERVA_ROW_BYTES] = {};
        minerva_row_fill(rows, 204000, kPllpOver2, 0);
        minerva_row_fill(rows + TEGRA_MINERVA_ROW_BYTES, awake, 0x80188000, awake > 1066000);
        ASSERT_EQ(tegra_minerva_cell_setup(rows, 2, awake), 0);
        ASSERT_EQ(tegra_minerva_cell_switch(204000), 0);
        EXPECT_EQ(tegra_minerva_cell_rate(), 204000u);
        EXPECT_EQ(Registers::at(TEGRA_MINERVA_CAR, kClkSourceEmc) >> 29, 2u) << "PLLP";
        ASSERT_EQ(tegra_minerva_cell_setup(rows, 2, 204000), 0);
        ASSERT_EQ(tegra_minerva_cell_switch(awake), 0);
        EXPECT_EQ(tegra_minerva_cell_rate(), awake);
        EXPECT_NE(Registers::at(TEGRA_MINERVA_CAR, kClkSourceEmc) >> 29, 2u) << "PLLP";
    }
}

// TegraMinerva.cpp's order: 204 MHz, train, the awake rate, then the trained row.
TEST(TegraMinervaCell, TrainsTheOverclockFrom204AndRunsIt)
{
    constexpr uint32_t kClkSourceEmc = 0x19c, kPllDividers = 0xffff;

    constexpr struct {
        uint32_t khz, dividers;
    } kSteps[] = {{1728000, 90u << 8 | 2u},  {1862400, 97u << 8 | 2u},  {1932800, 151u << 8 | 3u},
                  {1996800, 104u << 8 | 2u}, {2064000, 215u << 8 | 4u}, {2131200, 111u << 8 | 2u}};

    for (const auto &step : kSteps) {
        const Registers registers;
        alignas(64) uint8_t rows[4 * TEGRA_MINERVA_ROW_BYTES] = {};
        uint8_t *const oc = rows + 3 * TEGRA_MINERVA_ROW_BYTES;
        minerva_row_fill(rows, 204000, 0x40188002, 0);
        minerva_row_fill(rows + TEGRA_MINERVA_ROW_BYTES, 800000, 0x80188000, 0);
        minerva_row_1600(oc - TEGRA_MINERVA_ROW_BYTES);
        ASSERT_EQ(tegra_minerva_oc_row(oc - TEGRA_MINERVA_ROW_BYTES, step.khz, oc), nullptr);
        ASSERT_EQ(tegra_minerva_cell_setup(rows, 4, 800000), 0);
        EXPECT_EQ(tegra_minerva_cell_train(800000), -1);
        ASSERT_EQ(tegra_minerva_cell_switch(204000), 0);
        ASSERT_EQ(tegra_minerva_cell_train(step.khz), 0);
        EXPECT_EQ(tegra_minerva_le32(oc + TEGRA_MINERVA_OFF_TRAINED), 1u);
        EXPECT_EQ(tegra_minerva_cell_rate(), 204000u);
        ASSERT_EQ(tegra_minerva_cell_switch(800000), 0);
        ASSERT_EQ(tegra_minerva_cell_switch(step.khz), 0);
        EXPECT_EQ(tegra_minerva_cell_rate(), step.khz);
        const bool pllmb = Registers::at(TEGRA_MINERVA_CAR, kClkSourceEmc) >> 29 == 7;
        EXPECT_EQ(Registers::at(TEGRA_MINERVA_CAR, pllmb ? kPllmbBase : kPllmBase) & kPllDividers, step.dividers);
    }
}

TEST(TegraMinervaWindows, TheChannelsAreWhereTheBroadcastBaseReachesThem)
{
    const auto &emc = tegra_minerva_windows[TEGRA_MINERVA_EMC];
    EXPECT_EQ(emc.pa + TEGRA_MINERVA_EMC0_OFFSET, 0x7001e000u);
    EXPECT_EQ(emc.pa + TEGRA_MINERVA_EMC1_OFFSET, 0x7001f000u);
    EXPECT_EQ(emc.pa + emc.size, 0x70020000u);
}

}  // namespace
