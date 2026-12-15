///////////////////////////////////////////////////////////////////////
// RenderSystem.h
//
//  Copyright 01/11/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//
//  #include "Renders/RenderSystem.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "DefensorGameTypes.h"
#include "Math/Interpolators.h"
#include "Parsers/DependencyGraph.h"
#include "Render/Commands/RenderTarget.h"
#include "Render/DesktopApplication.h"
#include "Render/Pipeline/PipelineContext.h"
#include "Render/UI/FontRender.h"


namespace defensor::render
{
    class RenderSystem : public yaget::render::RenderSystemApp<RenderCoordinatorSet, comp::gs::GenerateEndMarker, Messaging, SceneComponent*>
    {
    public:
        RenderSystem(Messaging& messaging, Application& app, RenderCoordinatorSet& coordinatorSet);

    private:
        struct FrameRateCalculator
        {
            FrameRateCalculator(const io::Tag& fontTag);

            void Tick(const time::GameClock& gameClock, int resX, int resY, yaget::render::PipelineContext* pipelineContext);

            io::Tag mFontTag;

            float mFpsAlpha = 0.5f;
            float mFramesThisSecond = 1;
            float mAverageFps = 1.0f;
            float mCurrentCalcTime = 0.0f;
        };

        using AssetCacheType = yaget::render::AssetCacheType;
        using Section = io::VirtualTransportSystem::Section;

        void OnUpdate(comp::Id_t id, const time::GameClock& gameClock, metrics::Channel& channel, const SceneComponent* sceneComponent);
        void PreloadAssets();

        math3d::Interpolator<colors::Color> mColorInterpolator;
        math3d::Interpolator<float> mMatrixInterpolator;
        yaget::script::ScriptMappings mScriptMappings;

        using LevelPipelineContext = std::unique_ptr<yaget::render::PipelineContext>;
        LevelPipelineContext mPipelineContext;
        std::mutex mPipelineContextMutex;

        io::Tag mSwapChainRenderTargetTag{ .mName = "SwapChainRenderTarget", .mGuid = NewGuid() };
        io::Tag mSceneRenderTargetTag{ .mName = "SceneRenderTarget", .mGuid = NewGuid() };

        mt::JobPool mAssetPreloader{ "AssetPreloader", 1, mt::JobPool::Behaviour::StartAsRun, true };

        yaget::render::commands::RenderPassState mCurrentRenderPassState;

        FrameRateCalculator mFrameRateCalculator;
    };

}
