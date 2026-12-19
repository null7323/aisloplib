// ============================================================================
//  ASL/Cryptography/ConstantTimeFast.h
//  常数时间字节比较 / 异或 / 选择 / 清零：无早退分支的密码学小工具
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  校验 MAC、令牌与口令摘要时，带早退的 memcmp 会通过耗时泄露首个不同
//  字节位置。本文件提供固定遍数的字节比较、全零判定、无符号字节掩码
//  选择、原地异或与 volatile 写零函数；均在完整输入上执行，不因数据内容
//  提前返回，便于旁路敏感代码路径复用。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_CONSTANTTIMEFAST_H
#define ASL_CRYPTOGRAPHY_CONSTANTTIMEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>无数据相关早退的字节操作集合。</summary>
    class ConstantTimeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ConstantTimeFast() = delete;

        /// <summary>常数时间比较两段字节是否完全相等（长度也参与比较）。</summary>
        /// <param name="left">左字节视图。</param>
        /// <param name="right">右字节视图。</param>
        /// <returns>长度与全部字节相等返回 true。</returns>
        [[nodiscard]] static bool Equals(StringView left, StringView right) noexcept
        {
            const SizeType leftLength = left.Length();
            const SizeType rightLength = right.Length();
            const SizeType shorter = leftLength < rightLength ? leftLength : rightLength;
            UInt32 difference = static_cast<UInt32>(leftLength ^ rightLength);
            for (SizeType i = 0; i < shorter; ++i)
            {
                difference |= static_cast<UInt32>(
                    static_cast<unsigned char>(left[i]) ^
                    static_cast<unsigned char>(right[i]));
            }
            return difference == 0;
        }

        /// <summary>常数时间判断字节缓冲是否全部为 0。</summary>
        /// <param name="data">字节数组（length 为 0 时可为空）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>全部为 0 返回 true（空缓冲返回 true）。</returns>
        [[nodiscard]] static bool IsZero(const UInt8* data, SizeType length) noexcept
        {
            UInt32 accumulated = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                accumulated |= data == nullptr ? 0u : static_cast<UInt32>(data[i]);
            }
            return accumulated == 0;
        }

        /// <summary>原地异或（dst[i] ^= src[i]）。</summary>
        /// <param name="dst">目标可写缓冲。</param>
        /// <param name="src">源字节数组。</param>
        /// <param name="length">字节数。</param>
        static void XorInto(UInt8* dst, const UInt8* src, SizeType length) noexcept
        {
            for (SizeType i = 0; i < length; ++i) { dst[i] ^= src[i]; }
        }

        /// <summary>按布尔选择从两个等长数组拷贝到目标（无分支掩码）。</summary>
        /// <param name="dst">目标缓冲。</param>
        /// <param name="first">pickSecond 为 false 时选取的数组。</param>
        /// <param name="second">pickSecond 为 true 时选取的数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="pickSecond">选择开关。</param>
        static void SelectBytes(UInt8* dst, const UInt8* first,
                                 const UInt8* second, SizeType length,
                                 bool pickSecond) noexcept
        {
            const UInt32 mask = static_cast<UInt32>(-static_cast<Int32>(pickSecond ? 1 : 0)) & 0xFFu;
            const UInt32 inverse = mask ^ 0xFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                dst[i] = static_cast<UInt8>(
                    (static_cast<UInt32>(first[i]) & inverse) |
                    (static_cast<UInt32>(second[i]) & mask));
            }
        }

        /// <summary>使用 volatile 写入把缓冲清零，避免被优化器消除。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="length">字节数。</param>
        static void Zeroize(void* buffer, SizeType length) noexcept
        {
            if (buffer == nullptr) { return; }
            volatile UInt8* bytes = static_cast<volatile UInt8*>(buffer);
            for (SizeType i = 0; i < length; ++i) { bytes[i] = 0; }
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_CONSTANTTIMEFAST_H
