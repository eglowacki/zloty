#include "Render/Scene/RenderScenePass.h"


namespace
{
    void ResolveScenePass(const yaget::render::scene::ScenePassSetup& scenePassSetup, yaget::render::scene::ScenePass& scenePass, const yaget::io::Tag& /*tag*/, yaget::io::VirtualTransportSystem& vts)
    {
        using namespace yaget;

        scenePass.mName = scenePassSetup.mName;
        scenePass.mRenderSortPass = scenePassSetup.mRenderSortPass;
        scenePass.mRenderTarget = vts.GetTag(yaget::io::VirtualTransportSystem::Section{ scenePassSetup.mRenderTarget });

        scenePass.mDesignatedSceneItems = scenePassSetup.mDesignatedSceneItems | std::views::transform([&vts](const auto& element)
        {
            return vts.GetTag(yaget::io::VirtualTransportSystem::Section{ element });
        }) | std::ranges::to<io::Tags>();

        scenePass.mColorClear = scenePassSetup.mColorClear;
        scenePass.mDepthStencilClear = scenePassSetup.mDepthStencilClear;
        scenePass.mProjectionMatrix = scenePassSetup.mProjectionMatrix;
    }


    //-------------------------------------------------------------------------------------------------
    void BindScenePassSetup(sol::state& scriptState, const char* additionalNamespace)
    {
        using namespace yaget;

        auto yaget_lua_env = scriptState["yaget"].get_or_create<sol::table>();
        if (additionalNamespace)
        {
            yaget_lua_env = yaget_lua_env[additionalNamespace].get_or_create<sol::table>();
        }

        yaget_lua_env.new_enum<render::scene::ProjectionType>("ProjectionType", {
          { "None", render::scene::ProjectionType::None },
          { "Orthographic", render::scene::ProjectionType::Orthographic },
          { "OrthographicOffCenter", render::scene::ProjectionType::OrthographicOffCenter },
          { "PerspectiveFOV", render::scene::ProjectionType::PerspectiveFOV },
          { "Perspective", render::scene::ProjectionType::Perspective },
          { "PerspectiveOffCenter", render::scene::ProjectionType::PerspectiveOffCenter }
        });

        yaget_lua_env.new_usertype<render::scene::ScenePassSetup>("ScenePassSetup",
            "Name", &render::scene::ScenePassSetup::mName,
            "RenderSortPass", &render::scene::ScenePassSetup::mRenderSortPass,
            "RenderTarget", &render::scene::ScenePassSetup::mRenderTarget,
            "DesignatedSceneItems", &render::scene::ScenePassSetup::mDesignatedSceneItems,
            "ColorClear", &render::scene::ScenePassSetup::mColorClear,
            "DepthStencilClear", &render::scene::ScenePassSetup::mDepthStencilClear,
            "SetProjection", &render::scene::ScenePassSetup::SetProjection);
    }

}


YAGET_COMPILE_SUPPRESS_START(4189, "local variable is initialized but not referenced")
YAGET_COMPILE_SUPPRESS_START(4100, "unreferenced parameter")
//-------------------------------------------------------------------------------------------------
void yaget::render::scene::ScenePassSetup::SetProjection(ProjectionType type, sol::variadic_args va, sol::this_state /*s*/)
{
    if (va.size() == 1 && va[0].get_type() == sol::type::table)
    {
        auto values = va[0].as<sol::table>();

        switch (type)
        {
            case ProjectionType::None:
                mProjectionMatrix = math3d::Matrix::Identity;
                break;
            case ProjectionType::Perspective:
            case ProjectionType::Orthographic:
            {
                float width = values.get_or("Width", 0.0f);
                float height = values.get_or("Height", 1.0f);
                float nearV = values.get_or("Near", 0.0f);
                float farV = values.get_or("Far", 1.0f);

                if (type == ProjectionType::Perspective)
                {
                    mProjectionMatrix = math3d::Matrix::CreatePerspective(width, height, nearV, farV);
                }
                else
                {
                    mProjectionMatrix = math3d::Matrix::CreateOrthographic(width, height, nearV, farV);
                }

                break;
            }

            case ProjectionType::PerspectiveOffCenter:
            case ProjectionType::OrthographicOffCenter:
            {
                float left = values.get_or("Left", 0.0f);
                float right = values.get_or("Right", 1.0f);
                float bottom = values.get_or("Bottom", 0.0f);
                float top = values.get_or("Top", 1.0f);
                float nearV = values.get_or("Near", 0.0f);
                float farV = values.get_or("Far", 1.0f);

                if (type == ProjectionType::PerspectiveOffCenter)
                {
                    mProjectionMatrix = math3d::Matrix::CreatePerspectiveOffCenter(left, right, bottom, top, nearV, farV);
                }
                else
                {
                    mProjectionMatrix = math3d::Matrix::CreateOrthographicOffCenter(left, right, bottom, top, nearV, farV);
                }

                break;
            }
            case ProjectionType::PerspectiveFOV:
            {
                float fov = values.get_or("FOV", 0.0f);
                float aspectRatio = values.get_or("AspectRatio", 1.0f);
                float nearV = values.get_or("Near", 0.0f);
                float farV = values.get_or("Far", 1.0f);

                mProjectionMatrix = math3d::Matrix::CreatePerspectiveFieldOfView(fov, aspectRatio, nearV, farV);

                break;
            }
            default:
                YLOG_ERROR("LUA", "Invalid projection type: '%s'.", conv::ToString(type).c_str());
                break;
        }
    }
    else
    {
        //lua_Debug entry;
        //int depth = 0;
        //while (lua_getstack(s, depth, &entry))
        //{
        //    int status = lua_getinfo(s, "Sln", &entry);

        //    auto short_src = entry.short_src;
        //    auto currentline = entry.currentline;
        //    auto name = entry.name;
 
        //    ++depth;
        //}

        auto size = va.size();
        sol::type t = size ? va[0].get_type() : sol::type::none;
        const char* possibleTableValues = "Width, Height, Near, Far for 'Perspective' and 'Orthographic'; Left, Right, Bottom, Top, Near, Far for 'PerspectiveOffCenter' and 'OrthographicOffCenter'; FOV, AspectRatio, Near, Far for 'PerspectiveFOV'";
       
        YLOG_ERROR("LUA", "Invalid parameter for projection matrix of type: '%s'. Passed parameter is of type: '%s' with size: '%d', it must be a 'table'.\n\tValid table values: %s.", 
            conv::ToString(type).c_str(), 
            conv::ToString(t).c_str(), 
            size, 
            possibleTableValues);
    }
}
YAGET_COMPILE_SUPPRESS_END
YAGET_COMPILE_SUPPRESS_END

//-------------------------------------------------------------------------------------------------
yaget::render::scene::ScenePassStorage::ScenePassStorage(script::ScriptMappings& scriptMappings, yaget::io::VirtualTransportSystem& vts)
    : io::AssetStorage<ScenePass, ScenePassSetup>(scriptMappings, "ScenePass", ResolveScenePass, vts)
{
    BindScenePassSetup(*scriptMappings.mScriptState, "render");
}


//-------------------------------------------------------------------------------------------------
yaget::render::scene::ScenePassStorage::~ScenePassStorage() = default;
