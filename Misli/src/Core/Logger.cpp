#include "Misli/Core/Logger.h"

#include "Misli/Core/Exception.h"
#include "Misli/Core/Utf8Path.h"

namespace misli {

std::string_view ToString(LogLevel level) noexcept
{
    switch (level) {
    case LogLevel::Trace: return "Trace";
    case LogLevel::Debug: return "Debug";
    case LogLevel::Info: return "Info";
    case LogLevel::Warning: return "Warning";
    case LogLevel::Error: return "Error";
    }
    return "Unknown";
}

std::string FormatLogLine(const LogRecord& record)
{
    return std::format("[{}] [{}] {}", FormatLogTimestamp(record.time), ToString(record.level), record.message);
}

FileSink::FileSink(std::filesystem::path path) : path_(std::move(path))
{
    std::error_code error;
    if (path_.has_parent_path()) {
        std::filesystem::create_directories(path_.parent_path(), error);
    }
    stream_.open(path_, std::ios::out | std::ios::app | std::ios::binary);
    if (!stream_.is_open()) {
        throw Exception(std::format("Cannot open log file '{}'", PathToUtf8(path_)));
    }
}

void FileSink::Write(const LogRecord& record)
{
    stream_ << FormatLogLine(record) << '\n';
    stream_.flush(); // keep the log complete even if the game crashes right after
}

void MemorySink::Write(const LogRecord& record)
{
    const std::scoped_lock lock(mutex_);
    records_.push_back(record);
}

std::vector<LogRecord> MemorySink::Records() const
{
    const std::scoped_lock lock(mutex_);
    return records_;
}

void Logger::AddSink(std::shared_ptr<LogSink> sink)
{
    const std::scoped_lock lock(mutex_);
    sinks_.push_back(std::move(sink));
}

void Logger::Write(LogLevel level, std::string message)
{
    if (!IsEnabled(level)) {
        return;
    }
    const LogRecord record{level, LocalNow(), std::move(message)};

    const std::scoped_lock lock(mutex_);
    for (const auto& sink : sinks_) {
        sink->Write(record);
    }
}

} // namespace misli
