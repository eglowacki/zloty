#include "Renders/SceneComponent.h"
#include <ranges>


//-------------------------------------------------------------------------------------------------
defensor::render::SceneComponent::SceneComponent(comp::Id_t id)
    : BaseComponent(id)
{
}


//-------------------------------------------------------------------------------------------------
yaget::comp::ItemIds defensor::render::SceneComponent::GetRenderableIds() const
{
    comp::ItemIds ids = mBufferKeys | std::views::keys | std::ranges::to<std::set>();
    return ids;
}
