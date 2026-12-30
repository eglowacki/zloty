/////////////////////////////////////////////////////////////////////////
// RenderFramePasses.h


//  Copyright 12/5/2026 Edgar Glowacki.
//
// NOTES:
//      Provides facility to construct render passes 
//      from multiple scene passes and render them in order.
//      
//
// #include "Render/Scene/RenderFramePasses.h"
//
/////////////////////////////////////////////////////////////////////////
//! \file

#pragma once

#include "Render/RenderCore.h"
#include "GameSystem/AssetStorage.h"


namespace yaget::render::scene
{
    //-------------------------------------------------------------------------------------------------
    struct FramePasses
    {
        io::Tags mTags;
    };

    //-------------------------------------------------------------------------------------------------
    struct FramePassesSetup
    {
        Strings mNames;

        auto operator<=>(const FramePassesSetup&) const = default;
    };


    //-------------------------------------------------------------------------------------------------
    class FramePassesStorage : public io::AssetStorage<FramePasses, FramePassesSetup>
    {
    public:
        FramePassesStorage(script::ScriptMappings& scriptMappings, io::VirtualTransportSystem& vts);
        ~FramePassesStorage();
    };

}