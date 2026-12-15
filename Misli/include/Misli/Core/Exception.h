#pragma once

#include <source_location>
#include <stacktrace>
#include <stdexcept>
#include <string>

namespace misli {

/// Base class for engine errors. Remembers where it was thrown and the call stack,
/// so a fatal error in a log file tells you more than just "something failed".
class Exception : public std::runtime_error {
public:
    explicit Exception(const std::string& message, std::source_location location = std::source_location::current(),
                       std::stacktrace trace = std::stacktrace::current());

    [[nodiscard]] const std::source_location& Location() const noexcept { return location_; }
    [[nodiscard]] const std::stacktrace& Trace() const noexcept { return trace_; }

    /// Message, throw location and stack trace, ready to log.
    [[nodiscard]] std::string Describe() const;

private:
    std::source_location location_;
    std::stacktrace trace_;
};

} // namespace misli
