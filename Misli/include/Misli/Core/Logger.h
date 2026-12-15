#pragma once

#include "Misli/Core/TimeFormat.h"

#include <atomic>
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace misli {

enum class LogLevel { Trace, Debug, Info, Warning, Error };

[[nodiscard]] std::string_view ToString(LogLevel level) noexcept;

struct LogRecord {
    LogLevel level = LogLevel::Info;
    LocalTimePoint time{};
    std::string message;
};

/// One line of text: "[2026-12-15 18:12:03.045] [Info] message".
[[nodiscard]] std::string FormatLogLine(const LogRecord& record);

/// Where log records go. Sinks are called under the logger's lock, one record at a time.
class LogSink {
public:
    virtual ~LogSink() = default;
    virtual void Write(const LogRecord& record) = 0;
};

/// Appends UTF-8 lines to a file, creating missing parent folders.
class FileSink final : public LogSink {
public:
    /// Throws misli::Exception if the file cannot be opened.
    explicit FileSink(std::filesystem::path path);

    void Write(const LogRecord& record) override;
    [[nodiscard]] const std::filesystem::path& Path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
    std::ofstream stream_;
};

/// Keeps records in memory: for tests, and later an in-game console.
class MemorySink final : public LogSink {
public:
    void Write(const LogRecord& record) override;
    [[nodiscard]] std::vector<LogRecord> Records() const;

private:
    mutable std::mutex mutex_;
    std::vector<LogRecord> records_;
};

/// A thread-safe logger that fans each record out to its sinks.
///
///     logger.Info("Loaded {} meshes in {:.1f} ms", count, ms);
class Logger {
public:
    void AddSink(std::shared_ptr<LogSink> sink);

    void SetMinimumLevel(LogLevel level) noexcept { minimumLevel_ = level; }
    [[nodiscard]] LogLevel MinimumLevel() const noexcept { return minimumLevel_; }
    [[nodiscard]] bool IsEnabled(LogLevel level) const noexcept { return level >= MinimumLevel(); }

    void Write(LogLevel level, std::string message);

    template <class... Args>
    void Log(LogLevel level, std::format_string<Args...> format, Args&&... args)
    {
        if (IsEnabled(level)) {
            Write(level, std::format(format, std::forward<Args>(args)...));
        }
    }

    template <class... Args>
    void Trace(std::format_string<Args...> format, Args&&... args)
    {
        Log(LogLevel::Trace, format, std::forward<Args>(args)...);
    }
    template <class... Args>
    void Debug(std::format_string<Args...> format, Args&&... args)
    {
        Log(LogLevel::Debug, format, std::forward<Args>(args)...);
    }
    template <class... Args>
    void Info(std::format_string<Args...> format, Args&&... args)
    {
        Log(LogLevel::Info, format, std::forward<Args>(args)...);
    }
    template <class... Args>
    void Warning(std::format_string<Args...> format, Args&&... args)
    {
        Log(LogLevel::Warning, format, std::forward<Args>(args)...);
    }
    template <class... Args>
    void Error(std::format_string<Args...> format, Args&&... args)
    {
        Log(LogLevel::Error, format, std::forward<Args>(args)...);
    }

private:
    std::mutex mutex_;
    std::vector<std::shared_ptr<LogSink>> sinks_;
    std::atomic<LogLevel> minimumLevel_ = LogLevel::Trace;
};

} // namespace misli
