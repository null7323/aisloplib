#pragma once

// ============================================================================
//  ASL/Numerics/BitOperations.h
//  位运算工具（对应 System.Numerics.BitOperations）
//
//  说明
//  --------------------------------------------------------------------------
//  * 底层复用 Core/Types.h 的 PopCount / CountLeadingZeros / CountTrailingZeros
//    （在 clang/GCC 上是 __builtin_*，MSVC 上是 <intrin.h> 或位技巧回退）；
//  * 全部是 constexpr / noexcept，可以在编译期求值；
//  * Log2 与 .NET 一样返回"最高有效位的下标"（0 的 Log2 为 0）；
//  * Crc32C 是 .NET 9/10 新增的增量 CRC32C 指令门面：无初始/末尾取反，
//    按小端逐字节处理 1/2/4/8 字节，可与 System.IO.Hashing.Crc32C 串联；
//  * BitLength / ResetLowestSetBit 在 .NET 10 里还没有同名 API，
//    对应 C++20 <bit> 的 bit_width 与 Boost.Core 的 reset_lowest_set_bit。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Numerics
{
    /// <summary>类型 <c>BitOperations</c>：职责与用法见下列公开成员。</summary>
    class BitOperations final
    {
    public:
        /// <summary>移除 <c>PopCount</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 PopCount(UInt32 value) noexcept
        {
            return static_cast<Int32>(ASL::BitOperations::PopCount(value));
        }

        /// <summary>移除 <c>PopCount</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 PopCount(UInt64 value) noexcept
        {
            return static_cast<Int32>(ASL::BitOperations::PopCount(value));
        }

        /// <summary>提供 <c>LeadingZeroCount</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 LeadingZeroCount(UInt32 value) noexcept
        {
            return static_cast<Int32>(ASL::BitOperations::CountLeadingZeros(value));
        }

        /// <summary>提供 <c>LeadingZeroCount</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 LeadingZeroCount(UInt64 value) noexcept
        {
            return static_cast<Int32>(ASL::BitOperations::CountLeadingZeros(value));
        }

        /// <summary>提供 <c>TrailingZeroCount</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 TrailingZeroCount(UInt32 value) noexcept
        {
            return value == 0 ? 32 : static_cast<Int32>(ASL::BitOperations::CountTrailingZeros(value));
        }

        /// <summary>提供 <c>TrailingZeroCount</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 TrailingZeroCount(UInt64 value) noexcept
        {
            return value == 0 ? 64 : static_cast<Int32>(ASL::BitOperations::CountTrailingZeros(value));
        }

        /// <summary>提供 <c>RotateLeft</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 RotateLeft(UInt32 value, Int32 offset) noexcept
        {
            return ASL::BitOperations::RotateLeft(value, offset);
        }

        /// <summary>提供 <c>RotateLeft</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 RotateLeft(UInt64 value, Int32 offset) noexcept
        {
            return ASL::BitOperations::RotateLeft(value, offset);
        }

        /// <summary>提供 <c>RotateRight</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 RotateRight(UInt32 value, Int32 offset) noexcept
        {
            return ASL::BitOperations::RotateRight(value, offset);
        }

        /// <summary>提供 <c>RotateRight</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 RotateRight(UInt64 value, Int32 offset) noexcept
        {
            return ASL::BitOperations::RotateRight(value, offset);
        }

        /// <summary>判断 <c>IsPow2</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsPow2(UInt32 value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        /// <summary>判断 <c>IsPow2</c> 描述的条件是否成立。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsPow2(UInt64 value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        /// <summary>最高有效位下标；0 返回 0（与 .NET 一致）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static Int32 Log2(UInt32 value) noexcept
        {
            return value == 0 ? 0 : 31 - static_cast<Int32>(ASL::BitOperations::CountLeadingZeros(value));
        }

        /// <summary>提供 <c>Log2</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 Log2(UInt64 value) noexcept
        {
            return value == 0 ? 0 : 63 - static_cast<Int32>(ASL::BitOperations::CountLeadingZeros(value));
        }

        /// <summary>向上取整到 2 的幂（0 → 1）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 RoundUpToPowerOf2(UInt32 value) noexcept
        {
            if (value <= 1)
            {
                return 1;
            }
            --value;
            value |= value >> 1;
            value |= value >> 2;
            value |= value >> 4;
            value |= value >> 8;
            value |= value >> 16;
            return value + 1;
        }

        /// <summary>提供 <c>RoundUpToPowerOf2</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 RoundUpToPowerOf2(UInt64 value) noexcept
        {
            if (value <= 1)
            {
                return 1;
            }
            --value;
            value |= value >> 1;
            value |= value >> 2;
            value |= value >> 4;
            value |= value >> 8;
            value |= value >> 16;
            value |= value >> 32;
            return value + 1;
        }

        /// <summary>返回表示 value 所需的最少位数（0 → 0；对应 C++20 <c>std::bit_width</c> / Boost.Core <c>bit_width</c>）。</summary>
        /// <param name="value">待测量的无符号整数。</param>
        /// <returns>最高有效位下标加一；value 为 0 时返回 0。</returns>
        [[nodiscard]] static Int32 BitLength(UInt32 value) noexcept
        {
            return value == 0 ? 0 : 32 - static_cast<Int32>(ASL::BitOperations::CountLeadingZeros(value));
        }

        /// <summary>返回表示 value 所需的最少位数（0 → 0；对应 C++20 <c>std::bit_width</c> / Boost.Core <c>bit_width</c>）。</summary>
        /// <param name="value">待测量的无符号整数。</param>
        /// <returns>最高有效位下标加一；value 为 0 时返回 0。</returns>
        [[nodiscard]] static Int32 BitLength(UInt64 value) noexcept
        {
            return value == 0 ? 0 : 64 - static_cast<Int32>(ASL::BitOperations::CountLeadingZeros(value));
        }

        /// <summary>清除最低位的 1（Boost.Core <c>boost::core::reset_lowest_set_bit</c> 风格）；0 保持为 0。</summary>
        /// <param name="value">待处理的无符号整数。</param>
        /// <returns>清掉最低位 1 之后的值。</returns>
        [[nodiscard]] static UInt32 ResetLowestSetBit(UInt32 value) noexcept
        {
            return value & (value - 1);
        }

        /// <summary>清除最低位的 1（Boost.Core <c>boost::core::reset_lowest_set_bit</c> 风格）；0 保持为 0。</summary>
        /// <param name="value">待处理的无符号整数。</param>
        /// <returns>清掉最低位 1 之后的值。</returns>
        [[nodiscard]] static UInt64 ResetLowestSetBit(UInt64 value) noexcept
        {
            return value & (value - 1);
        }

        /// <summary>对应 .NET 10 <c>System.Numerics.BitOperations.Crc32C(uint, byte)</c>。</summary>
        /// <param name="crc">上一段数据的 CRC32C 累积值（不做初始/末尾取反）。</param>
        /// <param name="data">参与计算的 1 字节数据。</param>
        /// <returns>新的 CRC32C 累积值。</returns>
        [[nodiscard]] static UInt32 Crc32C(UInt32 crc, Byte data) noexcept
        {
            return Crc32CByte(crc, data);
        }

        /// <summary>对应 .NET 10 <c>System.Numerics.BitOperations.Crc32C(uint, ushort)</c>（小端逐字节）。</summary>
        /// <param name="crc">上一段数据的 CRC32C 累积值。</param>
        /// <param name="data">参与计算的 2 字节数据。</param>
        /// <returns>新的 CRC32C 累积值。</returns>
        [[nodiscard]] static UInt32 Crc32C(UInt32 crc, UInt16 data) noexcept
        {
            return Crc32CBytes(crc, data, 2);
        }

        /// <summary>对应 .NET 10 <c>System.Numerics.BitOperations.Crc32C(uint, uint)</c>（小端逐字节）。</summary>
        /// <param name="crc">上一段数据的 CRC32C 累积值。</param>
        /// <param name="data">参与计算的 4 字节数据。</param>
        /// <returns>新的 CRC32C 累积值。</returns>
        [[nodiscard]] static UInt32 Crc32C(UInt32 crc, UInt32 data) noexcept
        {
            return Crc32CBytes(crc, data, 4);
        }

        /// <summary>对应 .NET 10 <c>System.Numerics.BitOperations.Crc32C(uint, ulong)</c>（小端逐字节）。</summary>
        /// <param name="crc">上一段数据的 CRC32C 累积值。</param>
        /// <param name="data">参与计算的 8 字节数据。</param>
        /// <returns>新的 CRC32C 累积值。</returns>
        [[nodiscard]] static UInt32 Crc32C(UInt32 crc, UInt64 data) noexcept
        {
            return Crc32CBytes(crc, data, 8);
        }

        /// <summary>无分支的反射 CRC32C 多项式（0x82F63B78）单字节推进。</summary>
        /// <param name="crc">当前累积值。</param>
        /// <param name="value">当前字节。</param>
        /// <returns>推进后的累积值。</returns>
        [[nodiscard]] static UInt32 Crc32CByte(UInt32 crc, Byte value) noexcept
        {
            crc ^= static_cast<UInt32>(value);
            for (Int32 bit = 0; bit < 8; ++bit)
            {
                const UInt32 mask = static_cast<UInt32>(0u - (crc & 1u));
                crc = (crc >> 1) ^ (0x82F63B78u & mask);
            }
            return crc;
        }

        /// <summary>按小端字节序推进指定字节数（与硬件 CRC32C 指令的增量语义一致）。</summary>
        /// <param name="crc">当前累积值。</param>
        /// <param name="data">待处理数据，低字节在前。</param>
        /// <param name="byteCount">要处理的字节数。</param>
        /// <returns>推进后的累积值。</returns>
        [[nodiscard]] static UInt32 Crc32CBytes(UInt32 crc, UInt64 data, Int32 byteCount) noexcept
        {
            for (Int32 i = 0; i < byteCount; ++i)
            {
                crc = Crc32CByte(crc, static_cast<Byte>(data & 0xFFu));
                data >>= 8;
            }
            return crc;
        }

        /// <summary>无符号 32×32 → 64 位乘法</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 BigMul(UInt32 left, UInt32 right) noexcept
        {
            return static_cast<UInt64>(left) * static_cast<UInt64>(right);
        }

        /// <summary>无符号 64×64 → 128 位乘法，高位通过 high 返回</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 BigMul(UInt64 left, UInt64 right, UInt64& high) noexcept
        {
#if ASL_HAS_INT128
            unsigned __int128 product = static_cast<unsigned __int128>(left) *
                                        static_cast<unsigned __int128>(right);
            high = static_cast<UInt64>(product >> 64);
            return static_cast<UInt64>(product);
#else
            UInt64 leftLow = left & 0xFFFFFFFFull;
            UInt64 leftHigh = left >> 32;
            UInt64 rightLow = right & 0xFFFFFFFFull;
            UInt64 rightHigh = right >> 32;

            UInt64 lowLow = leftLow * rightLow;
            UInt64 lowHigh = leftLow * rightHigh;
            UInt64 highLow = leftHigh * rightLow;
            UInt64 highHigh = leftHigh * rightHigh;

            UInt64 middle = (lowLow >> 32) + (lowHigh & 0xFFFFFFFFull) + (highLow & 0xFFFFFFFFull);
            high = highHigh + (lowHigh >> 32) + (highLow >> 32) + (middle >> 32);
            return (middle << 32) | (lowLow & 0xFFFFFFFFull);
#endif
        }
    };
}  // namespace ASL::Numerics
