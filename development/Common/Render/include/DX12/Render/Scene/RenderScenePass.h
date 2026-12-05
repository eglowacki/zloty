/////////////////////////////////////////////////////////////////////////
// RenderScenePass.h
//
//  Copyright 12/4/2026 Edgar Glowacki.
//
// NOTES:
//      This represents oner render scene pass data,
//      which is used in RenderScenePass to execute rendering of scene items.
//      
//
// #include "Render/Scene/RenderScenePass.h"
//
/////////////////////////////////////////////////////////////////////////
//! \file

#pragma once

#include "Render/RenderCore.h"
#include "GameSystem/AssetStorage.h"


namespace yaget::render::scene
{
    struct ScenePass
    {
        std::string mName;
        io::Tag mRenderTarget;
        io::Tags mSceneItems; 
        bool mColorClear = false;
        bool mDepthStencilClear = false;
    };

    //-------------------------------------------------------------------------------------------------
    struct ScenePassSetup
    {
        std::string mName;
        std::string mRenderTarget;
        yaget::Strings mSceneItems; 
        bool mColorClear = false;
        bool mDepthStencilClear = false;

        auto operator<=>(const ScenePassSetup&) const = default;
    };


    //-------------------------------------------------------------------------------------------------
    class ScenePassStorage : public io::AssetStorage<ScenePass, ScenePassSetup>
    {
    public:
        ScenePassStorage(script::ScriptMappings& scriptMappings, io::VirtualTransportSystem& vts);
        ~ScenePassStorage();
    };
    
}
