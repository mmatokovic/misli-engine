#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace misli::win32 {

/// Command-line arguments as UTF-8, without the program name.
[[nodiscard]] std::vector<std::string> CommandLineArguments();

/// Folder that contains the running executable.
[[nodiscard]] std::filesystem::path ExecutableDirectory();

/// %AppData% (the roaming application data folder).
[[nodiscard]] std::filesystem::path RoamingAppDataDirectory();

/// Shows a blocking error dialog. Only for fatal errors at startup or shutdown.
void ShowErrorMessage(std::string_view title, std::string_view message) noexcept;

} // namespace misli::win32
