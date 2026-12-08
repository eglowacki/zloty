//////////////////////////////////////////////////////////////////////
// CameraComponent.h
//
//  Copyright 12/8/2026 Edgar Glowacki
//
//  Maintained by: Edgar
//
//  NOTES:
//      Provides camera component for items/entities.
//
//  #include "Components/CameraComponent.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Components/PersistentObserverComponent.h"


namespace yaget::comp
{

    namespace db_camera
    {
        struct Name { using Types = std::string; };

        using ValueTypes = std::tuple<Name>;
    }

    class CameraComponent : public db::PersistentObserverComponent<db_camera::ValueTypes>
    {
    public:
        CameraComponent(Id_t id, const db_camera::Name::Types& name)
            : PersistentObserverComponent(id, std::tie(name))
        {}
    };

} // namespace yaget::comp
