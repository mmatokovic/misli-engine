# Roadmap

Small steps, each about one cozy evening. Pick any unticked box; write a test first when you can.

## Done in the 2026 modernisation

- [x] CMake presets, C++23, MSVC `/W4 /WX`, GitHub Actions CI, clang-format
- [x] Static engine library with public and private headers
- [x] Closable, resizable, DPI-aware window with a dark title bar
- [x] Fixed-timestep game loop that does not burn a CPU core
- [x] Keyboard and mouse input with pressed/released edges
- [x] UTF-8 logger with file, debugger and memory sinks
- [x] Exceptions with source location and stack trace
- [x] Direct3D 12 renderer: clear and present, resize, vsync, WARP fallback
- [x] Splash screen that actually closes
- [x] 68 unit and integration tests
- [x] Folder layout: engine owns its tests (`Misli/tests`), games live in `Games/`

## Next up: seeing something

- [x] Draw a triangle: root signature, pipeline state, vertex buffer
- [x] Compile HLSL shaders at build time with DXC and load the `.cso` files
- [x] Wrap D3D12 objects in small RAII helpers as patterns repeat (resist doing it before)
- [x] Toggle borderless fullscreen with F11 (`Keys::F11`)
- [x] Show FPS and frame time in the title bar or an overlay

## Engine comfort

- [x] `Vec2` / `Vec3` / `Rect` value types (like Chil's `spa`), with tests
- [ ] A small `Timer` / stopwatch for profiling a scope into the log
- [ ] Dear ImGui overlay (debug UI, live-tweak the clear colour)
- [ ] In-game log console built on `MemorySink`
- [ ] Load `GameSettings` from a TOML/JSON file next to the game
- [ ] Hot-reload of shaders and content while the game runs

## Tooling

- [ ] When a second library appears (math, editor), give it its own `include/ src/ tests/` like `Misli/`
- [ ] Move dependencies to vcpkg manifest mode once there are 3+ of them
- [ ] clang-tidy in CI
- [ ] AddressSanitizer preset (`/fsanitize=address`)
- [ ] Try C++20 modules for the core (`import misli.core;`) once `import std` is stable in CMake
- [ ] Capture a frame in PIX and write down what you learned

## Someday, maybe

- [ ] A tiny ECS for game objects
- [ ] Audio (XAudio2, or miniaudio)
- [ ] Vulkan or SDL3 GPU backend (see [graphics-apis.md](graphics-apis.md))
- [ ] A real game in `Games/` next to BlankProject
