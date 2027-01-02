// SPDX-License-Identifier: BSD-2-Clause-Patent
// LPDDR4 rows for the T210 above 1600 MHz, which hekate's table does not have: the 1600 MHz row with its nanosecond
// timings counted in the shorter clock, untrained, so the cell trains it at its own rate. Past the 3200 MT/s these
// parts are sold for: a row runs only when boot-arg switch-emc-khz names it.
//
// Read and write latency (RL, WL) and the data-path delays counted from them stay the 1600 MHz row's, as in the
// overclocks Horizon users run on this board, whose VDD_DDR these are: 1125 mV at 1731 MHz, 1150 at 1862, 1175 at 1997,
// 1200 at 2131. A rate between two of them takes the higher one's. The list ends there: no v1 result or voltage is
// known above it, and the fixed RL is already 13 ns, against 17.5 ns at 1600 MHz.
#ifndef TEGRA_MINERVA_OVERCLOCK_H
#define TEGRA_MINERVA_OVERCLOCK_H

#include "TegraMinervaTable.h"

// hekate's VDD_CORE on the T210; the row's own minimum is unknown, so it runs at nothing below what 1600 MHz has had.
#define TEGRA_MINERVA_OC_CORE_MV 1125u

// MAX77620 SD1 (VDD_DDR on the T210): 600 mV + 12.5 mV a code, 7 bits.
#define TEGRA_MINERVA_SD1_REG  0x17u
#define TEGRA_MINERVA_SD1_MASK 0x7fu

struct tegra_minerva_oc_step {
    uint32_t khz, ddr_mv;
};

#ifdef __cplusplus
extern "C" {
#endif

static inline uint8_t tegra_minerva_sd1_code(uint32_t mv)
{
    return (uint8_t)((mv - 600u) * 2u / 25u);
}

// The step a boot-arg's rate names (within 1%), never one rounded to. NULL when it names none.
static inline const struct tegra_minerva_oc_step *tegra_minerva_oc_named(uint32_t want_khz)
{
    // Rates of hekate's pllm_clk_config_table.
    static const struct tegra_minerva_oc_step steps[] = {
        {1728000u, 1125u}, {1862400u, 1150u}, {1932800u, 1175u},
        {1996800u, 1175u}, {2064000u, 1200u}, {2131200u, 1200u},
    };
    for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        if (want_khz >= steps[i].khz / 100u * 99u && want_khz <= steps[i].khz / 100u * 101u)
            return &steps[i];
    }
    return 0;
}

// Build the row for `khz` at `oc` from hekate's trained 1600 MHz row `base` (both TEGRA_MINERVA_ROW_BYTES). NULL, or
// why not: a row whose layout or training steps are not the ones the untrained trimmers belong to.
const char *tegra_minerva_oc_row(const void *base, uint32_t khz, void *oc);

#ifdef __cplusplus
}
#endif

#endif
