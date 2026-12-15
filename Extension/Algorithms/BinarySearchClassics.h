#pragma once

// ============================================================================
//  Extension/Algorithms/BinarySearchClassics.h
//  二分与选择五件套：旋转数组搜索 / 二分边界 / 快速选择 / 螺旋矩阵 / 旋转矩阵
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  二分最难的是"边界"与"旋转"这两种变体，快速选择是 O(n) 求第 K 大的经典
//  解法，两个矩阵题考验下标映射的细心程度。这些都是算法面试与数据处理中的
//  高频件，且都容易写出差一错误。
//
//  实现要点
//  * SearchRotated：先判哪半有序，再决定收缩方向；
//  * LowerBound / UpperBound：半开区间 [lo, hi) 的一致写法；
//  * QuickSelect：三路划分后按排名收缩；
//  * SpiralOrder：四边界收缩，注意最后两趟的条件判断；
//  * Rotate90：新坐标 (j, n-1-i) 映射。
//
//  边界
//  --------------------------------------------------------------------------
//  中点一律用 lo + (hi - lo) / 2 防溢出；k 从 1 起。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>二分与选择算法。</summary>
    class BinarySearchClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        BinarySearchClassics() = delete;

        /// <summary>在旋转有序数组中搜索目标下标（无则 -1）。</summary>
        [[nodiscard]] static Int32 SearchRotated(const Int32* values, SizeType count,
                                                  Int32 target) noexcept
        {
            if (values == nullptr || count == 0) { return -1; }
            Int64 low = 0;
            Int64 high = static_cast<Int64>(count) - 1;
            while (low <= high)
            {
                // 用 low + (high-low)/2 防止 low+high 溢出
                const Int64 middle = low + (high - low) / 2;
                if (values[static_cast<SizeType>(middle)] == target)
                {
                    return static_cast<Int32>(middle);
                }
                if (values[static_cast<SizeType>(low)] <= values[static_cast<SizeType>(middle)])
                {
                    if (values[static_cast<SizeType>(low)] <= target
                        && target < values[static_cast<SizeType>(middle)])
                    {
                        high = middle - 1;
                    }
                    else
                    {
                        low = middle + 1;
                    }
                }
                else
                {
                    if (values[static_cast<SizeType>(middle)] < target
                        && target <= values[static_cast<SizeType>(high)])
                    {
                        low = middle + 1;
                    }
                    else
                    {
                        high = middle - 1;
                    }
                }
            }
            return -1;
        }

        /// <summary>第一个大于等于 target 的下标（无则 count）。</summary>
        [[nodiscard]] static SizeType LowerBound(const Int32* values, SizeType count,
                                                 Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (values[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }

        /// <summary>最后一个小于等于 target 的下标（无则 -1）。</summary>
        [[nodiscard]] static Int32 UpperBoundIndex(const Int32* values, SizeType count,
                                                    Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (values[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            return (low == 0) ? -1 : static_cast<Int32>(low - 1);
        }

        /// <summary>第 k 大元素（k 从 1 起）。</summary>
        [[nodiscard]] static Int32 QuickSelect(Int32* values, SizeType count, SizeType k)
        {
            if (values == nullptr || count == 0 || k == 0 || k > count) { return -1; }
            // 三路划分（荷兰国旗）
            SizeType low = 0;
            SizeType high = count - 1;
            const SizeType wanted = count - k;   // 转为升序第 wanted 位（0 起）
            while (true)
            {
                if (low >= high) { return values[low]; }
                const Int32 pivot = values[low + (high - low) / 2];
                SizeType less = low;
                SizeType index = low;
                SizeType greater = high;
                while (index <= greater)
                {
                    if (values[index] < pivot)
                    {
                        const Int32 temporary = values[less];
                        values[less] = values[index];
                        values[index] = temporary;
                        ++less;
                        ++index;
                    }
                    else if (values[index] > pivot)
                    {
                        const Int32 temporary = values[greater];
                        values[greater] = values[index];
                        values[index] = temporary;
                        if (greater == 0) { break; }   // 防御：理论上不会发生
                        --greater;
                    }
                    else
                    {
                        ++index;
                    }
                }
                if (wanted < less) { high = less; }
                else if (wanted > greater) { low = greater + 1; }
                else { return values[wanted]; }
            }
        }

        /// <summary>螺旋顺序输出矩阵元素。</summary>
        /// <param name="cells">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="output">输出（容量 >= rows*columns）。</param>
        /// <returns>输出元素数。</returns>
        [[nodiscard]] static SizeType SpiralOrder(const Int32* cells, SizeType rows,
                                                   SizeType columns, Int32* output) noexcept
        {
            if (cells == nullptr || output == nullptr || rows == 0 || columns == 0) { return 0; }
            // 有符号边界，避免 top/bottom 在空矩阵时回绕
            Int64 top = 0;
            Int64 bottom = static_cast<Int64>(rows) - 1;
            Int64 left = 0;
            Int64 right = static_cast<Int64>(columns) - 1;
            SizeType produced = 0;
            while (top <= bottom && left <= right)
            {
                for (Int64 c = left; c <= right; ++c)
                {
                    output[produced++] = cells[static_cast<SizeType>(top) * columns
                        + static_cast<SizeType>(c)];
                }
                ++top;
                for (Int64 r = top; r <= bottom; ++r)
                {
                    output[produced++] = cells[static_cast<SizeType>(r) * columns
                        + static_cast<SizeType>(right)];
                }
                --right;
                if (top <= bottom)
                {
                    for (Int64 c = right; c >= left; --c)
                    {
                        output[produced++] = cells[static_cast<SizeType>(bottom) * columns
                            + static_cast<SizeType>(c)];
                    }
                    --bottom;
                }
                if (left <= right)
                {
                    for (Int64 r = bottom; r >= top; --r)
                    {
                        output[produced++] = cells[static_cast<SizeType>(r) * columns
                            + static_cast<SizeType>(left)];
                    }
                    ++left;
                }
            }
            return produced;
        }

        /// <summary>矩阵顺时针旋转 90 度。</summary>
        /// <param name="cells">n*n 行主序。</param>
        /// <param name="size">阶数。</param>
        /// <param name="output">输出 n*n。</param>
        static void Rotate90(const Int32* cells, SizeType size, Int32* output) noexcept
        {
            if (cells == nullptr || output == nullptr) { return; }
            for (SizeType row = 0; row < size; ++row)
            {
                for (SizeType column = 0; column < size; ++column)
                {
                    output[column * size + (size - 1 - row)] = cells[row * size + column];
                }
            }
        }
    };
}  // namespace ASL::Algorithms
