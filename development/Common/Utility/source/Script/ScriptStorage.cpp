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
    const auto key = std::make_pair(tag, functionName);
    {
        mt::ReadLock locker(mMutex);
        if (auto function = FindFunction(key))
        {
            return *function;
        }
    }

    mt::WriteLock locker(mMutex);
    if (auto function = FindFunction(key))
    {
        return *function;
    }

    if (auto luaAsset = io::LoadAsset<io::LuaAsset>(mVTS, tag); luaAsset)
    {
        script::Run(*mScriptState, luaAsset->mSource, tag, ExecuteType::Safe);
        if (auto function = script::GetFunction(*mScriptState, functionName))
        {
            mFunctionsStorage[key] = function;

            return function;
        }
    }

    return {}; 
}


//--------------------------------------------------------------------------------------------------
const sol::protected_function* yaget::script::ScriptStorage::FindFunction(const FunctionKey& key) const
{
    if (auto it = mFunctionsStorage.find(key); it != mFunctionsStorage.end())
    {
        return &it->second;
    }

    return nullptr;
}
