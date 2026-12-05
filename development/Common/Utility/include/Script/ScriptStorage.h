///////////////////////////////////////////////////////////////////////
// ScriptStorage.h
//
//  Copyright 12/1/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      Caches scripts and script functions to avoid reloading and recompiling each time
//      
//
//  #include "Script/ScriptStorage.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Executant.h"
#include "Script/ScriptState.h"
#include "Streams/Buffers.h"
#include "VTS/ResolvedAssets.h"


namespace yaget::io
{
    class VirtualTransportSystem;
}

namespace yaget::script
{
    //--------------------------------------------------------------------------------------------------
    class ScriptStorage
    {
    public:
        ScriptStorage(sol::state* scriptState, io::VirtualTransportSystem& vts);
        ~ScriptStorage();

        //--------------------------------------------------------------------------------------------------
        sol::protected_function GetFunction(const io::Tag& tag, const std::string& functionName);

        //--------------------------------------------------------------------------------------------------
        template <typename T>
        T ExecuteFunction(const io::Tag& tag, const std::string& functionName, ExecuteType executeType = ExecuteType::Safe)
        {
            auto luaFunction = GetFunction(tag, functionName);
            if (luaFunction.valid())
            {
                return Execute<T>(tag, luaFunction, executeType);
            }

            YLOG_ERROR("LUA", "Function: '%s' for tag: '%s' is not valid.", functionName.c_str(), conv::ToString(tag).c_str());
            return {};
        }

        //--------------------------------------------------------------------------------------------------
        template <typename T>
        T Execute(const io::Tag& tag, sol::protected_function& luaFunction, ExecuteType executeType = ExecuteType::Safe)
        {
            std::string source;
            if (executeType == ExecuteType::Safe)
            {
                if (auto luaAsset = io::LoadAsset<io::LuaAsset>(mVTS, tag); luaAsset)
                {
                    source = luaAsset->mSource;
                }
            }

            return script::Execute<T>(*mScriptState, luaFunction, source, tag);
        }

    private:
        using FunctionKey = std::pair<io::Tag, std::string>;
        using FunctionsStorage = std::map<FunctionKey, sol::protected_function>;

        const sol::protected_function* FindFunction(const FunctionKey& key) const;

        sol::state* mScriptState;
        io::VirtualTransportSystem& mVTS;

        FunctionsStorage mFunctionsStorage;
        std::shared_mutex mMutex;
    };


    //--------------------------------------------------------------------------------------------------
    // Map of asset loaders for lua.
    // .first = AssetTypeName
    // .second = lua function name to call, which will return a specific type with config data created in lua script
    using AssetLoaderScriptMappings = std::map<std::string, std::string>;

    //--------------------------------------------------------------------------------------------------
    struct ScriptMappings
    {
        sol::state* mScriptState{};
        AssetLoaderScriptMappings mAssetLoaderScriptMappings;
        ScriptStorage mScriptStorage;
    };

}
