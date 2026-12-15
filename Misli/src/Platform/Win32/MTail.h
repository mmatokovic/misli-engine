#pragma once

#include <filesystem>
#include <string_view>

namespace misli::win32 {

enum class MTailResult { Started, AlreadyRunning, NotFound, LaunchFailed };

[[nodiscard]] std::string_view ToString(MTailResult result) noexcept;

/// Opens mTail (a log-tailing tool) on `logFile` when started with -mtail.
/// mTail.exe is looked up next to the game executable, then on PATH. It is a third-party
/// tool and is not shipped with the engine.
[[nodiscard]] MTailResult StartMTail(const std::filesystem::path& logFile);

} // namespace misli::win32
