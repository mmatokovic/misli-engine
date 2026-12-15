#include "Misli/Core/CommandLine.h"

#include <algorithm>
#include <string_view>

namespace misli {
namespace {

std::string ToLowerAscii(std::string_view text)
{
    std::string result(text);
    std::ranges::transform(result, result.begin(),
                           [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return result;
}

} // namespace

LaunchOptions ParseCommandLine(std::span<const std::string> args)
{
    LaunchOptions options;

    for (const std::string& arg : args) {
        if (!arg.starts_with('-')) {
            continue;
        }
        const auto nameStart = arg.find_first_not_of('-');
        if (nameStart == std::string::npos) {
            continue; // a lone "-" or "--"
        }

        const std::string flag = ToLowerAscii(std::string_view(arg).substr(nameStart));

        if (flag == "mtail") {
            options.startMTail = true;
        } else if (flag == "debug") {
            options.mode = EngineMode::Debug;
        } else if (flag == "release") {
            options.mode = EngineMode::Release;
        } else if (flag == "editor") {
            options.mode = EngineMode::Editor;
        } else if (flag == "server") {
            options.mode = EngineMode::Server;
        } else {
            options.unknownFlags.push_back(flag);
        }
    }

    return options;
}

} // namespace misli
