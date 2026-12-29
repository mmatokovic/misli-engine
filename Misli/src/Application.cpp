#include "Misli/Application.h"

#include "Misli/Core/Exception.h"
#include "Misli/Core/FixedTimestep.h"
#include "Misli/Core/Utf8Path.h"
#include "Platform/Win32/DebugOutputSink.h"
#include "Platform/Win32/GameWindow.h"
#include "Platform/Win32/MTail.h"
#include "Platform/Win32/MessageLoop.h"
#include "Platform/Win32/SplashWindow.h"
#include "Platform/Win32/StringConvert.h"
#include "Platform/Win32/System.h"

#include <chrono>
#include <cstdlib>

namespace misli {
namespace {

using Clock = std::chrono::steady_clock;

std::filesystem::path ResolveContentPath(const std::filesystem::path& path)
{
    return path.is_absolute() ? path : win32::ExecutableDirectory() / path;
}

std::filesystem::path StartFileLogging(Logger& log, const GameSettings& settings, LocalTimePoint bootTime)
{
    const auto directory =
        settings.logDirectory.value_or(win32::RoamingAppDataDirectory() / PathFromUtf8(settings.name) / "Log");
    const auto file = directory / PathFromUtf8(std::format("{}-{}.log", settings.name, FormatFileTimestamp(bootTime)));
    try {
        log.AddSink(std::make_shared<FileSink>(file));
    } catch (const std::exception& error) {
        log.Warning("File logging is off: {}", error.what());
    }
    return file;
}

HICON LoadGameIcon(int resourceId) noexcept
{
    if (resourceId == 0) {
        return nullptr;
    }
    return static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(resourceId), IMAGE_ICON, 0, 0,
                                         LR_DEFAULTSIZE | LR_SHARED));
}

} // namespace

Application::Application(GameSettings settings) : settings_(std::move(settings)) {}

Application::~Application() = default;

void Application::SetWindowTitle(std::string_view title)
{
    if (window_) {
        window_->SetTitle(title);
    }
}

void Application::ToggleBorderlessFullscreen()
{
    if (window_) {
        window_->ToggleBorderlessFullscreen();
    }
}

Dimensions Application::WindowSize() const noexcept
{
    return window_ ? window_->ClientSize() : Dimensions{};
}

void* Application::NativeWindowHandle() const noexcept
{
    return window_ ? window_->Handle() : nullptr;
}

int Run(Application& app, const LaunchOptions& options)
try {
    const GameSettings& settings = app.settings_;
    Logger& log = app.logger_;

    app.mode_ = options.mode;
    app.quitRequested_ = false;
    app.updateCount_ = 0;
    app.frameCount_ = 0;

    // --- Logging --------------------------------------------------------------------------
    const LocalTimePoint bootTime = LocalNow();
    log.AddSink(std::make_shared<win32::DebugOutputSink>());
    const auto logFile = StartFileLogging(log, settings, bootTime);

    log.Info("Application starting");
    log.Info("Game name: {}", settings.name);
    log.Info("Boot time: {}", FormatLogTimestamp(bootTime));
    log.Info("Engine mode: {}", ToString(app.mode_));
    log.Info("Log file: {}", PathToUtf8(logFile));
    for (const auto& flag : options.unknownFlags) {
        log.Warning("Unknown command-line flag ignored: -{}", flag);
    }
    if (options.startMTail) {
        log.Info("mTail: {}", win32::ToString(win32::StartMTail(logFile)));
    }

    // --- Splash, window, renderer, game ---------------------------------------------------
    const auto splashShownAt = Clock::now();
    std::unique_ptr<win32::SplashWindow> splash;
    if (!settings.splashImage.empty()) {
        splash = std::make_unique<win32::SplashWindow>(ResolveContentPath(settings.splashImage), app.mode_, log);
        splash->SetStatus("Creating window...");
    }

    win32::WindowDesc windowDesc;
    windowDesc.className = L"MisliGameWindow";
    windowDesc.title = settings.name;
    windowDesc.size = {settings.windowWidth, settings.windowHeight};
    windowDesc.icon = LoadGameIcon(settings.iconResourceId);
    app.window_ = std::make_unique<win32::GameWindow>(windowDesc, app.input_);

    if (settings.enableGraphics) {
        if (splash) {
            splash->SetStatus("Starting graphics...");
        }
        app.renderer_ = gfx::CreateD3D12Renderer(app.window_->Handle(), app.window_->ClientSize(), settings.graphics);
        log.Info("Graphics: Direct3D 12 on {}", app.renderer_->AdapterName());
    }

    if (splash) {
        splash->SetStatus("Loading game...");
    }
    app.OnInitialize();

    int exitCode = EXIT_SUCCESS;
    win32::MessageWaiter waiter;

    if (splash) {
        splash->SetStatus("Ready");
        // Keep the splash up for a moment so it can actually be seen on a fast machine.
        const auto splashUntil = splashShownAt + settings.minimumSplashTime;
        while (!app.quitRequested_ && Clock::now() < splashUntil) {
            if (const auto quit = win32::PumpMessages()) {
                exitCode = *quit;
                app.quitRequested_ = true;
            }
            waiter.Wait(splashUntil - Clock::now());
        }
        splash.reset();
    }

    if (settings.showWindow) {
        app.window_->Show();
    }

    // --- Main loop ------------------------------------------------------------------------
    FixedTimestep timestep = FixedTimestep::FromRate(settings.updatesPerSecond);
    const double deltaSeconds = timestep.StepSeconds();
    auto previous = Clock::now();

    while (!app.quitRequested_) {
        if (const auto quit = win32::PumpMessages()) {
            exitCode = *quit;
            break;
        }

        if (const auto size = app.window_->TakeResize(); size && !size->IsEmpty()) {
            if (app.renderer_) {
                app.renderer_->Resize(*size);
            }
            app.OnResize(*size);
        }

        const auto now = Clock::now();
        const int steps = timestep.Advance(now - previous);
        previous = now;

        for (int i = 0; i < steps && !app.quitRequested_; ++i) {
            app.OnUpdate(deltaSeconds);
            ++app.updateCount_;
        }

        if (steps > 0) {
            app.input_.EndFrame();
            if (!app.window_->IsMinimized()) {
                if (app.renderer_) {
                    app.renderer_->BeginFrame(app.clearColor_);
                }
                app.OnRender(timestep.Alpha());
                if (app.renderer_) {
                    app.renderer_->EndFrame();
                }
                ++app.frameCount_;
            }
        }

        waiter.Wait(timestep.TimeUntilNextStep());
    }

    // --- Shutdown -------------------------------------------------------------------------
    log.Info("Shutting down after {} updates and {} frames", app.updateCount_, app.frameCount_);
    app.OnShutdown();
    app.renderer_.reset();
    app.window_.reset();
    log.Info("Goodbye");
    return exitCode;
} catch (...) {
    // Release hardware resources even when a game hook or the renderer throws.
    app.renderer_.reset();
    app.window_.reset();
    throw;
}

int RunGame(const std::function<std::unique_ptr<Application>()>& createGame)
{
    std::unique_ptr<Application> game;
    try {
        const std::vector<std::string> args = win32::CommandLineArguments();
        const LaunchOptions options = ParseCommandLine(args);
        game = createGame();
        return Run(*game, options);
    } catch (const Exception& error) {
        if (game) {
            game->Log().Error("Fatal error: {}", error.Describe());
        }
        win32::ShowErrorMessage("Misli - fatal error", error.what());
    } catch (const std::exception& error) {
        if (game) {
            game->Log().Error("Fatal error: {}", error.what());
        }
        win32::ShowErrorMessage("Misli - fatal error", error.what());
    }
    return EXIT_FAILURE;
}

} // namespace misli
