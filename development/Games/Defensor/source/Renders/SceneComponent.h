///////////////////////////////////////////////////////////////////////
// SceneComponent.h
//
//  Copyright 6/23/2025 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//
//
//  #include "Renders/SceneComponent.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Components/Component.h"
#include "DefensorRenderTypes.h"

namespace defensor::render
{
    using namespace yaget;

    class SceneComponent : public comp::BaseComponent<comp::GlobalPoolSize>
    {
    public:
        SceneComponent(comp::Id_t id);

        comp::ItemIds GetRenderableIds() const;

        void AddState(const auto& newState)
        {
            const auto offset = mEntitiesBuffer.mWriteOffset;
            mEntitiesBuffer.AssureWriteSize(sizeof(newState));
            mEntitiesBuffer.WriteDataChunk(&newState, sizeof(newState));
            mBufferKeys.insert({ newState.mId, offset });
        }

        void AddCamera(const auto& newState)
        {
            mCameras.push_back(newState);
        }

        template <typename T>
        const T* FindState(comp::Id_t id) const
        {
            auto it = mBufferKeys.find(id);
            if (it != mBufferKeys.end())
            {
                auto offset = it->second;

                const auto entity = mEntitiesBuffer.GetPtr<T>(offset);
                if (entity->mFields == T::StateFields)
                {
                    return entity;
                }
            }

            return nullptr;
        }

        io::Tag mRenderPassTag;

        io::MessagingBuffer mEntitiesBuffer;
        // this contains mapping between item id and where in mEntitiesBuffer offset entity resides
        using BufferKeys = std::map<comp::Id_t, size_t>;
        BufferKeys mBufferKeys;

        using CameraStates = std::vector<items::CameraState>;
        CameraStates mCameras;
    };

}
