///////////////////////////////////////////////////////////////////////
// RenderItemsStateGenerator.h
//
//  Copyright 12/16/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      Generate permutations for items::State entities struct combination
//
//  #include "ComponentPatterns/RenderItemsStateGenerator.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "YagetCore.h"

namespace yaget::render::items_state::generator
{
    void GenerateFile(size_t maxBits, const char* filePathName);

}
