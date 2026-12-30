///////////////////////////////////////////////////////////////////////
// DefensorGameCoordinator.h
//
//  Copyright 06/30/2024 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      
//
//
//  #include "DefensorGameCoordinator.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Components/SystemsCoordinator.h"
#include "Squadron/BulletSystem.h"
#include "Squadron/MenuSystem.h"
#include "Squadron/PlayerSystem.h"
#include "Squadron/SquadronSystem.h"
#include "Stager/StagerSystem.h"
#include "Systems/InputSystem.h"
#include "Systems/FrameStateCollectorSystem.h"


namespace defensor::game
{
    class DefensorSystemsCoordinator : public yaget::comp::gs::SystemsCoordinator<GameCoordinatorSet, Messaging, Application
        , ProcessInputSystem
        , MenuSystem
        , PlayerSystem
        , BulletSystem
        , SquadronSystem
        , DefensorStagerSystem
        , ClearInputSystem
        , FrameStateCollectorSystem
    >
    {
    public:
        using ScriptBinder = std::function<void(sol::state& /*luaState*/, const std::string& /*luaNamespace*/)>;
        static ScriptBinder ScriptBinders[5];

        DefensorSystemsCoordinator(Messaging& m, Application& app);
        ~DefensorSystemsCoordinator() = default;

        void Tick(const time::GameClock& gameClock, metrics::Channel& channel);
    };
}
