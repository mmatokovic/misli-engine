#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace misli {

// Misli keeps text as UTF-8 std::string everywhere. std::filesystem::path's narrow
// constructor and string() use the ANSI code page on Windows, so go through these instead.

[[nodiscard]] std::filesystem::path PathFromUtf8(std::string_view utf8);
[[nodiscard]] std::string PathToUtf8(const std::filesystem::path& path);

} // namespace misli
