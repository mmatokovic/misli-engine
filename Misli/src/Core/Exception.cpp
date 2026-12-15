#include "Misli/Core/Exception.h"

#include <format>

namespace misli {

Exception::Exception(const std::string& message, std::source_location location, std::stacktrace trace)
    : std::runtime_error(message), location_(location), trace_(std::move(trace))
{}

std::string Exception::Describe() const
{
    return std::format("{}\n  at {}:{} ({})\nStack trace:\n{}", what(), location_.file_name(), location_.line(),
                       location_.function_name(), std::to_string(trace_));
}

} // namespace misli
