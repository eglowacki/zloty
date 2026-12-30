//////////////////////////////////////////////////////////////////////
// AssetStorage.h
//
//  Copyright 12/4/2026 Edgar Glowacki
//
//  Maintained by: Edgar
//
//  NOTES:
//      Base class to provide common code for storing and retrieving assets
//
//
//  #include "GameSystem/AssetStorage.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "YagetCore.h"
#include "Components/GameSystem.h"
#include "Script/ScriptStorage.h"


namespace yaget::io
{
    class VirtualTransportSystem;

    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    class AssetStorage
    {
    public:
        using AssetType = A;
        using SetupType = S;

        ~AssetStorage();

        AssetType* GetAsset(const io::Tag& tag);
        std::vector<AssetType*> GetAssets(const io::Tags& tags, comp::gs::mt::InitCounter* counter);

        void Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter);
        void ClearAsset(const io::Tag& tag);
        void ResetAssets();

    protected:
        using SetupFunction = std::function<void(const SetupType&, AssetType&, const io::Tag&, io::VirtualTransportSystem&)>;
        AssetStorage(script::ScriptMappings& scriptMappings, const std::string& scriptSetupFunctionName, SetupFunction&& setupFunction, io::VirtualTransportSystem& vts);

    private:
        A* FindAsset(const io::Tag& tag, comp::gs::mt::InitCounter* counter);

        script::ScriptMappings& mScriptMappings;
        std::string mScriptSetupFunctionName;
        SetupFunction mSetupFunction;
        io::VirtualTransportSystem& mVTS;

        using Container = std::map<io::Tag, AssetType>;
        Container mContainer;

        std::shared_mutex mMutex;
    };
    

    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    AssetStorage<A, S>::AssetStorage(script::ScriptMappings& scriptMappings, const std::string& scriptSetupFunctionName, SetupFunction&& setupFunction, io::VirtualTransportSystem& vts)
        : mScriptMappings{ scriptMappings }
        , mScriptSetupFunctionName{ scriptSetupFunctionName }
        , mSetupFunction{ setupFunction }
        , mVTS{ vts }
    {
    }


    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    AssetStorage<A, S>::~AssetStorage()
    {
    }


    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    A* AssetStorage<A, S>::GetAsset(const io::Tag& tag)
    {
        auto resources = GetAssets(io::Tags{ tag }, nullptr);
        return !resources.empty() ? *resources.begin() : nullptr;
    }


    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    std::vector<A*> AssetStorage<A, S>::GetAssets(const io::Tags& tags, comp::gs::mt::InitCounter* counter)
    {
        std::vector<AssetType*> results;

        if (mScriptMappings.mScriptState)
        {
            const auto& loaderFunctionName = mScriptMappings.mAssetLoaderScriptMappings.at(mScriptSetupFunctionName);

            for (const auto& tag : tags)
            {
                YAGET_ASSERT(tag.IsValid(), "Tag: '%s' is not valid.", yaget::conv::ToString(tag).c_str());
                {
                    mt::ReadLock locker(mMutex);
                    if (A* asset = FindAsset(tag, counter))
                    {
                        results.push_back(asset);
                        continue;
                    }
                }

                mt::WriteLock locker(mMutex);
                if (AssetType* asset = FindAsset(tag, counter))
                {
                    results.push_back(asset);
                    continue;
                }

                if (auto assetSetup = mScriptMappings.mScriptStorage.ExecuteFunction<S>(tag, loaderFunctionName); assetSetup != SetupType{})
                {
                    auto& asset = mContainer[tag];

                    mSetupFunction(assetSetup, asset, tag, mVTS);

                    results.push_back(&asset);
                }

                if (counter)
                {
                    ++(*counter);
                }
            }
        }

        return results;
    }


    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    void AssetStorage<A, S>::Preload(const io::Tags& tags, comp::gs::mt::InitCounter& counter)
    {
        GetAssets(tags, &counter);
    }


    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    void AssetStorage<A, S>::ClearAsset(const io::Tag& tag)
    {
        mt::WriteLock locker(mMutex);
        mContainer.erase(tag);
    }


    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    void AssetStorage<A, S>::ResetAssets()
    {
        mt::WriteLock locker(mMutex);
        mContainer.clear();
    }


    //-------------------------------------------------------------------------------------------------
    template <typename A, typename S>
    A* AssetStorage<A, S>::FindAsset(const io::Tag& tag, comp::gs::mt::InitCounter* counter)
    {
        if (auto it = mContainer.find(tag); it != mContainer.end())
        {
            if (counter)
            {
                ++(*counter);
            }

            return &it->second;
        }

        return nullptr; 
    }
}
