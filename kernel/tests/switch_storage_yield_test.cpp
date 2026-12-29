#include <gtest/gtest.h>

#include <string>

#include "bazel/testing/source_text.h"
#include "switch/storage_yield.h"

using switch_ios::test::Block;
using switch_ios::test::CodeText;
using switch_ios::test::SourceText;

TEST(SwitchStorageYield, OnlyTheDownloadUnpackerYields)
{
    EXPECT_TRUE(
        switch_storage_yields_exec_path("/System/Library/PrivateFrameworks/StreamingExtractor.framework/XPCServices/"
                                        "STExtractionService.xpc/STExtractionService"));
    for (const char *path : {"/Applications/MobileSafari.app/MobileSafari", "/usr/libexec/installd",
                             "/usr/libexec/nsurlsessiond", "/tmp/STExtractionService/other", ""}) {
        EXPECT_FALSE(switch_storage_yields_exec_path(path)) << path;
    }
    EXPECT_FALSE(switch_storage_yields_exec_path(nullptr));
}

TEST(SwitchStorageYield, BothExecPathsLowerTheTasksDiskTierAfterTheSpawnPolicy)
{
    for (const char *tree : {"../xnu-10063.141.1", "../xnu-12377.121.6"}) {
        SCOPED_TRACE(tree);
        const std::string exec = SourceText(std::string(tree) + "/bsd/kern/kern_exec.c");
        EXPECT_TRUE(CodeText(exec).has("imgp->ip_switch_storage_yields = switch_storage_yields_exec_path("
                                       "imgp->ip_strings + strlen(EXECUTABLE_KEY));"));
        const size_t policy = exec.find("error = exec_handle_spawnattr_policy(");
        const size_t spawn = exec.find("proc_set_task_policy(get_threadtask(imgp->ip_new_thread), TASK_POLICY_EXTERNAL");
        ASSERT_NE(policy, std::string::npos);
        ASSERT_NE(spawn, std::string::npos);
        EXPECT_LT(policy, spawn);
        EXPECT_NE(exec.find("proc_set_task_policy(new_task, TASK_POLICY_EXTERNAL, TASK_POLICY_IO"), std::string::npos);

        // An importance boost lifts the suppression tier but not this one: nsurlsessiond keeps the service boosted.
        const CodeText update(Block(SourceText(std::string(tree) + "/osfmk/kern/task_policy.c"),
                                    "task_policy_update_internal_locked("));
        EXPECT_TRUE(update.has("iopol = MAX(iopol, requested.trp_ext_iotier);"));
    }
}
