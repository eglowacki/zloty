#include "Script/ScriptStorage.h"

#include "VTS/ResolvedAssets.h"


//--------------------------------------------------------------------------------------------------
yaget::script::ScriptStorage::ScriptStorage(sol::state* scriptState, io::VirtualTransportSystem& vts)
    : mVTS{ vts }
    , mScriptState{ scriptState }
{
}


//--------------------------------------------------------------------------------------------------
yaget::script::ScriptStorage::~ScriptStorage() = default;


//--------------------------------------------------------------------------------------------------
sol::protected_function yaget::script::ScriptStorage::GetFunction(const io::Tag& tag, const std::string& functionName)
{
    if (auto luaAsset = io::LoadAsset<io::LuaAsset>(mVTS, tag); luaAsset)
    {
        script::Run(*mScriptState, luaAsset->mSource, tag, ExecuteType::Safe);
        return script::GetFunction(*mScriptState, functionName);
    }

    return {}; 
}
