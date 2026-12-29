#pragma once

#include "Misli/Core/CommandLine.h"
#include "Misli/Core/Dimensions.h"
#include "Misli/Core/EngineMode.h"
#include "Misli/Core/GameSettings.h"
#include "Misli/Core/Logger.h"
#include "Misli/Graphics/Renderer.h"
#include "Misli/Input/InputState.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>

namespace misli {

namespace win32 {
class GameWindow;
}

/// Base class for a game. Override the On* hooks you need; the engine calls them in this order:
///
///     OnInitialize -> (OnUpdate x N, OnRender)* -> OnShutdown
///
/// OnUpdate runs at a fixed rate (GameSettings::updatesPerSecond) with a constant delta.
/// OnRender runs once per frame that had updates, between the renderer's BeginFrame and EndFrame.
class Application {
public:
    explicit Application(GameSettings settings);
    virtual ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) = delete;
    Application& operator=(Application&&) = delete;

    [[nodiscard]] const GameSettings& Settings() const noexcept { return settings_; }
    [[nodiscard]] EngineMode Mode() const noexcept { return mode_; }
    [[nodiscard]] const InputState& Input() const noexcept { return input_; }
    [[nodiscard]] Logger& Log() noexcept { return logger_; }

    /// The renderer, or nullptr when GameSettings::enableGraphics is false.
    [[nodiscard]] gfx::Renderer* Graphics() noexcept { return renderer_.get(); }

    [[nodiscard]] std::uint64_t UpdateCount() const noexcept { return updateCount_; }
    [[nodiscard]] std::uint64_t FrameCount() const noexcept { return frameCount_; }

    /// Ends the main loop after the current update.
    void RequestQuit() noexcept { quitRequested_ = true; }

    void SetClearColor(const gfx::Color& color) noexcept { clearColor_ = color; }
    void SetWindowTitle(std::string_view title);
    void ToggleBorderlessFullscreen();
    [[nodiscard]] Dimensions WindowSize() const noexcept;

    /// The HWND of the game window, for renderers, tools and tests.
    [[nodiscard]] void* NativeWindowHandle() const noexcept;

protected:
    virtual void OnInitialize() {}
    virtual void OnUpdate(double /*deltaSeconds*/) {}
    virtual void OnRender(double /*alpha*/) {}
    virtual void OnResize(Dimensions /*size*/) {}
    virtual void OnShutdown() {}

private:
    friend int Run(Application& app, const LaunchOptions& options);

    GameSettings settings_;
    EngineMode mode_ = DefaultEngineMode();
    Logger logger_;
    InputState input_;
    std::unique_ptr<win32::GameWindow> window_;
    std::unique_ptr<gfx::Renderer> renderer_;
    gfx::Color clearColor_{0.03f, 0.21f, 0.26f, 1.0f};
    std::uint64_t updateCount_ = 0;
    std::uint64_t frameCount_ = 0;
    bool quitRequested_ = false;
};

/// Runs `app` until its window closes or it calls RequestQuit(). Returns the process exit code.
/// Exceptions from the game's hooks propagate to the caller after the renderer and window are released.
int Run(Application& app, const LaunchOptions& options);

/// Entry-point helper: reads the command line, creates the game, runs it and reports
/// fatal errors (to the log, with a stack trace, and in a message box).
int RunGame(const std::function<std::unique_ptr<Application>()>& createGame);

} // namespace misli
