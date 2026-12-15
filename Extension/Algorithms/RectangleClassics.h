#pragma once

// ============================================================================
//  Extension/Algorithms/RectangleClassics.h
//  矩形算法两件套：柱状图最大矩形 / 二进制矩阵最大矩形
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  单调栈的经典应用。柱状图问题用"高度递增栈"在 O(n) 内找出最大矩形；
//  二进制矩阵则把每一行当作柱状图的底，逐行复用前者，得到 O(rows*cols)。
//  这是面试高频题，也是图像分析（最大空白区域）的实用工具。
//
//  实现要点
//  * LargestRectangleInHistogram：栈中存下标，遇更矮柱弹出并计算面积；
//  * MaximalRectangleInBinaryMatrix：逐行累加高度，调用前者。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入返回 0；矩阵元素非 0 即视为 1。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>矩形算法。</summary>
    class RectangleClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        RectangleClassics() = delete;

        /// <summary>柱状图最大矩形面积。</summary>
        /// <param name="heights">柱高。</param>
        /// <param name="count">柱数。</param>
        /// <returns>最大面积。</returns>
        [[nodiscard]] static Int64 LargestRectangleInHistogram(const Int32* heights,
                                                              SizeType count) noexcept
        {
            if (heights == nullptr || count == 0) { return 0; }
            std::vector<SizeType> stack;
            Int64 best = 0;
            for (SizeType i = 0; i <= count; ++i)
            {
                const Int32 current = (i == count) ? 0 : heights[i];
                while (!stack.empty() && heights[stack.back()] > current)
                {
                    const SizeType top = stack.back();
                    stack.pop_back();
                    const Int64 height = heights[top];
                    const Int64 width = stack.empty()
                        ? static_cast<Int64>(i)
                        : static_cast<Int64>(i) - static_cast<Int64>(stack.back()) - 1;
                    const Int64 area = height * width;
                    if (area > best) { best = area; }
                }
                stack.push_back(i);
            }
            return best;
        }

        /// <summary>二进制矩阵最大矩形面积。</summary>
        /// <param name="matrix">行主序 0/1 矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>最大面积。</returns>
        [[nodiscard]] static Int64 MaximalRectangleInBinaryMatrix(const Int32* matrix,
                                                                 SizeType rows,
                                                                 SizeType columns) noexcept
        {
            if (matrix == nullptr || rows == 0 || columns == 0) { return 0; }
            std::vector<Int32> heights(columns, 0);
            Int64 best = 0;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const Int32 value = matrix[row * columns + column];
                    heights[column] = (value != 0) ? (heights[column] + 1) : 0;
                }
                const Int64 area = LargestRectangleInHistogram(heights.data(), columns);
                if (area > best) { best = area; }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms
