#pragma once

#include <string_view>

namespace misli {

/// What the engine is running as. Chosen at build time and overridable from the command line.
enum class EngineMode { Debug, Release, Editor, Server };

[[nodiscard]] constexpr std::string_view ToString(EngineMode mode) noexcept
{
    switch (mode) {
    case EngineMode::Debug: return "Debug";
    case EngineMode::Release: return "Release";
    case EngineMode::Editor: return "Editor";
    case EngineMode::Server: return "Server";
    }
    return "Unknown";
}

/// The mode used when no command-line flag overrides it.
[[nodiscard]] constexpr EngineMode DefaultEngineMode() noexcept
{
#ifdef NDEBUG
    return EngineMode::Release;
#else
    return EngineMode::Debug;
#endif
}

} // namespace misli
