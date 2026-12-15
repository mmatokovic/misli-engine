#pragma once

#include <string>
#include <string_view>

namespace misli::win32 {

// UTF-8 <-> UTF-16 at the Win32 API boundary. Invalid input becomes U+FFFD, never an error.

[[nodiscard]] std::wstring ToWide(std::string_view utf8);
[[nodiscard]] std::string ToUtf8(std::wstring_view wide);

} // namespace misli::win32
