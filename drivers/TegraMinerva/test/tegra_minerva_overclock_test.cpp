// SPDX-License-Identifier: BSD-2-Clause-Patent
// The rows above 1600 MHz out of a trained 1600 MHz row (hekate's ODINX02 V9.8.7 values), and which rates ask for it.
#include "drivers/TegraMinerva/TegraMinervaOverclock.h"
#include "drivers/TegraMinerva/test/minerva_rows.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstring>

namespace {

struct Rows {
    alignas(64) uint8_t base[TEGRA_MINERVA_ROW_BYTES] = {};
    alignas(64) uint8_t oc[TEGRA_MINERVA_ROW_BYTES] = {};

    Rows()
    {
        minerva_row_1600(base);
    }
};

TEST(TegraMinervaOverclock, KeepsEachMinimumDelayInNanoseconds)
{
    Rows rows;
    ASSERT_EQ(tegra_minerva_oc_row(rows.base, 1862400, rows.oc), nullptr);
    for (int variant = 0; variant < 4; variant++) {
        minerva_delays was, now;
        minerva_row_delays(rows.base, variant, &was);
        minerva_row_delays(rows.oc, variant, &now);
        for (unsigned i = 0; i < MINERVA_DELAYS; i++) {
            ASSERT_NE(was.scaled[i], 0u) << i;
            EXPECT_EQ(now.scaled[i], static_cast<uint32_t>(std::ceil(was.scaled[i] * 1862.4 / 1600.0))) << i;
        }
        EXPECT_EQ(was.zcal, 0x310640u);
        EXPECT_EQ(now.zcal, 58u << 16 | 1863u);
        EXPECT_EQ(now.vref_settle, 0x40000u | 932u);
        EXPECT_EQ(now.refresh, was.refresh);
        EXPECT_EQ(now.quse, was.quse);
    }
}

TEST(TegraMinervaOverclock, StartsUntrainedWithoutThe1600MHzResults)
{
    Rows rows;
    ASSERT_EQ(tegra_minerva_oc_row(rows.base, 1862400, rows.oc), nullptr);
    EXPECT_EQ(tegra_minerva_le32(rows.oc + TEGRA_MINERVA_OFF_RATE), 1862400u);
    EXPECT_EQ(tegra_minerva_le32(rows.oc + TEGRA_MINERVA_OFF_TRAINED), 0u);
    EXPECT_EQ(tegra_minerva_le32(rows.oc + TEGRA_MINERVA_OFF_MIN_MV), 1125u);
    EXPECT_EQ(minerva_row_training_leftovers(rows.base) == 0, false);
    EXPECT_EQ(minerva_row_training_leftovers(rows.oc), 0u);
}

TEST(TegraMinervaOverclock, RefusesARowItWasNotBuiltFor)
{
    Rows rows;
    const uint32_t zero = 0, slower = 1331200;
    std::memcpy(rows.base + TEGRA_MINERVA_OFF_TRAINED, &zero, 4);
    EXPECT_NE(tegra_minerva_oc_row(rows.base, 1862400, rows.oc), nullptr);
    minerva_row_1600(rows.base);
    std::memcpy(rows.base + TEGRA_MINERVA_OFF_RATE, &slower, 4);
    EXPECT_NE(tegra_minerva_oc_row(rows.base, 1862400, rows.oc), nullptr);
    Rows untrainable;
    std::memset(untrainable.base, 0, sizeof(untrainable.base));
    minerva_row_fill(untrainable.base, 1600000, 0x80188000, 1);  // no training steps
    EXPECT_NE(tegra_minerva_oc_row(untrainable.base, 1862400, untrainable.oc), nullptr);
}

TEST(TegraMinervaOverclock, CapsTheWaitsTheirFieldsCannotHold)
{
    Rows rows;
    ASSERT_EQ(tegra_minerva_oc_row(rows.base, 2131200, rows.oc), nullptr);
    minerva_delays was, now;
    minerva_row_delays(rows.base, 0, &was);
    minerva_row_delays(rows.oc, 0, &now);
    for (unsigned i = 0; i < MINERVA_DELAYS; i++)
        EXPECT_EQ(now.scaled[i], static_cast<uint32_t>(std::ceil(was.scaled[i] * 2131.2 / 1600.0))) << i;
    EXPECT_EQ(now.zcal, 0x3f07ffu);
}

TEST(TegraMinervaOverclock, IsOnlyAskedForByName)
{
    constexpr struct {
        uint32_t want, khz, mv;
        uint8_t code;
    } kSteps[] = {
        {1733000, 1728000, 1125, 42}, {1862400, 1862400, 1150, 44}, {1866000, 1862400, 1150, 44},
        {1933000, 1932800, 1175, 46}, {2000000, 1996800, 1175, 46}, {2066000, 2064000, 1200, 48},
        {2131200, 2131200, 1200, 48}, {2133000, 2131200, 1200, 48},
    };

    for (const auto &step : kSteps) {
        const tegra_minerva_oc_step *named = tegra_minerva_oc_named(step.want);
        ASSERT_NE(named, nullptr) << step.want;
        EXPECT_EQ(named->khz, step.khz);
        EXPECT_EQ(named->ddr_mv, step.mv);
        EXPECT_EQ(tegra_minerva_sd1_code(named->ddr_mv), step.code);
    }
    for (const uint32_t khz : {1600000u, 1800000u, 1900000u, 2200000u, 2400000u})
        EXPECT_EQ(tegra_minerva_oc_named(khz), nullptr) << khz;
}

}  // namespace
