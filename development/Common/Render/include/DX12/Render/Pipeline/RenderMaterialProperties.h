///////////////////////////////////////////////////////////////////////
// RenderMaterialProperties.h
//
//  Copyright 02/14/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//
//  #include "Render/Pipeline/RenderMaterialProperties.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Render/RenderCore.h"
#include "Render/Cache/CacheWatcher.h"
#include "GameSystem/AssetStorage.h"

namespace yaget
{
    class DependencyGraph;
}


namespace yaget::render
{
    class PipelineTags;

    //-------------------------------------------------------------------------------------------------
    struct MaterialPropertyTags
    {
        io::Tag mVertexShader;
        io::Tag mPixelShader;
        io::Tag mSignature;
        io::Tag mPSO;
        io::Tag mShaderBuffer;
    };

    //-------------------------------------------------------------------------------------------------
    struct MaterialPropertySetup
    {
        std::string mVertexShader;
        std::string mPixelShader;
        AssetCacheType mBlendMode{ AssetCacheType::BlendModeOpaque };
        AssetCacheType mDepthState{ AssetCacheType::DepthStateNone };
        AssetCacheType mRasterizerState{ AssetCacheType::RasterizerStateCounterClockwise };
        AssetCacheType mTopologyState{ AssetCacheType::TopologyStateTriangle };

        auto operator<=>(const MaterialPropertySetup&) const = default;
    };


    //-------------------------------------------------------------------------------------------------
    class RenderMaterialProperties : public io::AssetStorage<MaterialPropertyTags, MaterialPropertySetup>
    {
    public:
        RenderMaterialProperties(script::ScriptMappings& scriptMappings, PipelineTags& pipelineTags, io::VirtualTransportSystem& vts);
        ~RenderMaterialProperties();

        static void PopulateMappings(io::VirtualTransportSystem::Section fileName, io::VirtualTransportSystem& vts);
        static void SaveMappings(io::VirtualTransportSystem::Section fileName, io::VirtualTransportSystem& vts);

    private:
        void ResolveMaterial(const MaterialPropertySetup& setup, MaterialPropertyTags& asset, const io::Tag& tag, const io::VirtualTransportSystem& vts);

        PipelineTags& mPipelineTags;
    };
}


template<>
struct yaget::conv::Convertor<yaget::render::MaterialPropertyTags>
{
    static std::string ToString(const yaget::render::MaterialPropertyTags& value)
    {
        return std::format("Material Properties:\n\tvs:          '{}'\n\tps:          '{}'\n\tSignature    '{}'\n\tPipeline     '{}'\n\tShaderBuffer '{}'.",
                           conv::ToString(value.mVertexShader),
                           conv::ToString(value.mPixelShader),
                           conv::ToString(value.mSignature),
                           conv::ToString(value.mPSO),
                           conv::ToString(value.mShaderBuffer));
    }
};
