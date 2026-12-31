// SPDX-License-Identifier: BSD-2-Clause-Patent
// Fan curve level 0<->1 hysteresis, TMP451 limit cache, and lock/atomic source guards for SwitchThermal/SwitchSensors.
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>

#include "../SwitchThermalCurve.h"
#include "bazel/testing/source_text.h"

using switch_ios::test::Body;
using switch_ios::test::SourceText;
using testing::HasSubstr;
using testing::Not;

TEST(SwitchThermalFan, Level1HysteresisPrevents36CFlappingOnBothProfiles)
{
    using namespace switch_thermal;
    for (const Profile &p : {kAula.profiles[0], kAula.profiles[1], kIcosa.profiles[0], kIcosa.profiles[1]}) {
        EXPECT_EQ(p.trip[1], 36000) << p.name;
        EXPECT_EQ(p.hysteresis[1], 2000) << p.name;
        EXPECT_EQ(p.pwm[0], 0u) << p.name;
        EXPECT_EQ(p.pwm[1], 0u) << p.name;

        unsigned level = 0;
        level = stepFanLevel(p, level, 35999);
        EXPECT_EQ(level, 0u) << p.name;
        level = stepFanLevel(p, level, 36000);
        EXPECT_EQ(level, 1u) << p.name;

        // Oscillating right below 36 C must hold level 1 instead of flapping 1 -> 0 -> 1.
        for (const int t : {35999, 35500, 34500, 34000}) {
            level = stepFanLevel(p, level, t);
            EXPECT_EQ(level, 1u) << p.name << " at " << t;
        }
        level = stepFanLevel(p, level, 33999);
        EXPECT_EQ(level, 0u) << p.name;

        // Cooling from level 2 (drops below 36.1 C) lands cleanly in level 1 without falling straight to 0.
        level = stepFanLevel(p, 0, 40000);
        EXPECT_EQ(level, 2u) << p.name;
        level = stepFanLevel(p, level, 36099);
        EXPECT_EQ(level, 1u) << p.name;
    }
}

int offsetMilliC(const switch_thermal::Board &board)
{
    return static_cast<int8_t>(board.remoteOffset[0]) * 1000 + (board.remoteOffset[1] >> 4) * 625 / 10;
}

TEST(SwitchThermalFan, EachBoardHasItsOwnDiodeOffsetAndCurve)
{
    using namespace switch_thermal;
    EXPECT_EQ(offsetMilliC(kAula), -12500);
    EXPECT_EQ(offsetMilliC(kIcosa), 0);

    const Profile &p = kIcosa.profiles[1];
    EXPECT_EQ(p.pwm[stepFanLevel(p, 0, skin(p.soc, 40000))], 0u);
    EXPECT_EQ(p.pwm[stepFanLevel(p, 0, skin(p.soc, 41000))], 51u);
    EXPECT_EQ(p.pwm[stepFanLevel(p, 0, skin(p.soc, 56000))], 102u);
    EXPECT_EQ(p.pwm[stepFanLevel(p, 0, skin(p.soc, 78000))], 255u);
}

TEST(SwitchThermalFan, TheFanIsNearFullBeforeTheBudgetSlowsAHandheldV1)
{
    using namespace switch_thermal;
    const Profile &p = kIcosa.profiles[1];
    EXPECT_GE(p.pwm[stepFanLevel(p, 0, p.budgetSkin)], 204u);
    EXPECT_LT(skin(p.soc, 72000), p.budgetSkin);
}

TEST(SwitchThermalFan, AWarmBatteryKeepsAV1sFanUp)
{
    using namespace switch_thermal;
    const BatteryFan &fan = kIcosa.battery;
    unsigned step = stepBatteryFan(fan, 0, 36999);
    EXPECT_EQ(batteryDrive(fan, step), 0u);
    step = stepBatteryFan(fan, step, 37000);
    EXPECT_EQ(batteryDrive(fan, step), 102u);
    step = stepBatteryFan(fan, step, 39500);
    EXPECT_EQ(batteryDrive(fan, step), 178u);
    step = stepBatteryFan(fan, step, 42000);
    EXPECT_EQ(batteryDrive(fan, step), 255u);
    step = stepBatteryFan(fan, step, 41000);
    EXPECT_EQ(batteryDrive(fan, step), 255u);
    step = stepBatteryFan(fan, step, 40000);
    EXPECT_EQ(batteryDrive(fan, step), 178u);
    EXPECT_EQ(stepBatteryFan(fan, step, 35000), 0u);

    // The last step comes before iOS 27's model of the case (0.88 battery + 0.13 PCB - 0.22 C) slows it down at 43 C.
    EXPECT_LT(fan.trip[kBatterySteps - 1] * 88 / 100 + 48000 * 13 / 100 - 220, 43000);
    EXPECT_EQ(stepBatteryFan(kAula.battery, 0, 60000), 0u);
}

TEST(SwitchThermalFan, AV1sHandheldFanDoesNotFlapAtItsSecondSpeed)
{
    using namespace switch_thermal;
    const Profile &p = kIcosa.profiles[1];
    unsigned level = stepFanLevel(p, 0, 48039);
    EXPECT_EQ(p.pwm[level], 102u);
    level = stepFanLevel(p, level, 47868);
    EXPECT_EQ(p.pwm[level], 102u);
    EXPECT_EQ(p.pwm[stepFanLevel(p, level, 45900)], 51u);
}

TEST(SwitchThermalFan, LimitCacheSkipsUnchangedWritesAndInvalidates)
{
    switch_thermal::LimitCache cache;
    EXPECT_FALSE(cache.matches(50, 30, 45, 25));
    cache.update(50, 30, 45, 25);
    EXPECT_TRUE(cache.matches(50, 30, 45, 25));
    EXPECT_FALSE(cache.matches(51, 30, 45, 25));
    EXPECT_FALSE(cache.matches(50, 29, 45, 25));
    EXPECT_FALSE(cache.matches(50, 30, 46, 25));
    EXPECT_FALSE(cache.matches(50, 30, 45, 24));
    cache.invalidate();
    EXPECT_FALSE(cache.matches(50, 30, 45, 25));
}

TEST(SwitchThermalSource, SkipsUnchangedLimitsAndGatesFanLogs)
{
    const std::string thermal = SourceText("../SwitchThermal.cpp");
    const std::string arm = Body(thermal, "bool SwitchThermal::armAlert(");
    EXPECT_THAT(arm, HasSubstr("if (limits.matches(socHigh, socLow, pcbHigh, pcbLow))"));
    EXPECT_THAT(arm, HasSubstr("limits.update(socHigh, socLow, pcbHigh, pcbLow);"));

    const std::string eval = Body(thermal, "bool SwitchThermal::evaluate()");
    EXPECT_THAT(eval, HasSubstr("if (announced && target != drive && !reportedCritical)"));
    EXPECT_THAT(eval, HasSubstr("#if DEVELOPMENT || DEBUG"));
    EXPECT_THAT(eval, HasSubstr("if (target < batteryFloor)\n        target = batteryFloor;"));
    EXPECT_THAT(Body(SourceText("../../SwitchBattery/SwitchBattery.cpp"), "void storeTemperature("),
                HasSubstr("switch_thermal_battery_changed();"));

    EXPECT_THAT(thermal, HasSubstr("{RemoteOffsetHigh, kBoard.remoteOffset[0]}"));
    EXPECT_THAT(thermal, HasSubstr("{RemoteOffsetLow, kBoard.remoteOffset[1]}"));

    const std::string sensors = SourceText("../SwitchSensors.cpp");
    const std::string note = Body(sensors, "void noteSource(");
    EXPECT_THAT(note, HasSubstr("__atomic_load_n(&gSourceDown, __ATOMIC_RELAXED)"));
    const std::string ans = Body(sensors, "OSObject *answer(");
    EXPECT_THAT(ans, HasSubstr("__atomic_load_n(&gServed, __ATOMIC_RELAXED)"));
}
