/////////////////////////////////////////////////////////////////////////
// GuiSystem.h
//
//  Copyright 12/17/2026 Edgar Glowacki.
//
// NOTES:
//      Wrapper around imGui
//      
//
// #include "Render/UI/GuiSystem.h"
//
/////////////////////////////////////////////////////////////////////////
//! \file

#pragma once

#include "Render/RenderCore.h"
#include "Components/GameSystem.h"


namespace yaget::render::ui
{
    //------------------------------------------------------------------------------------------------
    template <typename CS, typename M>
    class GuiSystem : public comp::gs::GameSystem<CS, comp::gs::GenerateEndMarker, M>
    {
    public:
        GuiSystem(M& messaging, Application& app, CS& coordinatorSet)
            : comp::gs::GameSystem<CS, comp::gs::GenerateEndMarker, M>("GuiSystem", messaging, app, [this](auto&&... params) {OnUpdate(params...); }, coordinatorSet, true)
        {
        }

    private:
        void OnUpdate(comp::Id_t id, const time::GameClock& gameClock, metrics::Channel& channel);
    };

}


//------------------------------------------------------------------------------------------------
template <typename CS, typename M>
void yaget::render::ui::GuiSystem<CS, M>::OnUpdate(comp::Id_t /*id*/, const time::GameClock& /*gameClock*/, metrics::Channel& /*channel*/)
{
}