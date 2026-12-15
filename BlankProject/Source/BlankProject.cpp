// BlankProject: the smallest Misli game. A window, a softly breathing background colour,
// and a title bar showing how fast the simulation runs. Esc quits.

#include "resource.h"

#include <Misli/EntryPoint.h>
#include <Misli/Misli.h>

#include <cmath>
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

        time_ += deltaSeconds;
        UpdateTitle(deltaSeconds);
    }

    void OnRender(double /*alpha*/) override
    {
        // A slow, cosy pulse between deep teal and a slightly warmer teal.
        const auto pulse = static_cast<float>(0.5 + 0.5 * std::sin(time_ * std::numbers::pi / 4.0));
        SetClearColor({0.03f + 0.04f * pulse, 0.18f + 0.06f * pulse, 0.24f + 0.04f * pulse, 1.0f});
    }

private:
    void UpdateTitle(double deltaSeconds)
    {
        titleTimer_ += deltaSeconds;
        ++updatesSinceTitle_;
        if (titleTimer_ < 1.0) {
            return;
        }
        SetWindowTitle(
            std::format("{} | {} updates/s | {} mode", Settings().name, updatesSinceTitle_, ToString(Mode())));
        titleTimer_ -= 1.0;
        updatesSinceTitle_ = 0;
    }

    double time_ = 0.0;
    double titleTimer_ = 0.0;
    int updatesSinceTitle_ = 0;
};

MISLI_GAME(BlankProject)
