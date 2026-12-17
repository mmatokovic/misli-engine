#include "Misli/Core/MathTypes.h"

#include <gtest/gtest.h>

namespace misli {
namespace {

TEST(Vec2, AddsSubtractsAndScales)
{
    EXPECT_EQ((Vec2{4.0f, 6.0f} + Vec2{1.0f, 2.0f}), (Vec2{5.0f, 8.0f}));
    EXPECT_EQ((Vec2{4.0f, 6.0f} - Vec2{1.0f, 2.0f}), (Vec2{3.0f, 4.0f}));
    EXPECT_EQ((Vec2{4.0f, 6.0f} * 2.0f), (Vec2{8.0f, 12.0f}));
}

TEST(Vec3, AddsSubtractsAndScales)
{
    EXPECT_EQ((Vec3{4.0f, 6.0f, 8.0f} + Vec3{1.0f, 2.0f, 3.0f}), (Vec3{5.0f, 8.0f, 11.0f}));
    EXPECT_EQ((Vec3{4.0f, 6.0f, 8.0f} - Vec3{1.0f, 2.0f, 3.0f}), (Vec3{3.0f, 4.0f, 5.0f}));
    EXPECT_EQ((Vec3{4.0f, 6.0f, 8.0f} * 2.0f), (Vec3{8.0f, 12.0f, 16.0f}));
}

TEST(Rect, ContainsPointsInsideButNotOnExclusiveEdges)
{
    constexpr Rect rect{{10.0f, 20.0f}, {30.0f, 40.0f}};
    EXPECT_TRUE(rect.Contains({10.0f, 20.0f}));
    EXPECT_TRUE(rect.Contains({39.0f, 59.0f}));
    EXPECT_FALSE(rect.Contains({40.0f, 30.0f}));
    EXPECT_FALSE(rect.Contains({9.0f, 20.0f}));
}

TEST(Rect, NonPositiveSizeIsEmpty)
{
    EXPECT_TRUE((Rect{{}, {0.0f, 4.0f}}).IsEmpty());
    EXPECT_TRUE((Rect{{}, {4.0f, -1.0f}}).IsEmpty());
    EXPECT_FALSE((Rect{{}, {4.0f, 1.0f}}).IsEmpty());
}

} // namespace
} // namespace misli
