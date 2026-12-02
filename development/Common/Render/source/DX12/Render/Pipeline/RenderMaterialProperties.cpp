#include "Render/Pipeline/RenderMaterialProperties.h"
#include "Render/Pipeline/PipelineTags.h"
#include "HashUtilities.h"


namespace
{
    //-------------------------------------------------------------------------------------------------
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


    //-------------------------------------------------------------------------------------------------
    void BindMaterialPropertySetup(sol::state& scriptState, const char* additionalNamespace)
    {
        using namespace yaget;

        auto yaget_lua_env = scriptState["yaget"].get_or_create<sol::table>();
        if (additionalNamespace)
        {
            yaget_lua_env = yaget_lua_env[additionalNamespace].get_or_create<sol::table>();
        }

        yaget_lua_env.new_usertype<MaterialPropertySetup>("MaterialPropertySetup",
            "VertexShader", &MaterialPropertySetup::mVertexShader,
            "PixelShader", &MaterialPropertySetup::mPixelShader,
            "BlendMode", &MaterialPropertySetup::mBlendMode,
            "DepthState", &MaterialPropertySetup::mDepthState,
            "RasterizerState", &MaterialPropertySetup::mRasterizerState,
            "TopologyState", &MaterialPropertySetup::mTopologyState);
    }


    //-------------------------------------------------------------------------------------------------
    yaget::render::MaterialPropertyTags ResolveMaterialPropertySetup(const MaterialPropertySetup& materialPropertySetup, const yaget::io::Tag& assetTag, yaget::render::PipelineTags& pipelineTags, yaget::io::VirtualTransportSystem& vts)
    {
        using namespace yaget;
        using Section = io::VirtualTransportSystem::Section;

        render::MaterialPropertyTags materialTags{};

        auto vertexSection = Section{ materialPropertySetup.mVertexShader };
        auto pixelSection = Section{ materialPropertySetup.mPixelShader };

        materialTags.mVertexShader = vts.GetTag(vertexSection);
        materialTags.mPixelShader = vts.GetTag(pixelSection);

        //-------------------------------------------------------------------------------------------------
        // create signature (based on vertex and pixel shaders)
        std::string sigCreated = " ";
        size_t sigHash = 0;
        conv::hash_combine(sigHash, materialTags.mVertexShader.mGuid, materialTags.mPixelShader.mGuid);
        materialTags.mSignature = pipelineTags.GetTag(sigHash);
        if (!materialTags.mSignature.IsValid())
        {
            const std::string sigName = std::format("Signature=vertex{}-pixel{}", vertexSection.mFilter, pixelSection.mFilter);
            materialTags.mSignature = pipelineTags.ResolveTag(sigHash, sigName);
            sigCreated = "*";
        }

        //-------------------------------------------------------------------------------------------------
        // create PSO (based on signature and 'rasterizer state, blend mode, depth state, topology state, render target format')
        std::string psoCreated = " ";
        size_t psoHash = 0;
        auto renderTargetFormat = render::AssetCacheType::RTVFormatRGBA8;
        auto psoProperties = materialPropertySetup.mRasterizerState | materialPropertySetup.mBlendMode | materialPropertySetup.mDepthState | materialPropertySetup.mTopologyState | renderTargetFormat;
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

        //-------------------------------------------------------------------------------------------------
        // create constant buffer (based on signature and 'shader buffer')
        std::string constantCreated = " ";
        size_t constantHash = 0;
        auto constantProperties = render::AssetCacheType::ShaderBuffer;
        conv::hash_combine(constantHash, materialTags.mSignature.mGuid, constantProperties);
        materialTags.mShaderBuffer = pipelineTags.GetTag(constantHash);
        if (!materialTags.mShaderBuffer.IsValid())
        {
            std::string constantName = std::format("Constant=vertex{}-pixel{}={}", vertexSection.mFilter, pixelSection.mFilter, conv::ToString(constantProperties));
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
    YAGET_ASSERT(mScriptMappings.mScriptState, "No Script State setup.");

    std::vector<MaterialPropertyTags> results;

    if (mScriptMappings.mScriptState)
    {
        const auto& loaderFunctionName = mScriptMappings.mAssetLoaderScriptMappings.at("MaterialProperty");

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

            if (auto materialPropertySetup = mScriptMappings.mScriptStorage.ExecuteFunction<MaterialPropertySetup>(tag, loaderFunctionName); materialPropertySetup != MaterialPropertySetup{})
            {
                MaterialPropertyTags materialTags = ResolveMaterialPropertySetup(materialPropertySetup, tag, mPipelineTags, mVTS);
                results.push_back(materialTags);

                mMaterialTags[tag] = materialTags;
            }
        }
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
