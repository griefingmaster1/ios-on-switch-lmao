// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef MINERVA_ROWS_H
#define MINERVA_ROWS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// A two-rank, two-channel row with hekate's ODINX02 register counts; every per-channel value is distinct.
void minerva_row_fill(void *row, uint32_t khz, uint32_t clk_src, int periodic);

struct minerva_per_channel {
    uint32_t offset, value;  // offset from the broadcast EMC base
};

#define MINERVA_PER_CHANNEL 22u
void minerva_row_per_channel(const void *row, struct minerva_per_channel out[MINERVA_PER_CHANNEL]);

#ifdef __cplusplus
}
#endif

#endif
