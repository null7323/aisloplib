#pragma once

// ============================================================================
//  ASL/Cryptography/Operations.h
//  密码学操作辅助（对应 System.Security.Cryptography.CryptographicOperations /
//  RandomNumberGenerator）
//
//  说明
//  --------------------------------------------------------------------------
//  * FixedTimeEquals 是"常量时间比较"：无论第几个字节不同，耗时都一样，
//    避免通过计时侧信道逐字节猜 MAC / 口令；
//  * ZeroMemory 不会被优化掉（通过 volatile 指针写入），用于擦除密钥；
//  * RandomNumberGenerator 包装系统熵源（Windows BCryptGenRandom /
//    Linux getrandom），每次调用都重新取熵，适合生成密钥与盐。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "Random.h"

namespace ASL::Cryptography
{
    /// <summary>类型 <c>CryptographicOperations</c>：职责与用法见下列公开成员。</summary>
    class CryptographicOperations final
    {
    public:
        /// <summary>常量时间比较；长度不同直接返回 false（长度本身不是秘密）</summary>
        [[nodiscard]] static bool FixedTimeEquals(const void* left, const void* right,
                                                  SizeType length) noexcept
        {
            if (left == nullptr || right == nullptr)
            {
                return length == 0;
            }
            const Byte* a = static_cast<const Byte*>(left);
            const Byte* b = static_cast<const Byte*>(right);
            Byte difference = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                difference |= static_cast<Byte>(a[i] ^ b[i]);
            }
            return difference == 0;
        }

        /// <summary>
        /// 擦除敏感内存（不会被编译器优化掉）
        ///
        /// 注意：.NET 里这个方法叫 ZeroMemory，但 Windows SDK 把 ZeroMemory 定义
        /// 成了 RtlZeroMemory 的宏，同名函数会被预处理器改写；这里改名为
        /// ClearMemory，语义完全相同。
        /// </summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ClearMemory(void* destination, SizeType length) noexcept
        {
            if (destination == nullptr)
            {
                return;
            }
            volatile Byte* cursor = static_cast<volatile Byte*>(destination);
            for (SizeType i = 0; i < length; ++i)
            {
                cursor[i] = 0;
            }
        }
    };

    /// <summary>类型 <c>RandomNumberGenerator</c>：职责与用法见下列公开成员。</summary>
    class RandomNumberGenerator final
    {
    public:
        /// <summary>提供 <c>Fill</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Fill(void* destination, SizeType length)
        {
            SystemRandom::FillBytes(destination, length);
        }

        /// <summary>获取 <c>GetBytes</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Collections::List<Byte> GetBytes(SizeType length)
        {
            Collections::List<Byte> bytes;
            bytes.Resize(length);
            if (length > 0)
            {
                SystemRandom::FillBytes(bytes.Data(), length);
            }
            return bytes;
        }

        /// <summary>[fromInclusive, toExclusive) 内的均匀整数；越界抛 ArgumentOutOfRange</summary>
        /// <param name="fromInclusive">其类型与用途由方法签名决定。</param>
        /// <param name="toExclusive">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Int32 GetInt32(Int32 fromInclusive, Int32 toExclusive)
        {
            if (toExclusive <= fromInclusive)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("toExclusive");
            }
            UInt64 span = static_cast<UInt64>(static_cast<Int64>(toExclusive) - fromInclusive);
            UInt64 limit = (0xFFFFFFFFFFFFFFFFull / span) * span;   // 拒绝采样，消除模偏差
            UInt64 value = 0;
            do
            {
                value = SystemRandom::NextUInt64();
            } while (value >= limit);
            return static_cast<Int32>(fromInclusive + static_cast<Int64>(value % span));
        }

        /// <summary>获取 <c>GetUInt64</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static UInt64 GetUInt64()
        {
            return SystemRandom::NextUInt64();
        }
    };
}  // namespace ASL::Cryptography
