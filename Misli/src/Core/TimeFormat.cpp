#include "Misli/Core/TimeFormat.h"

#include <format>

namespace misli {

LocalTimePoint LocalNow()
{
    const auto now = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    return std::chrono::current_zone()->to_local(now);
}

std::string FormatLogTimestamp(LocalTimePoint time)
{
    return std::format("{:%Y-%m-%d %H:%M:%S}", time);
}

std::string FormatFileTimestamp(LocalTimePoint time)
{
    return std::format("{:%Y%m%d-%H%M%S}", std::chrono::floor<std::chrono::seconds>(time));
}

} // namespace misli
