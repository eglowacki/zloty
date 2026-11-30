#include "Core/ErrorHandlers.h"
#include "HashUtilities.h"
#include "Json/JsonHelpers.h"
#include "Render/Commands/RenderCommandList.h"
#include "Render/Commands/RenderCommandListStates.h"
#include "Render/Commands/RenderTarget.h"
#include "Render/Helpers/ResourceDescriptions.h"
#include "Render/Pipeline/RenderShaders.h"
#include "Render/Pipeline/RenderTextures.h"
#include "Render/Platform/SwapChain.h"
#include "Render/RenderStringHelpers.h"
#include "Script/Executant.h"
#include "sol/sol.hpp"


namespace yaget::render::commands
{
    //-------------------------------------------------------------------------------------------------
    inline void to_json(nlohmann::json& j, const DepthStencilClear& value)
    {
        DirectX::XMFLOAT2 adjustedValue{ value.mDepth, static_cast<float>(value.mStencil) };
        to_json(j, adjustedValue);
    }


    //-------------------------------------------------------------------------------------------------
    inline void from_json(const nlohmann::json& j, DepthStencilClear& value)
    {
        DirectX::XMFLOAT2 adjustedValue{};
        from_json(j, adjustedValue);

        value = DepthStencilClear{ adjustedValue.x, static_cast<uint8_t>(adjustedValue.y) };
    }

}


namespace
{
    enum class TargetType
    {
        Texture,
        FromSwapChain,
        AliasSwapChain
    };

    struct RenderTargetSetup
    {
        RenderTargetSetup() = default;
        RenderTargetSetup(TargetType type) : mType{ type } {}
        RenderTargetSetup(TargetType type, uint32_t sizeX, uint32_t sizeY) : mType{ type }, mSizeX{ sizeX }, mSizeY{ sizeY }{}

        TargetType mType;
        uint32_t mSizeX{};
        uint32_t mSizeY{};
        DXGI_FORMAT mRenderFormat{};
        DXGI_FORMAT mDepthStencilFormat{};
        colors::Color mColorClear{ colors::Black };
        yaget::render::commands::DepthStencilClear mDepthStencilClear{};
    };

    void BindRenderTargetSetup(sol::state& scriptState, const char* additionalNamespace)
    {
        using namespace yaget;

        auto yaget_lua_env = scriptState["yaget"].get_or_create<sol::table>();
        if (additionalNamespace)
        {
            yaget_lua_env = yaget_lua_env[additionalNamespace].get_or_create<sol::table>();
        }

        yaget_lua_env.new_usertype<render::commands::DepthStencilClear>("DepthStencilClear",
            sol::constructors<render::commands::DepthStencilClear(),
            render::commands::DepthStencilClear(float, uint8_t)>(),
            "Depth", &render::commands::DepthStencilClear::mDepth,
            "Stencil", &render::commands::DepthStencilClear::mStencil);

        yaget_lua_env.new_enum<DXGI_FORMAT>("DXGI_FORMAT", {
            { "R8G8B8A8", DXGI_FORMAT_R8G8B8A8_UNORM },
            { "D32_FLOAT", DXGI_FORMAT_D32_FLOAT },
            { "D24_FLOAT_S8_UINT", DXGI_FORMAT_D24_UNORM_S8_UINT }
        });

        yaget_lua_env.new_enum<TargetType>("TargetType", {
            { "Texture", TargetType::Texture },
            { "FromSwapChain", TargetType::FromSwapChain },
            { "AliasSwapChain", TargetType::AliasSwapChain }
        });

        yaget_lua_env.new_usertype<RenderTargetSetup>("RenderTargetSetup",
            sol::constructors<RenderTargetSetup(),
            RenderTargetSetup(TargetType),
            RenderTargetSetup(TargetType, uint32_t, uint32_t)>(),
            "Type", &RenderTargetSetup::mType,
            "SizeX", &RenderTargetSetup::mSizeX,
            "SizeY", &RenderTargetSetup::mSizeY,
            "RenderFormat", &RenderTargetSetup::mRenderFormat,
            "DepthStencilFormat", &RenderTargetSetup::mDepthStencilFormat,
            "ColorClear", &RenderTargetSetup::mColorClear,
            "DepthStencilClear", &RenderTargetSetup::mDepthStencilClear);
    }

    //-------------------------------------------------------------------------------------------------
    void from_json(const nlohmann::json& j, RenderTargetSetup& targetData)
    {
        targetData.mType = yaget::json::from_json_enum<TargetType>(j, "Type", "Texture");
        targetData.mSizeX = yaget::json::GetValue(j, "SizeX", targetData.mSizeX);
        targetData.mSizeY = yaget::json::GetValue(j, "SizeY", targetData.mSizeY);
        targetData.mRenderFormat = yaget::json::from_json_enum<DXGI_FORMAT>(j, "RenderFormat", "DXGI_FORMAT_UNKNOWN");
        targetData.mDepthStencilFormat = yaget::json::from_json_enum<DXGI_FORMAT>(j, "DepthStencilFormat", "DXGI_FORMAT_UNKNOWN");
        targetData.mColorClear = yaget::json::GetValue(j, "ColorClear", colors::Color(colors::Black));
        targetData.mDepthStencilClear = yaget::json::GetValue(j, "DepthStencilClear", yaget::render::commands::DepthStencilClear(1.0f, 0));
    }
    

    //-------------------------------------------------------------------------------------------------
    yaget::render::ComPtr<ID3D12DescriptorHeap> SetupDepthStencilDescriptorHeap(ID3D12Device* device, DXGI_FORMAT depthStencilFormat, ID3D12DescriptorHeap* descriptorHeap)
    {
        if (descriptorHeap)
        {
            return descriptorHeap;
        }

        if (depthStencilFormat == DXGI_FORMAT_UNKNOWN)
        {
            return {};
        }

        return yaget::render::helpers::CreateDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1);
    }


    //-------------------------------------------------------------------------------------------------
    yaget::render::ComPtr<ID3D12Resource> SetupDepthStencilResource(ID3D12Device* device, uint32_t sizeX, uint32_t sizeY, DXGI_FORMAT depthStencilFormat, ID3D12DescriptorHeap* descriptorHeap, ID3D12Resource* resource)
    {
        if (resource)
        {
            return resource;
        }

        return yaget::render::helpers::CreateDepthStencilBuffer(device, descriptorHeap, sizeX, sizeY, depthStencilFormat);
    }


    //-------------------------------------------------------------------------------------------------
    yaget::render::ComPtr<ID3D12Resource> SetupRenderResource(ID3D12Device* device, uint32_t sizeX, uint32_t sizeY, DXGI_FORMAT renderTargetFormat, D3D12_RESOURCE_STATES state, ID3D12DescriptorHeap* rtvHeap, ID3D12DescriptorHeap* srvHeap, colors::Color clearColor)
    {
        yaget::render::ComPtr<ID3D12Resource> renderTargetResource;
        D3D12_HEAP_PROPERTIES heapProperties{};
        heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

        D3D12_RESOURCE_DESC renderTargetDesc = {};
        renderTargetDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        renderTargetDesc.Alignment = 0;
        renderTargetDesc.Width = sizeX;
        renderTargetDesc.Height = sizeY;
        renderTargetDesc.DepthOrArraySize = 1;
        renderTargetDesc.MipLevels = 1;
        renderTargetDesc.Format = renderTargetFormat;
        renderTargetDesc.SampleDesc.Count = 1;
        renderTargetDesc.SampleDesc.Quality = 0;
        renderTargetDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        renderTargetDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

        D3D12_CLEAR_VALUE optimizedClearValue = {};
        optimizedClearValue.Format = renderTargetFormat;
        memcpy(optimizedClearValue.Color, clearColor, sizeof(optimizedClearValue.Color));

        HRESULT hr = device->CreateCommittedResource(&heapProperties, D3D12_HEAP_FLAG_ALLOW_ALL_BUFFERS_AND_TEXTURES, &renderTargetDesc, state, &optimizedClearValue, IID_PPV_ARGS(&renderTargetResource));
        yaget::error_handlers::ThrowOnError(hr, std::format("Could not create render target for texture format: '{}' with sizeX: '{}', sizeY: '{}'.", magic_enum::enum_name(renderTargetFormat), sizeX, sizeY).c_str());

        D3D12_CPU_DESCRIPTOR_HANDLE rtvCpuDescriptorHandle{ rtvHeap->GetCPUDescriptorHandleForHeapStart() };
        D3D12_CPU_DESCRIPTOR_HANDLE srvCpuDescriptorHandle{ srvHeap->GetCPUDescriptorHandleForHeapStart() };

        device->CreateRenderTargetView(renderTargetResource.Get(), nullptr, rtvCpuDescriptorHandle);
        device->CreateShaderResourceView(renderTargetResource.Get(), nullptr, srvCpuDescriptorHandle);

        return renderTargetResource;
    }


    bool IsRenderTargetSupported(ID3D12Device* mDevice, DXGI_FORMAT renderFormat)
    {
        D3D12_FEATURE_DATA_FORMAT_SUPPORT formatSupport = { renderFormat, D3D12_FORMAT_SUPPORT1_NONE, D3D12_FORMAT_SUPPORT2_NONE };
        HRESULT hr = mDevice->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &formatSupport, sizeof(formatSupport));
        yaget::error_handlers::ThrowOnError(hr, std::format("Could not CheckFeatureSupport for texture format: '{}'.", magic_enum::enum_name(renderFormat)).c_str());

        UINT required = D3D12_FORMAT_SUPPORT1_TEXTURE2D | D3D12_FORMAT_SUPPORT1_RENDER_TARGET;
        bool result = (formatSupport.Support1 & required) == required;
        return result;
    }

}
    

//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget::RenderTarget(const RenderTargetSetup& renderTargetSetup, ID3D12Device* device, ID3D12DescriptorHeap* depthStencilDescriptorHeap, ID3D12Resource* depthStencilResource)
    : mSRVDescriptorHeap{ helpers::CreateDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1) }
    , mRTVDescriptorHeap{ helpers::CreateDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1) }
    , mDSVDescriptorHeap{ SetupDepthStencilDescriptorHeap(device, renderTargetSetup.mDepthStencilFormat, depthStencilDescriptorHeap) }
    , mRenderTargetFormat{ renderTargetSetup.mRenderFormat }
    , mState{ D3D12_RESOURCE_STATE_COMMON }
    , mClearColor{ renderTargetSetup.mColorClear }
    , mDepthStencilClear{ renderTargetSetup.mDepthStencilClear }
    , mRenderTargetResource{ SetupRenderResource(device, renderTargetSetup.mSizeX, renderTargetSetup.mSizeY, mRenderTargetFormat, mState, mRTVDescriptorHeap.Get(), mSRVDescriptorHeap.Get(), mClearColor) }
    , mDepthStencilResource{ SetupDepthStencilResource(device, renderTargetSetup.mSizeX, renderTargetSetup.mSizeY, renderTargetSetup.mDepthStencilFormat, mDSVDescriptorHeap.Get(), depthStencilResource) }
    , mSwapChain{ nullptr }
{
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget::RenderTarget(platform::SwapChain& swapChain)
    : mSRVDescriptorHeap{}
    , mRTVDescriptorHeap{ swapChain.GetRTVDescriptorHeap() }
    , mDSVDescriptorHeap{ swapChain.GetDSVDescriptorHeap() }
    , mRenderTargetFormat{ swapChain.GetDescription().Format }
    , mState{ D3D12_RESOURCE_STATE_PRESENT }
    , mClearColor{ colors::Aqua }
    , mDepthStencilClear{ 1.0f, 0 }
    , mRenderTargetResource{ nullptr }
    , mDepthStencilResource{}
    , mSwapChain{ &swapChain }
{
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget::~RenderTarget() = default;


//-------------------------------------------------------------------------------------------------
void yaget::render::commands::RenderTarget::BeginFrame(const CommandList* commandList, const math3d::Color* clearColor, const DepthStencilClear* clearDepthStencil)
{
    uint32_t frameIndex = mSwapChain ? mSwapChain->GetCurrentBackBufferIndex() : 0;
    if (mSwapChain)
    {
        mRenderTargetResource = mSwapChain->GetCurrentRenderTarget();
    }

    mState = commands::TransitionToRenderTarget(commandList, mState, mRenderTargetResource.Get(), mRTVDescriptorHeap.Get(), mDSVDescriptorHeap.Get(), frameIndex);

    if (clearColor)
    {
        // texture render target cna only use optimized clear color set at the creation time,
        // otherwise use passed clear color for swap chain render target
        colors::Color rtClearColor;
        if (mSwapChain)
        {
            rtClearColor = *clearColor;
        }
        else
        {
            rtClearColor = mClearColor;
        }

        commands::ClearRenderTarget(commandList, rtClearColor, mRenderTargetResource.Get(), mRTVDescriptorHeap.Get(), frameIndex);
    }

    if (mDSVDescriptorHeap && clearDepthStencil)
    {
        DepthStencilClear rtDepthStencilClear;
        if (mSwapChain)
        {
            rtDepthStencilClear = *clearDepthStencil;
        }
        else
        {
            rtDepthStencilClear = mDepthStencilClear;
        }
        commands::ClearDepthStencil(commandList, rtDepthStencilClear.mDepth, rtDepthStencilClear.mStencil, mDSVDescriptorHeap.Get());
    }
}


//-------------------------------------------------------------------------------------------------
void yaget::render::commands::RenderTarget::EndFrame(const CommandList* commandList)
{
    D3D12_RESOURCE_STATES toState = mSwapChain ? D3D12_RESOURCE_STATE_PRESENT : D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    mState = commands::TransitionFromTo(commandList, mRenderTargetResource.Get(), mState, toState);
}


//-------------------------------------------------------------------------------------------------
bool yaget::render::commands::RenderTarget::Present(const time::GameClock& gameClock, metrics::Channel& channel)
{
    if (mSwapChain)
    {
        mSwapChain->Present(gameClock, channel);
        return true;
    }

    return false;
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTargetStorage::RenderTargetStorage(ID3D12Device* device, const ScriptMappings& scriptMappings, platform::SwapChain& swapChain, TextureResources& textureResources, io::VirtualTransportSystem& vts)
    : mDevice{ device }
    , mScriptMappings{ scriptMappings }
    , mSwapChain{ swapChain }
    , mTextureResources{ textureResources }
    , mVTS{ vts }
{
    if (mScriptMappings.mScriptState)
    {
        BindRenderTargetSetup(*mScriptMappings.mScriptState, "render");
    }
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTargetStorage::~RenderTargetStorage() = default;


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget* yaget::render::commands::RenderTargetStorage::GetRenderTarget(const io::Tag& tag, const RenderTargetSetup& renderTargetSetup, ID3D12DescriptorHeap* depthStencilDescriptorHeap, ID3D12Resource* depthStencilResource)
{
    if (!IsRenderTargetSupported(mDevice, renderTargetSetup.mRenderFormat))
    {
        YLOG_ERROR("REND", std::format("Render Target format: '{}' does not support required features.", magic_enum::enum_name(renderTargetSetup.mRenderFormat)).c_str());
        return {};
    }

    uint64_t hashValue = 0;
    conv::hash_combine(hashValue, renderTargetSetup.mSizeX, renderTargetSetup.mSizeY, renderTargetSetup.mRenderFormat);

    {
        mt::ReadLock locker(mMutex);
        if (auto renderTarget = FindRenderTarget(tag, hashValue, mRenderTargetMap))
        {
            return renderTarget;
        }
    }

    mt::WriteLock locker(mMutex);
    if (auto renderTarget = FindRenderTarget(tag, hashValue, mRenderTargetMap))
    {
        return renderTarget;
    }

    auto renderTargetPtr = new RenderTarget(renderTargetSetup, mDevice, depthStencilDescriptorHeap, depthStencilResource);
    std::shared_ptr<RenderTarget> renderTarget = std::shared_ptr<RenderTarget>(renderTargetPtr);
    mRenderTargetMap[tag] = { .mHash = hashValue, .mRenderTarget = renderTarget };

    return renderTarget.get();
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget* yaget::render::commands::RenderTargetStorage::AliasRenderTarget(const io::Tag& tag, platform::SwapChain& swapChain)
{
    uint64_t hashValue = tag.Hash();

    {
        mt::ReadLock locker(mMutex);
        if (auto renderTarget = FindRenderTarget(tag, hashValue, mRenderTargetMap))
        {
            return renderTarget;
        }
    }

    mt::WriteLock locker(mMutex);
    if (auto renderTarget = FindRenderTarget(tag, hashValue, mRenderTargetMap))
    {
        return renderTarget;
    }

    auto renderTargetPtr = new RenderTarget(swapChain);
    std::shared_ptr<RenderTarget> renderTarget = std::shared_ptr<RenderTarget>(renderTargetPtr);
    mRenderTargetMap[tag] = { .mHash = hashValue, .mRenderTarget = renderTarget };

    return renderTarget.get();
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget* yaget::render::commands::RenderTargetStorage::FindRenderTarget(const io::Tag& tag) const
{
    mt::ReadLock locker(mMutex);

    if (auto it = mRenderTargetMap.find(tag); it != mRenderTargetMap.end())
    {
        return it->second.mRenderTarget.get();
    }

    return nullptr;
}


//-------------------------------------------------------------------------------------------------
void yaget::render::commands::RenderTargetStorage::Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter)
{
    YAGET_ASSERT(mScriptMappings.mScriptState, "No Script State setup.");

    if (mScriptMappings.mScriptState)
    {
        const auto& loaderFunctionName = mScriptMappings.mAssetLoaderScriptMappings.at("RenderTarget");
        for (const auto& tag : tags)
        {
            if (auto luaAsset = io::LoadAsset<io::LuaAsset>(mVTS, tag); luaAsset)
            {
                auto renderTargetSetup = script::Execute<RenderTargetSetup>(*mScriptMappings.mScriptState, loaderFunctionName, luaAsset->mSource, tag, script::ExecuteType::Safe);
                SetupRenderTarget(tag, renderTargetSetup);
            }

            ++counter;
        }
    }
}


//-------------------------------------------------------------------------------------------------
void yaget::render::commands::RenderTargetStorage::ResetAll(const app::WindowFrame& /*windowFrame*/)
{
    mt::WriteLock locker(mMutex);
    mRenderTargetMap.clear();
}


//-------------------------------------------------------------------------------------------------
void yaget::render::commands::RenderTargetStorage::PopulateMappings(io::VirtualTransportSystem::Section /*fileName*/, io::VirtualTransportSystem& /*vts*/)
{
    //PopulateMap(fileName, vts, ShaderOptionsMappings);
}


//-------------------------------------------------------------------------------------------------
void yaget::render::commands::RenderTargetStorage::SaveMappings(io::VirtualTransportSystem::Section /*fileName*/, io::VirtualTransportSystem& /*vts*/)
{
    //SaveMap(fileName, vts, ShaderOptionsMappings);
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget* yaget::render::commands::RenderTargetStorage::SetupRenderTarget(const io::Tag& tag, const RenderTargetSetup& renderTargetSetup)
{
    RenderTarget* renderTarget{};
    switch (renderTargetSetup.mType)
    {
        case TargetType::Texture:
            renderTarget = GetRenderTarget(tag, renderTargetSetup, nullptr, nullptr);
            break;
        case TargetType::FromSwapChain:
            renderTarget = CreateRenderTargetFrom(tag, mSwapChain);
            break;
        case TargetType::AliasSwapChain:
            AliasRenderTarget(tag, mSwapChain);
            break;
        default:
            YLOG_ERROR("REND", std::format("Unsupported RenderTarget type: '{}' for tag: '{}'.", magic_enum::enum_name<>(renderTargetSetup.mType), conv::ToString(tag)).c_str());
    }

    if (renderTarget)
    {
        mTextureResources.AttachRenderTarget(tag, renderTarget);
    }

    return renderTarget;
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget* yaget::render::commands::RenderTargetStorage::FindRenderTarget(const io::Tag& tag, size_t hashValue, const RenderTargetMap& renderTargetMap)
{
    if (auto it = renderTargetMap.find(tag); it != renderTargetMap.end())
    {
        if (it->second.mHash == hashValue)
        {
            return it->second.mRenderTarget.get();
        }
    }

    return nullptr;
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget* yaget::render::commands::RenderTargetStorage::CreateRenderTargetFrom(const io::Tag& tag, const platform::SwapChain& swapChain)
{
    // this can be used to extract actual buffer size (window size)
    auto chainDesc = swapChain.GetDescription();
    auto depthStencilDesc = swapChain.GetDepthStencilDescription();
    auto depthStencilDescriptorHeap = swapChain.GetDSVDescriptorHeap();
    auto depthStencilResource = swapChain.GetCurrentDepthStencil();

    RenderTargetSetup renderTargetSetup{ TargetType::FromSwapChain, chainDesc.Width, chainDesc.Height };
    renderTargetSetup.mRenderFormat = chainDesc.Format;
    renderTargetSetup.mDepthStencilFormat = depthStencilDesc.Format;

    return GetRenderTarget(tag, renderTargetSetup, depthStencilDescriptorHeap, depthStencilResource);
}
