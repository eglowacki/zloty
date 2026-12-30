#include "Renders/FrameStateGatherSystem.h"

#include <VertexTypes.h>

#include "DefensorRenderTypes.h"
#include "Render/Pipeline/RenderGeometries.h"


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


                            //std::vector<uint32_t> indices;
                           // std::vector<DirectX::VertexPosition> vertices;

    void GenerateGeometryBuffer(const yaget::ui::widgets::Container* container, std::vector<DirectX::VertexPosition>& vertices, std::vector<uint32_t>& indices, uint32_t& baseIndexOffset)
    {
        math3d::Vector3 p0 = container->mBox.mMin;
        vertices.push_back(p0);

        math3d::Vector3 p1;
        p1.x = container->mBox.mMin.x;
        p1.y = container->mBox.mMax.y;
        p1.z = container->mBox.mMin.z;
        vertices.push_back(p1);

        math3d::Vector3 p2;
        p2.x = container->mBox.mMax.x;
        p2.y = container->mBox.mMax.y;
        p2.z = container->mBox.mMin.z;
        vertices.push_back(p2);

        math3d::Vector3 p3;
        p3.x = container->mBox.mMax.x;
        p3.y = container->mBox.mMin.y;
        p3.z = container->mBox.mMin.z;
        vertices.push_back(p3);

        uint32_t i0 = 0 + baseIndexOffset;
        uint32_t i1 = 1 + baseIndexOffset;
        uint32_t i2 = 2 + baseIndexOffset;
        uint32_t i3 = 0 + baseIndexOffset;
        uint32_t i4 = 2 + baseIndexOffset;
        uint32_t i5 = 3 + baseIndexOffset;
        std::vector ind{ i0, i1, i2, i3, i4, i5 };
        indices.append_range(ind);

        baseIndexOffset += 6;

        for (const auto& child : container->mChildren)
        {
            GenerateGeometryBuffer(&child, vertices, indices, baseIndexOffset);
        }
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
                    {
                        auto uiState = payload->GetNextState<items::UserDataState1024_t>();

                        ui::widgets::Container container1, container2;
                        bool isSame = container1 == container2;
                        isSame;

                        ui::widgets::Container container;
                        io::MessagingBuffer messaging(uiState->UserData());
                        ui::widgets::Deserialize(container, messaging);
                        if (container != ui::widgets::Container{})
                        {
                            std::vector<uint32_t> indices;
                            std::vector<DirectX::VertexPosition> vertices;

                            uint32_t baseIndexOffset = 0;
                            auto* currContainer = &container;

                            GenerateGeometryBuffer(currContainer, vertices, indices, baseIndexOffset);
                            auto vertexFormat = yaget::render::AssetCacheType::VertexPosition;
                            auto result = yaget::render::SerializeToBuffer(vertexFormat, vertices, indices, yaget::render::geom::Header::UpdateType::CpuUpload);
                        }

                        //auto* currContainer = &container;

                        //items::RenderableState entityState{ .mId = uiState->mId };

                        //math3d::GetMatrixAsFloats(math3d::Matrix::Identity, entityState.Matrix());
                        //constexpr auto guidSize = sizeof(Guid::DataBuffer);
                        //auto assetTag = io::Tag{};
                        //memcpy(entityState.mAssetGuid, assetTag.mGuid.bytes().data(), guidSize);

                        break;
                    }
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
