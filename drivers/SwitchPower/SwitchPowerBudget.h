// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef SWITCH_POWER_BUDGET_H
#define SWITCH_POWER_BUDGET_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SWITCH_BUDGET_CPU_STOCK_KHZ 1785000u
#define SWITCH_BUDGET_CPU_LPM_KHZ   1224000u
// T210B01's 1843.2 MHz NAPLL VCO has no 768 MHz divider (clock_ceiling_rate drops <= 768 MHz to 460.8 MHz); V1
// clamps policy_max_khz against its own maximum_khz in SwitchGpuPowerPolicy.
#define SWITCH_BUDGET_GPU_STOCK_KHZ 921600u
#define SWITCH_BUDGET_GPU_BOOST_KHZ 921600u
#define SWITCH_BUDGET_GPU_LPM_KHZ   384000u
// The v1's default rate. A v1 overclocked to 921.6 MHz has no divider for it and runs 460.8 MHz instead.
#define SWITCH_BUDGET_GPU_BATTERY_KHZ 768000u

#define SWITCH_BUDGET_TIER_MAX 3u

// What the battery can feed without the cell falling to the MAX77620's 2.8 V low-battery cutoff, which takes the power
// away with no warning. A v1's pack read 3138 mV at 51 % under a four-core benchmark at 1989 MHz and was cut off at 42
// % and 45 % at 1989 MHz. Tier 1 caps the CPU at 1581 MHz (1131 mV, two thirds of 1989's power) and ends a GPU
// overclock, tier 2 caps the CPU at 1224 MHz (under half) and the GPU at 460.8 MHz. Under video that pack averaged
// 3440..3660 mV in tier 1. Charge sets the tier ahead of the load, as the cutoff comes faster than any reading; a low
// reading raises it, charger or not, and holds it until the average recovers.
#define SWITCH_BATTERY_TIER_MAX     2u
#define SWITCH_BATTERY_RECOVERED_MV 3700u

static inline uint32_t switch_power_battery_low_mv(uint8_t tier)
{
    return tier == 0 ? 3400u : tier == 1 ? 3250u : 0u;
}

static inline uint8_t switch_power_battery_tier(uint8_t prev, bool power_in, uint32_t percent, uint32_t mv,
                                                uint32_t avg_mv)
{
    uint8_t tier = prev <= SWITCH_BATTERY_TIER_MAX ? prev : SWITCH_BATTERY_TIER_MAX;
    if (avg_mv >= SWITCH_BATTERY_RECOVERED_MV)
        tier = 0;
    if (mv && tier < SWITCH_BATTERY_TIER_MAX && mv <= switch_power_battery_low_mv(tier))
        ++tier;
    const uint8_t charge = power_in || percent > 60 ? 0 : percent > 20 ? 1 : 2;
    return tier > charge ? tier : charge;
}

// The MAX17050's VALRT_Th (20 mV steps, maximum off): an alert at the reading that raises the tier, none while the cell
// is already there.
static inline uint16_t switch_power_battery_valrt(uint8_t tier, uint32_t mv)
{
    const uint32_t low = switch_power_battery_low_mv(tier);
    return (uint16_t)(0xff00u | (low && mv > low + 40u ? low / 20u : 0u));
}

struct switch_power_budget_input {
    int32_t soc_mc;
    int32_t pcb_mc;
    int32_t gpu_mc;
    int32_t skin_mc;
    int32_t skin_limit_mc;  // the skin estimate of tier 1, the board's own (SwitchThermalCurve.h budgetSkin)
    bool docked;
    bool game_mode;
    bool low_power_mode;
    bool fan_stalled;
    uint8_t battery_tier;  // switch_power_battery_tier
    uint32_t cpu_top_khz;  // the rate tier 0 allows (SwitchCpuTop.h), never below stock
};

struct switch_power_budget {
    uint8_t tier;
    uint32_t cpu_max_khz;
    uint32_t gpu_max_khz;
    bool gpu_boost_allowed;
    bool emc_lpm;
};

// Docked: a display on DisplayPort, a USB-PD contract a dock could give (switch_pd_dock_power), and that power coming
// in (switch_battery_power_in: the input not Hi-Z, inflow not disabled). A display alone (an unpowered USB-C to HDMI
// adapter on battery) is handheld, and so is a dock's contract with no display or with its input off.
static inline bool switch_power_docked(bool display_connected, bool dock_power, bool power_in)
{
    return display_connected && dock_power && power_in;
}

static inline uint8_t switch_power_budget_tier(uint8_t prev, int32_t soc_mc, int32_t skin_mc, int32_t skin_limit_mc)
{
    static const int32_t kSocUp[SWITCH_BUDGET_TIER_MAX] = {72000, 78000, 84000};
    const int32_t skinUp[SWITCH_BUDGET_TIER_MAX] = {skin_limit_mc, skin_limit_mc + 3000, skin_limit_mc + 6000};
    static const int32_t kHyst = 2000;
    uint8_t tier = prev <= SWITCH_BUDGET_TIER_MAX ? prev : SWITCH_BUDGET_TIER_MAX;
    while (tier < SWITCH_BUDGET_TIER_MAX && (soc_mc >= kSocUp[tier] || skin_mc >= skinUp[tier]))
        ++tier;
    while (tier > 0 && soc_mc < kSocUp[tier - 1] - kHyst && skin_mc < skinUp[tier - 1] - kHyst)
        --tier;
    return tier;
}

static inline void switch_power_budget_step(uint8_t prev_tier, const struct switch_power_budget_input *in,
                                            struct switch_power_budget *out)
{
    static const uint32_t kCpuTierKhz[SWITCH_BUDGET_TIER_MAX + 1] = {1785000u, 1581000u, 1428000u, 1122000u};
    static const uint32_t kGpuTierKhz[SWITCH_BUDGET_TIER_MAX + 1] = {SWITCH_BUDGET_GPU_STOCK_KHZ,
                                                                     SWITCH_BUDGET_GPU_STOCK_KHZ, 460800u, 153600u};

    const uint8_t tier = switch_power_budget_tier(prev_tier, in->soc_mc, in->skin_mc, in->skin_limit_mc);
    uint32_t cpu = tier == 0 && in->cpu_top_khz > kCpuTierKhz[0] ? in->cpu_top_khz : kCpuTierKhz[tier];
    uint32_t gpu = kGpuTierKhz[tier];
    bool boost = false;

    if (in->fan_stalled) {
        if (in->soc_mc >= 76000) {
            if (cpu > 918000u)
                cpu = 918000u;
            if (gpu > 153600u)
                gpu = 153600u;
        } else {
            if (cpu > 1224000u)
                cpu = 1224000u;
            if (gpu > 384000u)
                gpu = 384000u;
        }
    } else if (!in->low_power_mode && tier == 0 && (in->docked || in->game_mode) && in->soc_mc < 68000 &&
               in->gpu_mc < 72000 && in->skin_mc < in->skin_limit_mc - 2000) {
        gpu = SWITCH_BUDGET_GPU_BOOST_KHZ;
        boost = true;
    }

    if (in->battery_tier) {
        const uint32_t batteryCpu = in->battery_tier == 1 ? 1581000u : 1224000u;
        if (cpu > batteryCpu)
            cpu = batteryCpu;
        const uint32_t batteryGpu = in->battery_tier == 1 ? SWITCH_BUDGET_GPU_BATTERY_KHZ : 460800u;
        if (gpu > batteryGpu)
            gpu = batteryGpu;
        boost = false;
    }

    if (in->low_power_mode) {
        if (cpu > SWITCH_BUDGET_CPU_LPM_KHZ)
            cpu = SWITCH_BUDGET_CPU_LPM_KHZ;
        if (gpu > SWITCH_BUDGET_GPU_LPM_KHZ)
            gpu = SWITCH_BUDGET_GPU_LPM_KHZ;
        boost = false;
    }

    out->tier = tier;
    out->cpu_max_khz = cpu;
    out->gpu_max_khz = gpu;
    out->gpu_boost_allowed = boost;
    out->emc_lpm = in->low_power_mode;
}

#ifdef __cplusplus
}
#endif
#endif
