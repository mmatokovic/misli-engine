#include "Misli/Core/EngineMode.h"

#include <gtest/gtest.h>

namespace misli {
namespace {

TEST(EngineMode, HasReadableNames)
{
    EXPECT_EQ(ToString(EngineMode::Debug), "Debug");
    EXPECT_EQ(ToString(EngineMode::Release), "Release");
    EXPECT_EQ(ToString(EngineMode::Editor), "Editor");
    EXPECT_EQ(ToString(EngineMode::Server), "Server");
}

TEST(EngineMode, DefaultFollowsTheBuildConfiguration)
{
#ifdef NDEBUG
    EXPECT_EQ(DefaultEngineMode(), EngineMode::Release);
#else
    EXPECT_EQ(DefaultEngineMode(), EngineMode::Debug);
#endif
}

} // namespace
} // namespace misli
