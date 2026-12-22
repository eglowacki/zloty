#include "MenuSystem.h"
#include "UI/Widgets/Layout.h"


//-------------------------------------------------------------------------------------------------
defensor::game::MenuSystem::MenuSystem(Messaging& messaging, Application& app, GameCoordinatorSet& coordinatorSet)
    : GameSystem("MenuSystem", messaging, app, [this](auto&&... params) {OnUpdate(params...); }, coordinatorSet, true)
{
}


//-------------------------------------------------------------------------------------------------
void defensor::game::MenuSystem::OnUpdate(yaget::comp::Id_t id, const yaget::time::GameClock& gameClock, yaget::metrics::Channel& channel, yaget::comp::MenuComponent* /*menuComponent*/, comp::InputComponent* inputComponent, comp::ScriptComponent* scriptComponent, comp::MenuScreenComponent* menuScreenComponent)
{
    id; gameClock; channel;
    scriptComponent;
    menuScreenComponent;

    //math::Box size{ DirectX::SimpleMath::Vector3::Zero, DirectX::SimpleMath::Vector3::One };
    //std::unique_ptr<ui::widgets::Container> mRootContainer;
    std::unique_ptr<ui::widgets::Container> menu_Options = std::make_unique<ui::widgets::Container>(std::string("Menu Options"));

    ui::widgets::Container option{ .mDebugName = "Options New" };
    menu_Options->mChildren.push_back(option);

    option = { .mDebugName = "Load Game" };
    menu_Options->mChildren.push_back(option);

    option = { .mDebugName = "Save Game" };
    menu_Options->mChildren.push_back(option);

    option = { .mDebugName = "Options" };
    menu_Options->mChildren.push_back(option);

    option = { .mDebugName = "Credits" };
    menu_Options->mChildren.push_back(option);

    option = { .mDebugName = "Quit" };
    menu_Options->mChildren.push_back(option);

    ui::widgets::Layout layout{ .mContainer = menu_Options.get(), .mOrient = ui::widgets::Layout::Orient::Vertical };
    ui::widgets::CalcLayout(layout);

    auto [resX, resY] = mApp.GetSurface().GetSize<float>();
    ui::widgets::AdjustContainers(*menu_Options, resX, resY);

    menuScreenComponent->mRootContainer = std::move(menu_Options);

    if (!inputComponent->mTriggeredAction.empty())
    {
        for (const auto& val : inputComponent->mTriggeredAction | std::views::values)
        {
            YLOG_INFO("DEF", "================================== Action: '%s' triggered. WARN", val.mName.c_str());
        }
    }
}

