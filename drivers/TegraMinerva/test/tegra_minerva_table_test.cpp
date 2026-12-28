// SPDX-License-Identifier: BSD-2-Clause-Patent
// TegraMinervaTable.h over rows laid out as hekate's L4T launch leaves them at 0xFFE80000: its trimmed, trained table
// (204, 408, 800, 1331.2, 1600 MHz; min_volt and periodic_training as hekate's ODINX02 V9.8.7 table has them).
#include "drivers/TegraMinerva/TegraMinervaTable.h"

#include <gtest/gtest.h>

#include <cstring>
#include <vector>

namespace {

struct Row {
    uint32_t rev, khz, mv, src, trained, periodic;
};

void put(std::vector<uint8_t> &t, size_t at, uint32_t v)
{
    std::memcpy(t.data() + at, &v, 4);  // little-endian host, as the T210
}

std::vector<uint8_t> table(const std::vector<Row> &rows, size_t slots = TEGRA_MINERVA_MAX_ROWS)
{
    std::vector<uint8_t> t(slots * TEGRA_MINERVA_ROW_BYTES, 0);
    for (size_t i = 0; i < rows.size(); i++) {
        const size_t b = i * TEGRA_MINERVA_ROW_BYTES;
        put(t, b + TEGRA_MINERVA_OFF_REV, rows[i].rev);
        put(t, b + TEGRA_MINERVA_OFF_RATE, rows[i].khz);
        put(t, b + TEGRA_MINERVA_OFF_MIN_MV, rows[i].mv);
        put(t, b + TEGRA_MINERVA_OFF_CLK_SRC, rows[i].src);
        put(t, b + TEGRA_MINERVA_OFF_TRAINED, rows[i].trained);
        put(t, b + TEGRA_MINERVA_OFF_PERIODIC, rows[i].periodic);
    }
    return t;
}

const std::vector<Row> kHekate = {
    {7, 204000, 800, 0x40188002, 1, 0},  {7, 408000, 812, 0xe0188000, 1, 0},  {7, 800000, 825, 0x80188000, 1, 0},
    {7, 1331200, 850, 0x80188000, 1, 1}, {7, 1600000, 887, 0x80188000, 1, 1},
};

TEST(TegraMinervaTable, ScansHekatesTrimmedTableAndStopsAtTheZeroes)
{
    const auto t = table(kHekate);
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    ASSERT_EQ(tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS), 5u);
    EXPECT_EQ(rows[2].khz, 800000u);
    EXPECT_EQ(rows[4].khz, 1600000u);
    EXPECT_EQ(rows[4].min_mv, 887u);
    EXPECT_EQ(rows[4].periodic, 1u);
}

TEST(TegraMinervaTable, StopsAtAnotherRevisionAFallingRateOrNoSource)
{
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    auto r = kHekate;
    r[3].rev = 3;
    auto t = table(r);
    EXPECT_EQ(tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS), 3u);
    r = kHekate;
    r[3].khz = 800000;
    t = table(r);
    EXPECT_EQ(tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS), 3u);
    r = kHekate;
    r[1].src = 0;
    t = table(r);
    EXPECT_EQ(tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS), 1u);
    const std::vector<uint8_t> zeroes(TEGRA_MINERVA_MAX_ROWS * TEGRA_MINERVA_ROW_BYTES, 0);
    EXPECT_EQ(tegra_minerva_scan(zeroes.data(), zeroes.size(), rows, TEGRA_MINERVA_MAX_ROWS), 0u);
}

TEST(TegraMinervaTable, NeverReadsPastTheBytesOrTheRows)
{
    const auto t = table(kHekate);
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    EXPECT_EQ(tegra_minerva_scan(t.data(), 3 * TEGRA_MINERVA_ROW_BYTES + 100, rows, TEGRA_MINERVA_MAX_ROWS), 3u);
    EXPECT_EQ(tegra_minerva_scan(t.data(), t.size(), rows, 2), 2u);
}

TEST(TegraMinervaTable, MatchesTheCarRateToItsRow)
{
    const auto t = table(kHekate);
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    const unsigned n = tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS);
    EXPECT_EQ(tegra_minerva_row_of(rows, n, 800000), 2);
    EXPECT_EQ(tegra_minerva_row_of(rows, n, 799999), 2);
    EXPECT_EQ(tegra_minerva_row_of(rows, n, 1600000), 4);
    EXPECT_EQ(tegra_minerva_row_of(rows, n, 1065600), -1);
    EXPECT_EQ(tegra_minerva_row_of(rows, n, 0), -1);
}

TEST(TegraMinervaTable, PicksTheNamedRowOrTheOneBelow)
{
    auto r = kHekate;
    r[3].khz = 1331200;
    const auto t = table(r);
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    const unsigned n = tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS);
    for (const uint32_t khz : {1330000u, 1331000u, 1331200u, 1333000u, 1500000u})
        EXPECT_EQ(tegra_minerva_pick(rows, n, khz), 3) << khz;
    EXPECT_EQ(tegra_minerva_pick(rows, n, 1200000), 2);
    EXPECT_EQ(tegra_minerva_pick(rows, n, 1600000), 4);
    EXPECT_EQ(tegra_minerva_pick(rows, n, 100000), -1);
}

TEST(TegraMinervaTable, RefusesUntrainedRowsLowCoreAndUnknownRates)
{
    auto r = kHekate;
    auto t = table(r);
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    unsigned n = tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS);
    EXPECT_EQ(tegra_minerva_refusal(rows, n, 2, 4, 1125), nullptr);  // hekate's VDD_CORE on the T210
    EXPECT_NE(tegra_minerva_refusal(rows, n, 2, 4, 875), nullptr);
    EXPECT_NE(tegra_minerva_refusal(rows, n, 2, 4, 0), nullptr);  // SD0 unreadable
    EXPECT_NE(tegra_minerva_refusal(rows, n, -1, 4, 1125), nullptr);
    EXPECT_NE(tegra_minerva_refusal(rows, n, 2, 5, 1125), nullptr);
    r[4].trained = 0;
    t = table(r);
    n = tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS);
    EXPECT_NE(tegra_minerva_refusal(rows, n, 2, 4, 1125), nullptr);
}

// hekate's ram_oc row is the 1600 MHz row with another rate: running it would clock the DRAM past its timings.
TEST(TegraMinervaTable, LeavesOutTheRamOcRowWithoutItsOwnTimings)
{
    auto r = kHekate;
    r.push_back(r.back());
    r.back().khz = 1862400;
    const auto t = table(r);
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    const unsigned n = tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS);
    ASSERT_EQ(n, kHekate.size());
    EXPECT_EQ(rows[tegra_minerva_pick(rows, n, 1862400)].khz, 1600000u);
}

// SC7 goes through the 204 MHz row and comes back to the row left, also when the CAR's reading is just under its rate.
TEST(TegraMinervaTable, Sc7HoldsTheRowItLeft)
{
    const auto t = table(kHekate);
    tegra_minerva_row rows[TEGRA_MINERVA_MAX_ROWS];
    const unsigned n = tegra_minerva_scan(t.data(), t.size(), rows, TEGRA_MINERVA_MAX_ROWS);
    EXPECT_EQ(tegra_minerva_pick(rows, n, TEGRA_MINERVA_SC7_KHZ), 0);
    EXPECT_EQ(rows[0].khz, TEGRA_MINERVA_SC7_KHZ);
    for (const uint32_t khz : {800000u, 1600000u}) {
        EXPECT_EQ(tegra_minerva_sc7_held(rows, n, khz), khz);
        EXPECT_EQ(tegra_minerva_sc7_held(rows, n, khz - 1), khz);
    }
    EXPECT_EQ(tegra_minerva_sc7_held(rows, n, 204000), 0u);
    EXPECT_EQ(tegra_minerva_sc7_held(rows, n, 1000000), 0u);
    EXPECT_TRUE(tegra_minerva_at_sc7_rate(204000));
    EXPECT_FALSE(tegra_minerva_at_sc7_rate(800000));
    EXPECT_FALSE(tegra_minerva_at_sc7_rate(0));
}

}  // namespace
