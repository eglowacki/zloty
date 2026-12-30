///////////////////////////////////////////////////////////////////////
// ScriptState.h
//
//  Copyright 10/21/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      Provides Lua state object
//      
//
//  #include "Script/ScriptState.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "YagetCore.h"
__pragma(warning(push))
__pragma(warning(disable : 4702))
#include "sol/sol.hpp"
__pragma(warning(pop))

namespace yaget::script
{
    //--------------------------------------------------------------------------------------------------
    sol::state GetState();

}
