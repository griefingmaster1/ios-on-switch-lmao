// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "drivers/SwitchPower/SwitchCpuTop.h"

#include <gtest/gtest.h>

#include <string>

#include "bazel/testing/source_text.h"

using switch_ios::test::SourceText;

namespace {

TEST(SwitchCpuTop, OnlyANamedOverclockRaisesTheTop)
{
    for (const uint32_t asked : {0u, 1u, 1224000u, 1785000u, 1886999u})
        EXPECT_EQ(switchCpuTopKhz(asked), 1785000u) << asked;
    EXPECT_EQ(switchCpuTopKhz(1887000u), 1887000u);
    EXPECT_EQ(switchCpuTopKhz(1988999u), 1887000u);
    EXPECT_EQ(switchCpuTopKhz(1989000u), 1989000u);
    EXPECT_EQ(switchCpuTopKhz(2091000u), 2091000u);
    EXPECT_EQ(switchCpuTopKhz(~0u), 2091000u);
}

TEST(SwitchCpuTop, EveryRowIsInTheT210sTableWithinItsRail)
{
    const std::string table = SourceText("../../TegraDFLL/linux/drivers/clk/tegra/clk-tegra124-dfll-fcpu.c");
    const size_t begin = table.find("#define CPU_CVB_TABLE_ODN");
    ASSERT_NE(begin, std::string::npos);
    const std::string rows = table.substr(begin, table.find("struct cvb_table", begin) - begin);
    for (const char *row : {"{1785000000UL,\t{1225000,", "{1887000000UL,\t{1225000,", "{1989000000UL,\t{1227500,",
                            "{2091000000UL,\t{1256250,"})
        EXPECT_NE(rows.find(row), std::string::npos) << row;
    EXPECT_NE(table.find("[3] = 2091000000UL,"), std::string::npos);
}

TEST(SwitchCpuTop, OnlyTheIcosaReadsTheArgument)
{
    const std::string thermal = SourceText("../SwitchThermal.cpp");
    const size_t read = thermal.find("\"switch-cpu-khz\"");
    ASSERT_NE(read, std::string::npos);
    EXPECT_EQ(thermal.find("\"switch-cpu-khz\"", read + 1), std::string::npos);
    const size_t guard = thermal.rfind("#if ", read);
    EXPECT_EQ(thermal.compare(guard, 23, "#if SWITCH_BOARD_ICOSA\n"), 0);
}

}  // namespace
