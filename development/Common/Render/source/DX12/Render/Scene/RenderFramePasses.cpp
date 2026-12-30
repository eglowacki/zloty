#include "Render/Scene/RenderFramePasses.h"
#include "Render/Scene/RenderScenePass.h"


namespace
{
    //-------------------------------------------------------------------------------------------------
    void ResolveFramePasses(const yaget::render::scene::FramePassesSetup& framePassesSetup, yaget::render::scene::FramePasses& framePasses, const yaget::io::Tag& /*tag*/, yaget::io::VirtualTransportSystem& vts)
    {
        using namespace yaget;
        
        framePasses.mTags = framePassesSetup.mNames | std::views::transform([&vts](const auto& element)
        {
            return vts.GetTag(yaget::io::VirtualTransportSystem::Section{ element });
        }) | std::ranges::to<io::Tags>();
    }

    //-------------------------------------------------------------------------------------------------
    void BindFramePassesSetup(sol::state& scriptState, const char* additionalNamespace)
    {
        using namespace yaget;

        auto yaget_lua_env = scriptState["yaget"].get_or_create<sol::table>();
        if (additionalNamespace)
        {
            yaget_lua_env = yaget_lua_env[additionalNamespace].get_or_create<sol::table>();
        }

        yaget_lua_env.new_usertype<render::scene::FramePassesSetup>("FramePassesSetup",
            "Names", &render::scene::FramePassesSetup::mNames);
    }

}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::FramePassesStorage::FramePassesStorage(yaget::script::ScriptMappings& scriptMappings, yaget::io::VirtualTransportSystem& vts)
    : io::AssetStorage<FramePasses, FramePassesSetup>(scriptMappings, "FramePasses", ResolveFramePasses, vts)
{
    BindFramePassesSetup(*scriptMappings.mScriptState, "render");}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::FramePassesStorage::~FramePassesStorage() = default;
