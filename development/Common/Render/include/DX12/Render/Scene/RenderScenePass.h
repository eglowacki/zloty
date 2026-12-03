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
    struct ScenePass
    {
        std::string mName;
        io::Tag mRenderTarget;
        io::Tags mSceneItems; 
        bool mColorClear = false;
        bool mDepthStencilClear = false;
    };

    //-------------------------------------------------------------------------------------------------
    class ScenePassStorage
    {
    public:
        ScenePassStorage(ScriptMappings& scriptMappings, io::VirtualTransportSystem& vts);
        ~ScenePassStorage();

        ScenePass* GetScenePass(const io::Tag& tag);
        std::vector<ScenePass*> GetScenePasses(const io::Tags& tags, comp::gs::mt::InitCounter* counter);

        void Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter);

    private:
        ScriptMappings& mScriptMappings;
        io::VirtualTransportSystem& mVTS;

        using ScenePasses = std::map<io::Tag, ScenePass>;
        ScenePasses mScenePasses;

        mutable std::shared_mutex mMutex;
    };
    
}
