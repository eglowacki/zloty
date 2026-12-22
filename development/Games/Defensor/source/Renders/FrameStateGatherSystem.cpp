#include "Renders/FrameStateGatherSystem.h"
#include "DefensorRenderTypes.h"


namespace
{
//    template <typename S>
//    const S* GetNextState(const auto* fieldState, const uint8_t* buffer, size_t& bufferSize)
//    {
//        using namespace yaget;
//
//        if (fieldState->mFields == S::StateFields)
//        {
//            auto requestedState = io::cast_data_to_ptr<S>(buffer);
//            bufferSize = sizeof(S);
//
//            return requestedState;
//        }
//        else
//        {
//            YAGET_ASSERT(false, "AssetType: '%s' with fields: '{%s}' not handled", conv::ToString(fieldState->mAssetType).c_str(), conv::EnumBitsToString(fieldState->mFields).c_str());
//        }
//
//        return {};
//    }
//
    void Copy(const defensor::render::SceneComponent* source, defensor::render::SceneComponent* target)
    {
        target->mRenderPassTag = source->mRenderPassTag;
        target->mEntitiesBuffer = source->mEntitiesBuffer;
        target->mBufferKeys = source->mBufferKeys;
        target->mCameras = source->mCameras;
    }

}

//-------------------------------------------------------------------------------------------------
defensor::render::FrameStateGatherSystem::FrameStateGatherSystem(Messaging& messaging, Application& app, RenderCoordinatorSet& coordinatorSet)
    : RenderSystemApp("FrameStateGatherSystem", messaging, app, [this](auto&&... params) { OnUpdate(params...); }, coordinatorSet, true)
    , mLastRenderSceneComponent{ comp::GLOBAL_ID_MARKER }
{
}


//-------------------------------------------------------------------------------------------------
void defensor::render::FrameStateGatherSystem::OnUpdate(comp::Id_t id, const time::GameClock& /*gameClock*/, metrics::Channel& /*channel*/,
                                                        SceneComponent* sceneComponent)
{
    if (id == comp::GLOBAL_ID_MARKER)
    {
        if (auto payload = mMessaging.ConsumePayload())
        {
            auto& vts = mApp.VTS();

            for (auto i = 0; i < payload->mNumEntities; ++i)
            {
                auto fieldState = payload->GetPtr<items::FieldsState>();

                switch (fieldState->mAssetType)
                {
                case items::AssetType::Default:
                    {
                        // if (fieldState->mFields == S::StateFields)
                        // NOTE(eg) can we verify this inside GetNextState?
                        auto renderableState = payload->GetNextState<items::RenderableState>();
                        sceneComponent->AddState(*renderableState);
                        break;

                    }
                case items::AssetType::Text:
                    {
                        YAGET_ASSERT(false, "Need to implement text component handling!");

                        auto textState = payload->GetNextState<items::TextState>();
                        textState;

                        break;

                    }
                case items::AssetType::RenderPass:
                    {
                        auto renderPassState = payload->GetNextState<items::RenderPassState>();

                        Guid guid(renderPassState->mAssetGuid);
                        auto renderPassTag = mApp.VTS().FindTag(guid);

                        sceneComponent->mRenderPassTag = renderPassTag;
                        break;

                    }
                case items::AssetType::Camera:
                    {
                        auto cameraState = payload->GetNextState<items::CameraState>();
                        sceneComponent->AddCamera(*cameraState);
                        break;

                    }
                case items::AssetType::UI:
                    break;
                default:
                    YAGET_ASSERT(false, "Need to implement Entity handling for type: '%s'.", conv::ToString(fieldState->mAssetType).c_str());
                    break;
                }
            }
                
            using RenderEntity = comp::RowPolicy<yaget::render::RenderComponent*>;

            comp::ItemIds newFrameRenderIds = sceneComponent->GetRenderableIds();

            auto& coordinator = GetCS().GetCoordinator<RenderEntity>();
            auto oldFrameRenderIds = coordinator.GetItemIds<RenderEntity>();

            auto newIds = meta::get_difference(newFrameRenderIds, oldFrameRenderIds);
            auto deletedIds = meta::get_difference(oldFrameRenderIds, newFrameRenderIds);

            std::ranges::for_each(newIds, [this, sceneComponent, &vts](const auto& id)
            {
                if (auto renderableState = sceneComponent->FindState<items::RenderableState>(id))
                {
                    Guid guid(renderableState->mAssetGuid);
                    auto assetTag = mApp.VTS().FindTag(guid);
                    YLOG_CERROR("REND", assetTag.IsValid(), "Render Asset '%s' does not exist.", conv::ToString(guid).c_str());

                    GetCS().AddComponent<yaget::render::RenderComponent>(id, math3d::Matrix(renderableState->mMatrix), assetTag);
                }
            });

            std::ranges::for_each(deletedIds, [this](const auto& id)
            {
                GetCS().RemoveComponent<yaget::render::RenderComponent>(id);
            });

            Copy(sceneComponent, &mLastRenderSceneComponent);
        }
        else if (!mLastRenderSceneComponent.mBufferKeys.empty() || !mLastRenderSceneComponent.mCameras.empty())
        {
            Copy(&mLastRenderSceneComponent, sceneComponent);
        }
    }
}


//-------------------------------------------------------------------------------------------------
defensor::render::FrameStateClearSystem::FrameStateClearSystem(Messaging& messaging, Application& app, RenderCoordinatorSet& coordinatorSet)
    : GameSystem("FrameStateClearSystem", messaging, app, [this](auto&&... params) { OnUpdate(params...); }, coordinatorSet, true)
{
}


//-------------------------------------------------------------------------------------------------
void defensor::render::FrameStateClearSystem::OnUpdate(comp::Id_t id, const time::GameClock& /*gameClock*/, metrics::Channel& /*channel*/,
                                                       SceneComponent* sceneComponent)
{
    if (id == comp::GLOBAL_ID_MARKER)
    {
        sceneComponent->mRenderPassTag = {};
        sceneComponent->mEntitiesBuffer.Clear();
        sceneComponent->mBufferKeys.clear();
        sceneComponent->mCameras = {};
    }
}
