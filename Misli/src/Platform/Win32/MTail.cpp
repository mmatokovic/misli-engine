#include "Platform/Win32/MTail.h"

#include "Platform/Win32/System.h"

#include <optional>
#include <windows.h>

#include <shellapi.h>
#include <tlhelp32.h>

namespace misli::win32 {
namespace {

constexpr const wchar_t* kExecutable = L"mTail.exe";

bool IsMTailRunning()
{
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    bool found = false;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, kExecutable) == 0) {
                found = true;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return found;
}

std::optional<std::filesystem::path> FindMTail()
{
    std::error_code error;
    const auto local = ExecutableDirectory() / kExecutable;
    if (std::filesystem::exists(local, error)) {
        return local;
    }

    wchar_t buffer[MAX_PATH]{};
    if (SearchPathW(nullptr, kExecutable, nullptr, MAX_PATH, buffer, nullptr) != 0) {
        return std::filesystem::path(buffer);
    }
    return std::nullopt;
}

} // namespace

std::string_view ToString(MTailResult result) noexcept
{
    switch (result) {
    case MTailResult::Started: return "started";
    case MTailResult::AlreadyRunning: return "already running";
    case MTailResult::NotFound: return "mTail.exe not found next to the game or on PATH";
    case MTailResult::LaunchFailed: return "failed to launch";
    }
    return "unknown";
}

MTailResult StartMTail(const std::filesystem::path& logFile)
{
    if (IsMTailRunning()) {
        return MTailResult::AlreadyRunning;
    }
    const auto executable = FindMTail();
    if (!executable) {
        return MTailResult::NotFound;
    }

    const std::wstring parameters = L"\"" + logFile.wstring() + L"\" /start";
    const auto instance =
        ShellExecuteW(nullptr, L"open", executable->c_str(), parameters.c_str(), nullptr, SW_SHOWDEFAULT);
    // ShellExecute returns a value greater than 32 on success.
    return reinterpret_cast<INT_PTR>(instance) > 32 ? MTailResult::Started : MTailResult::LaunchFailed;
}

} // namespace misli::win32
