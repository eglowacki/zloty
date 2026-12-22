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
        math3d::GetMatrixAsFloats(matrix, entityState.Matrix());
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

    //void SetName(const std::string& fromName, char* toName, size_t toSize)
    //{
    //    [[maybe_unused]] auto result = strncpy_s(toName, toSize, fromName.c_str(), _TRUNCATE);
    //    YLOG_CERROR("COMP", result == 0, std::format("Failed to copy name: '{}' into EntityState. Error code is: '{}'", fromName, result).c_str());
    //}

    void Serialize(const yaget::ui::widgets::Container& container, yaget::io::MessagingBuffer& messaging)
    {
        using namespace yaget;

        constexpr auto containerSize = ui::widgets::Container::Sizeof;
        messaging.AssureWriteSize(containerSize);

        messaging.WriteText(container.mDebugName.c_str(), 32);
        messaging.WriteDataChunk(&container.mBox, sizeof(container.mBox));

        auto numChildren = container.mChildren.size();
        messaging.WriteDataChunk(&numChildren, sizeof(numChildren));
        for (const auto& child : container.mChildren)
        {
            Serialize(child, messaging);
        }
    }


    void Deserialize(yaget::ui::widgets::Container& container, const yaget::io::MessagingBuffer& messaging)
    {
        using namespace yaget;

        if (io::size_data(messaging.mBuffer) >= ui::widgets::Container::Sizeof)
        {
            container.mDebugName = messaging.ReadText(ui::widgets::Container::NameSizeof);
            container.mBox = *messaging.GetNextState<math::Box>();

            auto numChildren = *messaging.GetNextState<size_t>();
            for (auto i = 0; i < numChildren; ++i)
            {
                container.mChildren.push_back({});
                Deserialize(container.mChildren.back(), messaging);
            }
        }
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
        ProcessComponents<CoordinatorSet, comp::LocationComponent3, comp::MaterialComponent>(mApp, currentFrameState, GetCS(), [](comp::Id_t itemId, const auto& row)
        {
            auto& [locationComponent, materialComponent] = row;

            render::items::RenderableState entityState{ .mId = comp::StripQualifiers(itemId) };

            ExtractMatrix(locationComponent, entityState);
            ExtractGuid(materialComponent, entityState);

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::Matrix) comp::LocationComponent3, comp::TextComponent
        ProcessComponents<CoordinatorSet, comp::LocationComponent3, comp::TextComponent>(mApp, currentFrameState, GetCS(), [](comp::Id_t itemId, const auto& row)
        {
            auto& [locationComponent, textComponent] = row;
            
            render::items::TextState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::items::AssetType::Text };
            ExtractMatrix(locationComponent, entityState);

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::Matrix | ValidFields::Name) comp::CameraComponent
        ProcessComponents<CoordinatorSet, comp::CameraComponent>(mApp, currentFrameState, GetCS(), [](comp::Id_t itemId, const auto& row)
        {
            auto& [cameraComponent] = row;
            
            render::items::CameraState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::items::AssetType::Camera };

            ExtractMatrix(cameraComponent, entityState);
            entityState.SetName(cameraComponent->template GetValue<yaget::comp::db_camera::Name>());

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::AssetGuid) comp::RenderPassComponent
        ProcessComponents<CoordinatorSet, comp::RenderPassComponent>(mApp, currentFrameState, GetCS(), [](comp::Id_t itemId, const auto& row)
        {
            auto& [renderPassComponent] = row;

            render::items::RenderPassState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::items::AssetType::RenderPass };
            ExtractGuid(renderPassComponent, entityState);

            return entityState;
        });

        //----------------------------------------------------------------------------------------------------------------------------------
        // (ValidFields::UserData) comp::MenuScreenComponent
        ProcessComponents<CoordinatorSet, comp::MenuScreenComponent>(mApp, currentFrameState, GetCS(), [](comp::Id_t itemId, const auto& row)
        {
            auto& [menuScreenComponent] = row;
            io::MessagingBuffer messaging;

            if (auto rootContainer = std::move(menuScreenComponent->mRootContainer))
            {
                Serialize(*rootContainer, messaging);

                messaging.Shrink();
                auto size = io::size_data(messaging.mBuffer);
                size;

                //if (size < 16)
                //{
                //    auto entityState = render::items::UserDataState<render::items::ValidFields::User, 16>(itemId, render::items::AssetType::UI);
                //    std::memcpy(entityState.mUserData, cast_data<const char>(messaging.mBuffer), size_data(messaging.mBuffer));
                //    return entityState;
                //}
                //else if (size < 32)
                //{
                //    auto entityState = render::items::UserDataState<render::items::ValidFields::User, 32>(itemId, render::items::AssetType::UI);
                //    std::memcpy(entityState.mUserData, cast_data<const char>(messaging.mBuffer), size_data(messaging.mBuffer));
                //    return entityState;
                //}
                //else if (size < 64)
                //{
                //    auto entityState = render::items::UserDataState<render::items::ValidFields::User, 64>(itemId, render::items::AssetType::UI);
                //    std::memcpy(entityState.mUserData, cast_data<const char>(messaging.mBuffer), size_data(messaging.mBuffer));
                //    return entityState;
                //}
                //else if (size < 128)
                //{
                //    auto entityState = render::items::UserDataState<render::items::ValidFields::User, 128>(itemId, render::items::AssetType::UI);
                //    std::memcpy(entityState.mUserData, cast_data<const char>(messaging.mBuffer), size_data(messaging.mBuffer));
                //    return entityState;
                //}
                //else if (size < 512)
                //{
                //    auto entityState = render::items::UserDataState<render::items::ValidFields::User, 512>(itemId, render::items::AssetType::UI);
                //    std::memcpy(entityState.mUserData, cast_data<const char>(messaging.mBuffer), size_data(messaging.mBuffer));
                //    return entityState;
                //}
                //else if (size < 1024)
                //{
                //    auto entityState = render::items::UserDataState<render::items::ValidFields::User, 1024>(itemId, render::items::AssetType::UI);
                //    std::memcpy(entityState.mUserData, cast_data<const char>(messaging.mBuffer), size_data(messaging.mBuffer));
                //    return entityState;
                //}
            }

            //messaging.Clear();
            //ui::widgets::Container copyContainer;
            //Deserialize(copyContainer, messaging);

            //render::items::RenderPassState entityState{ .mId = comp::StripQualifiers(itemId), .mAssetType = render::items::AssetType::RenderPass };
            //ExtractGuid(renderPassComponent, entityState);

            auto entityState = render::items::UserDataState<render::items::ValidFields::User, 512>(itemId, render::items::AssetType::UI);

            return entityState;
        });


        mEntitiesUsedMemory = io::size_data(currentFrameState->mBuffer);
        mMessaging.SetPayload(currentFrameState);
    }
}
