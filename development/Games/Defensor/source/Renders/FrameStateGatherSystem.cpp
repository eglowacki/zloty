#include "Renders/FrameStateGatherSystem.h"
#include "DefensorRenderTypes.h"


//-------------------------------------------------------------------------------------------------
defensor::render::FrameStateGatherSystem::FrameStateGatherSystem(Messaging& messaging, Application& app, RenderCoordinatorSet& coordinatorSet)
    : RenderSystemApp("FrameStateGatherSystem", messaging, app, [this](auto&&... params) { OnUpdate(params...); }, coordinatorSet, true)
{
}


//-------------------------------------------------------------------------------------------------
void defensor::render::FrameStateGatherSystem::OnUpdate(comp::Id_t id, const time::GameClock& /*gameClock*/, metrics::Channel& /*channel*/,
                                                        SceneComponent* sceneComponent)
{
    if (id == comp::GLOBAL_ID_MARKER)
    {
        //EntityState blankState;
        //math3d::GetMatrixAsFloats(math3d::Matrix::Identity, blankState.mMatrix);
        sceneComponent->mCameras = {};

        if (auto payload = mMessaging.ConsumePayload())
        {
            auto& vts = mApp.VTS();

            auto entityState = io::cast_data<EntityState>(payload->mBuffer);
            for (auto i = 0; i < payload->mNumEntities; ++i)
            {
                switch (entityState->mAssetType)
                {
                    case EntityState::AssetType::Default:
                        sceneComponent->mEntities.push_back(*entityState);
                        break;
                    case EntityState::AssetType::Text:
                        YAGET_ASSERT(false, "Need to implement text component handling!");
                        break;
                    case EntityState::AssetType::RenderPass:
                    {
                        Guid guid(entityState->mAssetGuid);
                        auto renderPassTag = mApp.VTS().FindTag(guid);

                        sceneComponent->mRenderPassTag = renderPassTag;
                        break;
                    }
                    case EntityState::AssetType::Camera:
                        sceneComponent->mCameras.push_back(*entityState);
                        break;
                    default:
                        YAGET_ASSERT(false, "Need to implement Entity handling for type: '%s'.", conv::ToString(entityState->mAssetType).c_str());
                        break;
                }

                entityState++;
            }

            using RenderEntity = comp::RowPolicy<yaget::render::RenderComponent*>;

            comp::ItemIds newFrameRenderIds = sceneComponent->mEntities | std::views::transform([](const auto& e)
            {
                return e.mId;
            }) | std::ranges::to<std::set>();

            auto& coordinator = GetCS().GetCoordinator<RenderEntity>();
            auto oldFrameRenderIds = coordinator.GetItemIds<RenderEntity>();

            comp::ItemIds newIds, deletedIds;
            std::ranges::set_difference(newFrameRenderIds, oldFrameRenderIds, std::inserter(newIds, newIds.end()));
            std::ranges::set_difference(oldFrameRenderIds, newFrameRenderIds, std::inserter(deletedIds, deletedIds.end()));

            auto& device = GetDevice();
            const auto& adapter = device.GetAdapter();
            std::ranges::for_each(newIds, [this, sceneComponent, &adapter, &vts](const auto& id)
            {
                auto data = sceneComponent->FindState(id);
                Guid guid(data->mAssetGuid);
                auto assetTag = mApp.VTS().FindTag(guid);
                YLOG_CERROR("REND", assetTag.IsValid(), "Render Asset '%s' does not exist.", conv::ToString(guid).c_str());

                GetCS().AddComponent<yaget::render::RenderComponent>(id, math3d::Matrix(data->mMatrix), assetTag);
            });

            std::ranges::for_each(deletedIds, [this](const auto& id)
            {
                GetCS().RemoveComponent<yaget::render::RenderComponent>(id);
            });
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
        sceneComponent->mEntities = {};
    }
}
