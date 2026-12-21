// ============================================================================
//  ASL/Algorithms/LongestRunFast.h
//  连续相同字节最长游程、游程总数与起始位置统计（单遍扫描）
// ============================================================================
#ifndef ASL_ALGORITHMS_LONGESTRUNFAST_H
#define ASL_ALGORITHMS_LONGESTRUNFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>连续相同字节游程统计工具。</summary>
    class LongestRunFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LongestRunFast() = delete;

        /// <summary>统计指定字节值的最长连续游程。</summary>
        /// <param name="data">字节数组；count 为 0 时可为空。</param>
        /// <param name="count">字节数。</param>
        /// <param name="value">要匹配的字节值。</param>
        /// <param name="start">可选输出：最长游程起始下标。</param>
        /// <returns>最长游程长度；无匹配返回 0。</returns>
        [[nodiscard]] static SizeType LongestRun(const UInt8* data, SizeType count,
                                                   UInt8 value,
                                                   SizeType* start = nullptr) noexcept
        {
            if (start != nullptr) { *start = 0; }
            if (data == nullptr || count == 0) { return 0; }
            SizeType bestLength = 0;
            SizeType bestStart = 0;
            SizeType index = 0;
            while (index < count)
            {
                if (data[index] != value)
                {
                    ++index;
                    continue;
                }
                const SizeType runStart = index;
                while (index < count && data[index] == value) { ++index; }
                const SizeType runLength = index - runStart;
                if (runLength > bestLength)
                {
                    bestLength = runLength;
                    bestStart = runStart;
                }
            }
            if (start != nullptr) { *start = bestStart; }
            return bestLength;
        }

        /// <summary>统计任意字节值的最长连续游程。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="start">输出：最长游程起始下标（无数据为 0）。</param>
        /// <param name="value">输出：最长游程的字节值（无数据为 0）。</param>
        /// <returns>最长游程长度。</returns>
        [[nodiscard]] static SizeType LongestEqualRun(const UInt8* data, SizeType count,
                                                        SizeType& start,
                                                        UInt8& value) noexcept
        {
            start = 0;
            value = 0;
            if (data == nullptr || count == 0) { return 0; }
            SizeType bestLength = 1;
            SizeType bestStart = 0;
            UInt8 bestValue = data[0];
            SizeType index = 0;
            while (index < count)
            {
                const SizeType runStart = index;
                const UInt8 current = data[index];
                while (index < count && data[index] == current) { ++index; }
                const SizeType runLength = index - runStart;
                if (runLength > bestLength)
                {
                    bestLength = runLength;
                    bestStart = runStart;
                    bestValue = current;
                }
            }
            start = bestStart;
            value = bestValue;
            return bestLength;
        }

        /// <summary>统计字节数组中极大连续游程的段数。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>游程段数；空输入返回 0。</returns>
        [[nodiscard]] static SizeType CountRuns(const UInt8* data,
                                                 SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                if (data[index] != data[index - 1]) { ++runs; }
            }
            return runs;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_LONGESTRUNFAST_H
