#pragma once

#include "Misli/Core/EngineMode.h"
#include "Misli/Core/Logger.h"
#include "Platform/Win32/Window.h"

#include <filesystem>
#include <string>
#include <string_view>

namespace misli::win32 {

/// Borderless splash screen: a bitmap, the engine mode (outside Release) in the top-right
/// corner, and a status line at the bottom.
class SplashWindow final : public Window {
public:
    SplashWindow(const std::filesystem::path& image, EngineMode mode, Logger& log);
    ~SplashWindow() override;

    SplashWindow(const SplashWindow&) = delete;
    SplashWindow& operator=(const SplashWindow&) = delete;
    SplashWindow(SplashWindow&&) = delete;
    SplashWindow& operator=(SplashWindow&&) = delete;

    /// Changes the status line and repaints right away.
    void SetStatus(std::string_view status);

protected:
    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    void Paint();

    HBITMAP bitmap_ = nullptr;
    std::wstring modeText_;
    std::wstring status_;
};

} // namespace misli::win32
