// Integration tests: the real Win32 window and main loop, with a hidden window.

#include "Misli/Application.h"
#include "TestHelpers.h"

#include <gtest/gtest.h>

#include <functional>
#include <stdexcept>
#include <windows.h>

namespace misli {
namespace {

GameSettings HeadlessSettings(const std::filesystem::path& logDirectory, bool graphics = false)
{
    GameSettings settings;
    settings.name = "MisliTestGame";
    settings.showWindow = false;
    settings.splashImage.clear();
    settings.updatesPerSecond = 500.0; // keep the tests fast
    settings.enableGraphics = graphics;
    settings.graphics.useWarp = true;
    settings.graphics.vsync = false;
    settings.logDirectory = logDirectory;
    return settings;
}

/// A game whose OnUpdate is a lambda. Always quits after `safetyLimit` updates so a broken
/// loop fails the test instead of hanging it.
class ScriptedGame final : public Application {
public:
    using UpdateScript = std::function<void(ScriptedGame&)>;

    ScriptedGame(GameSettings settings, UpdateScript script)
        : Application(std::move(settings)), script_(std::move(script))
    {}

    int initializeCalls = 0;
    int shutdownCalls = 0;
    int renderCalls = 0;
    static constexpr std::uint64_t safetyLimit = 5000;

    void PostToWindow(UINT message, WPARAM wParam = 0, LPARAM lParam = 0)
    {
        PostMessageW(static_cast<HWND>(NativeWindowHandle()), message, wParam, lParam);
    }

protected:
    void OnInitialize() override { ++initializeCalls; }
    void OnShutdown() override { ++shutdownCalls; }
    void OnRender(double alpha) override
    {
        ++renderCalls;
        EXPECT_GE(alpha, 0.0);
        EXPECT_LT(alpha, 1.0);
    }
    void OnUpdate(double deltaSeconds) override
    {
        EXPECT_DOUBLE_EQ(deltaSeconds, 1.0 / 500.0);
        script_(*this);
        if (UpdateCount() >= safetyLimit) {
            ADD_FAILURE() << "safety limit reached";
            RequestQuit();
        }
    }

private:
    UpdateScript script_;
};

TEST(Application, RunsUntilTheGameRequestsQuit)
{
    const test::TempDirectory temp;
    ScriptedGame game(HeadlessSettings(temp.Path()), [](ScriptedGame& g) {
        if (g.UpdateCount() == 4) { // the fifth update
            g.RequestQuit();
        }
    });

    EXPECT_EQ(misli::Run(game, LaunchOptions{}), 0);
    EXPECT_EQ(game.UpdateCount(), 5u);
    EXPECT_EQ(game.initializeCalls, 1);
    EXPECT_EQ(game.shutdownCalls, 1);
    EXPECT_GE(game.renderCalls, 1);
}

TEST(Application, ClosingTheWindowEndsTheLoop)
{
    const test::TempDirectory temp;
    ScriptedGame game(HeadlessSettings(temp.Path()), [](ScriptedGame& g) {
        if (g.UpdateCount() == 2) {
            g.PostToWindow(WM_CLOSE); // exactly what clicking the X does
        }
    });

    EXPECT_EQ(misli::Run(game, LaunchOptions{}), 0);
    EXPECT_LT(game.UpdateCount(), ScriptedGame::safetyLimit);
    EXPECT_EQ(game.shutdownCalls, 1);
    EXPECT_EQ(game.NativeWindowHandle(), nullptr);
}

TEST(Application, KeyboardMessagesReachTheGame)
{
    const test::TempDirectory temp;
    bool sawSpace = false;
    ScriptedGame game(HeadlessSettings(temp.Path()), [&sawSpace](ScriptedGame& g) {
        if (g.UpdateCount() == 1) {
            g.PostToWindow(WM_KEYDOWN, VK_SPACE);
        } else if (g.Input().WasKeyPressed(Keys::Space)) {
            sawSpace = g.Input().IsKeyDown(Keys::Space);
            g.RequestQuit();
        }
    });

    misli::Run(game, LaunchOptions{});
    EXPECT_TRUE(sawSpace);
}

TEST(Application, AppliesTheEngineModeFromTheCommandLine)
{
    const test::TempDirectory temp;
    ScriptedGame game(HeadlessSettings(temp.Path()), [](ScriptedGame& g) { g.RequestQuit(); });

    LaunchOptions options;
    options.mode = EngineMode::Editor;
    misli::Run(game, options);

    EXPECT_EQ(game.Mode(), EngineMode::Editor);
}

TEST(Application, WritesALogFile)
{
    const test::TempDirectory temp;
    ScriptedGame game(HeadlessSettings(temp.Path()), [](ScriptedGame& g) { g.RequestQuit(); });

    LaunchOptions options;
    options.unknownFlags = {"wat"};
    misli::Run(game, options);

    std::vector<std::filesystem::path> logs;
    for (const auto& entry : std::filesystem::directory_iterator(temp.Path())) {
        logs.push_back(entry.path());
    }
    ASSERT_EQ(logs.size(), 1u);
    EXPECT_TRUE(logs[0].filename().string().starts_with("MisliTestGame-"));

    const std::string contents = test::ReadFile(logs[0]);
    EXPECT_NE(contents.find("Application starting"), std::string::npos);
    EXPECT_NE(contents.find("Game name: MisliTestGame"), std::string::npos);
    EXPECT_NE(contents.find("Unknown command-line flag ignored: -wat"), std::string::npos);
    EXPECT_NE(contents.find("Goodbye"), std::string::npos);
}

TEST(Application, ExceptionsFromTheGamePropagateAndReleaseResources)
{
    const test::TempDirectory temp;
    HWND window = nullptr;
    ScriptedGame game(HeadlessSettings(temp.Path(), /*graphics=*/true), [&window](ScriptedGame& g) {
        window = static_cast<HWND>(g.NativeWindowHandle());
        EXPECT_NE(g.Graphics(), nullptr);
        throw std::runtime_error("game bug");
    });

    EXPECT_THROW(misli::Run(game, LaunchOptions{}), std::runtime_error);
    ASSERT_NE(window, nullptr);
    EXPECT_FALSE(IsWindow(window));
    EXPECT_EQ(game.NativeWindowHandle(), nullptr);
    EXPECT_EQ(game.Graphics(), nullptr);
}

TEST(Application, CanRunTwiceInARow)
{
    // A stale WM_QUIT from the first run must not end the second one immediately.
    const test::TempDirectory temp;
    for (int run = 0; run < 2; ++run) {
        ScriptedGame game(HeadlessSettings(temp.Path()), [](ScriptedGame& g) {
            if (g.UpdateCount() == 2) {
                g.PostToWindow(WM_CLOSE);
            }
        });
        misli::Run(game, LaunchOptions{});
        EXPECT_GE(game.UpdateCount(), 3u) << "run " << run;
    }
}

TEST(Application, RendersWithDirect3D12OnWarp)
{
    const test::TempDirectory temp;
    ScriptedGame game(HeadlessSettings(temp.Path(), /*graphics=*/true), [](ScriptedGame& g) {
        ASSERT_NE(g.Graphics(), nullptr);
        if (g.FrameCount() >= 10) {
            g.RequestQuit();
        }
    });

    EXPECT_EQ(misli::Run(game, LaunchOptions{}), 0);
    EXPECT_GE(game.FrameCount(), 10u);
    EXPECT_EQ(game.Graphics(), nullptr) << "renderer is released at shutdown";
}

} // namespace
} // namespace misli
