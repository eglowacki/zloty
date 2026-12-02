#include "Script/Executant.h"
#include "Script/ScriptState.h"

#include <regex>


namespace
{
    //--------------------------------------------------------------------------------------------------
    int FindLineNumber(const std::string& textToCheck)
    {
        int lineNumber = 0;
        std::regex lineSection("\\]:[0-9]+:\\s+");
        std::regex numberSection("[0-9]+");

        std::smatch m;
        if (std::regex_search(textToCheck, m, lineSection))
        {
            for (const auto x : m)
            {
                std::string result = x;
                std::smatch numberMatch;
                if (std::regex_search(result, numberMatch, numberSection))
                {
                    lineNumber = yaget::conv::FromString<int>(numberMatch[0].str().c_str());
                    break;
                }
            }
        }

        return lineNumber;
    }


    //--------------------------------------------------------------------------------------------------
    struct LuaErrorHandler
    {
        LuaErrorHandler(const std::string& source, const yaget::io::Tag& tag)
            : mSource(source), mTag(tag)
        {
        }
        

        //--------------------------------------------------------------------------------------------------
        sol::protected_function_result operator()(lua_State* L, sol::protected_function_result result) const
        {
            using namespace yaget;

            sol::type t = sol::type_of(L, result.stack_index());
            std::string err = "sol: ";
            err += to_string(result.status());
            err += " error";

    #if SOL_IS_ON(SOL_EXCEPTIONS)
            std::exception_ptr eptr = std::current_exception();
            if (eptr)
            {
                err += " with a ";
                try
                {
                    std::rethrow_exception(eptr);
                }
                catch (const std::exception& ex)
                {
                    err += "std::exception -- ";
                    err.append(ex.what());
                }
                catch (const std::string& message)
                {
                    err += "thrown message -- ";
                    err.append(message);
                }
                catch (const char* message)
                {
                    err += "thrown message -- ";
                    err.append(message);
                }
                catch (...)
                {
                    err.append("thrown but unknown type, cannot serialize into error message");
                }
            }
    #endif // serialize exception information if possible

            if (t == sol::type::string)
            {
                err += ": ";
                sol::string_view serr = sol::stack::unqualified_get<sol::string_view>(L, result.stack_index());
                err.append(serr.data(), serr.size());
            }

            std::filesystem::path p(mTag.ResolveVTS());

            auto lineNumber = FindLineNumber(err);

            auto adjustedSource = conv::ReplaceString(mSource, "\r", "");
            Strings sourceLines = conv::Split(adjustedSource, "\n");
            std::string offendingSourceLine = lineNumber - 1 < sourceLines.size() ? sourceLines[lineNumber - 1] : "unknown source line";
            auto fileLine = std::format("\n{}({}) : error source line: '{}'.", p.make_preferred().string(), lineNumber, offendingSourceLine);
            err += fileLine;

            // replacing information of stack error into pfr
            int target = result.stack_index();
            if (result.pop_count() > 0)
            {
                sol::stack::remove(L, target, result.pop_count());
            }

            sol::stack::push(L, err);
            int top = lua_gettop(L);
            int towards = top - target;
            if (towards != 0)
            {
                lua_rotate(L, top, towards);
            }

            return result;
        }

        const std::string& mSource;
        const yaget::io::Tag& mTag;
    };


}


//--------------------------------------------------------------------------------------------------
bool yaget::script::Run(sol::state& luaState, const std::string& source, const io::Tag& tag, ExecuteType execute)
{
    sol::protected_function_result result;

    if (execute == ExecuteType::Safe)
    {
        result = luaState.safe_script(source, LuaErrorHandler{ source, tag });
    }
    else
    {
        result = luaState.script(source, LuaErrorHandler{ source, tag });
    }

    if (!result.valid())
    {
        sol::error err = result;
        std::string errorString = err.what();
        YLOG_ERROR("LUA", "Error occurred executing lua script: %s", errorString.c_str());
    }

    return result.valid();
}


//--------------------------------------------------------------------------------------------------
sol::protected_function yaget::script::GetFunction(sol::state& luaState, const std::string& functionName)
{
    sol::protected_function f = luaState[functionName];
    return f;
}


//--------------------------------------------------------------------------------------------------
sol::protected_function_result yaget::script::GetError(const sol::state& luaState, sol::protected_function_result errorResult, const std::string& source, const io::Tag& tag)
{
    LuaErrorHandler errorHandler{ source, tag };
    return errorHandler.operator()(luaState.lua_state(), std::move(errorResult));
}


//--------------------------------------------------------------------------------------------------
std::string yaget::script::ParseEnvironment(sol::state& luaState, const std::string& /*environmentNames*/)
{
    std::string result;

    //auto envTable = luaState.globals();

    result = ParseEnvironment(luaState["_G"]["yaget"]["render"]["DXGI_FORMAT"]);

    //auto namespaces = conv::Split(environmentNames, ".", true);
    //if (!namespaces.empty())
    //{
    //    auto envTable = luaState[*namespaces.begin()];

    //    result += std::format("Environment: '{}'\n", *namespaces.begin());
    //    namespaces.erase(namespaces.begin());
    //    result += ParseEnvironment(envTable);

    //    for (const auto& tableName : namespaces)
    //    {
    //        envTable = envTable[tableName];

    //        result += std::format("Environment: '{}'\n", tableName);
    //        result += ParseEnvironment(envTable);
    //    }
    //}

    return result;
}


//--------------------------------------------------------------------------------------------------
std::string yaget::script::ParseEnvironment(const sol::table& luaTable)
{
    std::string result;
    if (luaTable.valid())
    {
        auto t = luaTable.get_type();
        t;
        auto tableSize = luaTable.size();
        tableSize;


        for (const auto& [key, value] : luaTable)
        {
            std::string keyResult;

            const auto keyType = key.get_type();
            std::string tableName;
            switch (keyType)
            {
                case sol::type::string:
                    tableName = key.as<std::string>();
                    keyResult = std::format("String: '{}'", tableName);
                    if (tableName == "DXGI_FORMAT")
                    {
                        int z = 0;
                        z;
                    }
                    break;
                case sol::type::number:
                    keyResult = std::format("Number: {}", key.as<double>());
                    break;
                case sol::type::boolean:
                    keyResult = std::format("Boolean: {}", key.as<bool>());
                    break;
                case sol::type::function:
                    keyResult = std::format("Function: {}", "function");//key.as<sol::function>());
                    break;
                case sol::type::userdata:
                    keyResult = std::format("Userdata: {}", "userdata");//, key.as<sol::userdata>());
                    break;
                case sol::type::lightuserdata:
                    keyResult = std::format("Lightuserdata: {}", "lightuserdata");// key.as<sol::lightuserdata>());
                    break;
                case sol::type::table:
                    keyResult = std::format("Table: {}", "table");//ParseEnvironment(key.as<sol::table>());
                    break;
                default:
                    keyResult = magic_enum::enum_name(keyType);
                    break;
            }

            std::string valueResult;

            const auto valueType = value.get_type();
            switch (valueType)
            {
                case sol::type::string:
                    valueResult = std::format("String: '{}'", value.as<std::string>());
                    break;
                case sol::type::number:
                    valueResult = std::format("Number: {}", value.as<double>());
                    break;
                case sol::type::boolean:
                    valueResult = std::format("Boolean: {}", value.as<bool>());
                    break;
                case sol::type::function:
                    valueResult = std::format("Function: {}", "function");//value.as<sol::function>());
                    break;
                case sol::type::userdata:
                    valueResult = std::format("Userdata: {}", "userdata");//value.as<sol::userdata>());
                    break;
                case sol::type::lightuserdata:
                    valueResult = std::format("Lightuserdata: {}", "lightuserdata");//value.as<sol::lightuserdata>());
                    break;
                case sol::type::table:
                    if (!tableName.empty())
                    {
                        //auto valueTable = value.as<sol::table>();
                        //auto valueTable = luaTable[tableName].get_or_create<sol::table>();
                        //auto valueTable = luaTable.get_or_create[tableName];
                        //auto tableSize = valueTable.size();
                        //tableSize;
                        int z = 0;
                        z;
                        //valueResult = ParseEnvironment(value.as<sol::userdata>()[tableName]);
                    }
                    else
                    {
                        valueResult = std::format("Table: {}", "table");//value.as<sol::userdata>());
                    }
                    break;
                default:
                    valueResult = magic_enum::enum_name(valueType);
                    break;
            }

            result += std::format("{} - {}\n", keyResult, valueResult);
        }
    }

    return result;
}
