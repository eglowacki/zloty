#include "Render/Scene/RenderScenePass.h"


namespace
{
    void ResolveScenePass(const yaget::render::scene::ScenePassSetup& scenePassSetup, yaget::render::scene::ScenePass& scenePass, const yaget::io::Tag& /*tag*/, yaget::io::VirtualTransportSystem& vts)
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

        yaget_lua_env.new_usertype<render::scene::ScenePassSetup>("ScenePassSetup",
            "Name", &render::scene::ScenePassSetup::mName,
            "RenderTarget", &render::scene::ScenePassSetup::mRenderTarget,
            "SceneItems", &render::scene::ScenePassSetup::mSceneItems,
            "ColorClear", &render::scene::ScenePassSetup::mColorClear,
            "DepthStencilClear", &render::scene::ScenePassSetup::mDepthStencilClear);
    }

}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::ScenePassStorage::ScenePassStorage(script::ScriptMappings& scriptMappings, yaget::io::VirtualTransportSystem& vts)
    : io::AssetStorage<ScenePass, ScenePassSetup>(scriptMappings, "ScenePass", ResolveScenePass, vts)
{
    BindScenePassSetup(*scriptMappings.mScriptState, "render");
}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::ScenePassStorage::~ScenePassStorage() = default;
