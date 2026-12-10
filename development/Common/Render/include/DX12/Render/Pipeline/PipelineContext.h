///////////////////////////////////////////////////////////////////////
// PipelinesContext.h
//
//  Copyright 05/22/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      Provides convenient way to hold all resources and be able
//      to render each frame.
//
//      https://www.3dgep.com/learning-directx-12-1/
//      https://petitl.fr/articles/creating-a-directx12-3d-engine-when-you-know-nothing
//
//
//  #include "Render/Pipeline/PipelineContext.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once


#include "Parsers/DependencyGraph.h"
#include "Render/Commands/RenderTarget.h"
#include "Render/Pipeline/PipelineTags.h"
#include "Render/Pipeline/RenderGeometries.h"
#include "Render/Pipeline/RenderMaterialProperties.h"
#include "Render/Pipeline/RenderPipelines.h"
#include "Render/Pipeline/RenderShaders.h"
#include "Render/Pipeline/RenderSignatures.h"
#include "Render/Pipeline/RenderTextures.h"
#include "Render/Pipeline/ShaderBuffers.h"
#include "Render/UI/FontRender.h"
#include "Render/Scene/RenderSceneItems.h"
#include "Render/Scene/RenderScenePass.h"
#include "Render/Scene/RenderFramePasses.h"
#include "Render/Device.h"
#include "Render/Components/RenderComponent.h"


namespace yaget::items
{
    class Director;
}


namespace yaget::render
{
    //-------------------------------------------------------------------------------------------------
    namespace helpers
    {
        //-------------------------------------------------------------------------------------------------
        struct ItemToRender
        {
            scene::SceneItem* mItem{};
            math3d::Matrix mWorldViewProj;
            float mTime{};
        };

        //-------------------------------------------------------------------------------------------------
        struct FramePass
        {
            scene::ScenePass* mScenePass{};
            commands::RenderTarget* mRenderTarget{};

            const math3d::Color* GetColor() const
            {
                if (mScenePass->mColorClear && mRenderTarget)
                {
                    return &mRenderTarget->GetColorClear();
                }
                return nullptr;
            }

            const commands::DepthStencilClear* GetDepthStencil() const
            {
                if (mScenePass->mDepthStencilClear && mRenderTarget)
                {
                    return &mRenderTarget->GetDepthStencilClear();
                }
                return nullptr;
            }

            const math3d::Matrix& GetProjectionMatrix() const
            {
                return mScenePass->mProjectionMatrix;
            }

            bool HasDesignatedItems() const
            {
                return !mScenePass->mDesignatedSceneItems.empty();
            }

            const io::Tags& GetDesignatedItems() const
            {
                return mScenePass->mDesignatedSceneItems;
            }

            using Result = std::tuple<DeviceB::FrameCommands, commands::CommandList*>;

            Result BeginFrame(DeviceB& device, const time::GameClock& gameClock, metrics::Channel& channel) const
            {
                auto colorClear = GetColor();
                auto depthClearValue = GetDepthStencil();
                auto frameCommands = device.GetFrameCommands(*mRenderTarget, gameClock, channel);
                auto commandList = frameCommands.BeginFrame(colorClear, depthClearValue);

                return Result{ std::move(frameCommands), commandList };
            }
        };

        using FrameScenePasses = std::vector<helpers::FramePass>;

        //-------------------------------------------------------------------------------------------------
        comp::ComponentSet<RenderComponent*> FilterComponentsByItemPasses(const FrameScenePasses& framePasses, const auto& components)
        {
            io::Tags passesDesignatedItems;
            for (const auto& frame : framePasses)
            {
                passesDesignatedItems.append_range(frame.mScenePass->mDesignatedSceneItems);
            }

            //auto components = coordinator.template GetComponents<RenderComponent>();
            auto filteredComponents = components | std::views::filter([&passesDesignatedItems](const auto& renderComponent)
            {
                bool result = std::ranges::none_of(passesDesignatedItems, [&renderComponent](const auto& tag)
                {
                    return renderComponent->mSceneItemTag == tag;
                });
                return result;
            }) | std::ranges::to<comp::ComponentSet<RenderComponent*>>();

            return filteredComponents;
        }

    }

    //-------------------------------------------------------------------------------------------------
    class PipelineContext
    {
    public:
        using ProgressCallback = std::function<void(const comp::gs::InitEvent& event)>;
        PipelineContext(script::ScriptMappings& scriptMappings, DeviceB& device, io::VirtualTransportSystem& vts, const std::string& stagePrefix, const items::Director& director, ProgressCallback progressCallback);
        ~PipelineContext();

        void PreloadAssets(const std::string& stagePrefix);

        void UpdateText(const io::Tag& tag, const ui::TextPrinters& textPrinters, commands::Type commandType);

        // this contains logic for rendering inside this class
        void Render(const auto& coordinatorSet, const time::GameClock& gameClock, metrics::Channel& channel);

        void BindFramePass(const io::Tag& tag);

        // represents a stack of cameras.
        // key - name of camera
        // value - matrix of a camera
        using CameraMatrices = std::map<std::string, math3d::Matrix>;
        void BindCameras(const CameraMatrices& cameraMatrices);

    private:
        using Section = io::VirtualTransportSystem::Section;

        commands::RenderTarget* FindRenderTarget(const io::Tag& tag) const;
        scene::SceneItem* GetSceneItem(const io::Tag& tag);
        void OnResetDevice(const app::WindowFrame& windowFrame, DeviceB::ResizeState resizeState);
        void RebindMaterial(const io::Tag& tag, const MaterialPropertyTags& material);
        void HotRebindItemProperties(const Guid& guid);

        io::Tags ExtractMaterialStageTags(const std::string& stagePrefix) const;
        helpers::FrameScenePasses ResolveFramePasses(scene::FramePasses* framePasses);
        void UpdateItemsToRender(std::vector<helpers::ItemToRender>& itemsToRender, const RenderComponent* renderComponent, const math3d::Matrix& viewMatrix, const math3d::Matrix& projectionMatrix, const std::string& passName);

        script::ScriptMappings& mScriptMappings;
        DeviceB& mDevice;
        size_t mResizeCallbackId{};
        DependencyGraph mDependencyGraph;
        RenderSignatures mRenderSignatures;
        RenderPipelines mRenderPipelines;
        RenderShaders mRenderShaders;
        PipelineTags mPipelineTags;
        RenderMaterialProperties mRenderMaterials;
        RenderTextures mRenderTextures;
        TextureResources mTextureResources;
        ShaderBuffers mShaderBuffers;
        RenderGeometries mRenderGeometries;
        GeometriesResources mGeometryResources;
        commands::RenderTargetStorage mRenderTargetStorage;
        scene::SceneItemsStorage mSceneItemsStorage;
        ui::FontStorage mFontStorage;
        scene::ScenePassStorage mScenePassStorage;
        scene::FramePassesStorage mFramePassStorage;

        io::VirtualTransportSystem& mVTS;
        const std::string mStagePrefix;
        const items::Director& mDirector;
        ProgressCallback mProgressCallback;

        // keep track of which frame passes was last bind, so we do not rebind it again
        io::Tag mBoundFramePasses;
        CameraMatrices mCameraMatrices;
    };

    template <typename T>
     T::value_type FindComponentByAsset(const io::Tag& tag, const T& container)
    {
        typename T::value_type result{};

        auto it = std::ranges::find_if(container, [&tag](const auto& component)
        {
            return component->mSceneItemTag == tag;
        });

        return (it != container.end()) ? *it : result;
    }

    inline comp::ComponentSet<RenderComponent*> GetPassDesignatedRenderComponents(const helpers::FramePass& pass, const comp::ComponentSet<RenderComponent*>& designatedRenderComponents)
    {
        comp::ComponentSet<RenderComponent*> designatedComponents;

        for (const auto& sceneItemTag : pass.GetDesignatedItems())
        {
            if (auto renderComponent = FindComponentByAsset(sceneItemTag, designatedRenderComponents))
            {
                designatedComponents.insert(renderComponent);
            }
        }

        return designatedComponents;
    }


    //-------------------------------------------------------------------------------------------------
    void PipelineContext::Render(const auto& coordinatorSet, const time::GameClock& gameClock, metrics::Channel& channel)
    {
        using RenderEntity = comp::RowPolicy<RenderComponent*>;

        if (mBoundFramePasses.IsValid())
        {
            helpers::FrameScenePasses framePasses = ResolveFramePasses(mFramePassStorage.GetAsset(mBoundFramePasses));

            if (framePasses.empty())
            {
                mDevice.Present(gameClock, channel);
            }
            else
            {
                auto& coordinator = coordinatorSet.template GetCoordinator<RenderEntity>();

                auto renderComponents = coordinator.template GetComponents<RenderComponent>();
                auto componentsToRender = helpers::FilterComponentsByItemPasses(framePasses, renderComponents);

                auto designatedRenderComponents = meta::get_difference(renderComponents, componentsToRender);

                for (const auto& pass : framePasses)
                {
                    commands::RenderPassState currentRenderPassState;
                    std::vector<helpers::ItemToRender> itemsToRender;

                    auto [frameCommands, commandList] = pass.BeginFrame(mDevice, gameClock, channel);

                    auto viewMatrix = math3d::Matrix::Identity;
                    if (auto cameraIt = mCameraMatrices.find(pass.mScenePass->mName); cameraIt != mCameraMatrices.end())
                    {
                        viewMatrix = cameraIt->second;
                    }

                    auto projectionMatrix = pass.GetProjectionMatrix();

                    auto passComponentsToRender = GetPassDesignatedRenderComponents(pass, designatedRenderComponents);
                    comp::ComponentSet<RenderComponent*>* passRenderComponents = pass.HasDesignatedItems() ? &passComponentsToRender : &componentsToRender;

                    for (auto renderComponent : *passRenderComponents)
                    {
                        UpdateItemsToRender(itemsToRender, renderComponent, viewMatrix, projectionMatrix, pass.mScenePass->mName);
                    }

                    std::ranges::sort(itemsToRender, [](const helpers::ItemToRender& item1, const helpers::ItemToRender& item2)
                    {
                        return item1.mItem->GetRenderOrder() < item2.mItem->GetRenderOrder();
                    });

                    auto currentFrameIndex = frameCommands.GetFrameIndex();
                    auto commandType = commandList->GetType();

                    std::ranges::for_each(itemsToRender, [&currentRenderPassState, commandList, currentFrameIndex, commandType](const helpers::ItemToRender& item)
                    {
                        item.mItem->UpdateData(currentFrameIndex, constant_shader_types::ConstantTypes::WorldViewProjection, item.mWorldViewProj, commandType);
                        item.mItem->UpdateData(currentFrameIndex, constant_shader_types::ConstantTypes::Time, item.mTime, commandType);
                        item.mItem->Render(currentFrameIndex, commandList, currentRenderPassState);
                    });

                    frameCommands.EndFrame();
                }
            }
        }
    }
}
