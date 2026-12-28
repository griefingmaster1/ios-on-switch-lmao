// SPDX-License-Identifier: BSD-2-Clause-Patent
// The register windows hekate's Minerva cell runs over (mtc.h's bases), mapped by TegraMinerva.cpp and by the host
// test's register model.
//
// The cell reaches the two EMC channels both by their own bases and by offsets 0x3000 and 0x4000 from the broadcast
// EMC base (its per-channel MRW, VREF and trimmer tables), so EMC, EMC0 and EMC1 have to come from one mapping: two
// ml_io_map calls are not neighbours, and iOS 27's kernel lays permanent ones out downwards. Mapped apart, channel 1's
// trimmers went to both channels and channel 0's went to 0x7001A000.
#ifndef TEGRA_MINERVA_WINDOWS_H
#define TEGRA_MINERVA_WINDOWS_H

#include <stdint.h>

enum {
    TEGRA_MINERVA_TMR,
    TEGRA_MINERVA_CAR,
    TEGRA_MINERVA_APB_MISC,
    TEGRA_MINERVA_FUSE,
    TEGRA_MINERVA_MC,
    TEGRA_MINERVA_EMC,
    TEGRA_MINERVA_EMC0,
    TEGRA_MINERVA_EMC1,
    TEGRA_MINERVA_BASES,
};

#define TEGRA_MINERVA_EMC0_OFFSET 0x3000u
#define TEGRA_MINERVA_EMC1_OFFSET 0x4000u

struct tegra_minerva_window {
    uint64_t pa;
    uint32_t size;
};

// Indexed by the enum above up to TEGRA_MINERVA_EMC, the last window mapped.
static const struct tegra_minerva_window tegra_minerva_windows[TEGRA_MINERVA_EMC + 1] = {
    {0x60005000, 0x1000}, {0x60006000, 0x1000}, {0x70000000, 0x1000},
    {0x7000F800, 0x800},  {0x70019000, 0x1000}, {0x7001B000, 0x5000},
};

// `window` holds the mapping of each entry of tegra_minerva_windows.
static inline void tegra_minerva_set_bases(volatile unsigned char *base[TEGRA_MINERVA_BASES],
                                           volatile unsigned char *const window[TEGRA_MINERVA_EMC + 1])
{
    for (unsigned i = 0; i <= TEGRA_MINERVA_EMC; i++)
        base[i] = window[i];
    base[TEGRA_MINERVA_EMC0] = window[TEGRA_MINERVA_EMC] + TEGRA_MINERVA_EMC0_OFFSET;
    base[TEGRA_MINERVA_EMC1] = window[TEGRA_MINERVA_EMC] + TEGRA_MINERVA_EMC1_OFFSET;
}

#endif
