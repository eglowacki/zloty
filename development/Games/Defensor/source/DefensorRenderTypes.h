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

namespace defensor::render
{
    using namespace yaget;

    //--------------------------------------------------------------------------
    // used in entity scene composition for renderer. This is filled in
    // from game thread and consumed by render thread
    struct EntityState
    {
        enum class AssetType : uint8_t
        {
            Default,
            Text,
            RenderPass,
            Camera
        };

        enum class ValidFields : uint8_t
        {
            None        = 0,
            Matrix      = 1 << 0,
            AssetGuid   = 1 << 1,
            Name        = 1 << 2
        };

        void CopyName(const char* name)
        {
            [[maybe_unused]]auto result = strncpy_s(mName, sizeof(mName), name, _TRUNCATE);
            YLOG_CERROR("COMP", result == 0, "Failed to copy name into EntityState. Error code is: '%d'", result);
        }

        void CopyName(const std::string& name)
        {
            CopyName(name.c_str());
        }


        comp::Id_t mId = comp::INVALID_ID;
        AssetType mAssetType = AssetType::Default;
        float mMatrix[16] = {};
        unsigned char mAssetGuid[16] = {};
        char mName[32] = {};
    };  

    using EntityStates = std::vector<EntityState>;

    // NOTE(edgar): This is just a placeholder to show that we can serialize data from game thread into buffer 
    // and then consume it in render thread. We will need to fill this in with actual data and logic to serialize/deserialize
    inline size_t Serialize(const EntityState& entityState, io::BufferView& buffer)
    {
        auto dataSize = sizeof(entityState.mId);
        if (io::size_data(buffer) >= dataSize)
        {
            memcpy(io::cast_data<char>(buffer), &entityState.mId, dataSize);
        }
        return dataSize;
    }
    //--------------------------------------------------------------------------

}
