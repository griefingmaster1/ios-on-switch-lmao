// SPDX-License-Identifier: GPL-2.0
// TegraMinervaOverclock.h over hekate's GPL-2.0 row type.
#include "TegraMinervaOverclock.h"
#undef NULL /* as in TegraMinervaCell.c */
#include "mtc.h"
#include "mtc_untrained_1600.h"
#include <string.h>

_Static_assert(sizeof(trim_regs_t) == sizeof(untrained_1600_trim_regs), "the untrained trimmers' layout");

#define TRAINING_1600 (NEEDS_TRAINING_WR | NEEDS_TRAINING_WR_VREF | NEEDS_TRAINING_RD | NEEDS_TRAINING_RD_VREF | \
		       NEEDS_TRAINING_IN_SELF_REFRESH)

static u32 clocks(u32 at_1600, u32 khz)
{
	return (u32)(((unsigned long long)at_1600 * khz + TEGRA_MINERVA_TIMED_MAX_KHZ - 1) / TEGRA_MINERVA_TIMED_MAX_KHZ);
}

static u32 clocks_within(u32 at_1600, u32 khz, u32 field)
{
	const u32 n = clocks(at_1600, khz);
	return n < field ? n : field;
}

/* Only minimum delays: a longer one is always allowed. The refresh interval, a maximum, keeps its 1600 MHz count and so
 * comes round sooner. */
static void scale(burst_regs_t *r, u32 khz)
{
	u32 *const delays[] = {
		&r->emc_rc,	  &r->emc_rfc,	   &r->emc_rfcpb,    &r->emc_ras,     &r->emc_rp,	&r->emc_r2p,
		&r->emc_w2p,	  &r->emc_w2r,	   &r->emc_rd_rcd,   &r->emc_wr_rcd,  &r->emc_rrd,	&r->emc_tfaw,
		&r->emc_trpab,	  &r->emc_txsr,	   &r->emc_txsrdll,  &r->emc_tcke,    &r->emc_tckesr,	&r->emc_tpd,
		&r->emc_cke2pden, &r->emc_pdex2wr, &r->emc_pdex2rd,  &r->emc_pdex2mrr, &r->emc_rw2pden,
	};
	for (u32 i = 0; i < sizeof(delays) / sizeof(delays[0]); i++)
		*delays[i] = clocks(*delays[i], khz);

	/* ZQ calibration (bits 0-10) and latch (16-21) waits, which their fields cap from 2047 MHz: 0.96 us of the 1 us at
	 * 2131.2 MHz, where the overclocks this follows leave 0.75. Then the settling time of a VREF step in training (0-15). */
	const u32 zcal = r->emc_zcal_wait_cnt, settle = r->emc_training_vref_settle;
	r->emc_zcal_wait_cnt = (zcal & ~0x3f07ffu) | clocks_within(zcal >> 16 & 0x3f, khz, 0x3f) << 16 |
			       clocks_within(zcal & 0x7ff, khz, 0x7ff);
	r->emc_training_vref_settle = (settle & ~0xffffu) | clocks_within(settle & 0xffff, khz, 0xffff);
}

const char *tegra_minerva_oc_row(const void *base, uint32_t khz, void *oc)
{
	const emc_table_t *from = base;
	emc_table_t *row = oc;

	if (from->rate_khz != TEGRA_MINERVA_TIMED_MAX_KHZ || !from->trained)
		return "no trained 1600 MHz row to build a faster one from";
	if ((from->needs_training & 0x3ff) != TRAINING_1600 || from->training_pattern > 4 || from->num_burst != 221 ||
	    from->num_burst_per_ch != 8 || from->num_trim != 138 || from->num_trim_per_ch != 10 ||
	    from->training_mod_num != 20)
		return "hekate's 1600 MHz row is not the one faster rows are built from";

	memcpy(row, from, sizeof(*row));
	row->rate_khz = khz;
	row->min_volt = TEGRA_MINERVA_OC_CORE_MV;
	row->trained = 0;
	memset(&row->trained_dram_clktree_c0d0u0, 0, 16 * sizeof(u32)); /* trained and current */
	memset(&row->ptfv_list, 0, 8 * sizeof(u32));			 /* the moving averages before its constants */
	memcpy(&row->trim_regs, untrained_1600_trim_regs, sizeof(untrained_1600_trim_regs));
	memset(&row->trim_perch_regs, 0, sizeof(row->trim_perch_regs));
	row->burst_reg_per_ch.emc0_mrw12 = untrained_1600_mrw12_13[0];
	row->burst_reg_per_ch.emc1_mrw12 = untrained_1600_mrw12_13[1];
	row->burst_reg_per_ch.emc0_mrw13 = untrained_1600_mrw12_13[2];
	row->burst_reg_per_ch.emc1_mrw13 = untrained_1600_mrw12_13[3];

	scale(&row->burst_regs, khz);
	scale(&row->shadow_regs_ca_train, khz);
	scale(&row->shadow_regs_quse_train, khz);
	scale(&row->shadow_regs_rdwr_train, khz);
	return 0;
}
