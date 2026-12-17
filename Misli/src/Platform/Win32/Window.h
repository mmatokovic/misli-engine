#pragma once

#include "Misli/Core/Dimensions.h"

#include <string>
#include <string_view>
#include <windows.h>

namespace misli::win32 {

struct WindowDesc {
    std::wstring className;
    std::string title;
    /// Client size. In device-independent pixels when scaleForDpi is true, else physical pixels.
    Dimensions size{1280, 720};
    DWORD style = WS_OVERLAPPEDWINDOW;
    DWORD exStyle = 0;
    HICON icon = nullptr;
    bool scaleForDpi = true;
    /// Windows 11: dark caption, caption colour and accent border (the "better GUI" look).
    bool darkTitleBar = true;
};

/// Owns one native window. Subclasses call Create() from their constructor and override
/// HandleMessage(); anything they do not handle goes to DefWindowProc.
///
/// Exceptions thrown inside HandleMessage cannot cross the Win32 window procedure, so they
/// are captured and rethrown from PumpMessages() or Create().
class Window {
public:
    virtual ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    [[nodiscard]] HWND Handle() const noexcept { return handle_; }
    [[nodiscard]] bool IsOpen() const noexcept { return handle_ != nullptr; }
    [[nodiscard]] Dimensions ClientSize() const noexcept;
    [[nodiscard]] bool IsMinimized() const noexcept;

    void Show() noexcept;
    void SetTitle(std::string_view title);
    /// Toggles between the normal window and borderless fullscreen on the current monitor.
    void ToggleBorderlessFullscreen();
    /// Asks the window to close, exactly as if the user clicked X.
    void Close() noexcept;

protected:
    Window() = default;

    /// Registers the class (once) and creates the window. Throws on failure.
    void Create(const WindowDesc& desc);

    virtual LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) noexcept;

    HWND handle_ = nullptr;
    bool borderlessFullscreen_ = false;
    DWORD windowedStyle_ = 0;
    WINDOWPLACEMENT windowedPlacement_{sizeof(WINDOWPLACEMENT)};
};

} // namespace misli::win32
