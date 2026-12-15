#include "Misli/Core/FixedTimestep.h"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

namespace misli {
namespace {

using namespace std::chrono_literals;

TEST(FixedTimestep, NoTimeMeansNoSteps)
{
    FixedTimestep timestep(10ms);
    EXPECT_EQ(timestep.Advance(0ms), 0);
    EXPECT_DOUBLE_EQ(timestep.Alpha(), 0.0);
}

TEST(FixedTimestep, ExactlyOneStep)
{
    FixedTimestep timestep(10ms);
    EXPECT_EQ(timestep.Advance(10ms), 1);
    EXPECT_DOUBLE_EQ(timestep.Alpha(), 0.0);
}

TEST(FixedTimestep, LeftoverTimeBecomesAlpha)
{
    FixedTimestep timestep(10ms);
    EXPECT_EQ(timestep.Advance(25ms), 2);
    EXPECT_DOUBLE_EQ(timestep.Alpha(), 0.5);
    EXPECT_EQ(timestep.TimeUntilNextStep(), 5ms);
}

TEST(FixedTimestep, AccumulatesAcrossShortFrames)
{
    FixedTimestep timestep(10ms);
    EXPECT_EQ(timestep.Advance(4ms), 0);
    EXPECT_EQ(timestep.Advance(4ms), 0);
    EXPECT_EQ(timestep.Advance(4ms), 1);
    EXPECT_DOUBLE_EQ(timestep.Alpha(), 0.2);
}

TEST(FixedTimestep, ClampsLongStallsToAvoidTheSpiralOfDeath)
{
    FixedTimestep timestep(10ms, 100ms);
    EXPECT_EQ(timestep.Advance(5s), 10);
}

TEST(FixedTimestep, NegativeFrameTimeCountsAsZero)
{
    FixedTimestep timestep(10ms);
    EXPECT_EQ(timestep.Advance(-50ms), 0);
    EXPECT_EQ(timestep.Advance(10ms), 1);
}

TEST(FixedTimestep, FromRateComputesTheStep)
{
    const auto timestep = FixedTimestep::FromRate(60.0);
    EXPECT_EQ(timestep.Step(), 16'666'667ns);
    EXPECT_NEAR(timestep.StepSeconds(), 1.0 / 60.0, 1e-9);
}

TEST(FixedTimestep, SixtyHertzForOneSecondIsSixtySteps)
{
    auto timestep = FixedTimestep::FromRate(60.0);
    int steps = 0;
    for (int frame = 0; frame < 144; ++frame) { // a 144 Hz monitor for one second
        steps += timestep.Advance(1'000'000'000ns / 144);
    }
    EXPECT_NEAR(steps, 60, 1);
}

TEST(FixedTimestep, RejectsInvalidConfiguration)
{
    EXPECT_THROW(FixedTimestep(0ms), std::invalid_argument);
    EXPECT_THROW(FixedTimestep(-1ms), std::invalid_argument);
    EXPECT_THROW(FixedTimestep(10ms, 5ms), std::invalid_argument);
    EXPECT_THROW((void)FixedTimestep::FromRate(0.0), std::invalid_argument);
    EXPECT_THROW((void)FixedTimestep::FromRate(-60.0), std::invalid_argument);
    EXPECT_THROW((void)FixedTimestep::FromRate(std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_THROW((void)FixedTimestep::FromRate(std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
}

TEST(FixedTimestep, VerySlowRatesStillAllowOneStep)
{
    auto timestep = FixedTimestep::FromRate(1.0); // a step longer than the default max frame time
    EXPECT_EQ(timestep.Advance(1s), 1);
}

} // namespace
} // namespace misli
