// Direct3D 12 renderer tests on WARP, the software rasteriser, so they run on any machine.

#include "Misli/Graphics/Renderer.h"
#include "Platform/Win32/Window.h"

#include <gtest/gtest.h>

namespace misli::gfx {
namespace {

class HiddenWindow final : public win32::Window {
public:
    explicit HiddenWindow(Dimensions size)
    {
        win32::WindowDesc desc;
        desc.className = L"MisliRendererTestWindow";
        desc.title = "Renderer test";
        desc.size = size;
        desc.scaleForDpi = false;
        Create(desc);
    }
};

RendererSettings WarpSettings()
{
    RendererSettings settings;
    settings.useWarp = true;
    settings.vsync = false;
    return settings;
}

TEST(D3D12Renderer, CreatesOnWarp)
{
    HiddenWindow window({320, 240});
    const auto renderer = CreateD3D12Renderer(window.Handle(), window.ClientSize(), WarpSettings());

    EXPECT_EQ(renderer->BackBufferSize(), window.ClientSize());
    EXPECT_FALSE(renderer->AdapterName().empty());
}

TEST(D3D12Renderer, RendersManyFramesWithoutErrors)
{
    HiddenWindow window({320, 240});
    const auto renderer = CreateD3D12Renderer(window.Handle(), window.ClientSize(), WarpSettings());

    for (int frame = 0; frame < 30; ++frame) {
        renderer->BeginFrame({0.1f, 0.2f, 0.3f, 1.0f});
        renderer->EndFrame();
    }
}

TEST(D3D12Renderer, ResizesTheSwapChain)
{
    HiddenWindow window({320, 240});
    const auto renderer = CreateD3D12Renderer(window.Handle(), window.ClientSize(), WarpSettings());
    renderer->BeginFrame({});
    renderer->EndFrame();

    renderer->Resize({640, 360});
    EXPECT_EQ(renderer->BackBufferSize(), (Dimensions{640, 360}));

    renderer->BeginFrame({});
    renderer->EndFrame();
}

TEST(D3D12Renderer, IgnoresEmptySizesFromMinimisedWindows)
{
    HiddenWindow window({320, 240});
    const auto renderer = CreateD3D12Renderer(window.Handle(), window.ClientSize(), WarpSettings());
    const auto before = renderer->BackBufferSize();

    renderer->Resize({0, 0});
    EXPECT_EQ(renderer->BackBufferSize(), before);
}

} // namespace
} // namespace misli::gfx
