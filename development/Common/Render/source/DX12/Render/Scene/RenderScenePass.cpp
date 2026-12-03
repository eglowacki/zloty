#include "Render/Scene/RenderScenePass.h"


namespace
{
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

    void ResolveScenePass(const ScenePassSetup& scenePassSetup, yaget::render::ScenePass& scenePass, yaget::io::VirtualTransportSystem& vts)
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

        yaget_lua_env.new_usertype<ScenePassSetup>("ScenePassSetup",
            "Name", &ScenePassSetup::mName,
            "RenderTarget", &ScenePassSetup::mRenderTarget,
            "SceneItems", &ScenePassSetup::mSceneItems,
            "ColorClear", &ScenePassSetup::mColorClear,
            "DepthStencilClear", &ScenePassSetup::mDepthStencilClear);
    }

}


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePassStorage::ScenePassStorage(ScriptMappings& scriptMappings, io::VirtualTransportSystem& vts)
    : mScriptMappings(scriptMappings)
    , mVTS(vts)
{
    BindScenePassSetup(*mScriptMappings.mScriptState, "render");
}


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePassStorage::~ScenePassStorage() = default;


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePass* yaget::render::ScenePassStorage::GetScenePass(const io::Tag& tag)
{
    auto resources = GetScenePasses(io::Tags{ tag }, nullptr);
    return !resources.empty() ? *resources.begin() : nullptr;
}


//-------------------------------------------------------------------------------------------------
std::vector<yaget::render::ScenePass*> yaget::render::ScenePassStorage::GetScenePasses(const io::Tags& tags, comp::gs::mt::InitCounter* counter)
{
    YAGET_ASSERT(mScriptMappings.mScriptState, "No Script State setup.");

    std::vector<yaget::render::ScenePass*> results;

    if (mScriptMappings.mScriptState)
    {
        const auto& loaderFunctionName = mScriptMappings.mAssetLoaderScriptMappings.at("ScenePass");

        for (const auto& tag : tags)
        {
            YAGET_ASSERT(tag.IsValid(), "Tag: '%s' is not valid.", yaget::conv::ToString(tag).c_str());
            {
                mt::ReadLock locker(mMutex);
                if (auto it = mScenePasses.find(tag); it != mScenePasses.end())
                {
                    results.push_back(&it->second);
                    if (counter)
                    {
                        ++(*counter);
                    }
                    continue;
                }
            }

            mt::WriteLock locker(mMutex);
            if (auto it = mScenePasses.find(tag); it != mScenePasses.end())
            {
                results.push_back(&it->second);
                if (counter)
                {
                    ++(*counter);
                }
                continue;
            }

            if (auto scenePassSetup = mScriptMappings.mScriptStorage.ExecuteFunction<ScenePassSetup>(tag, loaderFunctionName); scenePassSetup != ScenePassSetup{})
            {
                auto& scenePass = mScenePasses[tag];

                ResolveScenePass(scenePassSetup, scenePass, mVTS);
                
                results.push_back(&scenePass);
            }

            if (counter)
            {
                ++(*counter);
            }
        }
    }

    return results;
}


//-------------------------------------------------------------------------------------------------
void yaget::render::ScenePassStorage::Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter)
{
    GetScenePasses(tags, &counter);
}
