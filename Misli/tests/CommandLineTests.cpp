#include "Misli/Core/CommandLine.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace misli {
namespace {

LaunchOptions Parse(std::vector<std::string> args)
{
    return ParseCommandLine(args);
}

TEST(CommandLine, NoArgumentsGiveDefaults)
{
    const auto options = Parse({});
    EXPECT_EQ(options.mode, DefaultEngineMode());
    EXPECT_FALSE(options.startMTail);
    EXPECT_TRUE(options.unknownFlags.empty());
}

TEST(CommandLine, ModeFlagsSelectTheMode)
{
    EXPECT_EQ(Parse({"-debug"}).mode, EngineMode::Debug);
    EXPECT_EQ(Parse({"-release"}).mode, EngineMode::Release);
    EXPECT_EQ(Parse({"-editor"}).mode, EngineMode::Editor);
    EXPECT_EQ(Parse({"-server"}).mode, EngineMode::Server);
}

TEST(CommandLine, FlagsAreCaseInsensitive)
{
    EXPECT_EQ(Parse({"-EDITOR"}).mode, EngineMode::Editor);
    EXPECT_TRUE(Parse({"-MTail"}).startMTail);
}

TEST(CommandLine, DoubleDashWorksToo)
{
    EXPECT_EQ(Parse({"--server"}).mode, EngineMode::Server);
}

TEST(CommandLine, LastModeFlagWins)
{
    EXPECT_EQ(Parse({"-editor", "-server", "-debug"}).mode, EngineMode::Debug);
}

TEST(CommandLine, MTailCombinesWithAMode)
{
    const auto options = Parse({"-mtail", "-editor"});
    EXPECT_TRUE(options.startMTail);
    EXPECT_EQ(options.mode, EngineMode::Editor);
}

TEST(CommandLine, ArgumentsWithoutDashAreIgnored)
{
    const auto options = Parse({"debug", "level1.map"});
    EXPECT_EQ(options.mode, DefaultEngineMode());
    EXPECT_TRUE(options.unknownFlags.empty());
}

TEST(CommandLine, UnknownFlagsAreCollectedLowerCased)
{
    const auto options = Parse({"-Fullscreen", "--VSYNC"});
    EXPECT_EQ(options.unknownFlags, (std::vector<std::string>{"fullscreen", "vsync"}));
}

TEST(CommandLine, LoneDashesAreIgnored)
{
    const auto options = Parse({"-", "--"});
    EXPECT_TRUE(options.unknownFlags.empty());
}

} // namespace
} // namespace misli
