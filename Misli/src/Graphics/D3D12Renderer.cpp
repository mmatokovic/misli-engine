// Direct3D 12 backend. This is the only file in the engine that includes d3d12.h.

#include "Misli/Graphics/Renderer.h"

#include "Platform/Win32/HResult.h"
#include "Platform/Win32/StringConvert.h"

#include <algorithm>
#include <array>
#include <cstdint>

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

namespace misli::gfx {
namespace {

using Microsoft::WRL::ComPtr;
using win32::ThrowIfFailed;

constexpr UINT kFrameCount = 2;
constexpr DXGI_FORMAT kBackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
constexpr D3D_FEATURE_LEVEL kMinimumFeatureLevel = D3D_FEATURE_LEVEL_11_0;

D3D12_RESOURCE_BARRIER TransitionBarrier(ID3D12Resource* resource, D3D12_RESOURCE_STATES before,
                                         D3D12_RESOURCE_STATES after) noexcept
{
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = before;
    barrier.Transition.StateAfter = after;
    return barrier;
}

class D3D12Renderer final : public Renderer {
public:
    D3D12Renderer(HWND window, Dimensions size, const RendererSettings& settings);
    ~D3D12Renderer() override;

    D3D12Renderer(const D3D12Renderer&) = delete;
    D3D12Renderer& operator=(const D3D12Renderer&) = delete;
    D3D12Renderer(D3D12Renderer&&) = delete;
    D3D12Renderer& operator=(D3D12Renderer&&) = delete;

    void BeginFrame(const Color& clearColor) override;
    void EndFrame() override;
    void Resize(Dimensions size) override;

    [[nodiscard]] Dimensions BackBufferSize() const noexcept override { return size_; }
    [[nodiscard]] std::string AdapterName() const override { return adapterName_; }

private:
    void CreateFactory(bool debug);
    void CreateDevice(bool useWarp);
    void CreateSwapChain(HWND window);
    void CreateRenderTargets();
    void WaitForFence(std::uint64_t value);
    void WaitForGpu();
    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetView(UINT index) const noexcept;

    RendererSettings settings_;
    Dimensions size_;
    std::string adapterName_;
    bool tearingSupported_ = false;
    bool frameOpen_ = false;

    ComPtr<IDXGIFactory6> factory_;
    ComPtr<IDXGIAdapter1> adapter_;
    ComPtr<ID3D12Device> device_;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<IDXGISwapChain3> swapChain_;
    ComPtr<ID3D12DescriptorHeap> rtvHeap_;
    UINT rtvDescriptorSize_ = 0;
    std::array<ComPtr<ID3D12Resource>, kFrameCount> backBuffers_;
    std::array<ComPtr<ID3D12CommandAllocator>, kFrameCount> allocators_;
    ComPtr<ID3D12GraphicsCommandList> commandList_;

    ComPtr<ID3D12Fence> fence_;
    HANDLE fenceEvent_ = nullptr;
    std::array<std::uint64_t, kFrameCount> frameFenceValues_{};
    std::uint64_t nextFenceValue_ = 1;
    UINT frameIndex_ = 0;
};

D3D12Renderer::D3D12Renderer(HWND window, Dimensions size, const RendererSettings& settings)
    : settings_(settings), size_{std::max(size.width, 1), std::max(size.height, 1)}
{
    bool debug = false;
    if (settings_.enableDebugLayer) {
        ComPtr<ID3D12Debug> debugController;
        // Fails when the optional "Graphics Tools" Windows feature is not installed. Not fatal.
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController)))) {
            debugController->EnableDebugLayer();
            debug = true;
        }
    }

    CreateFactory(debug);
    CreateDevice(settings_.useWarp);

    const D3D12_COMMAND_QUEUE_DESC queueDesc{.Type = D3D12_COMMAND_LIST_TYPE_DIRECT};
    ThrowIfFailed(device_->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue_)), "CreateCommandQueue");

    CreateSwapChain(window);

    const D3D12_DESCRIPTOR_HEAP_DESC heapDesc{.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV, .NumDescriptors = kFrameCount};
    ThrowIfFailed(device_->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&rtvHeap_)), "CreateDescriptorHeap");
    rtvDescriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    CreateRenderTargets();

    for (auto& allocator : allocators_) {
        ThrowIfFailed(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)),
                      "CreateCommandAllocator");
    }
    ThrowIfFailed(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocators_[0].Get(), nullptr,
                                             IID_PPV_ARGS(&commandList_)),
                  "CreateCommandList");
    ThrowIfFailed(commandList_->Close(), "ID3D12GraphicsCommandList::Close");

    ThrowIfFailed(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)), "CreateFence");
    fenceEvent_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (fenceEvent_ == nullptr) {
        win32::ThrowLastError("CreateEventW");
    }
}

D3D12Renderer::~D3D12Renderer()
{
    // The GPU may still be using resources we are about to release.
    try {
        if (queue_ && fence_ && fenceEvent_ != nullptr) {
            WaitForGpu();
        }
    } catch (...) { // NOLINT(bugprone-empty-catch): nothing sensible to do while tearing down
    }
    if (fenceEvent_ != nullptr) {
        CloseHandle(fenceEvent_);
    }
}

void D3D12Renderer::CreateFactory(bool debug)
{
    const UINT flags = debug ? DXGI_CREATE_FACTORY_DEBUG : 0;
    ThrowIfFailed(CreateDXGIFactory2(flags, IID_PPV_ARGS(&factory_)), "CreateDXGIFactory2");

    BOOL allowTearing = FALSE;
    tearingSupported_ = SUCCEEDED(factory_->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing,
                                                                sizeof(allowTearing))) &&
                        allowTearing == TRUE;
}

void D3D12Renderer::CreateDevice(bool useWarp)
{
    if (!useWarp) {
        // The fastest hardware adapter that supports D3D12.
        for (UINT i = 0; factory_->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                              IID_PPV_ARGS(&adapter_)) != DXGI_ERROR_NOT_FOUND;
             ++i) {
            DXGI_ADAPTER_DESC1 desc{};
            adapter_->GetDesc1(&desc);
            if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 &&
                SUCCEEDED(D3D12CreateDevice(adapter_.Get(), kMinimumFeatureLevel, IID_PPV_ARGS(&device_)))) {
                adapterName_ = win32::ToUtf8(desc.Description);
                return;
            }
        }
    }

    // No suitable GPU (or WARP requested): the software rasteriser always works.
    ThrowIfFailed(factory_->EnumWarpAdapter(IID_PPV_ARGS(&adapter_)), "EnumWarpAdapter");
    ThrowIfFailed(D3D12CreateDevice(adapter_.Get(), kMinimumFeatureLevel, IID_PPV_ARGS(&device_)),
                  "D3D12CreateDevice (WARP)");
    DXGI_ADAPTER_DESC1 desc{};
    adapter_->GetDesc1(&desc);
    adapterName_ = win32::ToUtf8(desc.Description);
}

void D3D12Renderer::CreateSwapChain(HWND window)
{
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = static_cast<UINT>(size_.width);
    desc.Height = static_cast<UINT>(size_.height);
    desc.Format = kBackBufferFormat;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = kFrameCount;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.Flags = tearingSupported_ ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;

    ComPtr<IDXGISwapChain1> swapChain;
    ThrowIfFailed(factory_->CreateSwapChainForHwnd(queue_.Get(), window, &desc, nullptr, nullptr, &swapChain),
                  "CreateSwapChainForHwnd");
    ThrowIfFailed(swapChain.As(&swapChain_), "IDXGISwapChain3");
    // Alt+Enter exclusive fullscreen is legacy; borderless fullscreen is on the roadmap instead.
    ThrowIfFailed(factory_->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER), "MakeWindowAssociation");
    frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
}

void D3D12Renderer::CreateRenderTargets()
{
    for (UINT i = 0; i < kFrameCount; ++i) {
        ThrowIfFailed(swapChain_->GetBuffer(i, IID_PPV_ARGS(&backBuffers_[i])), "IDXGISwapChain::GetBuffer");
        device_->CreateRenderTargetView(backBuffers_[i].Get(), nullptr, RenderTargetView(i));
    }
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12Renderer::RenderTargetView(UINT index) const noexcept
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(index) * rtvDescriptorSize_;
    return handle;
}

void D3D12Renderer::WaitForFence(std::uint64_t value)
{
    if (fence_->GetCompletedValue() < value) {
        ThrowIfFailed(fence_->SetEventOnCompletion(value, fenceEvent_), "SetEventOnCompletion");
        WaitForSingleObject(fenceEvent_, INFINITE);
    }
}

void D3D12Renderer::WaitForGpu()
{
    const std::uint64_t value = nextFenceValue_++;
    ThrowIfFailed(queue_->Signal(fence_.Get(), value), "ID3D12CommandQueue::Signal");
    WaitForFence(value);
}

void D3D12Renderer::BeginFrame(const Color& clearColor)
{
    frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
    WaitForFence(frameFenceValues_[frameIndex_]); // the GPU must be done with this back buffer

    ID3D12CommandAllocator* allocator = allocators_[frameIndex_].Get();
    ThrowIfFailed(allocator->Reset(), "ID3D12CommandAllocator::Reset");
    ThrowIfFailed(commandList_->Reset(allocator, nullptr), "ID3D12GraphicsCommandList::Reset");

    const auto toRenderTarget = TransitionBarrier(backBuffers_[frameIndex_].Get(), D3D12_RESOURCE_STATE_PRESENT,
                                                  D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList_->ResourceBarrier(1, &toRenderTarget);

    const auto rtv = RenderTargetView(frameIndex_);
    const std::array<float, 4> color{clearColor.r, clearColor.g, clearColor.b, clearColor.a};
    commandList_->ClearRenderTargetView(rtv, color.data(), 0, nullptr);
    commandList_->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    frameOpen_ = true;
}

void D3D12Renderer::EndFrame()
{
    if (!frameOpen_) {
        return;
    }
    frameOpen_ = false;

    const auto toPresent = TransitionBarrier(backBuffers_[frameIndex_].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                                             D3D12_RESOURCE_STATE_PRESENT);
    commandList_->ResourceBarrier(1, &toPresent);
    ThrowIfFailed(commandList_->Close(), "ID3D12GraphicsCommandList::Close");

    ID3D12CommandList* lists[] = {commandList_.Get()};
    queue_->ExecuteCommandLists(1, lists);

    const UINT syncInterval = settings_.vsync ? 1 : 0;
    const UINT presentFlags = !settings_.vsync && tearingSupported_ ? DXGI_PRESENT_ALLOW_TEARING : 0;
    const HRESULT presented = swapChain_->Present(syncInterval, presentFlags);
    if (presented == DXGI_ERROR_DEVICE_REMOVED || presented == DXGI_ERROR_DEVICE_RESET) {
        ThrowIfFailed(device_->GetDeviceRemovedReason(), "Present (device removed)");
    }
    ThrowIfFailed(presented, "IDXGISwapChain::Present");

    const std::uint64_t value = nextFenceValue_++;
    ThrowIfFailed(queue_->Signal(fence_.Get(), value), "ID3D12CommandQueue::Signal");
    frameFenceValues_[frameIndex_] = value;
}

void D3D12Renderer::Resize(Dimensions size)
{
    if (size.IsEmpty() || size == size_) {
        return;
    }

    WaitForGpu(); // back buffers must be idle before they can be released
    for (auto& buffer : backBuffers_) {
        buffer.Reset();
    }
    frameFenceValues_.fill(0);

    const UINT flags = tearingSupported_ ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
    ThrowIfFailed(swapChain_->ResizeBuffers(kFrameCount, static_cast<UINT>(size.width), static_cast<UINT>(size.height),
                                            DXGI_FORMAT_UNKNOWN, flags),
                  "IDXGISwapChain::ResizeBuffers");
    size_ = size;
    CreateRenderTargets();
    frameIndex_ = swapChain_->GetCurrentBackBufferIndex();
}

} // namespace

std::unique_ptr<Renderer> CreateD3D12Renderer(void* nativeWindow, Dimensions size, const RendererSettings& settings)
{
    return std::make_unique<D3D12Renderer>(static_cast<HWND>(nativeWindow), size, settings);
}

} // namespace misli::gfx
