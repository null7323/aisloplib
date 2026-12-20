// ============================================================================
//  ASL/Buffers/BufferRepeatFast.h
//  周期缓冲填充与最小周期计算：KMP 前缀函数 + 按模复制
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  测试数据铺设、纹理填充与块重复检测需要判断缓冲的最短周期并生成周期
//  内容。逐候选周期暴力比较是 O(n²)；本文件用 KMP 前缀函数一次求出最小
//  周期，再按周期下标批量写入目标缓冲，并支持整段单字节填充。
// ============================================================================
#ifndef ASL_BUFFERS_BUFFERREPEATFAST_H
#define ASL_BUFFERS_BUFFERREPEATFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Buffers
{
    /// <summary>周期缓冲填充与周期长度计算工具。</summary>
    class BufferRepeatFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BufferRepeatFast() = delete;

        /// <summary>把模式重复写入目标缓冲，末尾不足一个周期时截断。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="length">要写入的字节数。</param>
        /// <param name="pattern">周期模式。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入字节数（等于 length）；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Repeat(UInt8* destination, SizeType length,
                                              const UInt8* pattern,
                                              SizeType patternLength) noexcept
        {
            if (destination == nullptr || pattern == nullptr || patternLength == 0)
            {
                return 0;
            }
            SizeType p = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                destination[i] = pattern[p];
                if (++p == patternLength) { p = 0; }
            }
            return length;
        }

        /// <summary>计算缓冲的最小周期长度（允许末尾为不完整周期）。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>最小周期；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType MinimalPeriod(const UInt8* data, SizeType length)
        {
            if (data == nullptr || length == 0) { return 0; }
            if (length == 1) { return 1; }
            Collections::List<SizeType> prefix;
            prefix.Resize(length);
            prefix[0] = 0;
            for (SizeType i = 1; i < length; ++i)
            {
                SizeType j = prefix[i - 1];
                while (j > 0 && data[i] != data[j]) { j = prefix[j - 1]; }
                if (data[i] == data[j]) { ++j; }
                prefix[i] = j;
            }
            return length - prefix[length - 1];
        }

        /// <summary>判断缓冲是否由长度 unitLength 的重复单元组成。</summary>
        /// <param name="data">缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="unitLength">单元长度，必须为 0 到 length 之间。</param>
        /// <returns>每个字节都等于 data[i % unitLength] 时返回 true。</returns>
        [[nodiscard]] static bool IsRepeating(const UInt8* data, SizeType length,
                                                SizeType unitLength) noexcept
        {
            if (data == nullptr) { return length == 0; }
            if (unitLength == 0 || unitLength > length) { return false; }
            for (SizeType i = unitLength; i < length; ++i)
            {
                if (data[i] != data[i % unitLength]) { return false; }
            }
            return true;
        }

        /// <summary>用单字节值填充整个缓冲。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">填充字节。</param>
        /// <returns>写入字节数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Fill(UInt8* destination, SizeType length,
                                            UInt8 value) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { destination[i] = value; }
            return length;
        }
    };
}  // namespace ASL::Buffers

#endif  // ASL_BUFFERS_BUFFERREPEATFAST_H
