// ASL/Algorithms/RunLengthCountFast.h
// 游程计数（不生成数据）
#ifndef ASL_ALGORITHMS_RUNLENGTHCOUNTFAST_H
#define ASL_ALGORITHMS_RUNLENGTHCOUNTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>字节序列的游程统计。</summary>
    /// <remarks>
    /// 只统计不展开：压缩率估算、位图分析等场景只需要段数与最长段，
    /// 因此单遍扫描时只维护当前段长与两个累加量。
    /// </remarks>
    class RunLengthCountFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunLengthCountFast() = delete;
        /// <summary>统计游程段数。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>段数（空输入返回 0）。</returns>
        [[nodiscard]] static SizeType Count(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[i - 1]) { ++runs; }
            }
            return runs;
        }
        /// <summary>统计最长游程长度。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>最长段长（空输入返回 0）。</returns>
        [[nodiscard]] static SizeType MaxRun(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] == data[i - 1]) { ++current; }
                else
                {
                    if (current > best) { best = current; }
                    current = 1;
                }
            }
            return current > best ? current : best;
        }
        /// <summary>取第 index 段的起点与长度。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="index">0 基段号。</param>
        /// <param name="offset">输出段起点。</param>
        /// <param name="length">输出段长度。</param>
        /// <param name="value">输出段字节值。</param>
        /// <returns>段存在返回 true。</returns>
        static bool RunAt(const Byte* data, SizeType count, SizeType index, SizeType& offset,
                          SizeType& length, Byte& value) noexcept
        {
            offset = 0;
            length = 0;
            value = 0;
            if (data == nullptr || count == 0) { return false; }
            SizeType current = 0;
            SizeType begin = 0;
            for (SizeType i = 1; i <= count; ++i)
            {
                const bool boundary = i == count || data[i] != data[begin];
                if (!boundary) { continue; }
                if (current == index)
                {
                    offset = begin;
                    length = i - begin;
                    value = data[begin];
                    return true;
                }
                ++current;
                begin = i;
            }
            return false;
        }
        /// <summary>估算 RLE 编码后的字节数（每段 value+len 两字节）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] static SizeType EstimateEncodedSize(const Byte* data, SizeType count) noexcept
        {
            return Count(data, count) * 2u;
        }
    };
}
#endif  // ASL_ALGORITHMS_RUNLENGTHCOUNTFAST_H
