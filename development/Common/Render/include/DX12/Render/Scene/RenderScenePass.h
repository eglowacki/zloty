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
    enum class ProjectionType { None, Orthographic, OrthographicOffCenter, PerspectiveFOV, Perspective, PerspectiveOffCenter };

    struct ScenePass
    {
        std::string mName;
        uint32_t mRenderSortPass{};
        io::Tag mRenderTarget;
        io::Tags mDesignatedSceneItems; 
        bool mColorClear = false;
        bool mDepthStencilClear = false;
        math3d::Matrix mProjectionMatrix = math3d::Matrix::Identity;
    };

    //-------------------------------------------------------------------------------------------------
    struct ScenePassSetup
    {
        std::string mName;
        uint32_t mRenderSortPass{};
        std::string mRenderTarget;
        yaget::Strings mDesignatedSceneItems; 
        bool mColorClear = false;
        bool mDepthStencilClear = false;
        math3d::Matrix mProjectionMatrix = math3d::Matrix::Identity;

        void SetProjection(ProjectionType type, sol::variadic_args va, sol::this_state s);

        bool operator == (const ScenePassSetup&) const = default;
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
