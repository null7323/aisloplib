#pragma once

// ============================================================================
//  Extension/Algorithms/ArrayTwoPointer.h
//  数组双指针六件套：三数之和 / 盛水容器 / 颜色分类 / 移动零 / 合并有序 / 旋转数组
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  双指针是数组类问题的第一把工具：对撞（三数、盛水）、快慢（移动零）、
//  三路划分（荷兰国旗）、逆向填充（合并有序）。这些技巧在数据清洗、流式
//  处理、原地重排中非常常用。本文件统一实现，可用 Python 对拍。
//
//  实现要点
//  * CountThreeSum：排序 + 固定一个数 + 对撞，注意跳过重复；
//  * MaxWaterArea：左右夹逼，每次移动较矮一侧；
//  * SortColors：荷兰国旗三路划分；
//  * MoveZeroes：快慢指针，快指针扫描非零写到慢指针；
//  * MergeSortedInPlace：从后往前填充，避免覆盖；
//  * RotateRight：三次反转法（O(1) 额外空间）。
//
//  边界
//  --------------------------------------------------------------------------
//  全用有符号 Int32；k 对 n 取模，n=0 直接返回。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>数组双指针算法。</summary>
    class ArrayTwoPointer final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        ArrayTwoPointer() = delete;

        /// <summary>和为 0 的不重复三元组个数。</summary>
        [[nodiscard]] static SizeType CountThreeSum(const Int32* values, SizeType count)
        {
            if (values == nullptr || count < 3) { return 0; }
            std::vector<Int32> sorted(values, values + count);
            std::sort(sorted.begin(), sorted.end());
            SizeType found = 0;
            for (SizeType i = 0; i + 2 < count; ++i)
            {
                if (i > 0 && sorted[i] == sorted[i - 1]) { continue; }
                // 用 Int64 索引：lo/hi 会互相逼近，避免无符号回退
                Int64 lo = static_cast<Int64>(i) + 1;
                Int64 hi = static_cast<Int64>(count) - 1;
                while (lo < hi)
                {
                    const Int64 sum = static_cast<Int64>(sorted[i])
                        + sorted[static_cast<SizeType>(lo)] + sorted[static_cast<SizeType>(hi)];
                    if (sum == 0)
                    {
                        ++found;
                        const Int32 leftValue = sorted[static_cast<SizeType>(lo)];
                        const Int32 rightValue = sorted[static_cast<SizeType>(hi)];
                        while (lo < hi && sorted[static_cast<SizeType>(lo)] == leftValue) { ++lo; }
                        while (lo < hi && sorted[static_cast<SizeType>(hi)] == rightValue) { --hi; }
                    }
                    else if (sum < 0) { ++lo; }
                    else { --hi; }
                }
            }
            return found;
        }

        /// <summary>盛水容器最大面积。</summary>
        [[nodiscard]] static Int64 MaxWaterArea(const Int32* heights, SizeType count) noexcept
        {
            if (heights == nullptr || count < 2) { return 0; }
            Int64 left = 0;
            Int64 right = static_cast<Int64>(count) - 1;
            Int64 best = 0;
            while (left < right)
            {
                const Int64 leftHeight = heights[static_cast<SizeType>(left)];
                const Int64 rightHeight = heights[static_cast<SizeType>(right)];
                const Int64 height = (leftHeight < rightHeight) ? leftHeight : rightHeight;
                const Int64 area = height * (right - left);
                if (area > best) { best = area; }
                if (leftHeight < rightHeight) { ++left; }
                else { --right; }
            }
            return best;
        }

        /// <summary>颜色分类（0/1/2 原地排序）。</summary>
        static void SortColors(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return; }
            Int64 low = 0;
            Int64 middle = 0;
            Int64 high = static_cast<Int64>(count) - 1;
            while (middle <= high)
            {
                const Int32 value = values[static_cast<SizeType>(middle)];
                if (value == 0)
                {
                    std::swap(values[static_cast<SizeType>(low)],
                              values[static_cast<SizeType>(middle)]);
                    ++low;
                    ++middle;
                }
                else if (value == 1)
                {
                    ++middle;
                }
                else
                {
                    std::swap(values[static_cast<SizeType>(middle)],
                              values[static_cast<SizeType>(high)]);
                    --high;
                }
            }
        }

        /// <summary>把所有 0 移到末尾，保持非零相对顺序。</summary>
        static void MoveZeroes(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return; }
            SizeType write = 0;
            for (SizeType read = 0; read < count; ++read)
            {
                if (values[read] != 0)
                {
                    values[write++] = values[read];
                }
            }
            for (SizeType index = write; index < count; ++index)
            {
                values[index] = 0;
            }
        }

        /// <summary>原地合并两个有序数组（第一个数组尾部预留空间）。</summary>
        /// <param name="first">数组 1（容量 >= m+n）。</param>
        /// <param name="firstCount">数组 1 有效元素数 m。</param>
        /// <param name="second">数组 2。</param>
        /// <param name="secondCount">数组 2 元素数 n。</param>
        static void MergeSortedInPlace(Int32* first, SizeType firstCount,
                                       const Int32* second, SizeType secondCount) noexcept
        {
            if (first == nullptr) { return; }
            Int64 left = static_cast<Int64>(firstCount) - 1;
            Int64 right = static_cast<Int64>(secondCount) - 1;
            Int64 write = static_cast<Int64>(firstCount + secondCount) - 1;
            while (right >= 0)
            {
                if (left >= 0 && first[static_cast<SizeType>(left)]
                    > second[static_cast<SizeType>(right)])
                {
                    first[static_cast<SizeType>(write)] = first[static_cast<SizeType>(left)];
                    --left;
                }
                else
                {
                    first[static_cast<SizeType>(write)] = second[static_cast<SizeType>(right)];
                    --right;
                }
                --write;
            }
        }

        /// <summary>右旋 k 位（三次反转，O(1) 空间）。</summary>
        static void RotateRight(Int32* values, SizeType count, SizeType positions) noexcept
        {
            if (values == nullptr || count < 2) { return; }
            const SizeType shift = positions % count;
            if (shift == 0) { return; }
            std::reverse(values, values + (count - shift));
            std::reverse(values + (count - shift), values + count);
            std::reverse(values, values + count);
        }
    };
}  // namespace ASL::Algorithms
