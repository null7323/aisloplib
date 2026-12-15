#pragma once

// ============================================================================
//  Extension/Algorithms/RainWater.h
//  接雨水：逐柱积水量 / 总积水量（双指针）、盛最多水的容器（对撞双指针）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Algorithms/Monotonic.h` 用单调栈解决「直方图最大矩形」，但接雨水是另一条
//  前缀极值约束：每根柱子上方能存多少水，只取决于它左右两侧最高的柱子里较矮
//  的那一根。双指针法可以在 O(n) 时间、O(1) 额外空间内同时给出总水量与逐柱
//  水量；「盛最多水」则是同一族的两端对撞问题。本文件把两者放在一起，并明确
//  高度与面积的整数语义。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `heights[i]` 是第 i 根柱子的高度；输入按约定应非负，负值一律按 0 处理；
//  * 逐柱水量：`max(0, min(左侧最高, 右侧最高) - heights[i])`，两端柱子
//    不可能存水；
//  * `ContainerWithMostWater` 选两根柱子与 x 轴围成容器，面积 =
//    `min(h[l], h[r]) * (r - l)`，返回最大面积；柱数不足 2 返回 0；
//  * 输入为空或指针为空（`count > 0`）时返回 0 / 失败，不写任何输出。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  水量与面积都按 `Int64` 计算；高度与横坐标跨度之积应落在 `Int64` 范围内，
//  本文件不做饱和处理。
//
//  复杂度
//  --------------------------------------------------------------------------
//  两个接口均为时间 O(n)、额外空间 O(1)。
// ============================================================================

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>接雨水与最大容器求解器。</summary>
    class RainWater final
    {
    public:
        /// <summary>计算逐柱积水量，并返回总积水量。</summary>
        /// <param name="heights">柱高数组，负值按 0 处理。</param>
        /// <param name="count">柱数。</param>
        /// <param name="water">输出逐柱水量，至少 `count` 项。</param>
        /// <returns>总积水量；输入非法返回 0 且不写输出。</returns>
        [[nodiscard]] static Int64 BuildProfile(const Int64* heights, SizeType count,
                                                Int64* water) noexcept
        {
            if (count == 0)
            {
                return 0;
            }
            if (heights == nullptr || water == nullptr)
            {
                return 0;
            }

            SizeType left = 0;
            SizeType right = count - 1;
            Int64 leftMax = 0;
            Int64 rightMax = 0;
            Int64 total = 0;
            while (left <= right)
            {
                const Int64 leftHeight = ClampHeight(heights[left]);
                const Int64 rightHeight = ClampHeight(heights[right]);
                if (leftMax <= rightMax)
                {
                    if (leftHeight < leftMax)
                    {
                        water[left] = leftMax - leftHeight;
                        total += water[left];
                    }
                    else
                    {
                        water[left] = 0;
                        leftMax = leftHeight;
                    }
                    ++left;
                }
                else
                {
                    if (rightHeight < rightMax)
                    {
                        water[right] = rightMax - rightHeight;
                        total += water[right];
                    }
                    else
                    {
                        water[right] = 0;
                        rightMax = rightHeight;
                    }
                    if (right == 0)
                    {
                        break;
                    }
                    --right;
                }
            }
            return total;
        }

        /// <summary>计算总积水量（不输出逐柱水量）。</summary>
        /// <param name="heights">柱高数组，负值按 0 处理。</param>
        /// <param name="count">柱数。</param>
        /// <returns>总积水量；输入非法或柱数不足 2 返回 0。</returns>
        [[nodiscard]] static Int64 TotalTrapped(const Int64* heights, SizeType count) noexcept
        {
            if (heights == nullptr || count < 2)
            {
                return 0;
            }

            SizeType left = 0;
            SizeType right = count - 1;
            Int64 leftMax = 0;
            Int64 rightMax = 0;
            Int64 total = 0;
            while (left <= right)
            {
                const Int64 leftHeight = ClampHeight(heights[left]);
                const Int64 rightHeight = ClampHeight(heights[right]);
                if (leftMax <= rightMax)
                {
                    if (leftHeight < leftMax)
                    {
                        total += leftMax - leftHeight;
                    }
                    else
                    {
                        leftMax = leftHeight;
                    }
                    ++left;
                }
                else
                {
                    if (rightHeight < rightMax)
                    {
                        total += rightMax - rightHeight;
                    }
                    else
                    {
                        rightMax = rightHeight;
                    }
                    if (right == 0)
                    {
                        break;
                    }
                    --right;
                }
            }
            return total;
        }

        /// <summary>两根柱子与 x 轴围成的最大容器面积。</summary>
        /// <param name="heights">柱高数组，负值按 0 处理。</param>
        /// <param name="count">柱数。</param>
        /// <returns>最大面积；柱数不足 2 或输入非法返回 0。</returns>
        [[nodiscard]] static Int64 ContainerWithMostWater(const Int64* heights,
                                                          SizeType count) noexcept
        {
            if (heights == nullptr || count < 2)
            {
                return 0;
            }

            SizeType left = 0;
            SizeType right = count - 1;
            Int64 best = 0;
            while (left < right)
            {
                const Int64 leftHeight = ClampHeight(heights[left]);
                const Int64 rightHeight = ClampHeight(heights[right]);
                const Int64 shorter = (leftHeight < rightHeight) ? leftHeight : rightHeight;
                const Int64 width = static_cast<Int64>(right - left);
                const Int64 area = shorter * width;
                if (area > best)
                {
                    best = area;
                }
                if (leftHeight <= rightHeight)
                {
                    ++left;
                }
                else
                {
                    --right;
                }
            }
            return best;
        }

    private:
        /// <summary>负高度按 0 处理。</summary>
        [[nodiscard]] static Int64 ClampHeight(Int64 height) noexcept
        {
            return (height > 0) ? height : 0;
        }
    };
}  // namespace ASL::Algorithms
