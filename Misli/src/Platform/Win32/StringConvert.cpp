#include "Platform/Win32/StringConvert.h"

#include <climits>
#include <stdexcept>
#include <windows.h>

namespace misli::win32 {
namespace {

int CheckedLength(std::size_t size)
{
    if (size > static_cast<std::size_t>(INT_MAX)) {
        throw std::length_error("String too long to convert");
    }
    return static_cast<int>(size);
}

} // namespace

std::wstring ToWide(std::string_view utf8)
{
    if (utf8.empty()) {
        return {};
    }
    const int inputLength = CheckedLength(utf8.size());
    const int length = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), inputLength, nullptr, 0);
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), inputLength, result.data(), length);
    return result;
}

std::string ToUtf8(std::wstring_view wide)
{
    if (wide.empty()) {
        return {};
    }
    const int inputLength = CheckedLength(wide.size());
    const int length = WideCharToMultiByte(CP_UTF8, 0, wide.data(), inputLength, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), inputLength, result.data(), length, nullptr, nullptr);
    return result;
}

} // namespace misli::win32
