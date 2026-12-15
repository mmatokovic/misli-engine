#include "Misli/Core/Exception.h"
#include "Misli/Core/Logger.h"
#include "TestHelpers.h"

#include <gtest/gtest.h>

#include <thread>
#include <vector>

namespace misli {
namespace {

TEST(Logger, SendsFormattedRecordsToSinks)
{
    Logger logger;
    auto sink = std::make_shared<MemorySink>();
    logger.AddSink(sink);

    logger.Info("Loaded {} meshes in {:.1f} ms", 3, 12.34);

    const auto records = sink->Records();
    ASSERT_EQ(records.size(), 1u);
    EXPECT_EQ(records[0].level, LogLevel::Info);
    EXPECT_EQ(records[0].message, "Loaded 3 meshes in 12.3 ms");
}

TEST(Logger, FiltersBelowTheMinimumLevel)
{
    Logger logger;
    auto sink = std::make_shared<MemorySink>();
    logger.AddSink(sink);
    logger.SetMinimumLevel(LogLevel::Warning);

    logger.Debug("hidden");
    logger.Info("hidden");
    logger.Warning("shown");
    logger.Error("shown");

    EXPECT_EQ(sink->Records().size(), 2u);
    EXPECT_FALSE(logger.IsEnabled(LogLevel::Info));
    EXPECT_TRUE(logger.IsEnabled(LogLevel::Error));
}

TEST(Logger, EverySinkGetsEveryRecord)
{
    Logger logger;
    auto first = std::make_shared<MemorySink>();
    auto second = std::make_shared<MemorySink>();
    logger.AddSink(first);
    logger.AddSink(second);

    logger.Info("one");
    logger.Info("two");

    EXPECT_EQ(first->Records().size(), 2u);
    EXPECT_EQ(second->Records().size(), 2u);
}

TEST(Logger, IsSafeToUseFromManyThreads)
{
    Logger logger;
    auto sink = std::make_shared<MemorySink>();
    logger.AddSink(sink);

    std::vector<std::jthread> threads;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&logger, t] {
            for (int i = 0; i < 100; ++i) {
                logger.Info("thread {} message {}", t, i);
            }
        });
    }
    threads.clear(); // joins

    EXPECT_EQ(sink->Records().size(), 800u);
}

TEST(Logger, LogLineFormat)
{
    using namespace std::chrono;
    const LogRecord record{LogLevel::Warning, local_days{2026y / December / 15} + 18h + 12min + 3s + 45ms, "Careful"};
    EXPECT_EQ(FormatLogLine(record), "[2026-12-15 18:12:03.045] [Warning] Careful");
}

TEST(FileSink, WritesUtf8LinesAndAppends)
{
    const test::TempDirectory temp;
    const auto file = temp.Path() / "nested" / "folder" / "game.log";
    {
        FileSink sink(file);
        sink.Write({LogLevel::Info, LocalNow(), "Pozdrav iz Zagreba: čćžšđ"});
    }
    {
        FileSink sink(file);
        sink.Write({LogLevel::Error, LocalNow(), "second run"});
    }

    const std::string contents = test::ReadFile(file);
    EXPECT_NE(contents.find("[Info] Pozdrav iz Zagreba: čćžšđ\n"), std::string::npos);
    EXPECT_NE(contents.find("[Error] second run\n"), std::string::npos);
}

TEST(FileSink, ThrowsWhenTheFileCannotBeOpened)
{
    const test::TempDirectory temp;
    // A directory cannot be opened as a file.
    EXPECT_THROW(FileSink sink(temp.Path()), Exception);
}

} // namespace
} // namespace misli
