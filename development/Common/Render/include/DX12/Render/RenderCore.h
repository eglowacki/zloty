/////////////////////////////////////////////////////////////////////////
// RenderCore.h
//
//  Copyright 07/12/2022 Edgar Glowacki.
//
// NOTES:
//  Default includes and bits for render library
//      
//
// #include "Render/RenderCore.h"
//
/////////////////////////////////////////////////////////////////////////
//! \file

#pragma once

#include "YagetCore.h"
#include "Script/ComponentBinder.h"
#include "Script/ScriptStorage.h"

#include <wrl/client.h>

namespace sol
{
    class state;
}

namespace yaget::render
{
    // Alias ComPtr to our render namespace
    template <typename T>
    using ComPtr = Microsoft::WRL::ComPtr<T>;

    // Used with *_ptr<> to provide custom deleter (calling Release() method).
    // 
    // Ex:
    // using MyPtr = std::unique_ptr<object_with_release_method, yaget::render::Deleter<object_with_release_method>>;
    template <typename T>
    struct Deleter
    {
        void operator()(T* object) const;
    };

    template <typename T>
    using unique_obj = std::unique_ptr<T, yaget::render::Deleter<T>>;

    struct YagetFileSignature
    {
        const char Signature[4] = { 'G', 'L', 'O', 'W' };
        size_t Version = 0;

        bool IsValid(size_t definedVersion) const
        {
            return std::memcmp(Signature, "GLOW", 4) == 0 && Version <= definedVersion;
        }
    };

    // Map of asset loaders for lua.
    // .first = AssetTypeName
    // .second = lua function name to call, which will return a specific type with config data created in lua script
    using AssetLoaderScriptMappings = std::map<std::string, std::string>;

    struct ScriptMappings
    {
        sol::state* mScriptState{};
        AssetLoaderScriptMappings mAssetLoaderScriptMappings;
        script::ScriptStorage mScriptStorage;
    };


}


template <typename T>
inline void yaget::render::Deleter<T>::operator()(T* object) const
{
    object->Release();
}
