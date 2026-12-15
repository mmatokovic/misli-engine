#pragma once

#include <chrono>
#include <string>

namespace misli {

using LocalTimePoint = std::chrono::local_time<std::chrono::milliseconds>;

/// Current wall-clock time in the system time zone.
[[nodiscard]] LocalTimePoint LocalNow();

/// "2026-12-15 18:12:03.045", used for log lines.
[[nodiscard]] std::string FormatLogTimestamp(LocalTimePoint time);

/// "20261215-181203", sortable and safe to use in file names.
[[nodiscard]] std::string FormatFileTimestamp(LocalTimePoint time);

} // namespace misli
