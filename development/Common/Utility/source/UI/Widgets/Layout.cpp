#include "UI/Widgets/Layout.h"


YAGET_COMPILE_SUPPRESS_START(4189, "local variable is initialized but not referenced")

//------------------------------------------------------------------------------------------------
void yaget::ui::widgets::CalcLayout(Layout& layout)
{
    auto container = layout.mContainer;
    auto size = container->GetSize();

    if (!container->mChildren.empty())
    {
        auto order = layout.mOrient;

        if (order == Layout::Orient::Vertical)
        {
            auto childPos = size.y / container->mChildren.size();
            auto startPos = container->mBox.mMin.y;

            for (auto& child : container->mChildren)
            {
                child.mBox.mMin.y = startPos;
                startPos += childPos;
                child.mBox.mMax.y = startPos;
            }

            container->mChildren.back().mBox.mMax.y = container->mBox.mMax.y;
        }
        else if (order == Layout::Orient::Horizontal)
        {
            auto childPos = size.x / container->mChildren.size();
            auto startPos = container->mBox.mMin.x;

            for (auto& child : container->mChildren)
            {
                child.mBox.mMin.x = startPos;
                startPos += childPos;
                child.mBox.mMax.x = startPos;
            }

            container->mChildren.back().mBox.mMax.x = container->mBox.mMax.x;
        }
    }

    if (layout.mNextLayout)
    {
        CalcLayout(*layout.mNextLayout);
    }
}


//------------------------------------------------------------------------------------------------
void yaget::ui::widgets::AdjustContainers(Container& container, float x, float y)
{
    math3d::Vector3 s{ x, y, 1.0f };
    container.mBox.mMin *= s;
    container.mBox.mMax *= s;

    for (auto& child : container.mChildren)
    {
        AdjustContainers(child, x, y);
    }
}


YAGET_COMPILE_SUPPRESS_END
