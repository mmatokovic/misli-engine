# Misli Engine

The killer of boredom game engine. Used for making me sleep under a blanket of heavy thoughts.

A small, cozy C++23 game engine for Windows: a Win32 window with a dark title bar, a
fixed-timestep game loop, keyboard and mouse input, UTF-8 logging, a splash screen, and a
Direct3D 12 renderer. It is meant to be picked up for an evening, improved a little, and put
down again, so every part is small, tested and documented.

## What you need

- Windows 10 or 11
- Visual Studio 2022 or 2026 (or just the Build Tools) with **Desktop development with C++**,
  which brings MSVC, the Windows SDK, CMake and Ninja
- Optional: the **Graphics Tools** Windows feature, for D3D12 debug-layer messages

## Build, test, run

From a *Developer PowerShell for VS* in the repository folder:

```powershell
cmake --workflow --preset debug          # configure + build + run all tests
.\build\debug\bin\BlankProject.exe       # run the game (Esc or X to quit)
```

Use `release` instead of `debug` for an optimised build. Visual Studio, CLion and VS Code
(with the CMake Tools extension) all open the folder directly and pick up `CMakePresets.json`.

Command-line flags: `-debug`, `-release`, `-editor`, `-server` pick the engine mode, and
`-mtail` opens the log in [mTail](docs/architecture.md#logging) if it is on your `PATH`.
Logs are written to `%AppData%\<GameName>\Log`.

## Making a game

```cpp
#include <Misli/EntryPoint.h>
#include <Misli/Misli.h>

class MyGame final : public misli::Application {
public:
    MyGame() : Application(MakeSettings()) {}

protected:
    void OnUpdate(double dt) override
    {
        if (Input().WasKeyPressed(misli::Keys::Escape)) {
            RequestQuit();
        }
    }
};

MISLI_GAME(MyGame)
```

To start a new game, copy `Games/BlankProject` to `Games/MyGame` and add it to
`Games/CMakeLists.txt`. In its CMakeLists, `misli_add_game(MyGame src/MyGame.cpp MyGame.rc MyGame.manifest)`
creates the executable and copies the `Content/` folders next to it.

## Project layout

```
Misli/                  the engine (static library)
  include/Misli/        public headers: what a game may use
  src/                  implementation; Platform/Win32 and Graphics hide windows.h and d3d12.h
  tests/                GoogleTest unit and integration tests (graphics run on WARP)
  Content/              engine assets (splash image)
Games/                  one folder per game
  BlankProject/         the smallest game, and the template for new ones
cmake/                  CMake helpers (misli_add_game)
docs/                   architecture notes, decisions, and the roadmap
```

## Coming back after a while?

1. `git pull`, then `cmake --workflow --preset debug`. If it is green, you are good.
2. Open [docs/ROADMAP.md](docs/ROADMAP.md) and pick one small, unticked item.
3. Write a test first if the item is testable, make it pass, tick the box, commit.

[docs/architecture.md](docs/architecture.md) explains how the pieces fit together, and
[docs/graphics-apis.md](docs/graphics-apis.md) explains why there is only Direct3D 12 (for now).

## Credits

Started from the [OlympusMons](https://github.com/OlympusMonsTutorials/OlympusMons) tutorial
series, with ideas borrowed from Planet Chili's [hw3d](https://github.com/planetchili/hw3d) and
[Chil](https://github.com/planetchili/Chil).

Licensed under the [MIT License](LICENSE).
