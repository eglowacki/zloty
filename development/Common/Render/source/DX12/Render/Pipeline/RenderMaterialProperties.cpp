#include "Render/Pipeline/RenderMaterialProperties.h"
#include "Render/Pipeline/PipelineTags.h"
#include "HashUtilities.h"


namespace
{
    struct MaterialPropertySetup
    {
        std::string mVertexShader;
        std::string mPixelShader;
        yaget::render::AssetCacheType mBlendMode{ yaget::render::AssetCacheType::BlendModeOpaque };
        yaget::render::AssetCacheType mDepthState{ yaget::render::AssetCacheType::DepthStateNone };
        yaget::render::AssetCacheType mRasterizerState{ yaget::render::AssetCacheType::RasterizerStateCounterClockwise };
        yaget::render::AssetCacheType mTopologyState{ yaget::render::AssetCacheType::TopologyStateTriangle };

        auto operator<=>(const MaterialPropertySetup&) const = default;
    };


    void BindMaterialPropertySetup(sol::state& scriptState, const char* additionalNamespace)
    {
        using namespace yaget;

        auto yaget_lua_env = scriptState["yaget"].get_or_create<sol::table>();
        if (additionalNamespace)
        {
            yaget_lua_env = yaget_lua_env[additionalNamespace].get_or_create<sol::table>();
        }

        yaget_lua_env.new_enum<render::AssetCacheType>("AssetCacheType", {
           { "VertexPosition", render::AssetCacheType::VertexPosition },
           { "VertexTexture0", render::AssetCacheType::VertexTexture0 },
           { "VertexTexture1", render::AssetCacheType::VertexTexture1 },
           { "VertexNormal", render::AssetCacheType::VertexNormal },
           { "VertexColor", render::AssetCacheType::VertexColor },

           { "PixelColor", render::AssetCacheType::PixelColor },
           { "PixelTexture0", render::AssetCacheType::PixelTexture0 },
           { "PixelTexture1", render::AssetCacheType::PixelTexture1 },

           { "BlendModeOpaque", render::AssetCacheType::BlendModeOpaque },
           { "BlendModeAlpha", render::AssetCacheType::BlendModeAlpha },
           { "BlendModeAdditive", render::AssetCacheType::BlendModeAdditive },
           { "BlendModeNonPremultiplied", render::AssetCacheType::BlendModeNonPremultiplied },

           { "RasterizerStateNone", render::AssetCacheType::RasterizerStateNone },
           { "RasterizerStateClockwise", render::AssetCacheType::RasterizerStateClockwise },
           { "RasterizerStateCounterClockwise", render::AssetCacheType::RasterizerStateCounterClockwise },
           { "RasterizerStateWireframe", render::AssetCacheType::RasterizerStateWireframe },

           { "DepthStateNone", render::AssetCacheType::DepthStateNone },
           { "DepthStateOn", render::AssetCacheType::DepthStateOn },
           { "DepthStateRead", render::AssetCacheType::DepthStateRead },
           { "DepthStencilStateOn", render::AssetCacheType::DepthStencilStateOn },

           { "TopologyStatePoint", render::AssetCacheType::TopologyStatePoint },
           { "TopologyStateLine", render::AssetCacheType::TopologyStateLine },
           { "TopologyStateTriangle", render::AssetCacheType::TopologyStateTriangle },

           { "NumRTVTargetsOne", render::AssetCacheType::NumRTVTargetsOne },
           { "NumRTVTargetsTwo", render::AssetCacheType::NumRTVTargetsTwo },
           { "NumRTVTargetsThree", render::AssetCacheType::NumRTVTargetsThree },
           { "NumRTVTargetsFour", render::AssetCacheType::NumRTVTargetsFour },

           { "RTVFormatRGBA8", render::AssetCacheType::RTVFormatRGBA8 },
           { "RTVFormatRGBA16F", render::AssetCacheType::RTVFormatRGBA16F },
           { "RTVFormatRGBA32F", render::AssetCacheType::RTVFormatRGBA32F },
           { "DSVFormatD24S8", render::AssetCacheType::DSVFormatD24S8 },
           { "DSVFormatD32F", render::AssetCacheType::DSVFormatD32F },

           { "ShaderBuffer", render::AssetCacheType::ShaderBuffer }
        });

        yaget_lua_env.new_usertype<MaterialPropertySetup>("MaterialPropertySetup",
            "VertexShader", &MaterialPropertySetup::mVertexShader,
            "PixelShader", &MaterialPropertySetup::mPixelShader,
            "BlendMode", &MaterialPropertySetup::mBlendMode,
            "DepthState", &MaterialPropertySetup::mDepthState,
            "RasterizerState", &MaterialPropertySetup::mRasterizerState,
            "TopologyState", &MaterialPropertySetup::mTopologyState);
        
    }


    //-------------------------------------------------------------------------------------------------
    yaget::render::MaterialPropertyTags ResolveAssetTag(const yaget::io::Tag& assetTag, yaget::render::PipelineTags& pipelineTags, yaget::io::VirtualTransportSystem& vts)
    {
        using namespace yaget;
        using Section = io::VirtualTransportSystem::Section;

        render::MaterialPropertyTags materialTags = {};

        if (auto jsonAsset = io::LoadJson(vts, assetTag); jsonAsset && jsonAsset->IsValid())
        {
            auto& jasonBlock = jsonAsset->root;

            auto vsSection = json::GetValue(jasonBlock, "VertexShader", Section{});
            materialTags.mVertexShader = vts.GetTag(vsSection);

            auto psSection = json::GetValue(jasonBlock, "PixelShader", Section{});
            materialTags.mPixelShader = vts.GetTag(psSection);

            auto rasterizerState = json::GetValue(jasonBlock, "RasterizerState", render::AssetCacheType::RasterizerStateNone);
            auto blendMode = json::GetValue(jasonBlock, "BlendMode", render::AssetCacheType::BlendModeOpaque);
            auto depthState = json::GetValue(jasonBlock, "DepthState", render::AssetCacheType::DepthStateNone);
            auto topologyState = json::GetValue(jasonBlock, "TopologyState", render::AssetCacheType::TopologyStateTriangle);
            auto rtFormat = render::AssetCacheType::RTVFormatRGBA8;

            std::string sigCreated = " ";
            size_t sigHash = 0;
            conv::hash_combine(sigHash, materialTags.mVertexShader.mGuid, materialTags.mPixelShader.mGuid);
            materialTags.mSignature = pipelineTags.GetTag(sigHash);
            if (!materialTags.mSignature.IsValid())
            {
                const std::string sigName = std::format("Signature=vertex{}-pixel{}", vsSection.mFilter, psSection.mFilter);
                materialTags.mSignature = pipelineTags.ResolveTag(sigHash, sigName);
                sigCreated = "*";
            }

            std::string psoCreated = " ";
            size_t psoHash = 0;
            auto psoProperties = rasterizerState | blendMode | depthState | topologyState | rtFormat;
            conv::hash_combine(psoHash, materialTags.mSignature.mGuid, psoProperties);
            materialTags.mPSO = pipelineTags.GetTag(psoHash);
            if (!materialTags.mPSO.IsValid())
            {
                std::string psoName = std::format("PSO={}={}", materialTags.mSignature.mName, conv::ToString(psoProperties));
                conv::ReplaceAll(psoName, "|", "-");
                conv::ReplaceAll(psoName, " ", "");
                materialTags.mPSO = pipelineTags.ResolveTag(psoHash, psoName);
                psoCreated = "*";

                render::AssetCache::AddTagToType(materialTags.mPSO, psoProperties);
            }

            std::string constantCreated = " ";
            size_t constantHash = 0;
            auto constantProperties = render::AssetCacheType::ShaderBuffer;
            conv::hash_combine(constantHash, materialTags.mSignature.mGuid, constantProperties);
            materialTags.mShaderBuffer = pipelineTags.GetTag(constantHash);
            if (!materialTags.mShaderBuffer.IsValid())
            {
                std::string constantName = std::format("Constant=vertex{}-pixel{}={}", vsSection.mFilter, psSection.mFilter, conv::ToString(constantProperties));
                conv::ReplaceAll(constantName, "|", "-");
                conv::ReplaceAll(constantName, " ", "");
                materialTags.mShaderBuffer = pipelineTags.ResolveTag(constantHash, constantName);
                constantCreated = "*";
            }

            YLOG_INFO("REND", std::format("Generated transient pipelines for Material: {}\n\tSignature: {}{}\n\tPSO:       {}{}\n\tConstant:  {}{}.",
                          conv::ToString(assetTag),
                          sigCreated, conv::ToString(materialTags.mSignature),
                          psoCreated, conv::ToString(materialTags.mPSO), 
                          constantCreated, conv::ToString(materialTags.mShaderBuffer)).c_str());
        }

        else
        {
            YLOG_ERROR("REND", "Did not load material '%s'.", assetTag.ResolveVTS().c_str());
        }

        return materialTags;
    }
}

//-------------------------------------------------------------------------------------------------
yaget::render::RenderMaterialProperties::RenderMaterialProperties(ScriptMappings& scriptMappings, PipelineTags& pipelineTags, io::VirtualTransportSystem& vts)
    : mScriptMappings{ scriptMappings }
    , mPipelineTags{ pipelineTags }
    , mVTS{ vts }
{
    BindMaterialPropertySetup(*mScriptMappings.mScriptState, "render");
}


//-------------------------------------------------------------------------------------------------
yaget::render::RenderMaterialProperties::~RenderMaterialProperties() = default;


//-------------------------------------------------------------------------------------------------
yaget::render::MaterialPropertyTags yaget::render::RenderMaterialProperties::GetMaterial(const io::Tag& tag)
{
    auto results = GetMaterials({ tag });

    return !results.empty() ? *results.begin() : MaterialPropertyTags{};
}


//-------------------------------------------------------------------------------------------------
std::vector<yaget::render::MaterialPropertyTags> yaget::render::RenderMaterialProperties::GetMaterials(const io::Tags& tags)
{
    std::vector<MaterialPropertyTags> results;

    for (auto tag : tags)
    {
        {
            mt::ReadLock locker(mMutexTags);
            if (auto it = mMaterialTags.find(tag); it != mMaterialTags.end())
            {
                results.push_back(it->second);
                continue;
            }
        }

        mt::WriteLock locker(mMutexTags);
        if (auto it = mMaterialTags.find(tag); it != mMaterialTags.end())
        {
            results.push_back(it->second);
            continue;
        }

        MaterialPropertyTags materialTags = ResolveAssetTag(tag, mPipelineTags, mVTS);
        results.push_back(materialTags);

        mMaterialTags[tag] = materialTags;
    }

    return results;
}


//-------------------------------------------------------------------------------------------------
void yaget::render::RenderMaterialProperties::ClearCache(const io::Tag& tag)
{
    mt::WriteLock locker(mMutexTags);
    mMaterialTags.erase(tag);
}


//-------------------------------------------------------------------------------------------------
void yaget::render::RenderMaterialProperties::PopulateMappings(io::VirtualTransportSystem::Section /*fileName*/, io::VirtualTransportSystem& /*vts*/)
{
}


//-------------------------------------------------------------------------------------------------
void yaget::render::RenderMaterialProperties::SaveMappings(io::VirtualTransportSystem::Section /*fileName*/, io::VirtualTransportSystem& /*vts*/)
{
}
