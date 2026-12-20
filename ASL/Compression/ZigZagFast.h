// ============================================================================
//  ASL/Compression/ZigZagFast.h
//  ZigZag 有符号映射与差分编码：小负数映射为正整数并支持数组往返
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  变长整数编码对绝对值小的负数会占用满字节，而时间序列相邻差值通常
//  接近零。本文件提供 32/64 位 ZigZag 映射（0,-1,1,-2,2... → 0,1,2,3,4...）
//  与数组差分/ZigZag 组合编码，全部纯位运算无分支，解码可逆且可用于
//  增量压缩前端。
// ============================================================================
#ifndef ASL_COMPRESSION_ZIGZAGFAST_H
#define ASL_COMPRESSION_ZIGZAGFAST_H

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>有符号整数 ZigZag 映射与数组差分编码工具。</summary>
    class ZigZagFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZigZagFast() = delete;

        /// <summary>把 32 位有符号整数映射为无符号 ZigZag 码。</summary>
        /// <param name="value">有符号输入。</param>
        /// <returns>ZigZag 编码值。</returns>
        [[nodiscard]] static UInt32 Encode32(Int32 value) noexcept
        {
            return (static_cast<UInt32>(value) << 1) ^
                   (value < 0 ? 0xFFFFFFFFu : 0u);
        }

        /// <summary>还原 32 位 ZigZag 码为有符号整数。</summary>
        /// <param name="value">ZigZag 编码值。</param>
        /// <returns>原始有符号整数。</returns>
        [[nodiscard]] static Int32 Decode32(UInt32 value) noexcept
        {
            return static_cast<Int32>((value >> 1) ^
                                      (0u - (value & 1u)));
        }

        /// <summary>把 64 位有符号整数映射为无符号 ZigZag 码。</summary>
        /// <param name="value">有符号输入。</param>
        /// <returns>ZigZag 编码值。</returns>
        [[nodiscard]] static UInt64 Encode64(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1) ^
                   (value < 0 ? 0xFFFFFFFFFFFFFFFFull : 0ull);
        }

        /// <summary>还原 64 位 ZigZag 码为有符号整数。</summary>
        /// <param name="value">ZigZag 编码值。</param>
        /// <returns>原始有符号整数。</returns>
        [[nodiscard]] static Int64 Decode64(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^
                                      (0ull - (value & 1ull)));
        }

        /// <summary>对 32 位数组做前向差分并编码为 ZigZag 无符号值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType EncodeDelta32(const Int32* data, SizeType count,
                                                     UInt32* output,
                                                     Int32 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 current = data[i];
                output[i] = Encode32(current - previous);
                previous = current;
            }
            return count;
        }

        /// <summary>还原差分 ZigZag 数组为原始 32 位序列。</summary>
        /// <param name="data">ZigZag 差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType DecodeDelta32(const UInt32* data, SizeType count,
                                                     Int32* output,
                                                     Int32 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                previous = previous + Decode32(data[i]);
                output[i] = previous;
            }
            return count;
        }

        /// <summary>对 64 位数组做前向差分并编码为 ZigZag 无符号值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType EncodeDelta64(const Int64* data, SizeType count,
                                                     UInt64* output,
                                                     Int64 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 current = data[i];
                output[i] = Encode64(current - previous);
                previous = current;
            }
            return count;
        }

        /// <summary>还原差分 ZigZag 数组为原始 64 位序列。</summary>
        /// <param name="data">ZigZag 差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，可与输入相同。</param>
        /// <param name="previous">首个元素之前的前值，默认为 0。</param>
        /// <returns>写出元素数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType DecodeDelta64(const UInt64* data, SizeType count,
                                                     Int64* output,
                                                     Int64 previous = 0) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                previous = previous + Decode64(data[i]);
                output[i] = previous;
            }
            return count;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_ZIGZAGFAST_H
