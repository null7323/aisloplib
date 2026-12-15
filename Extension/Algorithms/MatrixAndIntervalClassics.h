#pragma once

// ============================================================================
//  Extension/Algorithms/MatrixAndIntervalClassics.h
//  矩阵置零 / 杨辉三角行 / 合并区间 / 插入区间（具体问题求解）
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  这四题有明确题面语义，不属于通用底层；按项目约定物理分组到 Extension，
//  命名空间仍为 ASL::*。内部只用 vector + sort，不引入额外抽象层。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `SetMatrixZeroes`：行优先展平矩阵；任一元素为 0 则整行整列置 0（原地）；
//  * `PascalRow`：返回第 row 行（0 起）的 row+1 个 UInt64 值；容量不足返回 0；
//  * `MergeIntervals`：输入为 (start,end) 扁平对；start > end 视为非法返回 0；
//    按 start 升序合并重叠（next.start <= current.end 即合并）；
//  * `InsertInterval`：在原区间集合上插入 [start,end] 后再合并；
//    输出容量按 count+1 校验。
//  所有输出函数在指针为空、容量不足或参数非法时返回 0 且不写输出。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>矩阵与区间经典问题求解器。</summary>
    class MatrixAndIntervalClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        MatrixAndIntervalClassics() = delete;

        /// <summary>把含 0 的行与列整体置零（原地）。</summary>
        /// <param name="matrix">行优先展平的矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        static void SetMatrixZeroes(Int64* matrix, SizeType rows, SizeType cols)
        {
            if (matrix == nullptr || rows == 0 || cols == 0)
            {
                return;
            }
            std::vector<UInt8> zeroRows(rows, 0);
            std::vector<UInt8> zeroCols(cols, 0);
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    if (matrix[r * cols + c] == 0)
                    {
                        zeroRows[r] = 1;
                        zeroCols[c] = 1;
                    }
                }
            }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    if (zeroRows[r] != 0 || zeroCols[c] != 0)
                    {
                        matrix[r * cols + c] = 0;
                    }
                }
            }
        }

        /// <summary>杨辉三角第 row 行（0 起）。</summary>
        /// <param name="row">行号。</param>
        /// <param name="output">输出数组，至少 row+1 项。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入的元素个数；参数非法返回 0。</returns>
        static SizeType PascalRow(UInt32 row, UInt64* output, SizeType capacity)
        {
            if (output == nullptr || capacity == 0)
            {
                return 0;
            }
            const SizeType needed = static_cast<SizeType>(row) + 1;
            if (capacity < needed)
            {
                return 0;
            }
            output[0] = 1;
            for (SizeType i = 1; i < needed; ++i)
            {
                output[i] = 1;
            }
            for (SizeType i = 1; i < needed; ++i)
            {
                for (SizeType j = i - 1; j > 0; --j)
                {
                    output[j] += output[j - 1];
                }
            }
            return needed;
        }

        /// <summary>按起点排序并合并重叠区间。</summary>
        /// <param name="intervals">(start,end) 扁平数组。</param>
        /// <param name="count">区间数。</param>
        /// <param name="output">输出 (start,end) 扁平数组。</param>
        /// <param name="capacity">输出可容纳的区间数（不是元素数）。</param>
        /// <returns>合并后的区间数；参数非法返回 0。</returns>
        static SizeType MergeIntervals(const Int64* intervals, SizeType count,
                                       Int64* output, SizeType capacity)
        {
            if (intervals == nullptr || count == 0 || output == nullptr || capacity < count)
            {
                return 0;
            }
            std::vector<std::pair<Int64, Int64>> ranges;
            ranges.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 start = intervals[i * 2];
                const Int64 end = intervals[i * 2 + 1];
                if (start > end)
                {
                    return 0;
                }
                ranges.emplace_back(start, end);
            }
            std::sort(ranges.begin(), ranges.end());

            SizeType produced = 0;
            Int64 currentStart = ranges[0].first;
            Int64 currentEnd = ranges[0].second;
            for (SizeType i = 1; i < ranges.size(); ++i)
            {
                if (ranges[i].first <= currentEnd)
                {
                    if (ranges[i].second > currentEnd)
                    {
                        currentEnd = ranges[i].second;
                    }
                }
                else
                {
                    output[produced * 2] = currentStart;
                    output[produced * 2 + 1] = currentEnd;
                    ++produced;
                    currentStart = ranges[i].first;
                    currentEnd = ranges[i].second;
                }
            }
            output[produced * 2] = currentStart;
            output[produced * 2 + 1] = currentEnd;
            return produced + 1;
        }

        /// <summary>插入一个区间并合并。</summary>
        /// <param name="intervals">(start,end) 扁平数组。</param>
        /// <param name="count">区间数。</param>
        /// <param name="start">新区间起点。</param>
        /// <param name="end">新区间终点。</param>
        /// <param name="output">输出 (start,end) 扁平数组。</param>
        /// <param name="capacity">输出可容纳的区间数（>= count+1）。</param>
        /// <returns>合并后的区间数；参数非法返回 0。</returns>
        static SizeType InsertInterval(const Int64* intervals, SizeType count,
                                       Int64 start, Int64 end,
                                       Int64* output, SizeType capacity)
        {
            if (start > end || output == nullptr || capacity < count + 1)
            {
                return 0;
            }
            if (count > 0 && intervals == nullptr)
            {
                return 0;
            }
            std::vector<std::pair<Int64, Int64>> ranges;
            ranges.reserve(count + 1);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 left = intervals[i * 2];
                const Int64 right = intervals[i * 2 + 1];
                if (left > right)
                {
                    return 0;
                }
                ranges.emplace_back(left, right);
            }
            ranges.emplace_back(start, end);
            std::sort(ranges.begin(), ranges.end());

            SizeType produced = 0;
            Int64 currentStart = ranges[0].first;
            Int64 currentEnd = ranges[0].second;
            for (SizeType i = 1; i < ranges.size(); ++i)
            {
                if (ranges[i].first <= currentEnd)
                {
                    if (ranges[i].second > currentEnd)
                    {
                        currentEnd = ranges[i].second;
                    }
                }
                else
                {
                    output[produced * 2] = currentStart;
                    output[produced * 2 + 1] = currentEnd;
                    ++produced;
                    currentStart = ranges[i].first;
                    currentEnd = ranges[i].second;
                }
            }
            output[produced * 2] = currentStart;
            output[produced * 2 + 1] = currentEnd;
            return produced + 1;
        }
    };
}  // namespace ASL::Algorithms
