#include "Misli/Core/Utf8Path.h"

#include <gtest/gtest.h>

namespace misli {
namespace {

TEST(Utf8Path, RoundTripsNonAsciiNames)
{
    const std::string name = "Igre/Mišljenje čćž/save.dat";
    EXPECT_EQ(PathToUtf8(PathFromUtf8(name)), name);
}

TEST(Utf8Path, ProducesTheRightWidePath)
{
    EXPECT_EQ(PathFromUtf8("Žaba").wstring(), L"Žaba");
}

TEST(Utf8Path, EmptyStaysEmpty)
{
    EXPECT_TRUE(PathFromUtf8("").empty());
    EXPECT_EQ(PathToUtf8({}), "");
}

} // namespace
} // namespace misli
