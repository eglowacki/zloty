#include "Components/MaterialComponent.h"

#include "GameSystem/Messaging.h"
#include "Render/Pipeline/PipelineContext.h"
#include "Render/Platform/Adapter.h"

#include "Streams/Populators.h"

#include "VTS/ToolVirtualTransportSystem.h"


namespace
{
    //-------------------------------------------------------------------------------------------------
    yaget::io::VirtualTransportSystem::Section GetSection(const char* cacheName, const std::string& stagePrefix)
    {
        using Section = yaget::io::VirtualTransportSystem::Section;

#ifdef YAGET_DEBUG
        constexpr auto debugPrefix = "_Debug";
#else
        constexpr auto debugPrefix = "";
#endif

        const auto stageName = stagePrefix + (stagePrefix.empty() ? "" : "/");
        Section section("Caches@" + stageName + std::string(cacheName) + debugPrefix);
        section.mMatch = Section::FilterMatch::Exact;
        return section;
    }


    //-------------------------------------------------------------------------------------------------
    yaget::io::tool::VirtualTransportSystemReset::Section GetAssetSection(const std::string& sectionName, const std::string& stagePrefix)
    {
        yaget::io::tool::VirtualTransportSystemReset::Section result{};

        if (!stagePrefix.empty())
        {
            auto parameter = std::format("{}@{}", sectionName, stagePrefix);
            result = { parameter };
        }
        else
        {
            result = { sectionName };
        }

        return result;
    }


    //-------------------------------------------------------------------------------------------------
    yaget::io::Tags GetAssetTags(const std::string& sectionName, const yaget::io::VirtualTransportSystem& vts, const std::string& stagePrefix)
    {
        const auto renderTargetsSection = GetAssetSection(sectionName, stagePrefix);
        return vts.GetTags(renderTargetsSection);
    }


    //-------------------------------------------------------------------------------------------------
    ID3D12Device* GetDevice(const yaget::render::DeviceB& device)
    {
        return device.GetAdapter().GetDevice();
    }


    //-------------------------------------------------------------------------------------------------
    yaget::io::Buffer GetUserData(const yaget::render::DeviceB& device)
    {
        return yaget::io::CreateBuffer(device.GetSelectedAdapter().mDriverVersion.Compact());
    }

}


//-------------------------------------------------------------------------------------------------
yaget::render::PipelineContext::PipelineContext(script::ScriptMappings& scriptMappings, DeviceB& device, io::VirtualTransportSystem& vts, const std::string& stagePrefix, const items::Director& director, ProgressCallback progressCallback)
    : mScriptMappings{ scriptMappings }
    , mDevice{ device }
    , mResizeCallbackId{ mDevice.RegisterResizeCallback([this](auto&&... params) { OnResetDevice(params...); }) }
    , mDependencyGraph(vts, Section("Manifest@RenderDependencies"), [this](auto guid) { HotRebindItemProperties(guid); })
    , mRenderSignatures{ GetDevice(mDevice), vts, GetSection("Signatures", stagePrefix), GetUserData(mDevice) }
    , mRenderPipelines{ GetDevice(mDevice), vts, GetSection("Pipelines", stagePrefix), GetUserData(mDevice), mDevice.GetSelectedAdapter().GetSelectedResolution().mDepthStencilFormat }
    , mRenderShaders{ vts, GetSection("Shaders", stagePrefix), GetUserData(mDevice) }
    , mPipelineTags{ vts }
    , mRenderMaterials{ mScriptMappings, mPipelineTags, vts }
    , mRenderTextures{ vts, GetSection("Textures", stagePrefix), GetUserData(mDevice) }
    , mTextureResources{ mDevice, mRenderTextures }
    , mShaderBuffers{ mDevice.GetWindowFrame().GetSurface().NumBackBuffers(), mDevice.GetAdapter(), vts, GetSection("Constants", stagePrefix), mDevice.GetQueueFenceValues() }
    , mRenderGeometries{ GetDevice(mDevice), vts, GetSection("Geometries", stagePrefix), GetUserData(mDevice) }
    , mGeometryResources{ mDevice, mRenderGeometries }
    , mRenderTargetStorage{ mScriptMappings, GetDevice(mDevice), mDevice.GetSwapChain(), mTextureResources, vts }
    , mSceneItemsStorage{ mScriptMappings,
                         mRenderMaterials,
                         mRenderSignatures,
                         mRenderPipelines,
                         mShaderBuffers,
                         mTextureResources,
                         mGeometryResources,
                         vts, GetSection("SceneItems", stagePrefix) }
    , mFontStorage{ mRenderGeometries, mGeometryResources, mSceneItemsStorage, vts }
    , mScenePassStorage{ mScriptMappings, vts }
    , mFramePassStorage{ mScriptMappings, vts }
    , mVTS{ vts }
    , mStagePrefix{ stagePrefix }
    , mDirector{ director }
    , mProgressCallback{ progressCallback }
{
}


//-------------------------------------------------------------------------------------------------
yaget::render::PipelineContext::~PipelineContext()
{
    mDevice.UnregisterResizeCallback(mResizeCallbackId);
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::PreloadAssets(const std::string& stagePrefix)
{
    // we need to have some kind of manifest file which will enumerate all the files that need to be post process and saved into a cache
    auto& vts = mVTS;

    comp::gs::mt::InitCounter counter{ 0 };

    auto stageTags = ExtractMaterialStageTags(mStagePrefix);

    auto renderTargetsTags = GetAssetTags("RenderTargets", vts, stagePrefix);
    auto vertexShaderTags = GetAssetTags("VertexShaders", vts, stagePrefix);
    auto pixelShaderTags = GetAssetTags("PixelShaders", vts, stagePrefix);
    auto geometryTags = GetAssetTags("Geometry", vts, stagePrefix);
    auto textureTags = GetAssetTags("Images", vts, stagePrefix);
    auto materialTags = GetAssetTags("Materials", vts, stagePrefix);
    auto sceneItemsTags = GetAssetTags("SceneItems", vts, stagePrefix);
    auto scenePassesTags = GetAssetTags("ScenePasses", vts, stagePrefix);
    auto framePassesTags = GetAssetTags("FramePasses", vts, stagePrefix);

    auto numAssetsToLoad = renderTargetsTags.size() + vertexShaderTags.size() + pixelShaderTags.size() + (geometryTags.size() * 2) + (textureTags.size() * 2) + materialTags.size() + sceneItemsTags.size() + scenePassesTags.size() + framePassesTags.size();

    constexpr auto sleepTime = 0;
    const std::string formatedSuffix = stagePrefix.empty() ? "" : std::format(" {}", stagePrefix);
    //---------------------------------------------------------------------------------
    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Render Targets...", renderTargetsTags.size(), formatedSuffix) });
    mRenderTargetStorage.Preload(renderTargetsTags, counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Shaders...", vertexShaderTags.size() + pixelShaderTags.size(), formatedSuffix) });
    mRenderShaders.Preload(vertexShaderTags, yaget::render::RenderShaders::ShaderType::Vertex, counter);
    mRenderShaders.Preload(pixelShaderTags, yaget::render::RenderShaders::ShaderType::Pixel, counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Geometries...", geometryTags.size() * 2, formatedSuffix) });
    mRenderGeometries.Preload(geometryTags, counter);
    mGeometryResources.Preload(geometryTags, counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Textures...", textureTags.size() * 2, formatedSuffix) });
    mRenderTextures.Preload(textureTags, counter);
    mTextureResources.Preload(textureTags, counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Materials...", materialTags.size(), formatedSuffix) });
    auto materials = mRenderMaterials.GetAssets(materialTags, &counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);
    for (const auto& [material, matTag] : std::views::zip(materials, materialTags))
    {
        RebindMaterial(matTag, *material);
        ++counter;
    }

    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Items...", sceneItemsTags.size(), formatedSuffix) });
    mSceneItemsStorage.Preload(sceneItemsTags, counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Scene Passes...", scenePassesTags.size(), formatedSuffix) });
    mScenePassStorage.Preload(scenePassesTags, counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = &counter, .mText = std::format("Preloading {}{} Frame Passes...", framePassesTags.size(), formatedSuffix) });
    mFramePassStorage.Preload(framePassesTags, counter);
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    //---------------------------------------------------------------------------------
    yaget::platform::Sleep(sleepTime, time::kSecondUnit);

    //mMessaging.Dispatch(items::StageEvent{ "Main Menu", items::db_stage::BlendOp::Replace }, Messaging::DispatcherType::Logic);
    mProgressCallback(comp::gs::InitEvent{ .mNumItems = static_cast<int32_t>(numAssetsToLoad), .mItemsProcessed = nullptr, .mText = std::format("Finished{} Preloading", formatedSuffix) });
}


//-------------------------------------------------------------------------------------------------
yaget::io::Tags yaget::render::PipelineContext::ExtractMaterialStageTags(const std::string& stagePrefix) const
{
    auto stagedItems = mDirector.GetStageItems(stagePrefix);
    auto stageTags = stagedItems | std::views::transform([&vts = mVTS, &director = mDirector](const auto& id)
    {
        bool result = false;
        if (auto materialData = director.LoadComponentState<comp::MaterialComponent>(id, &result); result)
        {
            const auto& section = comp::db::GetValue<comp::db_material::Section, comp::db_material::ValueTypes>(materialData);

            return vts.GetTag(section);
        }

        return io::Tag{};
    }) | std::views::filter([](const auto& tag)
    {
        return tag.IsValid();
    }) | std::ranges::to<io::Tags>();

    return stageTags;
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::OnResetDevice(const app::WindowFrame& windowFrame, yaget::render::DeviceB::ResizeState resizeState)
{
    using Section = yaget::io::VirtualTransportSystem::Section;

    if (resizeState == DeviceB::ResizeState::Reset)
    {
        mRenderTargetStorage.ResetAll(windowFrame);
        mSceneItemsStorage.ResetAssets();
    }
    else if (resizeState == DeviceB::ResizeState::Set)
    {
        comp::gs::mt::InitCounter counter{ 0 };

        const Section renderTargetsSection("RenderTargets");
        auto renderTargetsTags = mVTS.GetTags(renderTargetsSection);
        mRenderTargetStorage.Preload(renderTargetsTags, counter);

        const Section sceneItemsSection("SceneItems");
        auto sceneItemsTags = mVTS.GetTags(sceneItemsSection);
        mSceneItemsStorage.Preload(sceneItemsTags, counter);
    }
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::BindFramePass(const io::Tag& /*tag*/)
{
    auto tag = mVTS.GetTag("FramePasses@MainMenu");

    if (mBoundFramePasses != tag)
    {
        if (auto passAsset = mFramePassStorage.GetAsset(tag))
        {
            auto framePasses = ResolveFramePasses(passAsset);
            if (passAsset->mTags.size() == framePasses.size())
            {
                mBoundFramePasses = tag;
            }
        }
    }
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::BindCameras(const CameraMatrices& cameraMatrices)
{
    mCameraMatrices = cameraMatrices;
}


//-------------------------------------------------------------------------------------------------
yaget::render::helpers::FrameScenePasses yaget::render::PipelineContext::ResolveFramePasses(scene::FramePasses* framePasses)
{
    if (framePasses)
    {
        auto frameScenePasses = framePasses->mTags | std::views::transform([this](const auto& tag)
        {
            helpers::FramePass framePass;
            if (auto scenePass = mScenePassStorage.GetAsset(tag))
            {
                framePass.mScenePass = scenePass;
                framePass.mRenderTarget = mRenderTargetStorage.FindRenderTarget(scenePass->mRenderTarget);
            }
            return framePass;
        }) | std::views::filter([](const auto& element)
        {
            return element.mScenePass && element.mRenderTarget;
        }) | std::ranges::to<std::vector<helpers::FramePass>>();

        return frameScenePasses;
    }

    return {};
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::UpdateItemsToRender(std::vector<helpers::ItemToRender>& itemsToRender, const RenderComponent* renderComponent, const math3d::Matrix& viewMatrix,
    const math3d::Matrix& projectionMatrix, const std::string& passName)
{
    auto sceneItem = GetSceneItem(renderComponent->mSceneItemTag);
    YAGET_ASSERT(sceneItem, "Scene item not found for a tag: '%s' in Pass: '%s'.", conv::ToString(renderComponent->mSceneItemTag).c_str(), passName.c_str());

    auto worldViewProj = (renderComponent->mMatrix * viewMatrix * projectionMatrix).Transpose();
    float timeData = 1.0f;

    itemsToRender.push_back({ .mItem = sceneItem, .mWorldViewProj = worldViewProj, .mTime = timeData });
}


//-------------------------------------------------------------------------------------------------
math3d::Matrix yaget::render::PipelineContext::GetViewMatrix(const std::string& passName) const
{
    auto viewMatrix = math3d::Matrix::Identity;
    if (auto cameraIt = mCameraMatrices.find(passName); cameraIt != mCameraMatrices.end())
    {
        viewMatrix = cameraIt->second;
    }
    else if (auto cameraIt = mCameraMatrices.find("*"); cameraIt != mCameraMatrices.end())
    {
        viewMatrix = cameraIt->second;
    }

    return viewMatrix;
}


//-------------------------------------------------------------------------------------------------
yaget::render::commands::RenderTarget* yaget::render::PipelineContext::FindRenderTarget(const io::Tag& tag) const
{
    auto renderTarget = mRenderTargetStorage.FindRenderTarget(tag);
    return renderTarget;
}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::SceneItem* yaget::render::PipelineContext::GetSceneItem(const io::Tag& tag)
{
    auto sceneItem = mSceneItemsStorage.GetAsset(tag);
    return sceneItem;
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::UpdateText(const io::Tag& tag, const ui::TextPrinters& textPrinters, commands::Type commandType)
{
    mFontStorage.UpdateText(tag, textPrinters, commandType);
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::RebindMaterial(const io::Tag& matTag, const yaget::render::MaterialPropertyTags& material)
{
    auto& vts = mVTS;

    auto vsTag = material.mVertexShader;
    auto psTag = material.mPixelShader;
    auto sigTag = material.mSignature;
    auto psoTag = material.mPSO;
    auto shaderBufferTag = material.mShaderBuffer;
    if (!vsTag.IsValid() || !psTag.IsValid() || !sigTag.IsValid() || !psoTag.IsValid() || !shaderBufferTag.IsValid())
    {
        YLOG_ERROR("REND", std::format("Material '{}' has invalid material tags. {}'",
                       conv::ToString(matTag),
                       conv::ToString(material)).c_str());
        return;
    }

    ID3D12RootSignature* signature = nullptr;
    mRenderShaders.CreateSignatureDescription(vsTag, psTag, [this, &sigTag, &signature, &shaderBufferTag](const auto& descResult)
    {
        signature = mRenderSignatures.GetSignature(sigTag, descResult);
        mShaderBuffers.MakeBuffers(shaderBufferTag, descResult.mIndexMap);
    });
    AttachTransientAsset(sigTag, vts);
    AttachTransientAsset(shaderBufferTag, vts);

    auto vsBlob = mRenderShaders.GetShader(vsTag, yaget::render::RenderShaders::ShaderType::Vertex);
    auto psBlob = mRenderShaders.GetShader(psTag, yaget::render::RenderShaders::ShaderType::Pixel);

    auto vertexPins = mRenderShaders.GetShaderPins(vsTag);
    auto pixelPins = mRenderShaders.GetShaderPins(psTag);

    /*ID3D12PipelineState* pipeline =*/
    mRenderPipelines.GetPipeline(psoTag, signature, vsBlob, vertexPins, psBlob, pixelPins);
    AttachTransientAsset(psoTag, vts);

    //NOTE(eg) now we need to add this dependencies data:
    //        Material
    //           |
    //        Pipeline
    //           |
    //       Signature --> IndexMap
    //           |
    //      ShaderBuffer
    //        |     |
    //     Vertex Pixel
    //     Shader Shader
    mDependencyGraph.Add(matTag.mGuid, psoTag.mGuid);
    mDependencyGraph.Add(psoTag.mGuid, sigTag.mGuid);
    mDependencyGraph.Add(sigTag.mGuid, shaderBufferTag.mGuid);
    mDependencyGraph.Add(shaderBufferTag.mGuid, vsTag.mGuid);
    mDependencyGraph.Add(shaderBufferTag.mGuid, psTag.mGuid);

    //mDependencyGraph.ClearDirty(matTag.mGuid);
}


//-------------------------------------------------------------------------------------------------
void yaget::render::PipelineContext::HotRebindItemProperties(const Guid& /*guid*/)
{
#if 0 // This is driven by DependencyGraph class
    Guid matGuid;
    DependencyNode* matNode = nullptr;
    std::vector<DependencyNode*> pathTo;

    /*DependencyNode *node =*/
    mDependencyGraph.Find(guid, &pathTo);
    if (!pathTo.empty())
    {
        matNode = *pathTo.begin();
        matGuid = matNode->mGuid;
    }
    else
    {
        YLOG_ERROR("REND", std::format("Material '{}' is not found in dependency graph, ignoring material rebind.", conv::ToString(guid)).c_str());
        return;
    }

    auto& vts = mApp.VTS();
    auto matTag = vts.FindTag(matGuid);
    auto oldMaterial = mRenderMaterials.GetMaterial(matTag);

    mRenderMaterials.ClearCache(matTag);

    auto material = mRenderMaterials.GetMaterial(matTag);

    auto oldMaterialText = conv::ToString(oldMaterial);
    auto newMaterialText = conv::ToString(material);
    YLOG_INFO("REND", std::format("Rebinding material '{}':\n\t== Old '{}'\n\n\t== New '{}'", conv::ToString(matTag), oldMaterialText, newMaterialText).c_str());

    auto vsTag = material.mVertexShader;
    mRenderShaders.ClearCache(vsTag);
    auto psTag = material.mPixelShader;
    mRenderShaders.ClearCache(psTag);

    auto sigTag = material.mSignature;
    mRenderSignatures.ClearCache(sigTag);

    auto psoTag = material.mPSO;
    mRenderPipelines.ClearCache(psoTag);

    RebindMaterial(matTag, material);

    matNode->Dirty() = true;
#endif
}
