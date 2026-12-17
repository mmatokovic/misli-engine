#include "Platform/Win32/Window.h"

#include "Platform/Win32/HResult.h"
#include "Platform/Win32/MessageLoop.h"
#include "Platform/Win32/StringConvert.h"

#include <dwmapi.h>

namespace misli::win32 {
namespace {

void RegisterWindowClass(HINSTANCE instance, const std::wstring& className, WNDPROC procedure)
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = procedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = className.c_str();

    if (RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        ThrowLastError("RegisterClassExW");
    }
}

void ApplyDarkTitleBar(HWND hwnd) noexcept
{
    // Supported on Windows 11; older versions ignore the attributes, which is fine.
    const BOOL dark = TRUE;
    const COLORREF caption = RGB(46, 46, 46);
    const COLORREF border = RGB(0, 100, 150);
    const COLORREF text = RGB(255, 255, 255);
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
    DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &border, sizeof(border));
    DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &text, sizeof(text));
}

} // namespace

Window::~Window()
{
    if (handle_ != nullptr) {
        // Runs with the base-class HandleMessage, so subclasses' WM_DESTROY logic (like
        // posting WM_QUIT) does not fire when the engine itself tears a window down.
        DestroyWindow(handle_);
    }
}

void Window::Create(const WindowDesc& desc)
{
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    RegisterWindowClass(instance, desc.className, &Window::WindowProc);

    const UINT dpi = desc.scaleForDpi ? GetDpiForSystem() : USER_DEFAULT_SCREEN_DPI;
    RECT bounds{0, 0, MulDiv(desc.size.width, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI),
                MulDiv(desc.size.height, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI)};
    AdjustWindowRectExForDpi(&bounds, desc.style, FALSE, desc.exStyle, dpi);
    const int width = bounds.right - bounds.left;
    const int height = bounds.bottom - bounds.top;

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    const int x = workArea.left + (workArea.right - workArea.left - width) / 2;
    const int y = workArea.top + (workArea.bottom - workArea.top - height) / 2;

    const std::wstring title = ToWide(desc.title);
    const HWND hwnd = CreateWindowExW(desc.exStyle, desc.className.c_str(), title.c_str(), desc.style, x, y, width,
                                      height, nullptr, nullptr, instance, this);
    RethrowWindowProcException();
    if (hwnd == nullptr) {
        ThrowLastError("CreateWindowExW");
    }

    if (desc.icon != nullptr) {
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(desc.icon));
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(desc.icon));
    }
    if (desc.darkTitleBar) {
        ApplyDarkTitleBar(hwnd);
    }
}

Dimensions Window::ClientSize() const noexcept
{
    RECT rect{};
    if (handle_ == nullptr || !GetClientRect(handle_, &rect)) {
        return {};
    }
    return {rect.right - rect.left, rect.bottom - rect.top};
}

bool Window::IsMinimized() const noexcept
{
    return handle_ != nullptr && IsIconic(handle_);
}

void Window::Show() noexcept
{
    if (handle_ != nullptr) {
        ShowWindow(handle_, SW_SHOW);
        UpdateWindow(handle_);
    }
}

void Window::SetTitle(std::string_view title)
{
    if (handle_ != nullptr) {
        SetWindowTextW(handle_, ToWide(title).c_str());
    }
}

void Window::ToggleBorderlessFullscreen()
{
    if (handle_ == nullptr) {
        return;
    }

    if (!borderlessFullscreen_) {
        windowedStyle_ = static_cast<DWORD>(GetWindowLongPtrW(handle_, GWL_STYLE));
        windowedPlacement_.length = sizeof(windowedPlacement_);
        if (!GetWindowPlacement(handle_, &windowedPlacement_)) {
            ThrowLastError("GetWindowPlacement");
        }

        MONITORINFO monitorInfo{sizeof(monitorInfo)};
        const HMONITOR monitor = MonitorFromWindow(handle_, MONITOR_DEFAULTTONEAREST);
        if (!GetMonitorInfoW(monitor, &monitorInfo)) {
            ThrowLastError("GetMonitorInfoW");
        }
        SetWindowLongPtrW(handle_, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        if (!SetWindowPos(handle_, HWND_TOP, monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
                          monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                          monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top, SWP_FRAMECHANGED)) {
            ThrowLastError("SetWindowPos (fullscreen)");
        }
        borderlessFullscreen_ = true;
        return;
    }

    SetWindowLongPtrW(handle_, GWL_STYLE, windowedStyle_);
    if (!SetWindowPlacement(handle_, &windowedPlacement_) ||
        !SetWindowPos(handle_, nullptr, 0, 0, 0, 0,
                      SWP_NOZORDER | SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED)) {
        ThrowLastError("Restore windowed placement");
    }
    borderlessFullscreen_ = false;
}

void Window::Close() noexcept
{
    if (handle_ != nullptr) {
        PostMessageW(handle_, WM_CLOSE, 0, 0);
    }
}

LRESULT Window::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_DPICHANGED) {
        // Windows suggests a rectangle that keeps the window the same physical size.
        const auto* suggested = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(handle_, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                     suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    return DefWindowProcW(handle_, message, wParam, lParam);
}

LRESULT CALLBACK Window::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) noexcept
{
    Window* self = nullptr;
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<Window*>(create->lpCreateParams);
        self->handle_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self == nullptr) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    if (message == WM_NCDESTROY) {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        self->handle_ = nullptr;
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    try {
        return self->HandleMessage(message, wParam, lParam);
    } catch (...) {
        CaptureWindowProcException(std::current_exception());
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

} // namespace misli::win32
