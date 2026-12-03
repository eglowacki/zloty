/////////////////////////////////////////////////////////////////////////
// RenderScenePass.h
//
//  Copyright SwapChain.h Edgar Glowacki.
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
#include "Components/GameSystem.h"


namespace yaget::render
{
    class ScenePass
    {
    public:
        ScenePass();
        ~ScenePass();

    };

    //-------------------------------------------------------------------------------------------------
    class ScenePassStorage
    {
    public:
        ScenePassStorage(ScriptMappings& scriptMappings, io::VirtualTransportSystem& vts);
        ~ScenePassStorage();

        ScenePass* GetScenePass(const io::Tag& tag);

        void Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter);

    private:
        ScriptMappings& mScriptMappings;
        io::VirtualTransportSystem& mVTS;
    };
    
}
