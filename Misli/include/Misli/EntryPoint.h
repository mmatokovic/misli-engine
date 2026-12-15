#pragma once

#include "Misli/Application.h"

#include <memory>
#include <windows.h>

/// Defines the program entry point for a game. Use it exactly once, in one .cpp file:
///
///     class MyGame : public misli::Application { ... };
///     MISLI_GAME(MyGame)
#define MISLI_GAME(GameClass)                                                                                          \
    int WINAPI wWinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int)                                      \
    {                                                                                                                  \
        return ::misli::RunGame([] { return std::make_unique<GameClass>(); });                                         \
    }
