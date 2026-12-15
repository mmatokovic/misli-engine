#include "Platform/Win32/SplashWindow.h"

#include "Misli/Core/Utf8Path.h"
#include "Platform/Win32/StringConvert.h"

namespace misli::win32 {
namespace {

constexpr Dimensions kFallbackSize{500, 600};

Dimensions BitmapSize(HBITMAP bitmap) noexcept
{
    BITMAP info{};
    if (bitmap == nullptr || GetObjectW(bitmap, sizeof(info), &info) == 0) {
        return kFallbackSize;
    }
    return {info.bmWidth, info.bmHeight};
}

} // namespace

SplashWindow::SplashWindow(const std::filesystem::path& image, EngineMode mode, Logger& log)
{
    bitmap_ = static_cast<HBITMAP>(LoadImageW(nullptr, image.c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE));
    if (bitmap_ == nullptr) {
        log.Warning("Splash image '{}' could not be loaded; showing a plain splash", PathToUtf8(image));
    }
    if (mode != EngineMode::Release) {
        modeText_ = ToWide(std::string(ToString(mode)) + " Mode");
    }

    WindowDesc desc;
    desc.className = L"MisliSplashWindow";
    desc.title = "Misli";
    desc.size = BitmapSize(bitmap_);
    desc.style = WS_POPUP;
    desc.exStyle = WS_EX_TOOLWINDOW; // no taskbar button for the splash
    desc.scaleForDpi = false;        // the bitmap is drawn 1:1
    desc.darkTitleBar = false;
    Create(desc);
    Show();
}

SplashWindow::~SplashWindow()
{
    if (bitmap_ != nullptr) {
        DeleteObject(bitmap_);
    }
}

void SplashWindow::SetStatus(std::string_view status)
{
    status_ = ToWide(status);
    if (IsOpen()) {
        InvalidateRect(Handle(), nullptr, FALSE);
        UpdateWindow(Handle());
    }
}

LRESULT SplashWindow::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_PAINT: Paint(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_NCHITTEST: return HTCAPTION; // drag the splash around by clicking anywhere
    default: return Window::HandleMessage(message, wParam, lParam);
    }
}

void SplashWindow::Paint()
{
    PAINTSTRUCT paint{};
    const HDC dc = BeginPaint(Handle(), &paint);
    RECT client{};
    GetClientRect(Handle(), &client);

    if (bitmap_ != nullptr) {
        const HDC memoryDc = CreateCompatibleDC(dc);
        const HGDIOBJ previous = SelectObject(memoryDc, bitmap_);
        BitBlt(dc, 0, 0, client.right, client.bottom, memoryDc, 0, 0, SRCCOPY);
        SelectObject(memoryDc, previous);
        DeleteDC(memoryDc);
    } else {
        const HBRUSH background = CreateSolidBrush(RGB(7, 54, 66));
        FillRect(dc, &client, background);
        DeleteObject(background);
    }

    const HGDIOBJ previousFont = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));

    if (!modeText_.empty()) {
        RECT corner{client.left, client.top + 15, client.right - 15, client.top + 40};
        DrawTextW(dc, modeText_.c_str(), static_cast<int>(modeText_.size()), &corner, DT_RIGHT | DT_SINGLELINE);
    }
    RECT bottom{client.left, client.bottom - 40, client.right, client.bottom - 15};
    DrawTextW(dc, status_.c_str(), static_cast<int>(status_.size()), &bottom, DT_CENTER | DT_SINGLELINE);

    SelectObject(dc, previousFont);
    EndPaint(Handle(), &paint);
}

} // namespace misli::win32
