/////////////////////////////////////////////////////////////////////////
// RenderSceneItems.h
//
//  Copyright SwapChain.h Edgar Glowacki.
//
// NOTES:
//      
//
// #include "Render/Scene/RenderSceneItems.h"
//
/////////////////////////////////////////////////////////////////////////
//! \file

#pragma once

#include "Render/RenderCore.h"
#include "VTS/VirtualTransportSystem.h"
#include "Render/Pipeline/RenderGeometries.h"
#include "Render/Polygons/RenderShape.h"
#include "Render/Pipeline/RenderShaders.h"
#include "Render/Commands/RenderCommandTypes.h"
#include "GameSystem/AssetStorage.h"

namespace yaget::app
{
    class WindowFrame;
}

struct ID3D12RootSignature;
struct ID3D12PipelineState;
struct ID3D12DescriptorHeap;

namespace yaget::render
{
    class ConstantBuffer;

    class RenderMaterialProperties;
    class RenderSignatures;
    class RenderPipelines;
    class ShaderBuffers;
    class TextureResources;
    class GeometriesResources;

    namespace commands
    {
        class CommandList;
    }

}


namespace yaget::render::scene
{
    class SceneItemsStorage;

    //-------------------------------------------------------------------------------------------------
    class SceneItem
    {
    public:
        static inline uint32_t PassOrderIndependent = 0;

        static constexpr uint32_t RenderPassOrderBackground = 0;
        static constexpr uint32_t RenderPassOrderScene = 1000;
        static constexpr uint32_t RenderPassOrderSceneTwo = 2000;
        static constexpr uint32_t RenderPassOrderSceneThree = 3000;
        static constexpr uint32_t RenderPassOrderSceneFour = 4000;
        static constexpr uint32_t RenderPassOrderText = 5000;
        static constexpr uint32_t RenderPassOrderUI = 6000;
        static constexpr uint32_t RenderPassOrderSwap = 7000;

        struct AssetTags
        {
            io::Tag mMaterialTag;
            io::Tags mGeometriesTags;
            io::Tags mTexturesTags;
            uint32_t mRenderOrder{ PassOrderIndependent };
            AssetCacheType mPsoCacheType{ AssetCacheType::Empty };
        };

        SceneItem();
        ~SceneItem();

        void Render(uint32_t bufferIndex, const commands::CommandList* commandList, commands::RenderPassState& currentRenderPassState);

        template <typename T>
        bool UpdateData(uint32_t bufferIndex, constant_shader_types::ConstantTypes constantTypes, const T& data, commands::Type commandType)
        {
            return UpdateData(bufferIndex, constantTypes, reinterpret_cast<const uint8_t*>(&data), sizeof(T), commandType);
        }

        // mRenderOrder is upper 32 bits and lower 32 bits
        // are combination of properties, like root, pipeline, constants, geometry data and texture resources.
        // That means the lower value of mRenderOrder will be rendered 'first'
        uint64_t GetRenderOrder() const;
        const AssetTags& GetTags() const;

    private:
        friend SceneItemsStorage;

        bool UpdateData(uint32_t bufferIndex, constant_shader_types::ConstantTypes constantTypes, const uint8_t* data, size_t dataSize, commands::Type commandType);

        ID3D12RootSignature* mRootSignature{};
        ID3D12PipelineState* mPipelineState{};
        ConstantBuffer* mConstantBuffer{};

        GeometriesResources::Geometries mGeometriesData{};
        std::vector<ID3D12DescriptorHeap*> mTextureResources{};

        AssetTags mTags;
    };

    //-------------------------------------------------------------------------------------------------
    struct SceneItemSetup
    {
        std::string mMaterial;
        yaget::Strings mGeometries;
        yaget::Strings mTextures;

        uint32_t mRenderOrder{ SceneItem::PassOrderIndependent};

        auto operator<=>(const SceneItemSetup&) const = default;
    };


    //-------------------------------------------------------------------------------------------------
    class SceneItemsStorage : public io::AssetStorage<SceneItem, SceneItemSetup>
    {
    public:
        using Section = io::VirtualTransportSystem::Section;
        using Sections = io::VirtualTransportSystem::Sections;

        SceneItemsStorage(script::ScriptMappings& scriptMappings,
                          RenderMaterialProperties& renderMaterials,
                          RenderSignatures& renderSignatures,
                          RenderPipelines& renderPipelines,
                          ShaderBuffers& shaderBuffers,
                          TextureResources& textureResources,
                          GeometriesResources& geometriesResources,
                          io::VirtualTransportSystem& vts, io::VirtualTransportSystem::Section fileName);

        ~SceneItemsStorage();

        static void PopulateMappings(io::VirtualTransportSystem::Section fileName, io::VirtualTransportSystem& vts);
        static void SaveMappings(io::VirtualTransportSystem::Section fileName, io::VirtualTransportSystem& vts);

    private:
        void ResolveSceneItem(const SceneItemSetup& setup, SceneItem& asset, const io::Tag& tag, const io::VirtualTransportSystem& vts) const;

        RenderMaterialProperties& mRenderMaterials;
        RenderSignatures& mSignatures;
        RenderPipelines& mPipelines;
        ShaderBuffers& mShaderBuffers;
        TextureResources& mTextures;
        GeometriesResources& mGeometries;
    };
}
