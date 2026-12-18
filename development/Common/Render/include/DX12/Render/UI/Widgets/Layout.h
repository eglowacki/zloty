///////////////////////////////////////////////////////////////////////
// Layout.h
//
//  Copyright 01/11/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//
//  #include "Render/UI/Widgets/Layout.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Render/RenderCore.h"


namespace yaget::render::ui
{
    namespace widgets
    {
        struct Container
        {
            // NOTE(eg) this is only for debug purpose
            std::string mDebugName;

            math::Box mBox{};

            using Children = std::vector<Container>;
            Children mChildren;
        };

        struct Layout
        {
            enum class Orient
            {
                Vertical,
                Horizontal
            };

            Orient mOrient{ Orient::Vertical };
            Container* mContainer{};
        };

    }

}
