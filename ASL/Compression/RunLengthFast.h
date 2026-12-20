// ============================================================================
//  ASL/Compression/RunLengthFast.h
//  游程编码快速路径：(值, 长度) 紧凑结构 + 单遍编码/解码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  位图、稀疏掩码与低熵传感器数据存在大量连续重复字节。通用 LZ 字典
//  对此类数据开销偏高，而游程编码只需线性扫描。本文件使用紧凑 RunLengthRun 结构
//  （值字节 + 长度字段）编码到调用方缓冲，解码按容量截断，另提供仅统计
//  游程数、最大游程与解码总长的查询，全部零内部分配。
// ============================================================================
#ifndef ASL_COMPRESSION_RUNLENGTHFAST_H
#define ASL_COMPRESSION_RUNLENGTHFAST_H

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>单个游程：重复字节值与其连续长度。</summary>
    struct RunLengthRun
    {
        /// <summary>重复出现的字节值。</summary>
        UInt8 Value = 0;
        /// <summary>连续重复的字节个数。</summary>
        SizeType Length = 0;
    };

    /// <summary>游程编码与解码工具。</summary>
    class RunLengthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunLengthFast() = delete;

        /// <summary>把字节缓冲编码为游程数组。</summary>
        /// <param name="data">输入字节缓冲。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="output">游程输出数组。</param>
        /// <param name="capacity">输出数组可容纳的游程数。</param>
        /// <returns>实际写出的游程数；容量不足时可能只编码前缀。</returns>
        [[nodiscard]] static SizeType Encode(const UInt8* data, SizeType length,
                                              RunLengthRun* output, SizeType capacity) noexcept
        {
            if (data == nullptr || length == 0 || output == nullptr || capacity == 0)
            {
                return 0;
            }
            SizeType written = 0;
            SizeType pos = 0;
            while (pos < length && written < capacity)
            {
                const UInt8 value = data[pos];
                SizeType runLength = 1;
                while (pos + runLength < length && data[pos + runLength] == value)
                {
                    ++runLength;
                }
                output[written].Value = value;
                output[written].Length = runLength;
                ++written;
                pos += runLength;
            }
            return written;
        }

        /// <summary>把游程数组解码回字节并写入输出缓冲。</summary>
        /// <param name="runs">游程数组。</param>
        /// <param name="runCount">游程个数。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出字节数；达到容量后停止。</returns>
        [[nodiscard]] static SizeType Decode(const RunLengthRun* runs, SizeType runCount,
                                              UInt8* output, SizeType capacity) noexcept
        {
            if (runs == nullptr || runCount == 0 || output == nullptr || capacity == 0)
            {
                return 0;
            }
            SizeType written = 0;
            for (SizeType i = 0; i < runCount && written < capacity; ++i)
            {
                SizeType remaining = runs[i].Length;
                if (remaining > capacity - written) { remaining = capacity - written; }
                for (SizeType j = 0; j < remaining; ++j)
                {
                    output[written++] = runs[i].Value;
                }
            }
            return written;
        }

        /// <summary>统计缓冲包含的游程个数（不写出）。</summary>
        /// <param name="data">输入字节缓冲。</param>
        /// <param name="length">输入字节数。</param>
        /// <returns>游程数；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType CountRuns(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType runs = 1;
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] != data[i - 1]) { ++runs; }
            }
            return runs;
        }

        /// <summary>计算最长游程的字节长度。</summary>
        /// <param name="data">输入字节缓冲。</param>
        /// <param name="length">输入字节数。</param>
        /// <returns>最长游程长度；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType MaxRunLength(const UInt8* data,
                                                    SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < length; ++i)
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

        /// <summary>计算游程数组解码后的总字节数。</summary>
        /// <param name="runs">游程数组。</param>
        /// <param name="runCount">游程个数。</param>
        /// <returns>解码总长度；空指针返回 0。</returns>
        [[nodiscard]] static SizeType DecodedLength(const RunLengthRun* runs,
                                                      SizeType runCount) noexcept
        {
            if (runs == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < runCount; ++i) { total += runs[i].Length; }
            return total;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_RUNLENGTHFAST_H
