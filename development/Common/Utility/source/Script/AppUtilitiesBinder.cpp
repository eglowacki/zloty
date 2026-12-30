#include "Script/AppUtilitiesBinder.h"
#include "App/Application.h"
#include "Script/ScriptState.h"

namespace
{
    int custom_lua_print(lua_State* L) 
    {
        int nargs = lua_gettop(L);
        std::string output;

        for (int i = 1; i <= nargs; ++i) {
            size_t len = 0;
            // luaL_tolstring pushes the string representation onto the stack
            const char* str = luaL_tolstring(L, i, &len);
            if (i > 1) 
            {
                output += "\t";
            }
            if (str) 
            {
                output.append(str, len);
            }
            lua_pop(L, 1); // Pop the string pushed by luaL_tolstring
        }

        YLOG_INFO("LUAS", "%s", output.c_str());
        std::cout << "[Lua Print]: " << output << "\n";

        return 0; // Number of return values
    }

}

//----------------------------------------------------------------------------------------------------------------------------------
void yaget::script::BindAppUtilities(sol::state& luaState, const std::string& luaNamespace, Application& app)
{
    if (luaNamespace.empty())
    {
        YLOG_ERROR("LUA", "Invalid namespace: '%s' provided.", luaNamespace.c_str());
        return;
    }

    luaState.set_function("print", custom_lua_print);

    auto yaget_lua_env = luaState[luaNamespace].get_or_create<sol::table>();

    yaget_lua_env.set_function("NewItemId", [&app]()
    {
        auto id = idspace::get_persistent(app.IdCache);;
        return id;
    });

    yaget_lua_env.set_function("GetWindowSize", [&app]()
    {
        auto windowSize = app.GetSurface().Size();
        return windowSize;
    });
}
