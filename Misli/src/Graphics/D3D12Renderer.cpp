// Direct3D 12 backend. This is the only file in the engine that includes d3d12.h.

#include "Misli/Graphics/Renderer.h"

#include "Platform/Win32/HResult.h"
#include "Platform/Win32/StringConvert.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

namespace misli::gfx {
namespace {

using Microsoft::WRL::ComPtr;
using win32::ThrowIfFailed;

class UniqueHandle final {
public:
    explicit UniqueHandle(HANDLE handle = nullptr) noexcept : handle_(handle) {}
    ~UniqueHandle()
    {
        if (handle_ != nullptr) {
            CloseHandle(handle_);
        }
    }
    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;
    UniqueHandle(UniqueHandle&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}
    UniqueHandle& operator=(UniqueHandle&& other) noexcept
    {
        if (this != &other) {
            if (handle_ != nullptr) {
                CloseHandle(handle_);
            }
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }
    [[nodiscard]] HANDLE Get() const noexcept { return handle_; }

private:
    HANDLE handle_ = nullptr;
};

constexpr UINT kFrameCount = 2;
constexpr UINT kRequestedSampleCount = 4;
constexpr DXGI_FORMAT kBackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
constexpr D3D_FEATURE_LEVEL kMinimumFeatureLevel = D3D_FEATURE_LEVEL_11_0;

struct Vertex {
    float position[3];
    float color[4];
};

constexpr std::array<Vertex, 3> kTriangleVertices{{
    {{0.0f, 0.6f, 0.0f}, {1.0f, 0.2f, 0.2f, 1.0f}},
    {{0.6f, -0.5f, 0.0f}, {0.2f, 1.0f, 0.2f, 1.0f}},
    {{-0.6f, -0.5f, 0.0f}, {0.2f, 0.4f, 1.0f, 1.0f}},
}};

std::vector<std::byte> LoadShader(const wchar_t* name)
{
    std::array<wchar_t, 32768> modulePath{};
    const DWORD pathLength = GetModuleFileNameW(nullptr, modulePath.data(), static_cast<DWORD>(modulePath.size()));
    if (pathLength == 0 || pathLength == static_cast<DWORD>(modulePath.size())) {
        throw std::runtime_error("Could not locate the running executable for loading renderer shaders.");
    }

    const auto shaderPath = std::filesystem::path(std::wstring(modulePath.data(), pathLength)).parent_path() / L"Shaders" /
                            name;
    std::ifstream shaderFile(shaderPath, std::ios::binary | std::ios::ate);
    if (!shaderFile) {
        throw std::runtime_error("Could not open a compiled renderer shader.");
    }

    const auto byteCount = shaderFile.tellg();
    if (byteCount <= 0) {
        throw std::runtime_error("A compiled renderer shader is empty.");
    }

    std::vector<std::byte> bytecode(static_cast<std::size_t>(byteCount));
    shaderFile.seekg(0);
    shaderFile.read(reinterpret_cast<char*>(bytecode.data()), static_cast<std::streamsize>(byteCount));
    if (!shaderFile) {
        throw std::runtime_error("Could not read a compiled renderer shader.");
    }
    return bytecode;
}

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
    void CreateTrianglePipeline();
    void DrawTriangle();
    void WaitForFence(std::uint64_t value);
    void WaitForGpu();
    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetView(UINT index) const noexcept;
    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE MultisampleRenderTargetView(UINT index) const noexcept;

    RendererSettings settings_;
    Dimensions size_;
    std::string adapterName_;
    bool tearingSupported_ = false;
    UINT sampleCount_ = 1;
    bool frameOpen_ = false;

    ComPtr<IDXGIFactory6> factory_;
    ComPtr<IDXGIAdapter1> adapter_;
    ComPtr<ID3D12Device> device_;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<IDXGISwapChain3> swapChain_;
    ComPtr<ID3D12DescriptorHeap> rtvHeap_;
    UINT rtvDescriptorSize_ = 0;
    std::array<ComPtr<ID3D12Resource>, kFrameCount> backBuffers_;
    std::array<ComPtr<ID3D12Resource>, kFrameCount> multisampleTargets_;
    std::array<ComPtr<ID3D12CommandAllocator>, kFrameCount> allocators_;
    ComPtr<ID3D12GraphicsCommandList> commandList_;
    ComPtr<ID3D12RootSignature> rootSignature_;
    ComPtr<ID3D12PipelineState> trianglePipeline_;
    ComPtr<ID3D12Resource> triangleVertexBuffer_;
    D3D12_VERTEX_BUFFER_VIEW triangleVertexBufferView_{};

    ComPtr<ID3D12Fence> fence_;
    UniqueHandle fenceEvent_;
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

    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS multisampleSupport{};
    multisampleSupport.Format = kBackBufferFormat;
    multisampleSupport.SampleCount = kRequestedSampleCount;
    if (SUCCEEDED(device_->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &multisampleSupport,
                                               sizeof(multisampleSupport))) &&
        multisampleSupport.NumQualityLevels > 0) {
        sampleCount_ = kRequestedSampleCount;
    }

    const D3D12_COMMAND_QUEUE_DESC queueDesc{.Type = D3D12_COMMAND_LIST_TYPE_DIRECT};
    ThrowIfFailed(device_->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue_)), "CreateCommandQueue");

    CreateSwapChain(window);

    const D3D12_DESCRIPTOR_HEAP_DESC heapDesc{.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
                                               .NumDescriptors = kFrameCount * 2};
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

    CreateTrianglePipeline();

    ThrowIfFailed(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)), "CreateFence");
    fenceEvent_ = UniqueHandle(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    if (fenceEvent_.Get() == nullptr) {
        win32::ThrowLastError("CreateEventW");
    }
}

D3D12Renderer::~D3D12Renderer()
{
    // The GPU may still be using resources we are about to release.
    try {
        if (queue_ && fence_ && fenceEvent_.Get() != nullptr) {
            WaitForGpu();
        }
    } catch (...) { // NOLINT(bugprone-empty-catch): nothing sensible to do while tearing down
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
        if (sampleCount_ > 1) {
            D3D12_HEAP_PROPERTIES heapProperties{};
            heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
            heapProperties.CreationNodeMask = 1;
            heapProperties.VisibleNodeMask = 1;

            D3D12_RESOURCE_DESC targetDesc{};
            targetDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
            targetDesc.Width = static_cast<UINT64>(size_.width);
            targetDesc.Height = static_cast<UINT>(size_.height);
            targetDesc.DepthOrArraySize = 1;
            targetDesc.MipLevels = 1;
            targetDesc.Format = kBackBufferFormat;
            targetDesc.SampleDesc.Count = sampleCount_;
            targetDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
            targetDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
            ThrowIfFailed(device_->CreateCommittedResource(&heapProperties, D3D12_HEAP_FLAG_NONE, &targetDesc,
                                                           D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr,
                                                           IID_PPV_ARGS(&multisampleTargets_[i])),
                          "Create multisample render target");
            device_->CreateRenderTargetView(multisampleTargets_[i].Get(), nullptr,
                                            MultisampleRenderTargetView(i));
        }
    }
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12Renderer::RenderTargetView(UINT index) const noexcept
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(index) * rtvDescriptorSize_;
    return handle;
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12Renderer::MultisampleRenderTargetView(UINT index) const noexcept
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += static_cast<SIZE_T>(index + kFrameCount) * rtvDescriptorSize_;
    return handle;
}

void D3D12Renderer::CreateTrianglePipeline()
{
    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    ComPtr<ID3DBlob> serializedRootSignature;
    ComPtr<ID3DBlob> rootSignatureErrors;
    ThrowIfFailed(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1,
                                              &serializedRootSignature, &rootSignatureErrors),
                  "D3D12SerializeRootSignature");
    ThrowIfFailed(device_->CreateRootSignature(0, serializedRootSignature->GetBufferPointer(),
                                               serializedRootSignature->GetBufferSize(),
                                               IID_PPV_ARGS(&rootSignature_)),
                  "CreateRootSignature");

    D3D12_HEAP_PROPERTIES heapProperties{};
    heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;
    heapProperties.CreationNodeMask = 1;
    heapProperties.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC bufferDesc{};
    bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bufferDesc.Width = sizeof(kTriangleVertices);
    bufferDesc.Height = 1;
    bufferDesc.DepthOrArraySize = 1;
    bufferDesc.MipLevels = 1;
    bufferDesc.SampleDesc.Count = 1;
    bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ThrowIfFailed(device_->CreateCommittedResource(&heapProperties, D3D12_HEAP_FLAG_NONE, &bufferDesc,
                                                   D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                   IID_PPV_ARGS(&triangleVertexBuffer_)),
                  "Create triangle vertex buffer");

    void* mapped = nullptr;
    const D3D12_RANGE noCpuReads{0, 0};
    ThrowIfFailed(triangleVertexBuffer_->Map(0, &noCpuReads, &mapped), "Map triangle vertex buffer");
    std::memcpy(mapped, kTriangleVertices.data(), sizeof(kTriangleVertices));
    triangleVertexBuffer_->Unmap(0, nullptr);
    triangleVertexBufferView_.BufferLocation = triangleVertexBuffer_->GetGPUVirtualAddress();
    triangleVertexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(kTriangleVertices));
    triangleVertexBufferView_.StrideInBytes = static_cast<UINT>(sizeof(Vertex));

    const auto vertexShader = LoadShader(L"TriangleVS.cso");
    const auto pixelShader = LoadShader(L"TrianglePS.cso");
    constexpr std::array<D3D12_INPUT_ELEMENT_DESC, 2> inputElements{{
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    }};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineDesc{};
    pipelineDesc.pRootSignature = rootSignature_.Get();
    pipelineDesc.VS = {vertexShader.data(), vertexShader.size()};
    pipelineDesc.PS = {pixelShader.data(), pixelShader.size()};
    pipelineDesc.BlendState.AlphaToCoverageEnable = FALSE;
    pipelineDesc.BlendState.IndependentBlendEnable = FALSE;
    auto& renderTargetBlend = pipelineDesc.BlendState.RenderTarget[0];
    renderTargetBlend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pipelineDesc.SampleMask = UINT_MAX;
    pipelineDesc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pipelineDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pipelineDesc.RasterizerState.DepthClipEnable = TRUE;
    pipelineDesc.DepthStencilState.DepthEnable = FALSE;
    pipelineDesc.DepthStencilState.StencilEnable = FALSE;
    pipelineDesc.InputLayout = {inputElements.data(), static_cast<UINT>(inputElements.size())};
    pipelineDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pipelineDesc.NumRenderTargets = 1;
    pipelineDesc.RTVFormats[0] = kBackBufferFormat;
    pipelineDesc.SampleDesc.Count = sampleCount_;
    ThrowIfFailed(device_->CreateGraphicsPipelineState(&pipelineDesc, IID_PPV_ARGS(&trianglePipeline_)),
                  "Create triangle pipeline state");
}

void D3D12Renderer::DrawTriangle()
{
    commandList_->SetGraphicsRootSignature(rootSignature_.Get());
    commandList_->SetPipelineState(trianglePipeline_.Get());

    const D3D12_VIEWPORT viewport{0.0f, 0.0f, static_cast<float>(size_.width), static_cast<float>(size_.height),
                                  0.0f, 1.0f};
    const D3D12_RECT scissor{0, 0, size_.width, size_.height};
    commandList_->RSSetViewports(1, &viewport);
    commandList_->RSSetScissorRects(1, &scissor);
    commandList_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList_->IASetVertexBuffers(0, 1, &triangleVertexBufferView_);
    commandList_->DrawInstanced(static_cast<UINT>(kTriangleVertices.size()), 1, 0, 0);
}

void D3D12Renderer::WaitForFence(std::uint64_t value)
{
    if (fence_->GetCompletedValue() < value) {
        ThrowIfFailed(fence_->SetEventOnCompletion(value, fenceEvent_.Get()), "SetEventOnCompletion");
        WaitForSingleObject(fenceEvent_.Get(), INFINITE);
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

    if (sampleCount_ == 1) {
        const auto toRenderTarget = TransitionBarrier(backBuffers_[frameIndex_].Get(), D3D12_RESOURCE_STATE_PRESENT,
                                                      D3D12_RESOURCE_STATE_RENDER_TARGET);
        commandList_->ResourceBarrier(1, &toRenderTarget);
    }

    const auto rtv = sampleCount_ > 1 ? MultisampleRenderTargetView(frameIndex_) : RenderTargetView(frameIndex_);
    const std::array<float, 4> color{clearColor.r, clearColor.g, clearColor.b, clearColor.a};
    commandList_->ClearRenderTargetView(rtv, color.data(), 0, nullptr);
    commandList_->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    DrawTriangle();
    frameOpen_ = true;
}

void D3D12Renderer::EndFrame()
{
    if (!frameOpen_) {
        return;
    }
    frameOpen_ = false;

    if (sampleCount_ > 1) {
        const auto toResolve = TransitionBarrier(backBuffers_[frameIndex_].Get(), D3D12_RESOURCE_STATE_PRESENT,
                                                D3D12_RESOURCE_STATE_RESOLVE_DEST);
        commandList_->ResourceBarrier(1, &toResolve);
        commandList_->ResolveSubresource(backBuffers_[frameIndex_].Get(), 0, multisampleTargets_[frameIndex_].Get(), 0,
                                         kBackBufferFormat);
        const auto toPresent = TransitionBarrier(backBuffers_[frameIndex_].Get(), D3D12_RESOURCE_STATE_RESOLVE_DEST,
                                                 D3D12_RESOURCE_STATE_PRESENT);
        commandList_->ResourceBarrier(1, &toPresent);
    } else {
        const auto toPresent = TransitionBarrier(backBuffers_[frameIndex_].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                                                 D3D12_RESOURCE_STATE_PRESENT);
        commandList_->ResourceBarrier(1, &toPresent);
    }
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
    for (auto& target : multisampleTargets_) {
        target.Reset();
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
