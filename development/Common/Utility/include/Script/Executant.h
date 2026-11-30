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
    T Execute(sol::state& luaState, const std::string& functionName, const std::string& source, const io::Tag& tag, ExecuteType execute = ExecuteType::AsIs)
    {
        Run(luaState, source, tag, execute);

        T result{};
        auto luaFunction = GetFunction(luaState, functionName);
        auto functionResult = luaFunction();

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
	            YLOG_ERROR("LUA", "Function: '%s' for Tag: '%s' did not execute. %s", functionName.c_str(), conv::ToString(tag).c_str(), what.c_str());
            }
        }
        catch (const std::exception& ex)
        {
            YLOG_ERROR("LUA", "Function: '%s' for Tag: '%s' did not execute. %s", functionName.c_str(), conv::ToString(tag).c_str(), ex.what());
        }

        return result;
    }

}
