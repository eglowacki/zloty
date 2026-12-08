//////////////////////////////////////////////////////////////////////
// RenderPassComponent.h
//
//  Copyright 11/15/2026 Edgar Glowacki
//
//  Maintained by: Edgar
//
//  NOTES:
//      Used to mark component as render pass, so that RenderSystem can find it and execute it.
//
//
//  #include "Components/RenderPassComponent.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Component.h"
#include "Components/PersistentObserverComponent.h"
#include "VTS/VirtualTransportSystem.h"


namespace yaget::comp
{
    namespace db_render_pass
    {
        struct Section { using Types = io::VirtualTransportSystem::Section; };

        using ValueTypes = std::tuple<Section>;
    }

    class RenderPassComponent : public db::PersistentBaseComponent<db_render_pass::ValueTypes>
    {
    public:
        RenderPassComponent(Id_t id, const db_render_pass::Section::Types& passSection)
            : PersistentBaseComponent(id, std::tie(passSection))
        {}

        io::Tag mAssetTag;
    };

}
