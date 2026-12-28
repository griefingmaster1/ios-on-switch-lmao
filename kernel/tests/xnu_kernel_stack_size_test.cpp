// XNU 12377 maps a page below a kernel stack that an interrupt would overflow, on SPTM kernels only. A kernel without
// that page must start with a stack that already holds it.
#include <gtest/gtest.h>

#include <string>

#include "kernel/tests/test_text.h"

using switch_ios::test::ReadRunfile;

TEST(XnuKernelStackSize, DoubledWithoutSptmsRedzonePage)
{
    const std::string source = ReadRunfile(VM_PARAM);
    const size_t start = source.find("#ifndef KERNEL_STACK_MULTIPLIER");
    ASSERT_NE(start, std::string::npos);
    const std::string choice = source.substr(start, source.find("#define INTSTACK_SIZE", start) - start);
    const size_t sptm = choice.find("#if CONFIG_SPTM"), one = choice.find("#define KERNEL_STACK_MULTIPLIER (1)"),
                 otherwise = choice.find("#else"), two = choice.find("#define KERNEL_STACK_MULTIPLIER (2)");
    ASSERT_NE(two, std::string::npos);
    EXPECT_LT(sptm, one);
    EXPECT_LT(one, otherwise);
    EXPECT_LT(otherwise, two);
    EXPECT_NE(choice.find("(4*4096*KERNEL_STACK_MULTIPLIER)"), std::string::npos);
}
