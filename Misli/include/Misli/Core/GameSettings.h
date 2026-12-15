#pragma once

#include "Misli/Graphics/Renderer.h"

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>

namespace misli {

/// Everything a game tells the engine about itself. Plain data: fill it in and pass it
/// to the Application constructor.
struct GameSettings {
    std::string name = "MisliGame";
    std::string shortName = "MG";

    /// Client area in device-independent pixels; scaled for the monitor's DPI.
    int windowWidth = 1280;
    int windowHeight = 720;
    /// Tests run with a hidden window.
    bool showWindow = true;
    /// Icon resource ID from the game's .rc file; 0 uses the default Windows icon.
    int iconResourceId = 0;

    /// Splash bitmap, relative to the executable folder. Empty means no splash screen.
    std::filesystem::path splashImage = "Content/Images/MisliSplash.bmp";
    std::chrono::milliseconds minimumSplashTime{1500};

    /// Fixed simulation rate for OnUpdate.
    double updatesPerSecond = 60.0;

    /// false runs without a renderer: servers and most tests.
    bool enableGraphics = true;
    gfx::RendererSettings graphics;

    /// Where log files go. Defaults to %AppData%/<name>/Log.
    std::optional<std::filesystem::path> logDirectory;
};

} // namespace misli
