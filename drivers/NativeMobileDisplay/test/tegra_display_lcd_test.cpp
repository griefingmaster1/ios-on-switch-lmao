// SPDX-License-Identifier: BSD-2-Clause-Patent
// The Switch v1 panels' LP init as packets: every long write carries the bytes its header counts, and every panel is
// left awake long enough to take its registers, then asleep.
#include "drivers/NativeMobileDisplay/TegraDisplayLcd.h"

#include <gtest/gtest.h>

namespace {
using namespace tegra_display_lcd;

constexpr uint32_t kPanels[] = {kPanelAuo62, kPanelInnolux62, kPanelJdi, 0x1020, 0x1030, 0x1040, 0x0F83, 0};

TEST(TegraDisplayLcd, EveryPacketHasTheWordsItsHeaderCounts)
{
    for (const uint32_t panel : kPanels) {
        const Init sequence = init(panel);
        for (size_t i = 0; i < sequence.count; i++) {
            const Packet &p = sequence.packets[i];
            const uint32_t type = p.words[0] & 0xff;
            if (type == 0x39) {
                const uint32_t bytes = p.words[0] >> 8 & 0xffff;
                EXPECT_EQ(p.count, 1 + (bytes + 3) / 4) << std::hex << panel << " packet " << i;
                if (bytes % 4)
                    EXPECT_EQ(p.words[p.count - 1] >> bytes % 4 * 8, 0u) << std::hex << panel << " packet " << i;
            } else {
                EXPECT_TRUE(type == 0x05 || type == 0x15) << std::hex << type;
                EXPECT_EQ(p.count, 1u);
            }
        }
    }
}

TEST(TegraDisplayLcd, EveryPanelWakesOnceAndEndsAsleep)
{
    for (const uint32_t panel : kPanels) {
        const Init sequence = init(panel);
        unsigned out = 0, in = 0;
        for (size_t i = 0; i < sequence.count; i++) {
            const Packet &p = sequence.packets[i];
            if (p.words[0] == kSleepOut[0]) {
                out++;
                EXPECT_GE(p.ms, 120u);
            }
            in += p.words[0] == kSleepIn[0];
        }
        EXPECT_EQ(out, 1u) << std::hex << panel;
        EXPECT_EQ(in, 1u) << std::hex << panel;
        EXPECT_EQ(sequence.packets[sequence.count - 1].words[0], kSleepIn[0]);
        EXPECT_GE(sequence.packets[sequence.count - 1].ms, 50u);
    }
}

TEST(TegraDisplayLcd, EachKnownPanelGetsItsOwnPowerControl)
{
    EXPECT_EQ(init(kPanelAuo62).packets[2].words[1], 0x711148B1u);
    EXPECT_EQ(init(kPanelInnolux62).packets[2].words[1], 0x751548B1u);
    EXPECT_EQ(init(kPanelJdi).count, 12u);
    EXPECT_EQ(init(0x1030).count, 2u);
}
}  // namespace
