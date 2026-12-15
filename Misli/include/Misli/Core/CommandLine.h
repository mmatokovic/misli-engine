#pragma once

#include "Misli/Core/EngineMode.h"

#include <span>
#include <string>
#include <vector>

namespace misli {

/// Everything the command line can change about a launch.
struct LaunchOptions {
    EngineMode mode = DefaultEngineMode();
    bool startMTail = false;
    std::vector<std::string> unknownFlags; ///< Unrecognised flags, lower-cased and without dashes.
};

/// Parses flags such as `-debug`, `--editor` or `-MTail`.
///
/// Flags are case-insensitive and may use one or two dashes. Arguments that do not start
/// with a dash are ignored. If several mode flags are given, the last one wins.
/// `args` must not contain the program name.
[[nodiscard]] LaunchOptions ParseCommandLine(std::span<const std::string> args);

} // namespace misli
