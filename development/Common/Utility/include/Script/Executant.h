///////////////////////////////////////////////////////////////////////
// Executant.h
//
//  Copyright 06/7/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      
//
//  #include "Script/Executant.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "YagetCore.h"
#include "Script/ScriptState.h"
#include "VTS/VirtualTransportSystem.h"


namespace sol
{
    class state;
}

namespace yaget::script
{
    //--------------------------------------------------------------------------------------------------
    enum class ExecuteType
    {
        AsIs,
        Safe
    };

    //--------------------------------------------------------------------------------------------------
    // Run specific script source code, which can be a function or just a script to execute
    bool Run(sol::state& luaState, const std::string& source, const io::Tag& tag, ExecuteType execute = ExecuteType::AsIs);

    //--------------------------------------------------------------------------------------------------
    // find and return function associated with lua state
    sol::protected_function GetFunction(sol::state& luaState, const std::string& functionName);

    //--------------------------------------------------------------------------------------------------
    sol::protected_function_result GetError(const sol::state& luaState, sol::protected_function_result errorResult, const std::string& source, const io::Tag& tag);

    //--------------------------------------------------------------------------------------------------
    // Execute a script for a specific function. source and tag are used only for error reporting.
    template <typename T>
    T Execute(sol::state& luaState, sol::protected_function& luaFunction, const std::string& source, const io::Tag& tag)
    {
        if constexpr (std::is_void_v<T>)
        {
            std::ignore = luaFunction();
            return;
        }
        else
        {
            auto functionResult = luaFunction();
            T result{};

            try
            {
                if (functionResult.valid())
                {
                    result = functionResult;
                }
                else
                {
                    sol::error err = GetError(luaState, std::move(functionResult), source, tag);;
                    std::string what = err.what();
                    YLOG_ERROR("LUA", "Function for Tag: '%s' did not execute. %s", conv::ToString(tag).c_str(), what.c_str());
                }
            }
            catch (const std::exception& ex)
            {
                YLOG_ERROR("LUA", "Function for Tag: '%s' did not execute. %s", conv::ToString(tag).c_str(), ex.what());
            }

            return result;
        }
    }

    //--------------------------------------------------------------------------------------------------
    // Execute a script for a specific function<name>
    template <typename T>
    T Execute(sol::state& luaState, const std::string& functionName, const std::string& source, const io::Tag& tag, ExecuteType execute = ExecuteType::AsIs)
    {
        Run(luaState, source, tag, execute);

        auto luaFunction = GetFunction(luaState, functionName);
        return Execute<T>(luaState, luaFunction, source, tag);
    }


    //--------------------------------------------------------------------------------------------------
    // Return text representing all variables, functions and user data in an environment
    // environmentNames is one or more 'namespaces' separated by .
    std::string ParseEnvironment(sol::state& luaState, const std::string& environmentNames);

    //--------------------------------------------------------------------------------------------------
    // same as above, but only dumps this lua table
    std::string ParseEnvironment(const sol::table& luaTable);

}
