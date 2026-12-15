#include "Platform/Win32/System.h"

#include "Platform/Win32/HResult.h"
#include "Platform/Win32/StringConvert.h"

#include <memory>
#include <windows.h>

#include <shellapi.h>
#include <shlobj.h>

namespace misli::win32 {
namespace {

struct LocalFreeDeleter {
    void operator()(void* memory) const noexcept { LocalFree(memory); }
};

struct CoTaskMemFreeDeleter {
    void operator()(void* memory) const noexcept { CoTaskMemFree(memory); }
};

} // namespace

std::vector<std::string> CommandLineArguments()
{
    int count = 0;
    const std::unique_ptr<LPWSTR, LocalFreeDeleter> argv(CommandLineToArgvW(GetCommandLineW(), &count));
    if (!argv) {
        ThrowLastError("CommandLineToArgvW");
    }

    std::vector<std::string> args;
    for (int i = 1; i < count; ++i) {
        args.push_back(ToUtf8(argv.get()[i]));
    }
    return args;
}

std::filesystem::path ExecutableDirectory()
{
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;) {
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            ThrowLastError("GetModuleFileNameW");
        }
        if (length < buffer.size()) {
            buffer.resize(length);
            return std::filesystem::path(buffer).parent_path();
        }
        buffer.resize(buffer.size() * 2); // path longer than the buffer: grow and retry
    }
}

std::filesystem::path RoamingAppDataDirectory()
{
    wchar_t* raw = nullptr;
    const HRESULT result = SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_DEFAULT, nullptr, &raw);
    const std::unique_ptr<wchar_t, CoTaskMemFreeDeleter> path(raw);
    ThrowIfFailed(result, "SHGetKnownFolderPath");
    return std::filesystem::path(path.get());
}

void ShowErrorMessage(std::string_view title, std::string_view message) noexcept
{
    try {
        MessageBoxW(nullptr, ToWide(message).c_str(), ToWide(title).c_str(), MB_OK | MB_ICONERROR);
    } catch (...) {
        MessageBoxW(nullptr, L"A fatal error occurred.", L"Misli", MB_OK | MB_ICONERROR);
    }
}

} // namespace misli::win32
