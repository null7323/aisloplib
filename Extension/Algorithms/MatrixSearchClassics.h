#pragma once

// ============================================================================
//  Extension/Algorithms/MatrixSearchClassics.h
//  有序矩阵经典题：二维查找 / 第 k 小 / 负数计数
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  三题都利用“行列单调”做阶梯式扫描或值域二分，属于明确的题面求解；核心
//  `Algorithms/` 保留通用搜索。矩阵行优先展平，不复制整表。
//
//  矩阵约定
//  --------------------------------------------------------------------------
//  * `SearchSortedMatrix` / `KthSmallest`：行内与列内均**非递减**；
//  * `CountNegatives`：行内与列内均**非递增**（负数集中在左上角）；
//  * 空矩阵、空指针、k 越界均返回失败值；k 从 1 开始。
// ============================================================================

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>有序矩阵搜索。</summary>
    class MatrixSearchClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        MatrixSearchClassics() = delete;

        /// <summary>在行列非递减矩阵中查找目标值（右上角阶梯扫描）。</summary>
        [[nodiscard]] static bool SearchSortedMatrix(const Int32* matrix, SizeType rows,
                                                     SizeType cols, Int32 target) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0)
            {
                return false;
            }
            SizeType row = 0;
            SizeType column = cols - 1;
            while (row < rows)
            {
                const Int32 value = matrix[row * cols + column];
                if (value == target)
                {
                    return true;
                }
                if (value > target)
                {
                    if (column == 0)
                    {
                        return false;
                    }
                    --column;
                }
                else
                {
                    ++row;
                }
            }
            return false;
        }

        /// <summary>行列非递减矩阵中第 k 小元素（k 从 1 起）。</summary>
        /// <returns>k 合法且矩阵非空返回 true。</returns>
        [[nodiscard]] static bool KthSmallest(const Int32* matrix, SizeType rows, SizeType cols,
                                              SizeType k, Int32& value) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0 || k == 0
                || k > rows * cols)
            {
                return false;
            }
            Int64 low = matrix[0];
            Int64 high = matrix[rows * cols - 1];
            while (low < high)
            {
                const Int64 middle = low + (high - low) / 2;
                // 统计 <= middle 的元素数：列指针只向右收缩，整体 O(rows + cols)。
                SizeType count = 0;
                Int64 column = static_cast<Int64>(cols) - 1;
                for (SizeType row = 0; row < rows; ++row)
                {
                    while (column >= 0
                           && static_cast<Int64>(matrix[row * cols
                                                        + static_cast<SizeType>(column)]) > middle)
                    {
                        --column;
                    }
                    if (column < 0)
                    {
                        break;
                    }
                    count += static_cast<SizeType>(column) + 1;
                }
                if (count >= k)
                {
                    high = middle;
                }
                else
                {
                    low = middle + 1;
                }
            }
            value = static_cast<Int32>(low);
            return true;
        }

        /// <summary>行列非递增矩阵中的负数个数（右上角阶梯扫描）。</summary>
        [[nodiscard]] static SizeType CountNegatives(const Int32* matrix, SizeType rows,
                                                     SizeType cols) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0)
            {
                return 0;
            }
            SizeType row = 0;
            SizeType column = cols - 1;
            SizeType count = 0;
            while (row < rows && column < cols)
            {
                if (matrix[row * cols + column] < 0)
                {
                    // 该列从 row 往下全是负数。
                    count += rows - row;
                    if (column == 0)
                    {
                        break;
                    }
                    --column;
                }
                else
                {
                    ++row;
                }
            }
            return count;
        }
    };
}  // namespace ASL::Algorithms
