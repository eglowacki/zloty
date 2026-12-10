#include "Systems/FrameStateCollectorSystem.h"
#include "DefensorRenderTypes.h"


//-------------------------------------------------------------------------------------------------
namespace
{
    //-------------------------------------------------------------------------------------------------
    template <typename K>
    void ResolveAssetTag(auto assetComponent, const yaget::io::VirtualTransportSystem& vts)
    {
        using namespace yaget;

        if (!assetComponent->mAssetTag.IsValid())
        {
            assetComponent->mAssetTag = vts.GetTag(assetComponent->template GetValue<K>());
        }
    }

    //-------------------------------------------------------------------------------------------------
    template <typename CS, typename... Comps>
    void ProcessComponents(auto& app, auto& currentFrameState, CS& coordinatorSet, auto callback)
    {
        using namespace yaget;

        using RowPolicy = comp::RowPolicy<Comps*...>;
        constexpr size_t coordinatorIndex = comp::metatypes::coordinator_index_for_components<typename RowPolicy::Row, CS>;
        constexpr size_t entitySize = sizeof(defensor::render::EntityState);

        YAGET_ASSERT(coordinatorIndex != comp::metatypes::InvalidCoordinatorIndex, "No Coordinator for requested Components: '%s'.", 
            conv::Combine(comp::db::GetPolicyRowNames<typename RowPolicy::Row>(), ", ").c_str());

        if (coordinatorIndex != comp::metatypes::InvalidCoordinatorIndex)
        {
            auto& coordinator = coordinatorSet.template GetCoordinator<coordinatorIndex>();
            comp::ItemIds itemIds = coordinator.template GetItemIds<RowPolicy>();

            coordinator.template ForEach<RowPolicy>(itemIds, [&callback, &currentFrameState, &app](comp::Id_t itemId, const auto& row)
            {
                if constexpr (meta::element_type_in_tuple_v<comp::MaterialComponent, typename RowPolicy::Row>)
                {
                    auto assetComponent = std::get<comp::MaterialComponent*>(row);
                    ResolveAssetTag<comp::db_material::Section>(assetComponent, app.VTS());
                }
                else if constexpr (meta::element_type_in_tuple_v<comp::RenderPassComponent, typename RowPolicy::Row>)
                {
                    auto assetComponent = std::get<comp::RenderPassComponent*>(row);
                    ResolveAssetTag<comp::db_render_pass::Section>(assetComponent, app.VTS());
                }

                defensor::render::EntityState entityState = callback(itemId, row);

                ++(currentFrameState->mNumEntities);
                currentFrameState->AssureWriteSize(entitySize);
                currentFrameState->WriteDataChunk(&entityState, sizeof(entityState));

                return true;
            });
        }
    }

    //-------------------------------------------------------------------------------------------------
    template<typename T>
    concept AssetMatrix = requires(T x) { x.Matrix(); };

    //-------------------------------------------------------------------------------------------------
    template <AssetMatrix T>   
    void ExtractMatrix(const T* assetComponent, defensor::render::EntityState& entityState)
    {
        const auto matrix = assetComponent->Matrix();
        math3d::GetMatrixAsFloats(matrix, entityState.mMatrix);
    }

    //-------------------------------------------------------------------------------------------------
    template<typename T>
    concept AssetGuid = requires(T x) { T::mAssetTag; };

    //-------------------------------------------------------------------------------------------------
    template <AssetGuid T>   
    void ExtractGuid(const T* assetComponent, defensor::render::EntityState& entityState)
    {
        constexpr auto guidSize = sizeof(yaget::Guid::DataBuffer);
        memcpy(entityState.mAssetGuid, assetComponent->mAssetTag.mGuid.bytes().data(), guidSize);
    }

}


//-------------------------------------------------------------------------------------------------
defensor::game::FrameStateCollectorSystem::FrameStateCollectorSystem(Messaging& messaging, Application& app, GameCoordinatorSet& coordinatorSet)
    : GameSystem("FrameStateCollectorSystem", messaging, app, [this](auto&&... params) { OnUpdate(params...); }, coordinatorSet, true)
{
}


//-------------------------------------------------------------------------------------------------
void defensor::game::FrameStateCollectorSystem::OnUpdate(comp::Id_t id, const time::GameClock& /*gameClock*/, metrics::Channel& /*channel*/)
{
    if (id == comp::END_ID_MARKER)
    {
        constexpr size_t entitySize = sizeof(render::EntityState);
        auto currentFrameState = mMessaging.CreatePayload(entitySize * mUsedEntitiesNumber);

        //----------------------------------------------------------------------------------------------------------------------------------
        ProcessComponents<CoordinatorSet, comp::LocationComponent3, comp::MaterialComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [locationComponent, materialComponent] = row;

            render::EntityState entityState{ .mId = comp::StripQualifiers(itemId) };

            ExtractMatrix(locationComponent, entityState);
            ExtractGuid(materialComponent, entityState);

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        ProcessComponents<CoordinatorSet, comp::LocationComponent3, comp::TextComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [locationComponent, textComponent] = row;
            
            render::EntityState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::EntityState::AssetType::Text };
            ExtractMatrix(locationComponent, entityState);

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        ProcessComponents<CoordinatorSet, comp::CameraComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [cameraComponent] = row;
            
            render::EntityState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::EntityState::AssetType::Camera };
            ExtractMatrix(cameraComponent, entityState);

            entityState.CopyName(cameraComponent->template GetValue<yaget::comp::db_camera::Name>());

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        ProcessComponents<CoordinatorSet, comp::RenderPassComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [renderPassComponent] = row;
            
            render::EntityState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::EntityState::AssetType::RenderPass };
            ExtractGuid(renderPassComponent, entityState);

            return entityState;
        });

        mUsedEntitiesNumber = currentFrameState->mNumEntities;
        mMessaging.SetPayload(currentFrameState);
    }
}
