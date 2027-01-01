// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <gtest/gtest.h>

#include <cstring>
#include <vector>

#include "../ACMContexts.h"
#include "bazel/testing/source_text.h"

namespace {

struct Bench {
    acm::Contexts<4> contexts;
    uint8_t seed = 0;
    acm::Reply reply;

    uint32_t call(const void *owner, uint8_t command, const std::vector<uint8_t> &payload = {}, size_t capacity = 64)
    {
        std::vector<uint8_t> in = {'D', 'R', 'C', 'S', command, 0, 0, acm::kVersion};
        in.insert(in.end(), payload.begin(), payload.end());
        uint8_t fresh[acm::kHandle];
        memset(fresh, ++seed, sizeof fresh);
        reply = {};
        return contexts.perform(owner, in.data(), in.size(), fresh, capacity, &reply);
    }

    std::vector<uint8_t> handle() const
    {
        return {reply.bytes, reply.bytes + acm::kHandle};
    }

    uint32_t word(size_t at) const
    {
        uint32_t value;
        memcpy(&value, reply.bytes + at, sizeof value);
        return value;
    }
};

const int kCoreauthd = 0, kPhotos = 0;

}  // namespace

TEST(ACMContexts, CreateAnswersTheSizesLibACMChecks)
{
    Bench b;
    for (const uint8_t command : {acm::kCreateTracked, acm::kCreateTrackedFlagged}) {
        ASSERT_EQ(b.call(&kCoreauthd, command, {}, 21), acm::kSuccess);
        EXPECT_EQ(b.reply.size, 21u);
        EXPECT_EQ(b.reply.bytes[16], acm::kLogErrors);
        EXPECT_NE(b.word(17), 0u);
    }
    ASSERT_EQ(b.call(&kCoreauthd, acm::kCreate, {}, 17), acm::kSuccess);
    EXPECT_EQ(b.reply.size, 17u);
}

TEST(ACMContexts, AContextIsKnownFromAnyConnectionUntilItIsDeleted)
{
    Bench b;
    ASSERT_EQ(b.call(&kCoreauthd, acm::kCreateTracked), acm::kSuccess);
    const auto handle = b.handle();
    const uint32_t tracking = b.word(17);
    EXPECT_EQ(b.call(&kPhotos, acm::kExternalForm, handle), acm::kSuccess);
    EXPECT_EQ(b.reply.size, 0u);
    ASSERT_EQ(b.call(&kPhotos, acm::kLookupTracked, handle, 9), acm::kSuccess);
    EXPECT_EQ(b.reply.size, 9u);
    EXPECT_EQ(b.word(0), 1u);
    EXPECT_EQ(b.word(5), tracking);
    EXPECT_EQ(b.call(&kPhotos, acm::kDelete, handle), acm::kSuccess);
    ASSERT_EQ(b.call(&kPhotos, acm::kLookup, handle, 5), acm::kSuccess);
    EXPECT_EQ(b.reply.size, 5u);
    EXPECT_EQ(b.word(0), 0u);
    EXPECT_EQ(b.call(&kPhotos, acm::kExternalForm, handle), acm::kNotFound);
    EXPECT_EQ(b.call(&kPhotos, acm::kDelete, handle), acm::kNotFound);
}

TEST(ACMContexts, AClosedConnectionTakesItsOwnContextsAlone)
{
    Bench b;
    ASSERT_EQ(b.call(&kCoreauthd, acm::kCreateTracked), acm::kSuccess);
    const auto kept = b.handle();
    for (int i = 0; i < 3; ++i)
        ASSERT_EQ(b.call(&kPhotos, acm::kCreateTracked), acm::kSuccess);
    EXPECT_EQ(b.call(&kPhotos, acm::kCreateTracked), acm::kNoResources);
    b.contexts.close(&kPhotos);
    EXPECT_EQ(b.call(&kPhotos, acm::kExternalForm, kept), acm::kSuccess);
    EXPECT_EQ(b.call(&kPhotos, acm::kCreateTracked), acm::kSuccess);
}

TEST(ACMContexts, OnlyContextBookkeepingIsEverAnswered)
{
    Bench b;
    ASSERT_EQ(b.call(&kCoreauthd, acm::kCreateTracked), acm::kSuccess);
    const auto handle = b.handle();
    for (int command = 0; command < 256; ++command) {
        switch (command) {
        case acm::kCreate:
        case acm::kDelete:
        case acm::kLookup:
        case acm::kExternalForm:
        case acm::kCreateTracked:
        case acm::kLookupTracked:
        case acm::kCreateTrackedFlagged:
            continue;
        default:
            break;
        }
        EXPECT_EQ(b.call(&kCoreauthd, uint8_t(command), handle, 4096), acm::kUnsupported) << command;
        EXPECT_EQ(b.reply.size, 0u) << command;
    }
}

TEST(ACMContexts, MalformedCallsChangeNothing)
{
    Bench b;
    ASSERT_EQ(b.call(&kCoreauthd, acm::kCreateTracked), acm::kSuccess);
    const auto handle = b.handle();
    EXPECT_EQ(b.call(&kCoreauthd, acm::kCreateTracked, {}, 20), acm::kNoSpace);
    EXPECT_EQ(b.call(&kCoreauthd, acm::kCreateTracked, handle), acm::kBadArgument);
    EXPECT_EQ(b.call(&kCoreauthd, acm::kDelete), acm::kBadArgument);
    EXPECT_EQ(b.call(&kCoreauthd, acm::kDelete, {1, 2, 3}), acm::kBadArgument);
    EXPECT_EQ(b.call(&kCoreauthd, acm::kLookupTracked, handle, 8), acm::kNoSpace);
    uint8_t fresh[acm::kHandle] = {};
    const uint8_t wrongMagic[8] = {'X', 'R', 'C', 'S', acm::kCreate, 0, 0, acm::kVersion};
    const uint8_t wrongVersion[8] = {'D', 'R', 'C', 'S', acm::kCreate, 0, 0, 1};
    acm::Reply reply;
    EXPECT_EQ(b.contexts.perform(&kCoreauthd, wrongMagic, 8, fresh, 64, &reply), acm::kBadArgument);
    EXPECT_EQ(b.contexts.perform(&kCoreauthd, wrongVersion, 8, fresh, 64, &reply), acm::kBadArgument);
    EXPECT_EQ(b.contexts.perform(&kCoreauthd, wrongMagic, 7, fresh, 64, &reply), acm::kBadArgument);
    EXPECT_EQ(b.call(&kCoreauthd, acm::kExternalForm, handle), acm::kSuccess);
}

// Apple's USB drivers look this class up too, so it exists only when asked for.
TEST(ACMContexts, TheServiceStaysOutWithoutItsBootArgument)
{
    using switch_ios::test::Block;
    using switch_ios::test::SourceText;
    const auto start =
        Block(SourceText("../SwitchCredentialManagerPublish.cpp"), "int switch_credential_manager_start(void)\n");
    EXPECT_TRUE(start.before("PE_parse_boot_argn(\"switch-acm\"", "return 0;"));
    EXPECT_TRUE(start.before("return 0;", "switch_kernel_classes("));
}
