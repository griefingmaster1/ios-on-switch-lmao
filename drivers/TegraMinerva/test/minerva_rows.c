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

static burst_regs_t *variant_of(emc_table_t *row, int variant)
{
    burst_regs_t *const all[4] = {&row->burst_regs, &row->shadow_regs_ca_train, &row->shadow_regs_quse_train,
                                  &row->shadow_regs_rdwr_train};
    return all[variant];
}

static void scaled_of(burst_regs_t *r, u32 *out[MINERVA_DELAYS])
{
    u32 *const all[MINERVA_DELAYS] = {
        &r->emc_rc,       &r->emc_rfc,     &r->emc_rfcpb,   &r->emc_ras,      &r->emc_rp,      &r->emc_r2p,
        &r->emc_w2p,      &r->emc_w2r,     &r->emc_rd_rcd,  &r->emc_wr_rcd,   &r->emc_rrd,     &r->emc_tfaw,
        &r->emc_trpab,    &r->emc_txsr,    &r->emc_txsrdll, &r->emc_tcke,     &r->emc_tckesr,  &r->emc_tpd,
        &r->emc_cke2pden, &r->emc_pdex2wr, &r->emc_pdex2rd, &r->emc_pdex2mrr, &r->emc_rw2pden,
    };
    for (u32 i = 0; i < MINERVA_DELAYS; i++)
        out[i] = all[i];
}

void minerva_row_1600(void *bytes)
{
    static const u32 scaled[MINERVA_DELAYS] = {
        96, 288, 144, 68, 29, 12, 45, 33, 29, 29, 16, 64, 34, 300, 300, 13, 24, 12, 14, 16, 16, 46, 56,
    };
    emc_table_t *row = bytes;
    minerva_row_fill(row, 1600000, 0x80188000, 1);
    row->needs_training = 0x2f0;
    row->run_clocks = 64;
    row->ptfv_list.ptfv_write_samples = 1;
    for (int v = 0; v < 4; v++) {
        burst_regs_t *r = variant_of(row, v);
        u32 *at[MINERVA_DELAYS];
        *r = row->burst_regs;
        scaled_of(r, at);
        for (u32 i = 0; i < MINERVA_DELAYS; i++)
            *at[i] = scaled[i];
        r->emc_zcal_wait_cnt = 0x310640;
        r->emc_training_vref_settle = 0x40320;
        r->emc_refresh = 6176;
        r->emc_quse = 36;
    }
    /* what training left */
    row->trained_dram_clktree_c0d0u0 = row->current_dram_clktree_c1d1u1 = 1234;
    row->ptfv_list.ptfv_dqsosc_movavg_c0d0u0 = 123400;
    row->trim_regs.emc_pmacro_ob_ddll_long_dq_rank0_0 = 0x210031;
}

void minerva_row_delays(void *bytes, int variant, struct minerva_delays *out)
{
    burst_regs_t *r = variant_of(bytes, variant);
    u32 *at[MINERVA_DELAYS];
    scaled_of(r, at);
    for (u32 i = 0; i < MINERVA_DELAYS; i++)
        out->scaled[i] = *at[i];
    out->zcal = r->emc_zcal_wait_cnt;
    out->vref_settle = r->emc_training_vref_settle;
    out->refresh = r->emc_refresh;
    out->quse = r->emc_quse;
}

uint32_t minerva_row_training_leftovers(const void *bytes)
{
    const emc_table_t *row = bytes;
    return row->trained_dram_clktree_c0d0u0 | row->current_dram_clktree_c1d1u1 |
           row->ptfv_list.ptfv_dqsosc_movavg_c0d0u0 | row->trim_perch_regs.emc0_data_brlshft_0 |
           (row->trim_regs.emc_pmacro_ob_ddll_long_dq_rank0_0 ^ 0x1e0026) |
           (row->burst_reg_per_ch.emc0_mrw12 ^ 0x8c0e4848);
}
