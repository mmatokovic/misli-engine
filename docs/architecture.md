# Architecture

Misli is two layers: a **platform-independent core** that is pure C++23 and fully unit-tested,
and a thin **Windows layer** that talks to Win32, DXGI and Direct3D 12. Games only see the
public headers in `Misli/include/Misli/`; `windows.h` and `d3d12.h` stay inside `Misli/src/`.

```
            Game (BlankProject)          derives from misli::Application
                     |
   +-----------------+-------------------------------+
   |  Public API: Application, GameSettings,         |  Misli/include/Misli
   |  Logger, InputState, Renderer, FixedTimestep ... |
   +-----------------+-------------------------------+
                     |
   +--------------------------+   +---------------------------+
   | Platform/Win32           |   | Graphics/D3D12Renderer    |   Misli/src
   | windows, messages, paths |   | device, swap chain, fence |
   +--------------------------+   +---------------------------+
```

## Startup and the main loop

`MISLI_GAME(MyGame)` defines `wWinMain`, which calls `misli::RunGame`:

1. Parse the command line into `LaunchOptions` (engine mode, `-mtail`).
2. Construct the game, then `misli::Run(game, options)`:
   - start logging (debugger output plus a file in `%AppData%`),
   - show the splash screen, create the game window (hidden) and the D3D12 renderer,
   - call `OnInitialize`, keep the splash up for `minimumSplashTime`, then show the window,
   - loop until the window closes or the game calls `RequestQuit()`,
   - call `OnShutdown` and tear everything down in reverse order.
3. Any exception that escapes is logged with its stack trace and shown in a message box.

The loop is the classic "fix your timestep":

```
pump Win32 messages -> handle resize -> N x OnUpdate(fixed dt) -> BeginFrame, OnRender(alpha), EndFrame -> wait
```

`FixedTimestep` turns real elapsed time into a whole number of updates (with a cap, so a
debugger pause cannot cause a "spiral of death"). Between frames the loop sleeps on a
high-resolution waitable timer *and* the message queue, so it wakes up for input immediately
but does not spin a CPU core at 100%.

## Logging

`Logger` formats with `std::format` and fans each record out to sinks: `FileSink` (UTF-8,
flushed every line), `MemorySink` (tests, a future in-game console) and `DebugOutputSink`
(Visual Studio's Output window). Add your own by deriving from `LogSink`.

`-mtail` opens mTail, a Windows log-tailing tool (think `tail -f`), on the log file if
`mTail.exe` sits next to the game or on `PATH`. The engine does not ship it.

## Errors

- `misli::Exception` captures `std::source_location` and `std::stacktrace` where it is thrown.
- `win32::ThrowIfFailed(hr, "What")` turns failed `HRESULT`s into `HResultError`s with the
  system's error text. This is the modern replacement for hw3d's `GFX_THROW_INFO` macros.
- Exceptions cannot cross a Win32 window procedure, so `Window` catches them there and
  `PumpMessages` rethrows them on the main loop's side.

## Strings

All engine text is UTF-8 `std::string`. Conversion to UTF-16 happens only at the Win32
boundary (`win32::ToWide` / `ToUtf8`), and paths go through `PathFromUtf8` / `PathToUtf8`.
The game's manifest also sets the process code page to UTF-8.

## Decisions (and why)

| Decision | Why |
|---|---|
| Static library, not a DLL | Exporting C++ classes with `std::` members from a DLL is fragile; static linking is simpler and testable. |
| CMake presets + Ninja | One command builds and tests everywhere; every IDE understands presets. |
| Headers, not C++20 modules (yet) | MSVC and CMake support modules, but `import std` is still experimental in CMake and IDE support is uneven. Revisit later. |
| GoogleTest via `FetchContent`, pinned by SHA-256 | No package manager to install; reproducible. Switch to vcpkg when there are more dependencies. |
| No singletons, no IoC container | Things are passed explicitly (`Application` owns the logger, window and renderer). Chil's IoC container would be overkill at this size. |
| Dark title bar through DWM, not a hand-painted caption | Native snap layouts, DPI and accessibility for free; OlympusMons S01E06's GDI caption leaked brushes and fought Windows. |
| One graphics backend | See [graphics-apis.md](graphics-apis.md). |
