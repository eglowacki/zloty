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

                auto entityState = callback(itemId, row);

                ++(currentFrameState->mNumEntities);
                currentFrameState->AssureWriteSize(sizeof(entityState));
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
    void ExtractMatrix(const T* assetComponent, auto& entityState)
    {
        const auto matrix = assetComponent->Matrix();
        math3d::GetMatrixAsFloats(matrix, entityState.mMatrix);
    }

    //-------------------------------------------------------------------------------------------------
    template<typename T>
    concept AssetGuid = requires(T x) { T::mAssetTag; };

    //-------------------------------------------------------------------------------------------------
    template <AssetGuid T>   
    void ExtractGuid(const T* assetComponent, auto& entityState)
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
        auto currentFrameState = mMessaging.CreatePayload(mEntitiesUsedMemory);

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::Matrix | ValidFields::AssetGuid) comp::LocationComponent3, comp::MaterialComponent
        ProcessComponents<CoordinatorSet, comp::LocationComponent3, comp::MaterialComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [locationComponent, materialComponent] = row;

            render::items::RenderableState entityState{ .mId = comp::StripQualifiers(itemId) };

            ExtractMatrix(locationComponent, entityState);
            ExtractGuid(materialComponent, entityState);

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::Matrix) comp::LocationComponent3, comp::TextComponent
        ProcessComponents<CoordinatorSet, comp::LocationComponent3, comp::TextComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [locationComponent, textComponent] = row;
            
            render::items::TextState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::items::AssetType::Text };
            ExtractMatrix(locationComponent, entityState);

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::Matrix | ValidFields::Name) comp::CameraComponent
        ProcessComponents<CoordinatorSet, comp::CameraComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [cameraComponent] = row;
            
            render::items::CameraState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::items::AssetType::Camera };

            ExtractMatrix(cameraComponent, entityState);

            entityState.CopyName(cameraComponent->template GetValue<yaget::comp::db_camera::Name>());

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::AssetGuid) comp::RenderPassComponent
        ProcessComponents<CoordinatorSet, comp::RenderPassComponent>(mApp, currentFrameState, GetCS(), [&currentFrameState, &app = mApp](comp::Id_t itemId, const auto& row)
        {
            auto& [renderPassComponent] = row;

            render::items::RenderPassState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::items::AssetType::RenderPass };
            ExtractGuid(renderPassComponent, entityState);

            return entityState;
        });

        mEntitiesUsedMemory = io::size_data(currentFrameState->mBuffer);
        mMessaging.SetPayload(currentFrameState);
    }
}
