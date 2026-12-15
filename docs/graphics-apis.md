# DirectX, OpenGL, Vulkan: which one?

**Short answer: one backend, behind a thin interface. Today that is Direct3D 12.**

## The options in 2026

| API | Verdict for Misli |
|---|---|
| **OpenGL** | Skip. No new features, no modern threading model, deprecated on macOS. Nothing new should start here. |
| **Direct3D 11** | Easy and still fine (hw3d uses it), but it is a dead end for learning modern GPU work. |
| **Direct3D 12** | ✅ Chosen. Native on Windows, best tooling (PIX, debug layer, GPU-based validation), and WARP gives a software GPU for tests and CI. Same concepts as Vulkan. |
| **Vulkan** | The cross-platform equivalent of D3D12 (Linux, Android, Steam Deck). Even more verbose. Add it if you want those platforms. |
| **Metal** | Apple only. Not a goal. |
| **SDL3 GPU API / WebGPU / NVRHI / bgfx** | Abstraction libraries that already wrap D3D12 + Vulkan + Metal. The pragmatic choice if cross-platform becomes the goal. |

## How the code is shaped for it

- Game code and the engine core only see `misli::gfx::Renderer` (`Misli/include/Misli/Graphics/Renderer.h`).
- Each backend lives in **one** `.cpp` file (`Misli/src/Graphics/D3D12Renderer.cpp`) and is
  the only place that includes its API's headers.
- A factory function creates the backend: `gfx::CreateD3D12Renderer(...)`.

## Why not write all three now?

An abstraction designed for APIs you are not using is always the wrong abstraction. You end up
with the lowest common denominator, three times the bugs and none of the fun. Let the
`Renderer` interface grow from what the D3D12 backend actually needs (buffers, pipelines,
textures). When a second platform becomes a real goal, add **Vulkan** or switch to the
**SDL3 GPU API** behind the same interface. By then the interface will know what it needs to be.
