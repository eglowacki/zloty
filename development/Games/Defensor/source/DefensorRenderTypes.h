///////////////////////////////////////////////////////////////////////
// DefensorRenderTypes.h
//
//  Copyright 06/26/2024 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      Specific render types needed for Defensor game
//
//
//  #include "DefensorRenderTypes.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Components/ComponentTypes.h"
#include "Streams/Buffers.h"


namespace defensor::render::items
{
    using namespace yaget;

    //------------------------------------------------------------------------------------------------
    enum class ValidFields : uint16_t
    {
        None      = 0,
        Matrix    = 1 << 0,
        AssetGuid = 1 << 1,
        Name      = 1 << 2,
        User      = 1 << 3,
        User16    = 1 << 4,
        User32    = 1 << 5,
        User64    = 1 << 6,
        User128   = 1 << 7,
        User256   = 1 << 8,
        User512   = 1 << 9,
        User1024  = 1 << 10
    };

    //------------------------------------------------------------------------------------------------
    enum class AssetType : uint8_t
    {
        Default,
        Text,
        RenderPass,
        Camera,
        UI
    };


    //------------------------------------------------------------------------------------------------
    // Overload the bitwise OR operator for CarOptions
    constexpr ValidFields operator|(ValidFields lhs, ValidFields rhs)
    {
        return meta::ored(lhs, rhs);
    }


    //------------------------------------------------------------------------------------------------
    // Overload bitwise AND operator (and others like &, ^, ~, etc.)
    constexpr ValidFields operator&(ValidFields lhs, ValidFields rhs)
    {
        return meta::anded(lhs, rhs);
    }


    //------------------------------------------------------------------------------------------------
    // Matrix, Guid, Name
    template <ValidFields E, size_t Size = 0, size_t U = 0>
    struct State;

    #include "generated/RenderItemStates.h"

    //------------------------------------------------------------------------------------------------
    // Predefined State types
    using FieldsState = State<ValidFields::None>;
    using RenderableState = State<ValidFields::Matrix | ValidFields::AssetGuid>;
    using CameraState = State<ValidFields::Matrix | ValidFields::Name>;
    using TextState = State<ValidFields::Matrix>;
    using RenderPassState = State<ValidFields::AssetGuid>;


    //------------------------------------------------------------------------------------------------
    constexpr size_t GetUserDataMinMaxSize(size_t requestedSize)
    {
        if (requestedSize < 9)
        {
            return 9;
        }
        if (requestedSize > 1024)
        {
            return 1024;
        }

        return requestedSize;
    }

    //------------------------------------------------------------------------------------------------
    // sample: using UserDataState = items::UserDataState_t<items::RenderPassState::StateFields, 16>;
    template <ValidFields E, size_t Size>
    using UserDataState_t = State<E | ValidFields::User, std::bit_ceil(GetUserDataMinMaxSize(Size)), Size>;

    //------------------------------------------------------------------------------------------------
    template <ValidFields E, size_t Size> requires (Size < 1025)
    auto UserDataState(comp::Id_t id, AssetType assetType)
    {
        std::map<size_t, ValidFields> userSizes = {
            { 16, ValidFields::User16 }, { 32, ValidFields::User32 }, { 64, ValidFields::User64 }, { 128, ValidFields::User128 }, { 256, ValidFields::User256 },
            { 512, ValidFields::User512 }, { 1024, ValidFields::User1024 }
        };

        auto userDataState = UserDataState_t<E, Size>{ .mId = comp::StripQualifiers(id), .mAssetType = assetType };
        userDataState.mFields = userDataState.mFields | userSizes[UserDataState_t<E, Size>::DataSize];

        return userDataState;
    }

    using UserDataState1024_t =  UserDataState_t<ValidFields::User, 1024>;

    using MatrixGuiUserDataState1024_t =  UserDataState_t<ValidFields::Matrix | ValidFields::AssetGuid, 1024>;
    //using UserDataState1024_t =  UserDataState_t<ValidFields::User, 1024>;

}
