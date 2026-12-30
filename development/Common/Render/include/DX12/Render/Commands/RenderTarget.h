///////////////////////////////////////////////////////////////////////
// RenderTarget.h
//
//  Copyright 03/30/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      
//
//  #include "Render/Commands/RenderTarget.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Components/GameSystem.h"
#include "MathFacade.h"
#include "Render/RenderCore.h"
#include "Streams/Buffers.h"
#include "VTS/VirtualTransportSystem.h"
#include <d3dx12.h>
#include <shared_mutex>


namespace yaget::render
{
    class TextureResources;
}

namespace yaget::app
{
    class WindowFrame;
}

namespace yaget::time
{
    class GameClock;
}

namespace yaget::metrics
{
    class Channel;
}

namespace yaget::render::platform
{
    class SwapChain;
}

namespace
{
    struct RenderTargetSetup;
}


namespace yaget::render::commands
{
    class CommandList;
    class RenderTargetStorage;

    struct DepthStencilClear
    {
        DepthStencilClear() = default;
        DepthStencilClear(float depth, uint8_t stencil) : mDepth{ depth }, mStencil{ stencil } {}

        float mDepth = 1.0f;
        uint8_t mStencil = 0;

        auto operator<=>(const DepthStencilClear&) const = default;
    };


    //-------------------------------------------------------------------------------------------------
    class RenderTarget
    {
    public:
        ~RenderTarget();

        ID3D12Resource* Resource() const { return mRenderTargetResource.Get(); }
        ID3D12DescriptorHeap* SRVDescriptorHeap() const { return mSRVDescriptorHeap.Get(); }
        ID3D12DescriptorHeap* RTVDescriptorHeap() const { return mRTVDescriptorHeap.Get(); }

        void BeginFrame(const CommandList* commandList, const math3d::Color* clearColor, const DepthStencilClear* clearDepthStencil);
        void EndFrame(const CommandList* commandList);

        bool Present(const time::GameClock& /*gameClock*/, metrics::Channel& /*channel*/);

        const math3d::Color& GetColorClear() const { return mClearColor; }
        const DepthStencilClear& GetDepthStencilClear() const { return mDepthStencilClear; }

    private:
        friend RenderTargetStorage;

        // if depthStencilFormat != DXGI_FORMAT_UNKNOWN then use that to create depth-stencil buffer of the size of render target
        RenderTarget(const RenderTargetSetup& renderTargetData, ID3D12Device* device, ID3D12DescriptorHeap* depthStencilDescriptorHeap, ID3D12Resource* depthStencilResource);
        RenderTarget(platform::SwapChain& swapChain);

        // this is used in pixel shader as source texture
        ComPtr<ID3D12DescriptorHeap> mSRVDescriptorHeap{};
        // this is used as render target texture
        ComPtr<ID3D12DescriptorHeap> mRTVDescriptorHeap{};
        // depth stencil buffer
        ComPtr<ID3D12DescriptorHeap> mDSVDescriptorHeap{};

        DXGI_FORMAT mRenderTargetFormat;
        D3D12_RESOURCE_STATES mState;
        math3d::Color mClearColor;
        DepthStencilClear mDepthStencilClear;
        ComPtr<ID3D12Resource> mRenderTargetResource;
        ComPtr<ID3D12Resource> mDepthStencilResource;
        platform::SwapChain* mSwapChain;
    };


    //-------------------------------------------------------------------------------------------------
    class RenderTargetStorage
    {
    public:
        RenderTargetStorage(script::ScriptMappings& scriptMappings, ID3D12Device* device, platform::SwapChain& swapChain, TextureResources& textureResources, io::VirtualTransportSystem& vts);
        ~RenderTargetStorage();

        // If render target exists, return it, otherwise return nullptr
        RenderTarget* FindRenderTarget(const io::Tag& tag) const;

        void Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter);
        void ResetAll(const app::WindowFrame& windowFrame);

        static void PopulateMappings(io::VirtualTransportSystem::Section fileName, io::VirtualTransportSystem& vts);
        static void SaveMappings(io::VirtualTransportSystem::Section fileName, io::VirtualTransportSystem& vts);

    private:
        RenderTarget* SetupRenderTarget(const io::Tag& tag, const RenderTargetSetup& renderTargetSetup);

        //-------------------------------------------------------------------------------------------------
        // Return new RenderTarget based on swapChain size and format
        RenderTarget* CreateRenderTargetFrom(const io::Tag& tag, const RenderTargetSetup& renderTargetSetup, const platform::SwapChain& swapChain);

        // create (or return existing) render target based on passed parameters
        RenderTarget* GetRenderTarget(const io::Tag& tag, const RenderTargetSetup& renderTargetSetup, ID3D12DescriptorHeap* depthStencilDescriptorHeap, ID3D12Resource* depthStencilResource);
        // Wrap RenderTarget around swapChain
        RenderTarget* AliasRenderTarget(const io::Tag& tag, platform::SwapChain& swapChain);

        struct RenderTargetData
        {
            size_t mHash{};
            std::shared_ptr<RenderTarget> mRenderTarget;
        };
        using RenderTargetMap = std::map<io::Tag, RenderTargetData>;

        static RenderTarget* FindRenderTarget(const io::Tag& tag, size_t hashValue, const RenderTargetMap& renderTargetMap);

        script::ScriptMappings& mScriptMappings;
        ID3D12Device* mDevice;
        platform::SwapChain& mSwapChain;
        TextureResources& mTextureResources;
        io::VirtualTransportSystem& mVTS;
        mutable std::shared_mutex mMutex;
        RenderTargetMap mRenderTargetMap;
    };

}
