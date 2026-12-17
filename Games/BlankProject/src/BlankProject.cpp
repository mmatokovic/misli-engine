// BlankProject: the smallest Misli game. A window, a softly breathing background colour,
// and a title bar showing how fast the simulation runs. Esc quits.

#include "resource.h"

#include <Misli/EntryPoint.h>
#include <Misli/Misli.h>

#include <cmath>
#include <chrono>
#include <format>
#include <numbers>

namespace {

misli::GameSettings MakeSettings()
{
    misli::GameSettings settings;
    settings.name = "BlankProject";
    settings.shortName = "BP";
    settings.iconResourceId = IDI_MAINICON;
    return settings;
}

} // namespace

class BlankProject final : public misli::Application {
public:
    BlankProject() : Application(MakeSettings()) {}

protected:
    void OnInitialize() override { Log().Info("BlankProject is up. Press Esc to quit."); }

    void OnUpdate(double deltaSeconds) override
    {
        if (Input().WasKeyPressed(misli::Keys::Escape)) {
            RequestQuit();
            return;
        }
        if (Input().WasKeyPressed(misli::Keys::F11)) {
            ToggleBorderlessFullscreen();
        }

        time_ += deltaSeconds;
    }

    void OnRender(double /*alpha*/) override
    {
        // A slow, cosy pulse between deep teal and a slightly warmer teal.
        const auto pulse = static_cast<float>(0.5 + 0.5 * std::sin(time_ * std::numbers::pi / 4.0));
        SetClearColor({0.03f + 0.04f * pulse, 0.18f + 0.06f * pulse, 0.24f + 0.04f * pulse, 1.0f});
        UpdatePerformanceTitle();
    }

private:
    void UpdatePerformanceTitle()
    {
        using Clock = std::chrono::steady_clock;
        const auto now = Clock::now();
        if (lastFrame_ == Clock::time_point{}) {
            lastFrame_ = now;
            return;
        }
        frameTimeSeconds_ += std::chrono::duration<double>(now - lastFrame_).count();
        lastFrame_ = now;
        ++framesSinceTitle_;
        if (frameTimeSeconds_ < 1.0) {
            return;
        }

        const double fps = framesSinceTitle_ / frameTimeSeconds_;
        const double frameMilliseconds = frameTimeSeconds_ * 1000.0 / framesSinceTitle_;
        SetWindowTitle(std::format("{} | {:.0f} FPS | {:.2f} ms | F11 fullscreen | {} mode", Settings().name, fps,
                                   frameMilliseconds, ToString(Mode())));
        frameTimeSeconds_ = 0.0;
        framesSinceTitle_ = 0;
    }

    double time_ = 0.0;
    std::chrono::steady_clock::time_point lastFrame_{};
    double frameTimeSeconds_ = 0.0;
    int framesSinceTitle_ = 0;
};

MISLI_GAME(BlankProject)
