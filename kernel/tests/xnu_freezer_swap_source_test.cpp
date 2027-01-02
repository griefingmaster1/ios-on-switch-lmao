// The freezer's swap files: their folder exists before anything opens one, and a Data volume without per-file keys is
// never asked for a protection class.
#include <gtest/gtest.h>

#include <string>

#include "bazel/testing/source_text.h"

using switch_ios::test::Between;
using switch_ios::test::SourceText;

namespace {

TEST(XnuFreezerSwapSource, ClassIsSetOnlyOnAProtectedMount)
{
    const std::string body = Between(SourceText("../xnu-12377.121.6/bsd/vm/vm_compressor_backing_file.c"),
                                     "\nvm_swapfile_preallocate(", "\n}\n");
    const size_t guard = body.find("if (vfs_flags(vnode_mount(vp)) & MNT_CPROTECT)");
    const size_t set = body.find("va_dataprotect_class, PROTECTION_CLASS_C");
    ASSERT_NE(guard, std::string::npos);
    ASSERT_NE(set, std::string::npos);
    EXPECT_LT(guard, set);
}

TEST(XnuFreezerSwapSource, FolderIsMadeOnceDataIsMounted)
{
    const std::string src = SourceText("../xnu-12377.121.6/bsd/kern/kern_exec.c");
    const size_t mounted = src.find("(void)switch_nvram_data_mounted();");
    const size_t folder = src.find("\"/private/var/vm\", 0, 0755)");
    ASSERT_NE(mounted, std::string::npos);
    ASSERT_NE(folder, std::string::npos);
    EXPECT_LT(mounted, folder);
}

}  // namespace
