#pragma once

// ============================================================================
//  ASL/Mathematics/IntegerExpansion.h
//  整数与有理数的「换一种进制」展开：Zeckendorf / 埃及分数 / 带符号二进制 /
//  阶乘进制 / 平衡三进制
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Mathematics/NumberTheory.h` 提供的是**算术**（gcd / 素性 / 分解 / 组合计数），
//  `RationalApproximation.h` 提供的是**实数 → 分数**的逼近。两者都不回答
//  「把一个整数写成某种受限的数字串」这类问题，而这类展开在压缩、随机数、
//  加法链、丢番图逼近里反复出现：
//
//  * **Zeckendorf**：每个正整数唯一地写成不相邻 Fibonacci 数之和。用于跳表式的
//    区间表示、Fibonacci 编码（自同步的变长整数编码，任意位置开始都能解码）。
//  * **埃及分数**：把 p/q 写成互不相同单位分数之和。它是贪心算法的经典正确性
//    例子，也是分数运算里「拆项」的来源。
//  * **带符号二进制（非相邻形式 NAF）**：把整数写成 ±2^k 之和且相邻位不同时
//    非零，非零位个数在期望上比普通二进制少三分之一，是椭圆曲线标量乘法的
//    标准加速手段。
//  * **阶乘进制**：第 i 位数字 ≤ i，用于「n! 以内的排列序 → 排列」的双射
//    （Lehmer 码），这是排列枚举的核心。
//  * **平衡三进制**：数位取 −1/0/+1，把整数表示得对称，是冗余表示里最省位的一种。
//
//  唯一性从哪来
//  --------------------------------------------------------------------------
//  这几种展开的**唯一性**都不是巧合，它们各自对应一个「权序列满足贪心条件」的
//  引理（Zeckendorf 用 F_{k+1} = F_k + F_{k-1}；阶乘进制用 (i+1)·i! = (i+1)!）。
//  本实现一律用**贪心**——每一步减去不超过余数的最大合法权重——正是因为这个
//  贪心在权序列满足上述条件时就是唯一表示。测试里对每个展开都验证了
//  「重建 == 原值」与「规范形式（相邻约束）成立」，而不是只验一遍往返。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。输入 0 得到空表示（而不是一个全零的数字串）；超出可表示范围、
//  或埃及分数步数超过上限时返回 false / 空列表，绝不返回一个看起来合法、
//  实际截断的结果。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <limits>

namespace ASL::Mathematics
{
    /// <summary>
    /// 整数展开工具：把整数写成某种受限数字串，并可逆地还原。
    /// </summary>
    /// <remarks>
    /// 所有展开都是无状态静态函数，因而可以安全并发调用。
    /// 空表示（`IsEmpty()` 为真的列表）表示数值 0。
    /// </remarks>
    class IntegerExpansion final
    {
    public:
        /// <summary>埃及分数贪心展开的默认步数上限。</summary>
        static constexpr SizeType DefaultEgyptianLimit = 64;

        /// <summary>禁止实例化。</summary>
        IntegerExpansion() = delete;

        // ------------------------------------------------------------------
        //  Zeckendorf：不相邻 Fibonacci 数之和
        // ------------------------------------------------------------------

        /// <summary>把正整数写成不相邻 Fibonacci 数之和的下标集合。</summary>
        /// <param name="value">待展开的非负整数。</param>
        /// <returns>从大到小的 Fibonacci 下标（F_1 = 1, F_2 = 2, F_3 = 3, F_4 = 5 …）；0 返回空列表。</returns>
        /// <remarks>
        /// 下标从 1 开始，且 F_1 = 1、F_2 = 2（跳过重复的第二个 1）。
        /// 贪心正确性来自 F_{k+1} = F_k + F_{k-1}：任何「用 F_k 太贵」的余数
        /// 都严格小于 F_k，而两个相邻 F 之和又恰好等于下一个，因此贪心不会
        /// 产生相邻下标。唯一性由此保证。
        /// </remarks>
        [[nodiscard]] static Collections::List<UInt32> Zeckendorf(UInt64 value)
        {
            Collections::List<UInt32> indices;
            if (value == 0)
            {
                return indices;
            }
            /// <summary>先造出不超过 value 的全部 Fibonacci 数（F_1 = 1, F_2 = 2）。</summary>
            Collections::List<UInt64> weights;
            weights.PushBack(1);
            weights.PushBack(2);
            while (true)
            {
                const UInt64 next = weights[weights.Count() - 1u] + weights[weights.Count() - 2u];
                if (next > value || next < weights[weights.Count() - 1u])
                {
                    break;
                }
                weights.PushBack(next);
            }
            UInt64 remaining = value;
            for (SizeType slot = weights.Count(); slot > 0; --slot)
            {
                const UInt64 weight = weights[slot - 1u];
                if (weight <= remaining)
                {
                    indices.PushBack(static_cast<UInt32>(slot));
                    remaining -= weight;
                }
            }
            return indices;
        }

        /// <summary>把 Zeckendorf 下标集合还原成整数。</summary>
        /// <param name="indices">从大到小的 Fibonacci 下标（F_1 = 1, F_2 = 2）。</param>
        /// <returns>对应的整数；下标越界或给出相邻下标时返回 false 且 <paramref name="value"/> 被清零。</returns>
        /// <remarks>
        /// 相邻下标在这里**拒绝**而不是「照算」：相邻组合不构成规范形式，
        /// 允许它会让同一个整数有两种表示，破坏 Zeckendorf 的唯一性。
        /// </remarks>
        [[nodiscard]] static bool TryZeckendorfValue(const Collections::List<UInt32>& indices,
                                                     UInt64& value) noexcept
        {
            value = 0;
            if (indices.IsEmpty())
            {
                return true;
            }
            UInt32 previous = 0;
            for (SizeType slot = 0; slot < indices.Count(); ++slot)
            {
                const UInt32 index = indices[slot];
                if (index == 0)
                {
                    return false;
                }
                UInt64 weight = 0;
                if (!TryFibonacci(index, weight))
                {
                    return false;
                }
                // 拒绝相邻下标与重复下标（两者都会破坏唯一性）
                if (previous != 0 && previous - index <= 1u)
                {
                    value = 0;
                    return false;
                }
                if (weight > std::numeric_limits<UInt64>::max() - value)
                {
                    value = 0;
                    return false;
                }
                value += weight;
                previous = index;
            }
            return true;
        }

        /// <summary>第 index 个 Zeckendorf 权重（F_1 = 1, F_2 = 2）。</summary>
        /// <param name="index">下标，从 1 开始。</param>
        /// <param name="value">输出：对应的 Fibonacci 数。</param>
        /// <returns>下标有效且不溢出时返回 true。</returns>
        [[nodiscard]] static bool TryFibonacci(UInt32 index, UInt64& value) noexcept
        {
            value = 0;
            if (index == 0)
            {
                return false;
            }
            if (index == 1)
            {
                value = 1;
                return true;
            }
            if (index == 2)
            {
                value = 2;
                return true;
            }
            UInt64 previous = 1;
            UInt64 current = 2;
            for (UInt32 step = 3; step <= index; ++step)
            {
                const UInt64 next = previous + current;
                if (next < current)
                {
                    value = 0;
                    return false;
                }
                previous = current;
                current = next;
            }
            value = current;
            return true;
        }

        // ------------------------------------------------------------------
        //  埃及分数
        // ------------------------------------------------------------------

        /// <summary>用贪心算法把 p/q 拆成互不相同的单位分数之和。</summary>
        /// <param name="numerator">分子，必须为正。</param>
        /// <param name="denominator">分母，必须为正。</param>
        /// <param name="limit">最多允许拆出多少项；取 0 时按 <see cref="DefaultEgyptianLimit"/>。</param>
        /// <returns>从小到大排列的分母列表；参数非法或超限时返回空列表。</returns>
        /// <remarks>
        /// 每一步取 `ceil(q/p)` 作为下一个分母，这是 Fibonacci 证明过的贪心：
        /// 分裂后余下的分数 `&lt; 1/(n·(n+1))`，故余数分子的「新分母」严格增大，
        /// 不会陷在同一个分母上。重复分母会被跳过（那样会破坏「互不相同」）。
        /// </remarks>
        [[nodiscard]] static Collections::List<UInt64> EgyptianFractions(UInt64 numerator,
                                                                        UInt64 denominator,
                                                                        SizeType limit = 0)
        {
            Collections::List<UInt64> parts;
            if (numerator == 0 || denominator == 0 || numerator >= denominator)
            {
                return parts;
            }
            const SizeType cap = limit == 0 ? DefaultEgyptianLimit : limit;
            UInt64 p = numerator;
            UInt64 q = denominator;
            while (p != 0)
            {
                if (parts.Count() >= cap)
                {
                    parts.Clear();
                    return parts;
                }
                /// <summary>下一个分母 = ceil(q / p)，用整数运算避免浮点误差。</summary>
                const UInt64 unit = q / p + ((q % p) == 0 ? 0 : 1);
                parts.PushBack(unit);
                // p/q - 1/unit = (p·unit - q) / (q·unit)
                const UInt64 newNumerator = p * unit - q;
                const UInt64 newDenominator = q * unit;
                if (newDenominator / unit != q || newDenominator % unit != 0)
                {
                    // 乘积溢出
                    parts.Clear();
                    return parts;
                }
                p = newNumerator;
                q = newDenominator;
                if (p != 0 && q != 0)
                {
                    const UInt64 divisor = Gcd(p, q);
                    p /= divisor;
                    q /= divisor;
                }
            }
            return parts;
        }

        /// <summary>把单位分数分母列表还原成分数的分子与分母。</summary>
        /// <param name="denominators">互不相同的单位分数分母。</param>
        /// <param name="numerator">输出：和的分子（已约分）。</param>
        /// <param name="denominator">输出：和的分母（已约分）。</param>
        /// <returns>还原成功返回 true；列表为空或分母为 0 / 重复 / 溢出时返回 false 且输出被清零。</returns>
        /// <remarks>
        /// 这里显式检查「分母互不相同」：埃及分数的定义要求如此，
        /// 而贪心输出恰好满足，所以往返必须逐位一致。
        /// </remarks>
        [[nodiscard]] static bool TryEgyptianValue(const Collections::List<UInt64>& denominators,
                                                   UInt64& numerator,
                                                   UInt64& denominator) noexcept
        {
            numerator = 0;
            denominator = 1;
            if (denominators.IsEmpty())
            {
                return false;
            }
            for (SizeType outer = 0; outer < denominators.Count(); ++outer)
            {
                if (denominators[outer] == 0)
                {
                    numerator = 0;
                    denominator = 1;
                    return false;
                }
                for (SizeType inner = outer + 1; inner < denominators.Count(); ++inner)
                {
                    if (denominators[outer] == denominators[inner])
                    {
                        numerator = 0;
                        denominator = 1;
                        return false;
                    }
                }
            }
            // 逐项相加并约分，避免中间量过大
            for (SizeType slot = 0; slot < denominators.Count(); ++slot)
            {
                const UInt64 unit = denominators[slot];
                // numerator/denominator + 1/unit
                if (denominator > std::numeric_limits<UInt64>::max() / unit)
                {
                    numerator = 0;
                    denominator = 1;
                    return false;
                }
                const UInt64 scaledLeft = numerator * unit;
                if (unit != 0 && scaledLeft / unit != numerator)
                {
                    numerator = 0;
                    denominator = 1;
                    return false;
                }
                const UInt64 newDenominator = denominator * unit;
                if (scaledLeft > std::numeric_limits<UInt64>::max() - denominator)
                {
                    numerator = 0;
                    denominator = 1;
                    return false;
                }
                const UInt64 newNumerator = scaledLeft + denominator;
                const UInt64 divisor = Gcd(newNumerator, newDenominator);
                numerator = newNumerator / divisor;
                denominator = newDenominator / divisor;
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  非相邻形式（NAF，带符号二进制）
        // ------------------------------------------------------------------

        /// <summary>把整数写成非相邻形式：±2^k 之和，且非零位互不相邻。</summary>
        /// <param name="value">非负整数。</param>
        /// <returns>从低位到高位的数字串（−1 / 0 / +1）；0 返回空列表。</returns>
        /// <remarks>
        /// 标准做法：若当前最低位是 1 且余数的次低位也是 1，就把它写成
        /// `+1·2^k + ...` 并让余数进位，于是每一位都变成 −1；否则直接取位。
        /// 结果里非零位一定不相邻，且非零位个数不超过普通二进制的一半加一。
        /// </remarks>
        [[nodiscard]] static Collections::List<Int32> NonAdjacentForm(UInt64 value)
        {
            Collections::List<Int32> digits;
            if (value == 0)
            {
                return digits;
            }
            UInt64 remaining = value;
            while (remaining != 0)
            {
                if ((remaining & 1u) != 0u)
                {
                    const Int32 digit = ((remaining & 3u) == 3u) ? -1 : 1;
                    digits.PushBack(digit);
                    /**
                     * remaining = (remaining - digit) / 2。
                     *
                     * digit = -1 时要算 (remaining + 1) / 2，而 remaining 可能
                     * 等于 UInt64::max（例如输入 2^64-1）：`remaining + 1` 会回绕成 0，
                     * 表示随之塌缩成单个负位。改用「先减一再取半再加一」的等价式
                     * `(remaining >> 1) + 1`，全程不越界。
                     */
                    if (digit < 0)
                    {
                        remaining = (remaining >> 1) + 1u;
                    }
                    else
                    {
                        remaining = (remaining - 1u) >> 1;
                    }
                }
                else
                {
                    digits.PushBack(0);
                    remaining >>= 1;
                }
            }
            return digits;
        }

        /// <summary>把非相邻形式还原成整数。</summary>
        /// <param name="digits">从低位到高位的数字串（−1 / 0 / +1）。</param>
        /// <param name="value">输出：还原的整数。</param>
        /// <returns>成功返回 true；digit 越出 {−1, 0, 1}、出现相邻非零位或溢出时返回 false。</returns>
        /// <remarks>
        /// 相邻非零位被拒绝：那样同一个整数会有多种表示，NAF 的唯一性
        /// （以及它省位数的结论）都建立在这个约束上。
        /// </remarks>
        [[nodiscard]] static bool TryNonAdjacentFormValue(const Collections::List<Int32>& digits,
                                                          UInt64& value) noexcept
        {
            value = 0;
            bool previousNonZero = false;
            UInt64 scale = 1;
            /**
             * 正部与负部分开累加，最后再相减。
             *
             * 不能边累加边检查「当前和 < 权」：NAF 里负位是合法且必然出现的
             * （例如 3 = [-1, 0, +1] 表示 -1 + 4），若在中间时刻要求累计和
             * 不小于当前权，所有以负位开头的表示都会被误判成下溢。
             * 分开累加后，每一步只是在无符号域里加，溢出一律返回 false。
             */
            UInt64 positive = 0;
            UInt64 negative = 0;
            for (SizeType slot = 0; slot < digits.Count(); ++slot)
            {
                const Int32 digit = digits[slot];
                if (digit < -1 || digit > 1)
                {
                    return false;
                }
                if (digit != 0)
                {
                    if (previousNonZero)
                    {
                        return false;
                    }
                    if (digit > 0)
                    {
                        if (positive > std::numeric_limits<UInt64>::max() - scale)
                        {
                            return false;
                        }
                        positive += scale;
                    }
                    else
                    {
                        if (negative > std::numeric_limits<UInt64>::max() - scale)
                        {
                            return false;
                        }
                        negative += scale;
                    }
                    previousNonZero = true;
                }
                else
                {
                    previousNonZero = false;
                }
                if (slot + 1u < digits.Count())
                {
                    if (scale > std::numeric_limits<UInt64>::max() / 2u)
                    {
                        return false;
                    }
                    scale *= 2u;
                }
            }
            if (negative > positive)
            {
                return false;
            }
            value = positive - negative;
            return true;
        }

        /// <summary>非零位数（NAF 的重量），用于衡量表示法的稀疏度。</summary>
        /// <param name="digits">NAF 数字串。</param>
        /// <returns>非零位的个数。</returns>
        [[nodiscard]] static SizeType NonAdjacentFormWeight(
            const Collections::List<Int32>& digits) noexcept
        {
            SizeType weight = 0;
            for (SizeType slot = 0; slot < digits.Count(); ++slot)
            {
                if (digits[slot] != 0)
                {
                    ++weight;
                }
            }
            return weight;
        }

        /// <summary>普通二进制表示里 1 的个数，供与 NAF 重量对比。</summary>
        /// <param name="value">非负整数。</param>
        /// <returns>二进制 1 的个数。</returns>
        [[nodiscard]] static SizeType BinaryWeight(UInt64 value) noexcept
        {
            SizeType weight = 0;
            while (value != 0)
            {
                if ((value & 1u) != 0u)
                {
                    ++weight;
                }
                value >>= 1;
            }
            return weight;
        }

        // ------------------------------------------------------------------
        //  阶乘进制（Lehmer 码）
        // ------------------------------------------------------------------

        /// <summary>把整数写成阶乘进制：第 i 位（从 0 起）的数字不超过 i + 1。</summary>
        /// <param name="value">待展开的非负整数。</param>
        /// <returns>从低位到高位的数字串；0 返回空列表。</returns>
        /// <remarks>
        /// 权序列是 1!, 2!, 3! …（第 i 位的权是 (i+1)!），相邻权之比是 i+2，
        /// 因此第 i 位的数字落在 [0, i+1]。例如 4 = 2·2! 的第 1 位是 2，
        /// 3 = 1·1! + 1·2! 的第 0、1 位都是 1。把上界误写成 [0, i] 会让
        /// 4、9、10 这类数无法表示 —— 这正是 Lehmer 码必须用 [0, k] 的原因
        /// （那里的位是从 1 数的）。
        /// </remarks>
        [[nodiscard]] static Collections::List<UInt32> FactorialBase(UInt64 value)
        {
            Collections::List<UInt32> digits;
            if (value == 0)
            {
                return digits;
            }
            UInt64 remaining = value;
            UInt32 radix = 1;
            while (remaining != 0)
            {
                digits.PushBack(static_cast<UInt32>(remaining % (static_cast<UInt64>(radix) + 1u)));
                remaining /= (static_cast<UInt64>(radix) + 1u);
                if (radix < std::numeric_limits<UInt32>::max())
                {
                    ++radix;
                }
            }
            return digits;
        }

        /// <summary>把阶乘进制数字串还原成整数。</summary>
        /// <param name="digits">从低位到高位的数字串。</param>
        /// <param name="value">输出：还原的整数。</param>
        /// <returns>成功返回 true；第 i 位超过 i 或溢出时返回 false 且输出被清零。</returns>
        [[nodiscard]] static bool TryFactorialBaseValue(const Collections::List<UInt32>& digits,
                                                        UInt64& value) noexcept
        {
            value = 0;
            UInt64 weight = 1;
            for (SizeType slot = 0; slot < digits.Count(); ++slot)
            {
                const UInt64 digit = digits[slot];
                // 第 slot 位的权是 (slot+1)!，相邻权之比 slot+2，故上界是 slot+1。
                if (digit > static_cast<UInt64>(slot) + 1u)
                {
                    value = 0;
                    return false;
                }
                if (digit != 0)
                {
                    if (weight > std::numeric_limits<UInt64>::max() / digit)
                    {
                        value = 0;
                        return false;
                    }
                    const UInt64 term = weight * digit;
                    if (term > std::numeric_limits<UInt64>::max() - value)
                    {
                        value = 0;
                        return false;
                    }
                    value += term;
                }
                if (slot + 1u < digits.Count())
                {
                    const UInt64 radix = static_cast<UInt64>(slot) + 2u;
                    if (weight > std::numeric_limits<UInt64>::max() / radix)
                    {
                        value = 0;
                        return false;
                    }
                    weight *= radix;
                }
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  平衡三进制
        // ------------------------------------------------------------------

        /// <summary>把整数写成平衡三进制：数字取 −1 / 0 / +1，权为 3 的幂。</summary>
        /// <param name="value">任意有符号整数。</param>
        /// <returns>从低位到高位的数字串；0 返回空列表。</returns>
        /// <remarks>
        /// 做法是反复「取模 3，把 2 记成 −1 并把商加一」：
        /// 这样每一步的余数都落到 {−1, 0, +1}，而权仍是 3 的幂。
        /// 平衡三进制的位数比二进制多约 58%，但它是**对称**的 ——
        /// 取负只需把每位取反，不需要补码那套特殊处理。
        /// </remarks>
        [[nodiscard]] static Collections::List<Int32> BalancedTernary(Int64 value)
        {
            Collections::List<Int32> digits;
            if (value == 0)
            {
                return digits;
            }
            Int64 remaining = value;
            while (remaining != 0)
            {
                Int64 digit = remaining % 3;
                remaining /= 3;
                if (digit == 2)
                {
                    digit = -1;
                    ++remaining;
                }
                else if (digit == -2)
                {
                    digit = 1;
                    --remaining;
                }
                digits.PushBack(static_cast<Int32>(digit));
            }
            return digits;
        }

        /// <summary>把平衡三进制数字串还原成整数。</summary>
        /// <param name="digits">从低位到高位的数字串（−1 / 0 / +1）。</param>
        /// <param name="value">输出：还原的整数。</param>
        /// <returns>成功返回 true；数字越界或溢出时返回 false 且输出被清零。</returns>
        [[nodiscard]] static bool TryBalancedTernaryValue(const Collections::List<Int32>& digits,
                                                          Int64& value) noexcept
        {
            value = 0;
            Int64 scale = 1;
            for (SizeType slot = 0; slot < digits.Count(); ++slot)
            {
                const Int32 digit = digits[slot];
                if (digit < -1 || digit > 1)
                {
                    value = 0;
                    return false;
                }
                if (digit != 0)
                {
                    if (digit > 0)
                    {
                        if (value > std::numeric_limits<Int64>::max() - scale)
                        {
                            value = 0;
                            return false;
                        }
                        value += scale;
                    }
                    else
                    {
                        if (value < std::numeric_limits<Int64>::min() + scale)
                        {
                            value = 0;
                            return false;
                        }
                        value -= scale;
                    }
                }
                if (slot + 1u < digits.Count())
                {
                    if (scale > std::numeric_limits<Int64>::max() / 3)
                    {
                        value = 0;
                        return false;
                    }
                    scale *= 3;
                }
            }
            return true;
        }

    private:
        /// <summary>
        /// 二进制最大公约数：埃及分数的分子分母约分用，避免 BigInteger 依赖。
        /// </summary>
        /// <param name="left">非负整数。</param>
        /// <param name="right">非负整数。</param>
        /// <returns>最大公约数；两者都为 0 时返回 0。</returns>
        [[nodiscard]] static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
        {
            while (right != 0)
            {
                const UInt64 remainder = left % right;
                left = right;
                right = remainder;
            }
            return left;
        }
    };
} // namespace ASL::Mathematics
