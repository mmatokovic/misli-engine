#pragma once

#include "Misli/Core/Dimensions.h"
#include "Misli/Core/EngineMode.h"

#include <memory>
#include <string>

namespace misli::gfx {

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

struct RendererSettings {
    bool vsync = true;
    /// Turns on the D3D12 debug layer when it is installed (Windows "Graphics Tools" feature).
    bool enableDebugLayer = DefaultEngineMode() == EngineMode::Debug;
    /// Uses the WARP software rasteriser instead of a GPU. Slow, but it runs anywhere, CI included.
    bool useWarp = false;
};

/// The renderer the game sees. Each graphics API backend implements it in exactly one
/// .cpp file, so nothing outside that file includes d3d12.h, vulkan.h or similar.
/// See docs/graphics-apis.md for why there is one backend (D3D12) today.
class Renderer {
public:
    virtual ~Renderer() = default;

    /// Starts a frame and clears the back buffer.
    virtual void BeginFrame(const Color& clearColor) = 0;
    /// Submits the frame and presents it.
    virtual void EndFrame() = 0;

    /// Resizes the swap chain. Empty sizes (minimised window) are ignored.
    virtual void Resize(Dimensions size) = 0;

    [[nodiscard]] virtual Dimensions BackBufferSize() const noexcept = 0;
    [[nodiscard]] virtual std::string AdapterName() const = 0;
};

/// Creates the Direct3D 12 renderer for a window (`nativeWindow` is an HWND).
[[nodiscard]] std::unique_ptr<Renderer> CreateD3D12Renderer(void* nativeWindow, Dimensions size,
                                                            const RendererSettings& settings);

} // namespace misli::gfx
