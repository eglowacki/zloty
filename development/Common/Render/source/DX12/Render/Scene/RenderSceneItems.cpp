#include "Render/Cache/AssetCache.h"
#include "Render/Commands/RenderCommandList.h"
#include "Render/Pipeline/ConstantBuffer.h"
#include "Render/Pipeline/RenderMaterialProperties.h"
#include "Render/Pipeline/RenderPipelines.h"
#include "Render/Pipeline/RenderSignatures.h"
#include "Render/Pipeline/RenderTextures.h"
#include "Render/Pipeline/ShaderBuffers.h"
#include "Render/Scene/RenderSceneItems.h"
#include "Script/ScriptStorage.h"

namespace
{
    //-------------------------------------------------------------------------------------------------
    yaget::render::scene::SceneItem::AssetTags ResolveSceneItemTags(const yaget::render::scene::SceneItemSetup& sceneItemSetup, const yaget::io::VirtualTransportSystem& vts)
    {
        using namespace yaget;

        io::VirtualTransportSystem::Section materialSection{ sceneItemSetup.mMaterial };
        auto geometryTags = sceneItemSetup.mGeometries | std::views::transform([&vts](const auto& element)
        {
            return vts.GetTag(yaget::io::VirtualTransportSystem::Section{ element });
        }) | std::ranges::to<io::Tags>();

        auto textureTags = sceneItemSetup.mTextures | std::views::transform([&vts](const auto& element)
        {
            return vts.GetTag(yaget::io::VirtualTransportSystem::Section{ element });
        }) | std::ranges::to<io::Tags>();

        render::scene::SceneItem::AssetTags tags =
        {
            .mMaterialTag = vts.GetTag(materialSection),
            .mGeometriesTags = std::move(geometryTags),
            .mTexturesTags = std::move(textureTags),
            .mRenderOrder = sceneItemSetup.mRenderOrder
        };

        return tags;
    }


    //-------------------------------------------------------------------------------------------------
    void BindItemPropertiesSetup(sol::state& scriptState, const char* additionalNamespace)
    {
        using namespace yaget;

        auto yaget_lua_env = scriptState["yaget"].get_or_create<sol::table>();
        if (additionalNamespace)
        {
            yaget_lua_env = yaget_lua_env[additionalNamespace].get_or_create<sol::table>();
        }

        yaget_lua_env.new_usertype<render::scene::SceneItem>("RenderOrder",
            "Background", sol::var(std::cref(render::scene::SceneItem::RenderPassOrderBackground)),
            "Scene", sol::var(std::cref(render::scene::SceneItem::RenderPassOrderScene)),
            "Text", sol::var(std::cref(render::scene::SceneItem::RenderPassOrderText)),
            "UI", sol::var(std::cref(render::scene::SceneItem::RenderPassOrderUI)),
            "Swap", sol::var(std::cref(render::scene::SceneItem::RenderPassOrderSwap))
        );

        yaget_lua_env.new_usertype<render::scene::SceneItemSetup>("SceneItemSetup",
            "Material", &render::scene::SceneItemSetup::mMaterial,
            "Geometries", &render::scene::SceneItemSetup::mGeometries,
            "Textures", &render::scene::SceneItemSetup::mTextures,
            "RenderOrder", &render::scene::SceneItemSetup::mRenderOrder
        );
    }


    //-------------------------------------------------------------------------------------------------
    D3D_PRIMITIVE_TOPOLOGY GetTopologyType(yaget::render::AssetCacheType psoType)
    {
        using namespace yaget::render;

        D3D_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
        if (has(psoType, AssetCacheType::TopologyStateTriangle))
        {
            topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        }
        else if (has(psoType, AssetCacheType::TopologyStatePoint))
        {
            topology = D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
        }
        else if (has(psoType, AssetCacheType::TopologyStateLine))
        {
            topology = D3D_PRIMITIVE_TOPOLOGY_LINELIST;
        }

        return topology;
    }

}

//-------------------------------------------------------------------------------------------------
yaget::render::scene::SceneItem::SceneItem() = default;


//-------------------------------------------------------------------------------------------------
yaget::render::scene::SceneItem::~SceneItem() = default;


//-------------------------------------------------------------------------------------------------
void yaget::render::scene::SceneItem::Render(uint32_t bufferIndex, const commands::CommandList* commandList, commands::RenderPassState& currentRenderPassState)
{
    auto deviceCommandList = commandList->GetDeviceCommandList();

    if (currentRenderPassState.CheckNewHash(mRootSignature, commands::RenderPassState::HashType::RootSignature))
    {
        deviceCommandList->SetGraphicsRootSignature(mRootSignature);
    }

    if (currentRenderPassState.CheckNewHash(mPipelineState, commands::RenderPassState::HashType::PipelineState))
    {
        deviceCommandList->SetPipelineState(mPipelineState);
    }

    auto topology = GetTopologyType(mTags.mPsoCacheType);
    if (currentRenderPassState.CheckNewHash(topology, commands::RenderPassState::HashType::Topology))
    {
        deviceCommandList->IASetPrimitiveTopology(topology);
    }

    constexpr constant_shader_types::ConstantTypes textureTypes[4] =
    {
        constant_shader_types::ConstantTypes::Texture2d,
        constant_shader_types::ConstantTypes::Texture2dSecond,
        constant_shader_types::ConstantTypes::Texture2dThird,
        constant_shader_types::ConstantTypes::Texture2dFourth
    };

    auto commandType = commandList->GetType();
    for (size_t i = 0; i < mTextureResources.size(); ++i)
    {
        if (currentRenderPassState.CheckNewHash(mTextureResources[i], static_cast<commands::RenderPassState::HashType>(i)))
        {
            mConstantBuffer->UpdateData(bufferIndex, textureTypes[i], mTextureResources[i], commandType);
        }
    }

    mConstantBuffer->Bind (deviceCommandList);

    std::vector<RenderShape> renderShapes{ mGeometriesData.size() };

    for (const auto& [geom, shape] : std::views::zip(mGeometriesData, renderShapes))
    {
        shape.Bind(geom);
        shape.Render(deviceCommandList);
    }
}


//-------------------------------------------------------------------------------------------------
uint64_t yaget::render::scene::SceneItem::GetRenderOrder() const
{
    uint64_t order{};
    uint32_t propertiesOrder = 0;

    order = (static_cast<uint64_t>(mTags.mRenderOrder) << 32) | propertiesOrder;

    return order;
}


//-------------------------------------------------------------------------------------------------
const yaget::render::scene::SceneItem::AssetTags& yaget::render::scene::SceneItem::GetTags() const
{
    return mTags;
}


//-------------------------------------------------------------------------------------------------
bool yaget::render::scene::SceneItem::UpdateData(uint32_t bufferIndex, constant_shader_types::ConstantTypes constantTypes, const uint8_t* data, size_t dataSize, commands::Type commandType)
{
    if (constantTypes == constant_shader_types::ConstantTypes::GeometryData)
    {
        const auto geomData = reinterpret_cast<const GeometriesResources::GeometryData*>(data);
        const auto& passIndex = geomData->mPassIndex;

        auto minSizeNeeded = std::max<size_t>(mGeometriesData.size(), passIndex + 1);
        mGeometriesData.resize(minSizeNeeded);

        mGeometriesData[passIndex] = *geomData;

        return true;
    }

    return mConstantBuffer->UpdateData(bufferIndex, constantTypes, data, dataSize, commandType);
}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::SceneItemsStorage::SceneItemsStorage(script::ScriptMappings& scriptMappings,
                                                           RenderMaterialProperties& renderMaterials,
                                                           RenderSignatures& renderSignatures,
                                                           RenderPipelines& renderPipelines,
                                                           ShaderBuffers& shaderBuffers,
                                                           TextureResources& textureResources,
                                                           GeometriesResources& geometriesResources,
                                                           io::VirtualTransportSystem& vts, io::VirtualTransportSystem::Section /*fileName*/)
    : io::AssetStorage<SceneItem, SceneItemSetup>(scriptMappings, "SceneItem", [this](const auto& setup, auto& asset, const auto& tag, auto& vts)
    {
        ResolveSceneItem(setup, asset, tag, vts);
    }, vts)
    , mRenderMaterials{ renderMaterials }
    , mSignatures{ renderSignatures }
    , mPipelines{ renderPipelines }
    , mShaderBuffers{ shaderBuffers }
    , mTextures{ textureResources }
    , mGeometries{ geometriesResources }
{
    if (scriptMappings.mScriptState)
    {
        BindItemPropertiesSetup(*scriptMappings.mScriptState, "render");
    }
}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::SceneItemsStorage::~SceneItemsStorage() = default;


//-------------------------------------------------------------------------------------------------
void yaget::render::scene::SceneItemsStorage::ResolveSceneItem(const SceneItemSetup& setup, SceneItem& sceneItem, const io::Tag& /*tag*/, const io::VirtualTransportSystem& vts) const
{
    sceneItem.mTags = ResolveSceneItemTags(setup, vts);
    MaterialPropertyTags materialProperties = *mRenderMaterials.GetAsset(sceneItem.mTags.mMaterialTag);
    auto geometriesData = mGeometries.GetResources(sceneItem.mTags.mGeometriesTags, nullptr);
    auto textures = mTextures.GetResourceViews(sceneItem.mTags.mTexturesTags);

    sceneItem.mTags.mPsoCacheType = AssetCache::TagToType(materialProperties.mPSO);

    sceneItem.mGeometriesData = std::move(geometriesData);
    sceneItem.mTextureResources = std::move(textures);
    sceneItem.mRootSignature = mSignatures.GetSignature(materialProperties.mSignature);
    sceneItem.mPipelineState = mPipelines.GetPipeline(materialProperties.mPSO);
    sceneItem.mConstantBuffer = mShaderBuffers.GetBuffer(materialProperties.mShaderBuffer);
}


//-------------------------------------------------------------------------------------------------
void yaget::render::scene::SceneItemsStorage::PopulateMappings(io::VirtualTransportSystem::Section /*fileName*/, io::VirtualTransportSystem& /*vts*/)
{
    //PopulateMap(fileName, vts, ShaderOptionsMappings);
}


//-------------------------------------------------------------------------------------------------
void yaget::render::scene::SceneItemsStorage::SaveMappings(io::VirtualTransportSystem::Section /*fileName*/, io::VirtualTransportSystem& /*vts*/)
{
    //SaveMap(fileName, vts, ShaderOptionsMappings);
}
