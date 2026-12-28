///////////////////////////////////////////////////////////////////////
// Layout.h
//
//  Copyright 01/11/2026 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//
//  #include "UI/Widgets/Layout.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "MathFacade.h"
#include "YagetCore.h"


namespace yaget::io
{
    struct MessagingBuffer;
}

namespace yaget::ui
{
    namespace widgets
    {
        //------------------------------------------------------------------------------------------------
        struct Container
        {
            using Children = std::vector<Container>;

            // NOTE(eg) this is only for debug purpose
            std::string mDebugName;
            math::Box mBox{ DirectX::SimpleMath::Vector3::Zero, DirectX::SimpleMath::Vector3::One };
            Children mChildren;
            // this is only for binary serialization needed space per one Container struct
            // Serialization preserves:
            //  * text up to 31 characters in length (32 including null terminated),
            //  * Min and Max size of container (math::Box)
            //  * size_t for number of children
            //  * for any children repeat Serialization on that child.
            static constexpr size_t NameSizeof = sizeof(char[32]);
            static constexpr size_t BoxSizeof = sizeof(math::Box);
            static constexpr size_t NumSizeof = sizeof(size_t);
            static constexpr size_t Sizeof = NameSizeof + BoxSizeof + NumSizeof;

            math3d::Vector3 GetSize() const { return mBox.GetSize(); }

            auto operator<=>(const Container&) const = default;
        };


        void Serialize(const Container& container, yaget::io::MessagingBuffer& messaging);
        void Deserialize(Container& container, const yaget::io::MessagingBuffer& messaging);

        struct Layout
        {
            enum class Orient
            {
                NotUsed,
                Vertical,
                Horizontal
            };

            Container* mContainer{};
            Orient mOrient{ Orient::NotUsed };

            Layout* mNextLayout{};
        };


        //------------------------------------------------------------------------------------------------
        void CalcLayout(Layout& layout);
        void AdjustContainers(Container& container, float x, float y);

    }

}
