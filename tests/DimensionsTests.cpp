#include "Misli/Core/Dimensions.h"

#include <gtest/gtest.h>

namespace misli {
namespace {

TEST(Dimensions, ZeroOrNegativeSizesAreEmpty)
{
    EXPECT_TRUE((Dimensions{}).IsEmpty());
    EXPECT_TRUE((Dimensions{0, 10}).IsEmpty());
    EXPECT_TRUE((Dimensions{10, -1}).IsEmpty());
    EXPECT_FALSE((Dimensions{1, 1}).IsEmpty());
}

TEST(Dimensions, AspectRatio)
{
    EXPECT_FLOAT_EQ((Dimensions{1920, 1080}).AspectRatio(), 16.0f / 9.0f);
    EXPECT_FLOAT_EQ((Dimensions{100, 0}).AspectRatio(), 0.0f);
}

TEST(Dimensions, Equality)
{
    EXPECT_EQ((Dimensions{4, 3}), (Dimensions{4, 3}));
    EXPECT_NE((Dimensions{4, 3}), (Dimensions{3, 4}));
}

} // namespace
} // namespace misli
