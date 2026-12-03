#include "Render/Scene/RenderScenePass.h"



//-------------------------------------------------------------------------------------------------
yaget::render::ScenePassStorage::ScenePassStorage(ScriptMappings& scriptMappings, io::VirtualTransportSystem& vts)
    : mScriptMappings(scriptMappings)
    , mVTS(vts)
{
}


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePassStorage::~ScenePassStorage() = default;


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePass* yaget::render::ScenePassStorage::GetScenePass(const io::Tag& /*tag*/)
{
    return {};
}


//-------------------------------------------------------------------------------------------------
void yaget::render::ScenePassStorage::Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter)
{
    for (const auto& tag : tags)
    {
        GetScenePass(tag);

        ++counter;
    }
}


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePass::ScenePass()
{
}


//-------------------------------------------------------------------------------------------------
yaget::render::ScenePass::~ScenePass() = default;
