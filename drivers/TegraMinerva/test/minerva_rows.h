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

// hekate's 1600 MHz row after its training, as far as TegraMinervaOverclock.c reads or changes it.
void minerva_row_1600(void *row);

#define MINERVA_DELAYS 23u

struct minerva_delays {
    uint32_t scaled[MINERVA_DELAYS], zcal, vref_settle, refresh, quse;
};

// `variant`: 0 the row's own registers, 1 to 3 its CA, QUSE and read/write training ones.
void minerva_row_delays(void *row, int variant, struct minerva_delays *out);
// 0 when none of what minerva_row_1600 left of training is in the row.
uint32_t minerva_row_training_leftovers(const void *row);

#ifdef __cplusplus
}
#endif

#endif
