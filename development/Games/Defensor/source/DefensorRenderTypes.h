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

//#include <variant>
#include <algorithm>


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
        Camera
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
    struct NameField
    {
    protected:
        static void CopyNameField(const char* fromName, char* toName, size_t fromSize)
        {
            [[maybe_unused]] auto result = strncpy_s(toName, fromSize, fromName, _TRUNCATE);
            YLOG_CERROR("COMP", result == 0, std::format("Failed to copy name: '{}' into EntityState. Error code is: '{}'", fromName, result).c_str());
        }
    };

    //------------------------------------------------------------------------------------------------
    struct UserDataField
    {
        io::BufferView GetUserData(size_t userDataSize)
        {
            auto* ptr = reinterpret_cast<uint8_t*>(this + 1);
            return { ptr, userDataSize };
        }
    };

    //------------------------------------------------------------------------------------------------
    // Matrix, Guid, Name
    template <ValidFields E, size_t Size = 0, size_t U = 0>
    struct State;

    //------------------------------------------------------------------------------------------------
    // 0 0 0
    template <>
    struct State<ValidFields::None>
    {
        constexpr static auto StateFields{ ValidFields::None };

        ValidFields mFields{};
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
    };

    //------------------------------------------------------------------------------------------------
    // 1 0 0
    template <>
    struct State<ValidFields::Matrix>
    {
        constexpr static auto StateFields{ ValidFields::Matrix };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
    };

    template <size_t Size, size_t U>
    struct UserDataStateInfo
    {
        constexpr static size_t DataSize{ Size };
        constexpr static size_t ViewSize{ U };
    };

    //------------------------------------------------------------------------------------------------
    // 1 0 0 1
    template <size_t Size, size_t U>
    struct State<ValidFields::Matrix | ValidFields::User, Size, U> : UserDataStateInfo<Size, U>
    {
        constexpr static ValidFields StateFields{ ValidFields::Matrix | ValidFields::User };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};
        uint8_t mUserData[Size] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
        io::BufferView UserData() { return io::BufferView{ mUserData, U }; }
    };

    //------------------------------------------------------------------------------------------------
    // 0 1 0
    template <>
    struct State<ValidFields::AssetGuid>
    {
        constexpr static auto StateFields{ ValidFields::AssetGuid };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        unsigned char mAssetGuid[16] = {};
    };

    //------------------------------------------------------------------------------------------------
    // 0 1 0 1
    template <size_t Size, size_t U>
    struct State<ValidFields::AssetGuid | ValidFields::User, Size, U> : UserDataStateInfo<Size, U>
    {
        constexpr static ValidFields StateFields{ ValidFields::AssetGuid | ValidFields::User };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        unsigned char mAssetGuid[16] = {};
        uint8_t mUserData[Size] = {};

        io::BufferView UserData() { return io::BufferView{ mUserData, U }; }
    };

    //------------------------------------------------------------------------------------------------
    // 0 0 1
    template <>
    struct State<ValidFields::Name> : NameField
    {
        constexpr static auto StateFields{ ValidFields::Name };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        char mName[32] = {};

        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

    //------------------------------------------------------------------------------------------------
    // 0 0 1 1
    template <size_t Size, size_t U>
    struct State<ValidFields::Name | ValidFields::User, Size, U> : UserDataStateInfo<Size, U>, NameField
    {
        constexpr static ValidFields StateFields{ ValidFields::Name | ValidFields::User };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        char mName[32] = {};
        uint8_t mUserData[Size] = {};

        io::BufferView UserData() { return io::BufferView{ mUserData, U }; }
        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

    //------------------------------------------------------------------------------------------------
    // 1 1 0
    template <>
    struct State<ValidFields::Matrix | ValidFields::AssetGuid>
    {
        constexpr static ValidFields StateFields{ ValidFields::Matrix | ValidFields::AssetGuid };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};
        unsigned char mAssetGuid[16] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
    };

    //------------------------------------------------------------------------------------------------
    // 1 1 0 1
    template <size_t Size, size_t U>
    struct State<ValidFields::Matrix | ValidFields::AssetGuid | ValidFields::User, Size, U> : UserDataStateInfo<Size, U>
    {
        constexpr static ValidFields StateFields{ ValidFields::Matrix | ValidFields::AssetGuid | ValidFields::User };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};
        unsigned char mAssetGuid[16] = {};
        uint8_t mUserData[Size] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
        io::BufferView UserData() { return io::BufferView{ mUserData, U }; }
    };

    //------------------------------------------------------------------------------------------------
    // 1 0 1
    template <>
    struct State<ValidFields::Matrix | ValidFields::Name> : NameField
    {
        constexpr static ValidFields StateFields{ ValidFields::Matrix | ValidFields::Name };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};
        char mName[32] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

    //------------------------------------------------------------------------------------------------
    // 1 0 1 1
    template <size_t Size, size_t U>
    struct State<ValidFields::Matrix | ValidFields::Name | ValidFields::User, Size, U> : UserDataStateInfo<Size, U>, NameField
    {
        constexpr static ValidFields StateFields{ ValidFields::Matrix | ValidFields::Name | ValidFields::User };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};
        char mName[32] = {};
        uint8_t mUserData[Size] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
        io::BufferView UserData() { return io::BufferView{ mUserData, U }; }
        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

    //------------------------------------------------------------------------------------------------
    // 1 1 1
    template <>
    struct State<ValidFields::Matrix | ValidFields::AssetGuid | ValidFields::Name> : NameField
    {
        constexpr static ValidFields StateFields{ ValidFields::Matrix | ValidFields::AssetGuid | ValidFields::Name };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};
        unsigned char mAssetGuid[16] = {};
        char mName[32] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

    //------------------------------------------------------------------------------------------------
    // 1 1 1 1
    template <size_t Size, size_t U>
    struct State<ValidFields::Matrix | ValidFields::AssetGuid | ValidFields::Name | ValidFields::User, Size, U> : UserDataStateInfo<Size, U>, NameField
    {
        constexpr static ValidFields StateFields{ ValidFields::Matrix | ValidFields::AssetGuid | ValidFields::Name | ValidFields::User };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        float mMatrix[16] = {};
        unsigned char mAssetGuid[16] = {};
        char mName[32] = {};
        uint8_t mUserData[Size] = {};

        float* Matrix() { return mMatrix; }
        const float* Matrix() const { return mMatrix; }
        io::BufferView UserData() { return io::BufferView{ mUserData, U }; }
        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

    //------------------------------------------------------------------------------------------------
    // 0 1 1
    template <>
    struct State<ValidFields::AssetGuid | ValidFields::Name> : NameField
    {
        constexpr static ValidFields StateFields{ ValidFields::AssetGuid | ValidFields::Name };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        unsigned char mAssetGuid[16] = {};
        char mName[32] = {};

        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

    //------------------------------------------------------------------------------------------------
    // 0 1 1 1
    template <size_t Size, size_t U>
    struct State<ValidFields::AssetGuid | ValidFields::Name | ValidFields::User, Size, U> : UserDataStateInfo<Size, U>, NameField
    {
        constexpr static ValidFields StateFields{ ValidFields::AssetGuid | ValidFields::Name | ValidFields::User };

        ValidFields mFields = StateFields;
        AssetType mAssetType = AssetType::Default;
        comp::Id_t mId = comp::INVALID_ID;
        unsigned char mAssetGuid[16] = {};
        char mName[32] = {};
        uint8_t mUserData[Size] = {};

        io::BufferView UserData() { return io::BufferView{ mUserData, U }; }
        void CopyName(const std::string& fromName) { CopyNameField(fromName.c_str(), mName, sizeof(mName)); }
    };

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
}
