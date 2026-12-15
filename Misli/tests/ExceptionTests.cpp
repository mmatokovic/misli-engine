#include "Misli/Core/Exception.h"
#include "Platform/Win32/HResult.h"

#include <gtest/gtest.h>

#include <string>

namespace misli {
namespace {

TEST(Exception, RecordsWhereItWasThrown)
{
    const int line = __LINE__ + 1;
    const Exception error("boom");

    EXPECT_STREQ(error.what(), "boom");
    EXPECT_EQ(error.Location().line(), static_cast<unsigned>(line));
    EXPECT_NE(std::string(error.Location().file_name()).find("ExceptionTests.cpp"), std::string::npos);
}

TEST(Exception, DescribeIncludesMessageLocationAndStackTrace)
{
    const Exception error("boom");
    const std::string text = error.Describe();

    EXPECT_NE(text.find("boom"), std::string::npos);
    EXPECT_NE(text.find("ExceptionTests.cpp"), std::string::npos);
    EXPECT_NE(text.find("Stack trace:"), std::string::npos);
    EXPECT_FALSE(error.Trace().empty());
}

TEST(HResult, SuccessDoesNotThrow)
{
    EXPECT_NO_THROW(win32::ThrowIfFailed(S_OK, "Nothing"));
    EXPECT_NO_THROW(win32::ThrowIfFailed(S_FALSE, "Nothing"));
}

TEST(HResult, FailureThrowsWithCodeAndDescription)
{
    try {
        win32::ThrowIfFailed(E_INVALIDARG, "CreateThing");
        FAIL() << "expected an exception";
    } catch (const win32::HResultError& error) {
        EXPECT_EQ(error.Result(), E_INVALIDARG);
        const std::string message = error.what();
        EXPECT_NE(message.find("CreateThing failed"), std::string::npos);
        EXPECT_NE(message.find("0x80070057"), std::string::npos);
    }
}

TEST(HResult, DescribesUnknownCodesGracefully)
{
    EXPECT_FALSE(win32::DescribeHResult(static_cast<HRESULT>(0xA0001234)).empty());
}

} // namespace
} // namespace misli
