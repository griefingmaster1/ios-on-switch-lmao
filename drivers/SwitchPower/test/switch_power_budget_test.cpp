// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "drivers/SwitchPower/SwitchPowerBudget.h"

#include <gtest/gtest.h>

#include <string>

#include "bazel/testing/source_text.h"

namespace {

switch_power_budget_input coolHandheld()
{
    return {
        .soc_mc = 45000,
        .pcb_mc = 35000,
        .gpu_mc = 45000,
        .skin_mc = 36000,
        .skin_limit_mc = 46000,
        .docked = false,
        .game_mode = false,
        .low_power_mode = false,
        .fan_stalled = false,
        .battery_tier = 0,
        .cpu_top_khz = 1785000,
    };
}

TEST(SwitchPowerBudget, AnOverclockedTopHoldsOnlyWhileCool)
{
    switch_power_budget_input in = coolHandheld();
    in.cpu_top_khz = 2091000;
    switch_power_budget out = {};
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, 2091000u);

    in.soc_mc = 72000;
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, 1581000u);

    in = coolHandheld();
    in.cpu_top_khz = 2091000;
    in.low_power_mode = true;
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, SWITCH_BUDGET_CPU_LPM_KHZ);
}

TEST(SwitchPowerBudget, ABatteryThatSagsIsAskedForLess)
{
    EXPECT_EQ(switch_power_battery_tier(0, false, 90, 3830, 3850), 0u);
    EXPECT_EQ(switch_power_battery_tier(0, false, 60, 3650, 3650), 1u);
    EXPECT_EQ(switch_power_battery_tier(1, false, 21, 3430, 3440), 1u);
    EXPECT_EQ(switch_power_battery_tier(1, false, 20, 3450, 3450), 2u);
    EXPECT_EQ(switch_power_battery_tier(2, true, 30, 3800, 3750), 0u);

    EXPECT_EQ(switch_power_battery_tier(0, false, 89, 3400, 3550), 1u);
    EXPECT_EQ(switch_power_battery_tier(1, false, 89, 3600, 3650), 1u) << "held until the average recovers";
    EXPECT_EQ(switch_power_battery_tier(1, false, 89, 3250, 3400), 2u);
    EXPECT_EQ(switch_power_battery_tier(1, false, 89, 3800, 3700), 0u);
    EXPECT_EQ(switch_power_battery_tier(0, true, 20, 3390, 3500), 1u) << "a weak charger leaves the battery to sag";
    EXPECT_EQ(switch_power_battery_tier(0, false, 90, 0, 0), 0u) << "no reading yet";

    EXPECT_EQ(switch_power_battery_valrt(0, 3800), 0xff00u | 170u);
    EXPECT_EQ(switch_power_battery_valrt(0, 3440), 0xff00u);
    EXPECT_EQ(switch_power_battery_valrt(1, 3390), 0xff00u | 162u);
    EXPECT_EQ(switch_power_battery_valrt(2, 3390), 0xff00u);

    switch_power_budget_input in = coolHandheld();
    in.cpu_top_khz = 1989000;
    in.docked = true;
    switch_power_budget out = {};
    in.battery_tier = 1;
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, 1581000u);
    EXPECT_EQ(out.gpu_max_khz, 768000u) << "the v1's default GPU rate stays, an overclock does not";
    EXPECT_FALSE(out.gpu_boost_allowed);
    in.battery_tier = 2;
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, 1224000u);
    EXPECT_EQ(out.gpu_max_khz, 460800u);
    EXPECT_FALSE(out.gpu_boost_allowed);
}

TEST(SwitchPowerBudget, StockHandheldAllowsFullStockGpuAndCpuAt1785)
{
    const switch_power_budget_input in = coolHandheld();
    switch_power_budget out = {};
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.tier, 0u);
    EXPECT_EQ(out.cpu_max_khz, 1785000u);
    EXPECT_EQ(out.gpu_max_khz, SWITCH_BUDGET_GPU_STOCK_KHZ);
    EXPECT_FALSE(out.gpu_boost_allowed);
    EXPECT_FALSE(out.emc_lpm);
}

TEST(SwitchPowerBudget, DockedOrGameModeAllowsGpuBoostOnlyWithinThermalHeadroom)
{
    switch_power_budget_input in = coolHandheld();
    in.docked = true;
    switch_power_budget out = {};
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.gpu_max_khz, 921600u);
    EXPECT_TRUE(out.gpu_boost_allowed);

    in.docked = false;
    in.game_mode = true;
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.gpu_max_khz, 921600u);
    EXPECT_TRUE(out.gpu_boost_allowed);

    in.soc_mc = 68000;
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.gpu_max_khz, SWITCH_BUDGET_GPU_STOCK_KHZ);
    EXPECT_FALSE(out.gpu_boost_allowed);

    in.soc_mc = 60000;
    in.skin_mc = 44000;
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.gpu_max_khz, SWITCH_BUDGET_GPU_STOCK_KHZ);
    EXPECT_FALSE(out.gpu_boost_allowed);
}

TEST(SwitchPowerBudget, ThermalTiersHaveTwoDegreeHysteresis)
{
    EXPECT_EQ(switch_power_budget_tier(0, 71999, 40000, 46000), 0u);
    EXPECT_EQ(switch_power_budget_tier(0, 72000, 40000, 46000), 1u);
    EXPECT_EQ(switch_power_budget_tier(1, 70000, 40000, 46000), 1u);
    EXPECT_EQ(switch_power_budget_tier(1, 69999, 40000, 46000), 0u);
    EXPECT_EQ(switch_power_budget_tier(0, 84000, 40000, 46000), 3u);
    EXPECT_EQ(switch_power_budget_tier(3, 81999, 40000, 46000), 2u);
    EXPECT_EQ(switch_power_budget_tier(0, 50000, 49000, 46000), 2u);
    EXPECT_EQ(switch_power_budget_tier(0, 50000, 57999, 58000), 0u);
    EXPECT_EQ(switch_power_budget_tier(0, 50000, 58000, 58000), 1u);
}

TEST(SwitchPowerBudget, LowPowerModeOverridesBoostAndCapsBothDomains)
{
    switch_power_budget_input in = coolHandheld();
    in.docked = true;
    in.game_mode = true;
    in.low_power_mode = true;
    switch_power_budget out = {};
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, 1224000u);
    EXPECT_EQ(out.gpu_max_khz, 384000u);
    EXPECT_FALSE(out.gpu_boost_allowed);
    EXPECT_TRUE(out.emc_lpm);
}

TEST(SwitchPowerBudget, StalledFanTightensBudgetWithoutBoost)
{
    switch_power_budget_input in = coolHandheld();
    in.docked = true;
    in.fan_stalled = true;
    switch_power_budget out = {};
    switch_power_budget_step(0, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, 1224000u);
    EXPECT_EQ(out.gpu_max_khz, 384000u);
    EXPECT_FALSE(out.gpu_boost_allowed);

    in.soc_mc = 76000;
    switch_power_budget_step(out.tier, &in, &out);
    EXPECT_EQ(out.cpu_max_khz, 918000u);
    EXPECT_EQ(out.gpu_max_khz, 153600u);
}

TEST(SwitchPowerBudget, DockedNeedsADisplayAndADocksPowerComingIn)
{
    EXPECT_TRUE(switch_power_docked(true, true, true));
    EXPECT_FALSE(switch_power_docked(true, true, false));
    EXPECT_FALSE(switch_power_docked(true, false, true));
    EXPECT_FALSE(switch_power_docked(false, true, true));
}

TEST(SwitchPowerBudget, ThermalDecidesDockedOnce)
{
    const std::string thermal = switch_ios::test::StripComments(switch_ios::test::SourceText("../SwitchThermal.cpp"));
    const auto docked = switch_ios::test::Block(thermal, "extern \"C\" bool switch_power_is_docked(void)");
    for (const char *input :
         {"switch_displayport_connected()", "switch_pd_dock_power()", "switch_battery_power_in()"}) {
        EXPECT_TRUE(docked.after("switch_power_docked(").has(input)) << input;
    }
    for (const char *user : {"void SwitchThermal::selectProfile()", "void SwitchThermal::applyBudget("})
        EXPECT_TRUE(switch_ios::test::Block(thermal, user).has("switch_power_is_docked()")) << user;
}

}  // namespace
