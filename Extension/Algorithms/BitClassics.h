#pragma once

// ============================================================================
//  Extension/Algorithms/BitClassics.h
//  位运算四件套：只出现一次的两个数 / 3 的幂 / 范围按位与 / 缺失数字
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  位运算的经典技巧集：异或分组、整除判定、公共前缀提取、求和公式。
//  这些技巧在权限标志、哈希分片、内存对齐、稀疏数组中广泛使用，且都不需要
//  额外空间。本文件实现四者，可用 Python 独立对拍。
//
//  实现要点
//  * SingleNumbers：全体异或得 a^b，取最低置位分组，分别异或还原 a、b；
//  * IsPowerOfThree：反复除以 3 直到不能整除，判是否为 1；
//  * RangeBitwiseAnd：左右端点同步右移直到相等，再左移回公共前缀；
//  * MissingNumber：期望和与实际和之差。
//
//  边界
//  --------------------------------------------------------------------------
//  非正数不是 3 的幂；范围按位和使用 Int32。
// ============================================================================

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>位运算经典技巧。</summary>
    class BitClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        BitClassics() = delete;

        /// <summary>找出只出现一次的两个数（其余均出现两次）。</summary>
        /// <param name="numbers">整数数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="first">输出较小的。</param>
        /// <param name="second">输出较大的。</param>
        static void SingleNumbers(const Int32* numbers, SizeType count,
                                  Int32& first, Int32& second) noexcept
        {
            Int32 combined = 0;
            for (SizeType i = 0; i < count; ++i) { combined ^= numbers[i]; }
            // 取最低置位（用无符号避免负数右移的实现定义行为）
            const UInt32 bit = static_cast<UInt32>(combined) & (~static_cast<UInt32>(combined) + 1u);
            Int32 groupA = 0;
            Int32 groupB = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if ((static_cast<UInt32>(numbers[i]) & bit) != 0) { groupA ^= numbers[i]; }
                else { groupB ^= numbers[i]; }
            }
            first = (groupA < groupB) ? groupA : groupB;
            second = (groupA < groupB) ? groupB : groupA;
        }

        /// <summary>是否为 3 的幂。</summary>
        /// <param name="value">值。</param>
        /// <returns>是返回 true。</returns>
        [[nodiscard]] static bool IsPowerOfThree(Int32 value) noexcept
        {
            if (value <= 0) { return false; }
            while (value % 3 == 0) { value /= 3; }
            return value == 1;
        }

        /// <summary>[left, right] 内所有数的按位与。</summary>
        /// <param name="left">左端。</param>
        /// <param name="right">右端。</param>
        /// <returns>按位与结果。</returns>
        [[nodiscard]] static Int32 RangeBitwiseAnd(Int32 left, Int32 right) noexcept
        {
            if (left > right) { return 0; }
            SizeType shift = 0;
            while (left < right)
            {
                left >>= 1;
                right >>= 1;
                ++shift;
            }
            return static_cast<Int32>(static_cast<UInt32>(left) << shift);
        }

        /// <summary>求 [0,n] 中缺失的那个数。</summary>
        /// <param name="numbers">长度为 n 的数组，元素取自 0..n。</param>
        /// <param name="count">数组长度 n。</param>
        /// <returns>缺失数；非法输入返回 -1。</returns>
        [[nodiscard]] static Int32 MissingNumber(const Int32* numbers, SizeType count) noexcept
        {
            if (numbers == nullptr || count == 0) { return -1; }
            Int64 expected = static_cast<Int64>(count) * (static_cast<Int64>(count) + 1) / 2;
            Int64 actual = 0;
            for (SizeType i = 0; i < count; ++i) { actual += numbers[i]; }
            const Int64 result = expected - actual;
            if (result < 0 || result > static_cast<Int64>(count)) { return -1; }
            return static_cast<Int32>(result);
        }
    };
}  // namespace ASL::Algorithms
