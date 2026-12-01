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
#include <sol/sol.hpp>
#include "VTS/VirtualTransportSystem.h"


namespace sol
{
    class state;
}

namespace yaget::script
{
    //--------------------------------------------------------------------------------------------------
    //std::string Run(const std::string& sourceText);

    //--------------------------------------------------------------------------------------------------
    enum class ExecuteType
    {
        AsIs,
        Safe
    };

    //--------------------------------------------------------------------------------------------------
    bool Run(sol::state& luaState, const std::string& source, const io::Tag& tag, ExecuteType execute = ExecuteType::AsIs);

    //--------------------------------------------------------------------------------------------------
    sol::protected_function GetFunction(sol::state& luaState, const std::string& functionName);

    //--------------------------------------------------------------------------------------------------
    sol::protected_function_result GetError(const sol::state& luaState, sol::protected_function_result errorResult, const std::string& source, const io::Tag& tag);

    //--------------------------------------------------------------------------------------------------
    template <typename T>
    T Execute(sol::state& luaState, sol::protected_function& luaFunction, const std::string& source, const io::Tag& tag)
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

    //--------------------------------------------------------------------------------------------------
    template <typename T>
    T Execute(sol::state& luaState, const std::string& functionName, const std::string& source, const io::Tag& tag, ExecuteType execute = ExecuteType::AsIs)
    {
        Run(luaState, source, tag, execute);

        auto luaFunction = GetFunction(luaState, functionName);
        return Execute<T>(luaState, luaFunction, source, tag);
    }

}
