#include "Render/Scene/RenderScenePass.h"


namespace
{
    void ResolveScenePass(const yaget::render::ScenePassSetup& scenePassSetup, yaget::render::ScenePass& scenePass, yaget::io::VirtualTransportSystem& vts)
    {
        using namespace yaget;

        scenePass.mName = scenePassSetup.mName;
        scenePass.mRenderTarget = vts.GetTag(yaget::io::VirtualTransportSystem::Section{ scenePassSetup.mRenderTarget });

        scenePass.mSceneItems = scenePassSetup.mSceneItems | std::views::transform([&vts](const auto& element)
        {
            return vts.GetTag(yaget::io::VirtualTransportSystem::Section{ element });
        }) | std::ranges::to<io::Tags>();

        scenePass.mColorClear = scenePassSetup.mColorClear;
        scenePass.mDepthStencilClear = scenePassSetup.mDepthStencilClear;
    }


    //-------------------------------------------------------------------------------------------------
    void BindScenePassSetup(sol::state& scriptState, const char* additionalNamespace)
    {
        using namespace yaget;

        auto yaget_lua_env = scriptState["yaget"].get_or_create<sol::table>();
        if (additionalNamespace)
        {
            yaget_lua_env = yaget_lua_env[additionalNamespace].get_or_create<sol::table>();
        }

        yaget_lua_env.new_usertype<render::ScenePassSetup>("ScenePassSetup",
            "Name", &render::ScenePassSetup::mName,
            "RenderTarget", &render::ScenePassSetup::mRenderTarget,
            "SceneItems", &render::ScenePassSetup::mSceneItems,
            "ColorClear", &render::ScenePassSetup::mColorClear,
            "DepthStencilClear", &render::ScenePassSetup::mDepthStencilClear);
    }

}


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePassStorage::ScenePassStorage(script::ScriptMappings& scriptMappings, io::VirtualTransportSystem& vts)
    : io::AssetStorage<ScenePass, ScenePassSetup>(scriptMappings, "ScenePass", [](const auto& setup, auto& asset, const auto& /*tag*/, auto& vts)
    {
        ResolveScenePass(setup, asset, vts);
    }, vts)
{
    BindScenePassSetup(*scriptMappings.mScriptState, "render");
}


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePassStorage::~ScenePassStorage() = default;
