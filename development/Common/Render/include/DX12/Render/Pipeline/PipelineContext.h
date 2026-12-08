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
#include "Render/Commands/RenderPasses.h"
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
        struct ItemToRender
        {
            scene::SceneItem* mItem{};
            math3d::Matrix mWorldViewProj;
            float mTime{};
        };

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

        inline comp::ComponentSet<RenderComponent*> FilterComponentsByItemPasses(const FrameScenePasses& framePasses, const auto& coordinator)
        {
            io::Tags passesDesignatedItems;
            for (const auto& frame : framePasses)
            {
                passesDesignatedItems.append_range(frame.mScenePass->mDesignatedSceneItems);
            }

            auto components = coordinator.template GetComponents<RenderComponent>();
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
        commands::RenderPasses& RenderPasses() { return mRenderPasses; }

        // this contains logic for rendering inside this class
        void Render(const auto& coordinatorSet, const time::GameClock& gameClock, metrics::Channel& channel);

        void BindFramePass(const io::Tag& tag);

    private:
        using Section = io::VirtualTransportSystem::Section;

        commands::RenderTarget* FindRenderTarget(const io::Tag& tag) const;
        scene::SceneItem* GetSceneItem(const io::Tag& tag);
        void OnResetDevice(const app::WindowFrame& windowFrame, DeviceB::ResizeState resizeState);
        void RebindMaterial(const io::Tag& tag, const MaterialPropertyTags& material);
        void HotRebindItemProperties(const Guid& guid);

        io::Tags ExtractMaterialStageTags(const std::string& stagePrefix) const;
        helpers::FrameScenePasses ResolveFramePasses(scene::FramePasses* framePasses);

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
        commands::RenderPasses mRenderPasses;
        scene::ScenePassStorage mScenePassStorage;
        scene::FramePassesStorage mFramePassStorage;

        io::VirtualTransportSystem& mVTS;
        const std::string mStagePrefix;
        const items::Director& mDirector;
        ProgressCallback mProgressCallback;

        // keep track of which frame passes was last bind, so we do not rebind it again
        io::Tag mBoundFramePasses;
    };


    //-------------------------------------------------------------------------------------------------
    void PipelineContext::Render(const auto& coordinatorSet, const time::GameClock& gameClock, metrics::Channel& channel)
    {
        using RenderEntity = comp::RowPolicy<RenderComponent*>;

        if (mBoundFramePasses.IsValid())
        {
            helpers::FrameScenePasses framePasses;

            if (auto passes = mFramePassStorage.GetAsset(mBoundFramePasses))
            {
                framePasses = ResolveFramePasses(passes);
            }

            if (framePasses.empty())
            {
                mDevice.Present(gameClock, channel);
            }
            else
            {
                auto& coordinator = coordinatorSet.template GetCoordinator<RenderEntity>();

                auto componentsToRender = helpers::FilterComponentsByItemPasses(framePasses, coordinator);

                for (const auto& pass : framePasses)
                {
                    commands::RenderPassState currentRenderPassState;
                    std::vector<helpers::ItemToRender> itemsToRender;

                    auto [frameCommands, commandList] = pass.BeginFrame(mDevice, gameClock, channel);
                    //auto viewMatrix = renderPass.GetViewMatrix();
                    auto projectionMatrix = pass.GetProjectionMatrix();
                    projectionMatrix;

                    if (pass.HasDesignatedItems())
                    {
                    }
                    else
                    {
                        for (auto renderComponent : componentsToRender)
                        {
                            renderComponent;
                        }
                    }

                    frameCommands.EndFrame();
                }
            }
        }


#if 0
        auto& renderPasses = mRenderPasses.GetPasses();
        if (renderPasses.empty())
        {
            mDevice.Present(gameClock, channel);
        }
        else
        {
            auto& coordinator = coordinatorSet.template GetCoordinator<RenderEntity>();

            for (const auto& renderPass : renderPasses)
            {
                std::vector<helpers::ItemToRender> itemsToRender;
                commands::RenderPassState currentRenderPassState;

                auto renderTarget = FindRenderTarget(renderPass.mRenderTargetTag);
                auto colorClear = renderPass.GetColorClear(renderTarget);
                auto depthClearValue = renderPass.GetDepthStencilClear(renderTarget);

                auto frameCommands = mDevice.GetFrameCommands(*renderTarget, gameClock, channel);
                auto commandList = frameCommands.BeginFrame(colorClear, depthClearValue);
                auto viewMatrix = renderPass.GetViewMatrix();
                auto orthoMatrix = renderPass.GetProjectionMatrix();

                if (renderPass.mSceneItemTags.empty())
                {
                    coordinator.template ForEach<RenderEntity>([&itemsToRender, &viewMatrix, &orthoMatrix, &renderPass, this](comp::Id_t /*id*/, const auto& row)
                    {
                        auto renderComponent = std::get<RenderComponent*>(row);
                        if (RenderPasses().RenderThisPass(renderComponent->mSceneItemTag, renderPass))
                        {
                            auto sceneItem = GetSceneItem(renderComponent->mSceneItemTag);

                            auto worldViewProj = (renderComponent->mMatrix * viewMatrix * orthoMatrix).Transpose();
                            float timeData = 1.0f;

                            itemsToRender.push_back({ .mItem = sceneItem, .mWorldViewProj = worldViewProj, .mTime = timeData });
                        }

                        return true;
                    });
                }
                else
                {
                    for (const auto& sceneItemTag : renderPass.mSceneItemTags)
                    {
                        auto sceneItem = GetSceneItem(sceneItemTag);

                        auto worldViewProj = (viewMatrix * orthoMatrix).Transpose();
                        float timeData = 1.0f;

                        itemsToRender.push_back({ .mItem = sceneItem, .mWorldViewProj = worldViewProj, .mTime = timeData });
                    }
                }

                std::ranges::sort(itemsToRender, [](const helpers::ItemToRender& item1, const helpers::ItemToRender& item2)
                {
                    return item1.mItem->GetRenderOrder() < item2.mItem->GetRenderOrder();
                });

                auto currentFrameIndex = frameCommands.GetFrameIndex();
                auto commandType = commandList->GetType();

                std::ranges::for_each(itemsToRender, [&currentRenderPassState, commandList, currentFrameIndex, commandType, this](const helpers::ItemToRender& item)
                {
                    item.mItem->UpdateData(currentFrameIndex, constant_shader_types::ConstantTypes::WorldViewProjection, item.mWorldViewProj, commandType);
                    item.mItem->UpdateData(currentFrameIndex, constant_shader_types::ConstantTypes::Time, item.mTime, commandType);
                    item.mItem->Render(currentFrameIndex, commandList, currentRenderPassState);
                });

                frameCommands.EndFrame();
            }
        }
#endif
    }
}
