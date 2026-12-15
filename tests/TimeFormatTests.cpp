#include "Misli/Core/TimeFormat.h"

#include <gtest/gtest.h>

namespace misli {
namespace {

using namespace std::chrono;

const LocalTimePoint kSample = local_days{2026y / December / 5} + 8h + 2min + 3s + 7ms;

TEST(TimeFormat, LogTimestampHasMilliseconds)
{
    EXPECT_EQ(FormatLogTimestamp(kSample), "2026-12-05 08:02:03.007");
}

TEST(TimeFormat, FileTimestampIsCompactAndSortable)
{
    EXPECT_EQ(FormatFileTimestamp(kSample), "20261205-080203");
}

TEST(TimeFormat, LocalNowIsCloseToTheSystemClock)
{
    const auto local = LocalNow();
    const auto expected = current_zone()->to_local(system_clock::now());
    EXPECT_LT(abs(duration_cast<milliseconds>(expected - local)), 5s);
}

} // namespace
} // namespace misli
