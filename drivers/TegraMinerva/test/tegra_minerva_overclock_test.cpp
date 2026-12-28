// SPDX-License-Identifier: BSD-2-Clause-Patent
// The 1862.4 MHz row out of a trained 1600 MHz row (hekate's ODINX02 V9.8.7 values), and which rates ask for it.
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
    ASSERT_EQ(tegra_minerva_oc_row(rows.base, rows.oc), nullptr);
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
    ASSERT_EQ(tegra_minerva_oc_row(rows.base, rows.oc), nullptr);
    EXPECT_EQ(tegra_minerva_le32(rows.oc + TEGRA_MINERVA_OFF_RATE), TEGRA_MINERVA_OC_KHZ);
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
    EXPECT_NE(tegra_minerva_oc_row(rows.base, rows.oc), nullptr);
    minerva_row_1600(rows.base);
    std::memcpy(rows.base + TEGRA_MINERVA_OFF_RATE, &slower, 4);
    EXPECT_NE(tegra_minerva_oc_row(rows.base, rows.oc), nullptr);
    Rows untrainable;
    std::memset(untrainable.base, 0, sizeof(untrainable.base));
    minerva_row_fill(untrainable.base, 1600000, 0x80188000, 1);  // no training steps
    EXPECT_NE(tegra_minerva_oc_row(untrainable.base, untrainable.oc), nullptr);
}

TEST(TegraMinervaOverclock, IsOnlyAskedForByName)
{
    EXPECT_TRUE(tegra_minerva_oc_wanted(1862400));
    EXPECT_TRUE(tegra_minerva_oc_wanted(1862000));
    EXPECT_TRUE(tegra_minerva_oc_wanted(1866000));
    for (const uint32_t khz : {1600000u, 1800000u, 1900000u, 2133000u})
        EXPECT_FALSE(tegra_minerva_oc_wanted(khz)) << khz;
    EXPECT_EQ(TEGRA_MINERVA_OC_DDR_CODE, 44u);
}

}  // namespace
