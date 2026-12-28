/* SPDX-License-Identifier: MIT */
/* The Switch v1's VDD_GPU for a rate asked for with boot-arg switch-gpu-khz. Its GPCPLL runs without noise-aware mode
 * (gpu_clock.c), so the voltage is L4T's for that mode: tegra210-dvfs.c FIXED_FREQ_CVB_TABLE, which has no temperature
 * terms and asks for more than NA_FREQ_CVB_TABLE. */
#ifndef TEGRA_GM20B_FIXED_PLL_H
#define TEGRA_GM20B_FIXED_PLL_H

#include <stdint.h>

#define TGM_FIXED_UV_STEP 6250
#define TGM_FIXED_UV_MAX 1150000 /* the speedo ID 3 row's max_mv, and the DT's regulator-max */

struct tgm_fixed_pick {
	uint32_t khz;
	int uv;
};

/* The rates on offer divide their VCO down to the 460.8 MHz and 76.8 MHz the power budget and idle clock use, or are
 * the default rate. 844.8 MHz has no divider between itself and 76.8 MHz, so a warm chip would fall that far. */
static const struct {
	uint32_t khz;
	int c0, c1, c2;
} tgm_fixed_cvb[] = {
	{768000, 2458841, -102685, 1632},
	{921600, 2647676, -106455, 1632},
};

static inline int tgm_fixed_div100(int x) /* Linux DIV_ROUND_CLOSEST(x, 100) */
{
	return x > 0 ? (x + 50) / 100 : (x - 50) / 100;
}

/* {wanted_khz, its voltage rounded up to a rail step}, or `fallback` for a rate that is not offered or that this chip's
 * speedo puts above the rail's maximum. Never below the fallback's voltage. */
static inline struct tgm_fixed_pick tgm_fixed_choose(uint32_t wanted_khz, int speedo,
						     struct tgm_fixed_pick fallback)
{
	unsigned int i = 0;

	if (speedo <= 0)
		return fallback;
	for (i = 0; i < sizeof(tgm_fixed_cvb) / sizeof(tgm_fixed_cvb[0]); i++) {
		struct tgm_fixed_pick pick = {wanted_khz, 0};

		if (tgm_fixed_cvb[i].khz != wanted_khz)
			continue;
		pick.uv = tgm_fixed_div100(tgm_fixed_cvb[i].c2 * speedo) + tgm_fixed_cvb[i].c1;
		pick.uv = tgm_fixed_div100(pick.uv * speedo) + tgm_fixed_cvb[i].c0;
		if (pick.uv <= 0 || pick.uv > TGM_FIXED_UV_MAX)
			return fallback;
		pick.uv = (pick.uv + TGM_FIXED_UV_STEP - 1) / TGM_FIXED_UV_STEP * TGM_FIXED_UV_STEP;
		if (pick.uv < fallback.uv)
			pick.uv = fallback.uv;
		return pick;
	}
	return fallback;
}

#endif
