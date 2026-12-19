#include "MenuSystem.h"


//-------------------------------------------------------------------------------------------------
defensor::game::MenuSystem::MenuSystem(Messaging& messaging, Application& app, GameCoordinatorSet& coordinatorSet)
    : GameSystem("MenuSystem", messaging, app, [this](auto&&... params) {OnUpdate(params...); }, coordinatorSet, true)
{
}


//-------------------------------------------------------------------------------------------------
void defensor::game::MenuSystem::OnUpdate(yaget::comp::Id_t id, const yaget::time::GameClock& gameClock, yaget::metrics::Channel& channel, yaget::comp::MenuComponent* /*menuComponent*/, comp::InputComponent* inputComponent, comp::ScriptComponent* scriptComponent)
{
    id; gameClock; channel;
    scriptComponent;

    if (!inputComponent->mTriggeredAction.empty())
    {
        for (const auto& val : inputComponent->mTriggeredAction | std::views::values)
        {
            YLOG_INFO("DEF", "================================== Action: '%s' triggered. WARN", val.mName.c_str());
        }
    }
}

