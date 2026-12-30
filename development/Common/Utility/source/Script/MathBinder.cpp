#include "Script/MathBinder.h"
#include "Script/ScriptState.h"
#include <MathFacade.h>


//----------------------------------------------------------------------------------------------------------------------------------
void yaget::script::BindMath(sol::state& scriptState, const std::string& additionalNamespace)
{
    if (additionalNamespace.empty())
    {
        YLOG_ERROR("LUA", "Invalid namespace: '%s' provided.", additionalNamespace.c_str());
        return;
    }

    auto yaget_lua_env = scriptState[additionalNamespace].get_or_create<sol::table>();

    yaget_lua_env.new_usertype<math3d::Vector2>("Vector2",
        // 3 constructors
        sol::constructors<math3d::Vector2(),
        math3d::Vector2(float),
        math3d::Vector2(float, float)>(),
        "x", &math3d::Vector2::x,
        "y", &math3d::Vector2::y,
        "Zero", sol::var(std::cref(math3d::Vector2::Zero)),
        "One", sol::var(std::cref(math3d::Vector2::One)),
        "UnitX", sol::var(std::cref(math3d::Vector2::UnitX)),
        "UnitY", sol::var(std::cref(math3d::Vector2::UnitY)));

    yaget_lua_env.new_usertype<math3d::Vector3>("Vector3",
        // 3 constructors
        sol::constructors<math3d::Vector3(),
        math3d::Vector3(float),
        math3d::Vector3(float, float, float)>(),
        "x", &math3d::Vector3::x,
        "y", &math3d::Vector3::y,
        "z", &math3d::Vector3::z,
        "Zero", sol::var(std::cref(math3d::Vector3::Zero)),
        "One", sol::var(std::cref(math3d::Vector3::One)),
        "UnitX", sol::var(std::cref(math3d::Vector3::UnitX)),
        "UnitY", sol::var(std::cref(math3d::Vector3::UnitY)),
        "UnitZ", sol::var(std::cref(math3d::Vector3::UnitZ)));

    yaget_lua_env.new_usertype<math3d::Vector4>("Vector4",
        // 3 constructors
        sol::constructors<math3d::Vector4(),
        math3d::Vector4(float),
        math3d::Vector4(float, float, float, float)>(),
        "x", &math3d::Vector4::x,
        "y", &math3d::Vector4::y,
        "z", &math3d::Vector4::z,
        "w", &math3d::Vector4::w,
        "Zero", sol::var(std::cref(math3d::Vector4::Zero)),
        "One", sol::var(std::cref(math3d::Vector4::One)),
        "UnitX", sol::var(std::cref(math3d::Vector4::UnitX)),
        "UnitY", sol::var(std::cref(math3d::Vector4::UnitY)),
        "UnitZ", sol::var(std::cref(math3d::Vector4::UnitZ)),
        "UnitW", sol::var(std::cref(math3d::Vector4::UnitW)));

    yaget_lua_env.new_usertype<math3d::Quaternion>("Quaternion",
        // 2 constructors
        sol::constructors<math3d::Quaternion(),
        math3d::Quaternion(float, float, float, float)>(),
        "x", &math3d::Quaternion::x,
        "y", &math3d::Quaternion::y,
        "z", &math3d::Quaternion::z,
        "w", &math3d::Quaternion::w,
        "Identity", sol::var(std::cref(math3d::Quaternion::Identity)));

    yaget_lua_env.new_usertype<colors::Color>("Color",
        // 2 constructors
        sol::constructors<colors::Color(),
        colors::Color(float, float, float, float)>(),
        "r", &colors::Color::x,
        "g", &colors::Color::y,
        "b", &colors::Color::z,
        "a", &colors::Color::w);
}
