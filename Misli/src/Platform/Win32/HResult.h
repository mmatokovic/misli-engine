#pragma once

#include "Misli/Core/Exception.h"

#include <source_location>
#include <string>
#include <string_view>
#include <windows.h>

namespace misli::win32 {

/// A failed HRESULT (Win32, DXGI or D3D12), with the system's description of the error.
class HResultError : public Exception {
public:
    HResultError(HRESULT result, std::string_view what, std::source_location location);

    [[nodiscard]] HRESULT Result() const noexcept { return result_; }

private:
    HRESULT result_;
};

/// The system's text for an HRESULT, e.g. "The parameter is incorrect."
[[nodiscard]] std::string DescribeHResult(HRESULT result);

/// Throws HResultError if `result` is a failure code.
///     ThrowIfFailed(device->CreateFence(...), "CreateFence");
inline void ThrowIfFailed(HRESULT result, std::string_view what,
                          std::source_location location = std::source_location::current())
{
    if (FAILED(result)) {
        throw HResultError(result, what, location);
    }
}

/// Throws HResultError built from GetLastError().
[[noreturn]] void ThrowLastError(std::string_view what,
                                 std::source_location location = std::source_location::current());

} // namespace misli::win32
