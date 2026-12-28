// SPDX-License-Identifier: BSD-2-Clause-Patent
// The T210's 1862.4 MHz LPDDR4 row, which hekate's table does not have: the 1600 MHz row with its nanosecond timings
// counted in the shorter clock, untrained, so the cell trains it at its own rate. Past the 3200 MT/s these parts are sold
// for: it runs only when boot-arg switch-emc-khz names it.
//
// Read and write latency (RL, WL) and the data-path delays counted from them stay the 1600 MHz row's, as in the
// overclocks Horizon users run on this board (1862.4 MHz, retrained, VDD_DDR 1150 mV).
#ifndef TEGRA_MINERVA_OVERCLOCK_H
#define TEGRA_MINERVA_OVERCLOCK_H

#include "TegraMinervaTable.h"

#define TEGRA_MINERVA_OC_KHZ 1862400u
// hekate's VDD_CORE on the T210; the row's own minimum is unknown, so it runs at nothing below what 1600 MHz has had.
#define TEGRA_MINERVA_OC_CORE_MV 1125u
#define TEGRA_MINERVA_OC_DDR_MV  1150u

// MAX77620 SD1 (VDD_DDR on the T210): 600 mV + 12.5 mV a code, 7 bits.
#define TEGRA_MINERVA_SD1_REG     0x17u
#define TEGRA_MINERVA_SD1_MASK    0x7fu
#define TEGRA_MINERVA_OC_DDR_CODE ((TEGRA_MINERVA_OC_DDR_MV - 600u) * 2u / 25u)

#ifdef __cplusplus
extern "C" {
#endif

// The overclock is asked for by name (within 1%), never by rounding a higher rate down to it.
static inline int tegra_minerva_oc_wanted(uint32_t want_khz)
{
    return want_khz >= TEGRA_MINERVA_OC_KHZ / 100u * 99u && want_khz <= TEGRA_MINERVA_OC_KHZ / 100u * 101u;
}

// Build the row at `oc` from hekate's trained 1600 MHz row `base` (both TEGRA_MINERVA_ROW_BYTES). NULL, or why not: a row
// whose layout or training steps are not the ones the untrained trimmers belong to.
const char *tegra_minerva_oc_row(const void *base, void *oc);

#ifdef __cplusplus
}
#endif

#endif
