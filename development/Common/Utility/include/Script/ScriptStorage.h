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
#include "sol/sol.hpp"
#include "Streams/Buffers.h"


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
        T ExecuteFunction(const io::Tag& tag, const std::string& functionName)
        {
            auto luaFunction = GetFunction(tag, functionName);
            if (luaFunction.valid())
            {
                return Execute<T>(tag, luaFunction);
            }

            YLOG_ERROR("LUA", "Function: '%s' for tag: '%s' is not valid.", functionName.c_str(), conv::ToString(tag).c_str());
            return {};
        }

        //--------------------------------------------------------------------------------------------------
        template <typename T>
        T Execute(const io::Tag& tag, sol::protected_function& luaFunction)
        {
            return script::Execute<T>(*mScriptState, luaFunction, {}, tag);
        }

    private:
        sol::state* mScriptState;
        io::VirtualTransportSystem& mVTS;
    };

}
