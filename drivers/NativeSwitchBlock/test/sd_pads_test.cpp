// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <gtest/gtest.h>

#include "../SwitchSdPads.h"

namespace {

// SDMMC1_PAD_CFGPADCTRL fallbacks: hekate _sdmmc_pad_config_fallback ORs these in at bit 12.
TEST(SwitchSdPads, EachSocKeepsItsOwnValues)
{
    constexpr const SwitchSdPads &b01 = kSwitchSdPadsT210B01;
    EXPECT_EQ(b01.tap, 11);
    EXPECT_EQ(b01.trim, 14);
    EXPECT_EQ(b01.at1V8.pullDownOffset << 8 | b01.at1V8.pullUpOffset, 0x0606);
    EXPECT_EQ(b01.at1V8.fallback, 0x808);
    EXPECT_FALSE(b01.setsPins);
    EXPECT_TRUE(b01.over200MHz);

    constexpr const SwitchSdPads &t210 = kSwitchSdPadsT210;
    EXPECT_EQ(t210.tap, 4);
    EXPECT_EQ(t210.trim, 2);
    EXPECT_EQ(t210.at1V8.pullDownOffset << 8 | t210.at1V8.pullUpOffset, 0x7b7b);
    EXPECT_EQ(t210.at3V3.pullDownOffset << 8 | t210.at3V3.pullUpOffset, 0x7d00);
    EXPECT_EQ(t210.at1V8.fallback, 0xb0f);
    EXPECT_EQ(t210.at3V3.fallback, 0xc0c);
    EXPECT_EQ(t210.clockPin, 0x2044u);
    EXPECT_FALSE(t210.over200MHz);
}

TEST(SwitchSdPads, TheT210RunsDdr200OnlyWhenAsked)
{
    EXPECT_FALSE(switchSdDdr200Allowed(kSwitchSdPadsT210, false, false));
    EXPECT_TRUE(switchSdDdr200Allowed(kSwitchSdPadsT210, true, false));
    EXPECT_FALSE(switchSdDdr200Allowed(kSwitchSdPadsT210, true, true));
    EXPECT_TRUE(switchSdDdr200Allowed(kSwitchSdPadsT210B01, false, false));
    EXPECT_FALSE(switchSdDdr200Allowed(kSwitchSdPadsT210B01, false, true));
}

TEST(SwitchSdPads, OnlyTheT210CalibratesAgain)
{
    constexpr uint64_t kLast = 5000000000ULL;
    EXPECT_FALSE(switchSdCalibrationDue(kSwitchSdPadsT210, kLast, kLast + 99999999ULL));
    EXPECT_TRUE(switchSdCalibrationDue(kSwitchSdPadsT210, kLast, kLast + 100000000ULL));
    EXPECT_FALSE(switchSdCalibrationDue(kSwitchSdPadsT210B01, 0, kLast));
}

}  // namespace
