
#include "MemoryManager/NewAllocator.h"
#include "Render/DesktopApplication.h"
#include "Render/Device.h"
#include "Render/Pipeline/ShaderBuffers.h"
#include "Render/Platform/Adapter.h"
#include "Renders/RenderSystem.h"
#include "Render/UI/FontRender.h"
#include "Streams/Populators.h"


extern "C" { __declspec(dllexport) extern const UINT D3D12SDKVersion = D3D12_SDK_VERSION;}
extern "C" { __declspec(dllexport) extern const char* D3D12SDKPath = ".\\D3D12\\"; }


//-------------------------------------------------------------------------------------------------
defensor::render::RenderSystem::RenderSystem(Messaging& messaging, Application& app, RenderCoordinatorSet& coordinatorSet)
    : RenderSystemApp("RenderSystem", messaging, app, [this](auto&&... params) { OnUpdate(params...); }, coordinatorSet, false)
    , mScriptMappings(GetCS().ScriptState(), 
        PopulateMap<yaget::script::AssetLoaderScriptMappings>(io::VirtualTransportSystem::Section("=Settings@AssetLoaderScriptMappings"), mApp.VTS()), 
        { GetCS().ScriptState(), mApp.VTS() })
    , mFrameRateCalculator(mApp.VTS().GetTag(Section{ "SceneItems@MediumFont" }))
{
    mAssetPreloader.AddTask([this]()
    {
        PreloadAssets();
    });
}


//-------------------------------------------------------------------------------------------------
defensor::render::RenderSystem::FrameRateCalculator::FrameRateCalculator(const io::Tag& fontTag)
    : mFontTag{ fontTag }
{
}


//-------------------------------------------------------------------------------------------------
void defensor::render::RenderSystem::FrameRateCalculator::Tick(const time::GameClock& gameClock, int resX, int resY, yaget::render::PipelineContext* pipelineContext)
{
    mFramesThisSecond++;
    mCurrentCalcTime += gameClock.GetDeltaTimeSecond();
    if (mCurrentCalcTime > 1.0f)
    {
        mAverageFps = mFpsAlpha * mAverageFps + (1.0f - mFpsAlpha) * mFramesThisSecond;
        auto framePerSecond = std::format("FPS: {} ", static_cast<uint32_t>(mAverageFps));
        auto milliPerFrame = std::format("Ms: {:.4f} ", 1000.0f / mAverageFps);
        auto resolution = std::format("{}x{} ", resX, resY);

        yaget::render::ui::TextPrinters textPrinters
        {
            { .mText = framePerSecond, .mX = 10, .mY = 10, .mSize = 2.0f, .mColor = math3d::Color{ colors::Red } },
            { .mText = milliPerFrame, .mColor = math3d::Color{ colors::Yellow } },
            { .mText = resolution, .mColor = math3d::Color{ colors::White } }
        };

        pipelineContext->UpdateText(mFontTag, textPrinters, yaget::render::commands::Type::Direct);

        mCurrentCalcTime -= 1.0f;
        mFramesThisSecond = 0;
    }
}


////-------------------------------------------------------------------------------------------------
//colors::Color lerp(const colors::Color& a, const colors::Color& b, float t)
//{
//    return colors::Color::Lerp(a, b, t);
//}


//-------------------------------------------------------------------------------------------------
void defensor::render::RenderSystem::OnUpdate(comp::Id_t id, const time::GameClock& gameClock, metrics::Channel& channel, const SceneComponent* sceneComponent)
{
    std::lock_guard locker(mPipelineContextMutex);

    YAGET_ASSERT(mPipelineContext, "Pipeline context is not initialized");

    using namespace yaget::render;
    using RenderEntity = comp::RowPolicy<RenderComponent*>;
    auto& coordinator = GetCS().GetCoordinator<RenderEntity>();

    if (id == comp::END_ID_MARKER)
    {
        memory::StartRecordAllocations();

        auto [resX, resY] = mApp.GetSurface().GetSize<int>();
        mFrameRateCalculator.Tick(gameClock, resX, resY, mPipelineContext.get());

        mPipelineContext->Render(GetCS(), gameClock, channel);

        memory::StopRecordAllocations();
    }
    else
    {
        const auto& newFrameRenderIds = sceneComponent->GetRenderableIds();

        mPipelineContext->BindFramePass(sceneComponent->mRenderPassTag);

        if (!sceneComponent->mCameras.empty())
        {
            PipelineContext::CameraMatrices cameraMatrices;

            for (const auto& cameraState : sceneComponent->mCameras)
            {
                math3d::Matrix cameraMatrix{ math3d::Matrix(cameraState.mMatrix) };
                cameraMatrices.insert({ cameraState.mName, cameraMatrix });
            }

            mPipelineContext->BindCameras(cameraMatrices);
        }

        coordinator.ForEach<RenderEntity>(newFrameRenderIds, [sceneComponent, &vts = mApp.VTS(), this](comp::Id_t id, const auto& row)
        {
            if (auto renderableState = sceneComponent->FindState<items::RenderableState>(id); renderableState->mAssetType == items::AssetType::Default)
            {
                auto renderComponent = std::get<RenderComponent*>(row);
                renderComponent->UpdateMatrix(math3d::Matrix(renderableState->mMatrix));
                if (renderComponent->mSceneItemTag.mGuid != renderableState->AssetGuid())
                {
                    renderComponent->mSceneItemTag = vts.FindTag(renderableState->AssetGuid());
                }
            }
            else
            {
                YAGET_ASSERT(false, "Can not find renderableState for id: '%d'", id);
            }

            return true;
        });
    }
}


//-------------------------------------------------------------------------------------------------
void defensor::render::RenderSystem::PreloadAssets()
{
    //mPipelineContext.PreloadAssets("Boot");
    //mMessaging.Dispatch(items::StageEvent{ "Asset Load", items::db_stage::BlendOp::Replace }, Messaging::DispatcherType::Logic);

    std::lock_guard locker(mPipelineContextMutex);

    mPipelineContext = nullptr;

    mPipelineContext = std::make_unique<yaget::render::PipelineContext>(mScriptMappings, GetDevice(), mApp.VTS(), "Main Menu", mApp.Director(), [this](const auto event){ mMessaging.Dispatch(event, Messaging::DispatcherType::Logic); } );

    mPipelineContext->PreloadAssets("");
    //mMessaging.Dispatch(items::StageEvent{ "Main Menu", items::db_stage::BlendOp::Replace }, Messaging::DispatcherType::Logic);

    io::VirtualTransportSystem::Section section{"Scripts@Debug/Print"};
    io::SingleBLobLoader<io::LuaAsset> luaLoader(mApp.VTS(), section);
    if (auto asset = luaLoader.GetAsset(); asset && io::size_data(asset->mBuffer))
    {
        const auto& source = asset->mSource;
        script::Run(*GetCS().ScriptState(), source, asset->mTag, script::ExecuteType::Safe);
    }

    SetTickEnabled(true);

    // NOTE(eg) How do I get to SystemCoordinator to extract a specific GameSystem?
}
