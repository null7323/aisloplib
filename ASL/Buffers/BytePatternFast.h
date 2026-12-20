// ============================================================================
//  ASL/Buffers/BytePatternFast.h
//  字节模式与批量变换快速路径：单遍查找、重复填充与密钥异或
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  协议拆包、填充区检查与简单混淆常在字节缓冲上执行单字节查找、重复
//  模式填充与异或。逐次调用高级容器接口会引入迭代器与边界检查开销；
//  本文件直接以指针与长度推进，FindAny 先用 256 项位图标记目标字节，
//  填充与检查按周期下标取模，全部无分配。
// ============================================================================
#ifndef ASL_BUFFERS_BYTEPATTERNFAST_H
#define ASL_BUFFERS_BYTEPATTERNFAST_H

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>字节缓冲查找、周期填充与异或工具。</summary>
    class BytePatternFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BytePatternFast() = delete;

        /// <summary>查找指定字节首次出现位置。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>首次出现的下标；未找到或空缓冲返回 length。</returns>
        [[nodiscard]] static SizeType FindByte(const UInt8* data, SizeType length,
                                                UInt8 value) noexcept
        {
            if (data == nullptr) { return length; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == value) { return i; }
            }
            return length;
        }

        /// <summary>查找任意目标字节首次出现位置（目标集合构建 256 项位图）。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="needles">目标字节数组。</param>
        /// <param name="needleCount">目标字节个数。</param>
        /// <returns>首次命中下标；未命中、空输入或空集合返回 length。</returns>
        [[nodiscard]] static SizeType FindAny(const UInt8* data, SizeType length,
                                               const UInt8* needles,
                                               SizeType needleCount) noexcept
        {
            if (data == nullptr || needles == nullptr || needleCount == 0)
            {
                return length;
            }
            bool table[256] = {};
            for (SizeType i = 0; i < needleCount; ++i) { table[needles[i]] = true; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (table[data[i]]) { return i; }
            }
            return length;
        }

        /// <summary>统计指定字节在缓冲中的出现次数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">目标字节。</param>
        /// <returns>出现次数；空缓冲返回 0。</returns>
        [[nodiscard]] static SizeType CountByte(const UInt8* data, SizeType length,
                                                 UInt8 value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == value) { ++count; }
            }
            return count;
        }

        /// <summary>用周期模式重复填充目标缓冲。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="length">目标字节数。</param>
        /// <param name="pattern">周期模式字节。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入字节数（等于 length）；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType FillPattern(UInt8* destination, SizeType length,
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

        /// <summary>检查缓冲是否完全由周期模式重复组成（末周期可截断）。</summary>
        /// <param name="data">待检查缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="pattern">周期模式字节。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>完全匹配返回 true；参数非法或空模式返回 false。</returns>
        [[nodiscard]] static bool CheckPattern(const UInt8* data, SizeType length,
                                                 const UInt8* pattern,
                                                 SizeType patternLength) noexcept
        {
            if (data == nullptr || pattern == nullptr || patternLength == 0)
            {
                return false;
            }
            SizeType p = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] != pattern[p]) { return false; }
                if (++p == patternLength) { p = 0; }
            }
            return true;
        }

        /// <summary>原地反转字节顺序。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        static void Reverse(UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 2) { return; }
            SizeType left = 0;
            SizeType right = length - 1;
            while (left < right)
            {
                const UInt8 temp = data[left];
                data[left] = data[right];
                data[right] = temp;
                ++left;
                --right;
            }
        }

        /// <summary>原地用单字节密钥异或缓冲。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="key">异或密钥。</param>
        /// <returns>处理的字节数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType XorInPlace(UInt8* data, SizeType length,
                                                   UInt8 key) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i) { data[i] ^= key; }
            return length;
        }
    };
}  // namespace ASL::Buffers

#endif  // ASL_BUFFERS_BYTEPATTERNFAST_H
