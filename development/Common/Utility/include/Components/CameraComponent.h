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

#include "Components/PersistentBaseComponent.h"


namespace yaget::comp
{

    namespace db_camera
    {
        struct Name { using Types = std::string; };
        struct Position { using Types = math3d::Vector3; };
        struct Target { using Types = math3d::Vector3; };
        struct Up { using Types = math3d::Vector3; };

        using ValueTypes = std::tuple<Name, Position, Target, Up>;
    }

    class CameraComponent : public db::PersistentBaseComponent<db_camera::ValueTypes>
    {
    public:
        CameraComponent(Id_t id, const db_camera::Name::Types& name, const db_camera::Position::Types& position, const db_camera::Target::Types& target, const db_camera::Up::Types& up)
            : PersistentBaseComponent(id, std::tie(name, position, target, up))
        {}

        math3d::Matrix Matrix() const
        {
            return math3d::Matrix::CreateLookAt(GetValue<db_camera::Position>(), GetValue<db_camera::Target>(), GetValue<db_camera::Up>());
        }
    };

} // namespace yaget::comp
