#include "Platform/Win32/HResult.h"

#include "Platform/Win32/StringConvert.h"

#include <format>

namespace misli::win32 {

std::string DescribeHResult(HRESULT result)
{
    wchar_t* buffer = nullptr;
    const DWORD length =
        FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                       nullptr, static_cast<DWORD>(result), 0, reinterpret_cast<wchar_t*>(&buffer), 0, nullptr);
    if (length == 0 || buffer == nullptr) {
        return "Unknown error";
    }
    std::wstring_view text(buffer, length);
    while (!text.empty() && (text.back() == L'\r' || text.back() == L'\n' || text.back() == L' ')) {
        text.remove_suffix(1);
    }
    std::string message = ToUtf8(text);
    LocalFree(buffer);
    return message;
}

HResultError::HResultError(HRESULT result, std::string_view what, std::source_location location)
    : Exception(
          std::format("{} failed: 0x{:08X} {}", what, static_cast<unsigned long>(result), DescribeHResult(result)),
          location),
      result_(result)
{}

void ThrowLastError(std::string_view what, std::source_location location)
{
    throw HResultError(HRESULT_FROM_WIN32(GetLastError()), what, location);
}

} // namespace misli::win32
