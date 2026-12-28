// SPDX-License-Identifier: GPL-2.0
// The host test's only unit that speaks hekate's GPL-2.0 types.
#include "drivers/TegraMinerva/test/minerva_rows.h"
#undef NULL
#include "mtc.h"
#include "mtc_mc_emc_regs.h"

void minerva_row_fill(void *bytes, uint32_t khz, uint32_t clk_src, int periodic)
{
    emc_table_t *row = bytes;
    row->rev = 7;
    row->rate_khz = khz;
    row->min_volt = 850;
    row->clk_src_emc = clk_src;
    row->trained = 1;
    row->periodic_training = periodic;
    row->run_clocks = 13;
    row->tree_margin = 1;
    row->num_burst = 221;
    row->num_burst_per_ch = 8;
    row->num_trim = 138;
    row->num_trim_per_ch = 10;
    row->num_mc_regs = 33;
    row->num_up_down = 24;
    row->vref_num = 4;
    row->training_mod_num = 20;
    row->burst_regs.emc_fbio_cfg5 = 1;  // LPDDR4: the next switch reads it back
    row->burst_regs.emc_fbio_cfg7 = 7;  // both channels
    row->burst_regs.emc_cfg_dig_dll = 1;
    row->ptfv_list.ptfv_dvfs_samples = 1;
    row->ptfv_list.ptfv_movavg_weight = 1;
    const u32 tag = khz << 8;
    for (u32 i = 0; i < 8; i++)
        ((u32 *)&row->burst_reg_per_ch)[i] = tag + i;
    for (u32 i = 0; i < 4; i++)
        ((u32 *)&row->vref_perch_regs)[i] = tag + 0x20 + i;
    for (u32 i = 0; i < 10; i++)
        ((u32 *)&row->trim_perch_regs)[i] = tag + 0x40 + i;
}

void minerva_row_per_channel(const void *bytes, struct minerva_per_channel out[MINERVA_PER_CHANNEL])
{
    static const u32 mrw[8] = {EMC0_MRW10, EMC1_MRW10, EMC0_MRW11, EMC1_MRW11,
                               EMC0_MRW12, EMC1_MRW12, EMC0_MRW13, EMC1_MRW13};
    static const u32 vref[4] = {EMC0_TRAINING_OPT_DQS_IB_VREF_RANK0, EMC1_TRAINING_OPT_DQS_IB_VREF_RANK0,
                                EMC0_TRAINING_OPT_DQS_IB_VREF_RANK1, EMC1_TRAINING_OPT_DQS_IB_VREF_RANK1};
    static const u32 trim[10] = {EMC0_CMD_BRLSHFT_0,  EMC1_CMD_BRLSHFT_1,  EMC0_DATA_BRLSHFT_0, EMC1_DATA_BRLSHFT_0,
                                 EMC0_DATA_BRLSHFT_1, EMC1_DATA_BRLSHFT_1, EMC0_QUSE_BRLSHFT_0, EMC1_QUSE_BRLSHFT_1,
                                 EMC0_QUSE_BRLSHFT_2, EMC1_QUSE_BRLSHFT_3};
    const emc_table_t *row = bytes;
    u32 n = 0;
    for (u32 i = 0; i < 8; i++)
        out[n++] = (struct minerva_per_channel){mrw[i], ((const u32 *)&row->burst_reg_per_ch)[i]};
    for (u32 i = 0; i < 4; i++)
        out[n++] = (struct minerva_per_channel){vref[i], ((const u32 *)&row->vref_perch_regs)[i]};
    for (u32 i = 0; i < 10; i++)
        out[n++] = (struct minerva_per_channel){trim[i], ((const u32 *)&row->trim_perch_regs)[i]};
}
