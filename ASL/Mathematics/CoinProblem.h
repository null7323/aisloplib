#pragma once

// ============================================================================
//  ASL/Mathematics/CoinProblem.h
//  硬币问题的数论面：线性丢番图、两币 Frobenius 数、不可表示上界
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `CombinatorialOptimization` 从"给定面额、求最优/计数"的角度做硬币 DP，
//  本文件从数论角度补三件事：`ax + by = c` 的整数解、两枚互素硬币的
//  Frobenius 数 `ab - a - b`、以及多枚硬币在给定上界内最大的不可表示金额。
//  前者用于判定可解性，后者用于刻画"硬币系统的覆盖率"。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 面额为 0 的硬币被忽略；负数不在无符号接口中出现；
//  * `IsRepresentable` 的时间/空间是 O(amount)，调用方需自行控制上界；
//  * `FrobeniusNumber` 只对互素正数有定义，否则返回 `InvalidFrobenius`；
//  * `LargestNonRepresentable` 要求面额集合的 gcd 为 1；若 `[0, limit]`
//    内全部可表示则返回 `Invalid`（表示"没有找到不可表示值"）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  ExtendedGcd O(log min(a,b))；两币 Frobenius O(1)；
//  可表示性 O(amount)；不可表示上界 O(limit · 面额数)。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Mathematics
{
    /// <summary>硬币问题与线性丢番图。</summary>
    class CoinProblem final
    {
    public:
        /// <summary>无解/无定义时返回的 UInt32 哨兵。</summary>
        static constexpr UInt32 Invalid = 0xFFFFFFFFu;
        /// <summary>Frobenius 数无定义时返回的 UInt64 哨兵。</summary>
        static constexpr UInt64 InvalidFrobenius = 0xFFFFFFFFFFFFFFFFull;

        /// <summary>扩展欧几里得：返回 gcd 并给出 `a·x + b·y = gcd`。</summary>
        /// <param name="a">整数（可负）。</param>
        /// <param name="b">整数（可负）。</param>
        /// <param name="x">输出系数。</param>
        /// <param name="y">输出系数。</param>
        /// <returns>非负 gcd；`a == b == 0` 时为 0。</returns>
        [[nodiscard]] static Int64 ExtendedGcd(Int64 a, Int64 b, Int64& x, Int64& y) noexcept
        {
            if (a == 0 && b == 0)
            {
                x = 0;
                y = 0;
                return 0;
            }
            const Int64 signA = (a < 0) ? -1 : 1;
            const Int64 signB = (b < 0) ? -1 : 1;
            Int64 oldR = a * signA;
            Int64 r = b * signB;
            Int64 oldS = 1;
            Int64 s = 0;
            Int64 oldT = 0;
            Int64 t = 1;
            while (r != 0)
            {
                const Int64 quotient = oldR / r;
                const Int64 nextR = oldR - quotient * r;
                oldR = r;
                r = nextR;
                const Int64 nextS = oldS - quotient * s;
                oldS = s;
                s = nextS;
                const Int64 nextT = oldT - quotient * t;
                oldT = t;
                t = nextT;
            }
            x = oldS * signA;
            y = oldT * signB;
            return oldR;
        }

        /// <summary>求 `a·x + b·y = c` 的一组整数解。</summary>
        /// <param name="a">系数。</param>
        /// <param name="b">系数。</param>
        /// <param name="c">右端常数。</param>
        /// <param name="x">输出解。</param>
        /// <param name="y">输出解。</param>
        /// <returns>有整数解返回 true。</returns>
        [[nodiscard]] static bool SolveLinear(Int64 a, Int64 b, Int64 c, Int64& x, Int64& y) noexcept
        {
            Int64 baseX = 0;
            Int64 baseY = 0;
            const Int64 divisor = ExtendedGcd(a, b, baseX, baseY);
            if (divisor == 0)
            {
                x = 0;
                y = 0;
                return c == 0;
            }
            if (c % divisor != 0)
            {
                return false;
            }
            const Int64 scale = c / divisor;
            x = baseX * scale;
            y = baseY * scale;
            return true;
        }

        /// <summary>判断金额能否由不限量的面额表示。</summary>
        /// <param name="coins">面额数组（0 被忽略）。</param>
        /// <param name="count">面额个数。</param>
        /// <param name="amount">目标金额。</param>
        /// <returns>可表示返回 true；非法输入返回 false。</returns>
        [[nodiscard]] static bool IsRepresentable(const UInt32* coins, SizeType count, UInt32 amount)
        {
            if (count != 0 && coins == nullptr)
            {
                return false;
            }
            if (amount == 0)
            {
                return true;
            }
            std::vector<UInt8> reachable(static_cast<SizeType>(amount) + 1, 0);
            reachable[0] = 1;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 coin = coins[i];
                if (coin == 0 || coin > amount)
                {
                    continue;
                }
                for (UInt32 value = coin; value <= amount; ++value)
                {
                    if (reachable[value - coin] != 0)
                    {
                        reachable[value] = 1;
                    }
                }
            }
            return reachable[amount] != 0;
        }

        /// <summary>两枚互素硬币的 Frobenius 数 `ab - a - b`。</summary>
        /// <param name="a">第一枚面额（正）。</param>
        /// <param name="b">第二枚面额（正）。</param>
        /// <returns>最大不可表示金额；非互素/非法返回 `InvalidFrobenius`。</returns>
        [[nodiscard]] static UInt64 FrobeniusNumber(UInt32 a, UInt32 b) noexcept
        {
            if (a == 0 || b == 0)
            {
                return InvalidFrobenius;
            }
            Int64 x = 0;
            Int64 y = 0;
            if (ExtendedGcd(static_cast<Int64>(a), static_cast<Int64>(b), x, y) != 1)
            {
                return InvalidFrobenius;
            }
            return static_cast<UInt64>(a) * b - a - b;
        }

        /// <summary>在 `[0, limit]` 内找最大不可表示金额。</summary>
        /// <param name="coins">面额数组（0 被忽略）。</param>
        /// <param name="count">面额个数。</param>
        /// <param name="limit">搜索上界（含）。</param>
        /// <returns>最大不可表示金额；gcd 非 1 或全部可表示返回 `Invalid`。</returns>
        [[nodiscard]] static UInt32 LargestNonRepresentable(const UInt32* coins, SizeType count,
                                                            UInt32 limit)
        {
            if (count == 0 || coins == nullptr)
            {
                return Invalid;
            }
            UInt32 divisor = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (coins[i] == 0)
                {
                    continue;
                }
                divisor = (divisor == 0) ? coins[i] : Gcd(divisor, coins[i]);
            }
            if (divisor != 1)
            {
                return Invalid;
            }
            std::vector<UInt8> reachable(static_cast<SizeType>(limit) + 1, 0);
            reachable[0] = 1;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 coin = coins[i];
                if (coin == 0 || coin > limit)
                {
                    continue;
                }
                for (UInt32 value = coin; value <= limit; ++value)
                {
                    if (reachable[value - coin] != 0)
                    {
                        reachable[value] = 1;
                    }
                }
            }
            for (UInt32 value = limit;; --value)
            {
                if (reachable[value] == 0)
                {
                    return value;
                }
                if (value == 0)
                {
                    break;
                }
            }
            return Invalid;
        }

    private:
        /// <summary>欧几里得 gcd。</summary>
        [[nodiscard]] static UInt32 Gcd(UInt32 a, UInt32 b) noexcept
        {
            while (b != 0)
            {
                const UInt32 next = a % b;
                a = b;
                b = next;
            }
            return a;
        }
    };
}  // namespace ASL::Mathematics
