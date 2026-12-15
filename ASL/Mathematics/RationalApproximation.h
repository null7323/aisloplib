#pragma once

// ============================================================================
//  ASL/Mathematics/RationalApproximation.h
//  连分数展开、渐近分数与分母受限的最佳有理逼近
//
//  与 Mathematics/Series.h 中 ContinuedFraction 的关系
//  --------------------------------------------------------------------------
//    Series::ContinuedFraction 用修正 Lentz 算法对一个**已知系数**的连分数
//    做数值求值（正问题）；本模块方向相反——从实数**反求**系数 a_i，再据此
//    构造分母受限的最佳有理逼近（反问题）。两者没有依赖关系，故类名用
//    RationalApproximation 而非 ContinuedFraction。
//
//  算法依据
//  --------------------------------------------------------------------------
//    * 正规简单连分数 x = a0 + 1/(a1 + 1/(a2 + ...))，其中 a0 = floor(x)、
//      a_i = floor(1/(x_{i-1} - a_{i-1}))，i >= 1（Knuth, TAOCP Vol.2
//      §4.5.3 的展开过程；Khinchin《Continued Fractions》§1 的正规形式）。
//      负数必须用 floor（向负无穷取整）而不是向零截断：截断会把 -0.75 拆成
//      [0; -1, 3] 这种含负项的非正规形式，用 floor 才得到 [-1; 4]，与
//      Khinchin 的定义一致，也保证 i >= 1 时恒有 a_i >= 1。
//    * 渐近分数递推 p_i = a_i*p_{i-1} + p_{i-2}、q_i = a_i*q_{i-1} + q_{i-2}，
//      初值 p_{-2}=0, p_{-1}=1, q_{-2}=1, q_{-1}=0（TAOCP 4.5.3 式 (3)）。
//      对 i 归纳可得 p_i*q_{i-1} - p_{i-1}*q_i = (-1)^{i-1}，所以渐近分数
//      天然既约且 q_i > 0；本模块仍然统一再做一次 gcd 约分，避免调用方
//      把“既约”当成 API 契约之外还必须成立的前提。
//    * 最佳逼近：分母不超过 N 的最优分数必为某个渐近分数，或它的一个
//      半收敛项 (k*p_{i-1} + p_{i-2}) / (k*q_{i-1} + q_{i-2})，1 <= k <= a_i
//      （Khinchin《Continued Fractions》§1 定理 15 的推论；TAOCP 4.5.3
//      习题 4.5.3-19）。因此只要沿展开走到“最后一个仍满足分母约束的
//      渐近分数”，再按 (N - q_{i-2}) / q_{i-1} 补试一个半收敛项，与最后
//      一个渐近分数比较误差即可——不需要枚举所有 k。
//    * Stern–Brocot：以 0/1 与 1/0 为两端，中位分数 (p1+p2)/(q1+q2) 构成
//      一棵二叉搜索树，其中序遍历恰好是全部非负既约分数（TAOCP 4.5.3
//      图 10）。用中位分数把区间二分，当 (q1+q2) > N 时区间内已不存在
//      分母 <= N 的分数，此时两端点中误差更小者就是最优解。
//
//  数值稳定性与溢出
//  --------------------------------------------------------------------------
//    * 有符号整数溢出在 C++ 中是 UB，不能“算完再判断”：所有 Int64 乘加
//      都先做边界检查再计算，溢出时 TryConvergent / TryBestApproximation /
//      TrySternBrocot 返回 false，Expand 提前结束，绝不静默截断；
//    * Expand 的输出是 Int32*，|a_i| 超出 Int32 时该项无法返回；而
//      |a_i| > 2^31 又必然让 q_i 立刻爆出 Int64（q_i >= a_i*q_{i-1}），
//      所以统一按“分母爆炸”提前终止，两项判据天然一致；
//    * Stern–Brocot 与半收敛的“一次跳 k 步”用 long double 估计步数，
//      估计值可能因舍入差 1；提交前用 long double 复核并在必要时回退，
//      保证夹逼区间始终真的包含 value——区间一旦失效，返回值就不再是
//      “分母受限下的最优”，只是某个可行分数；
//    * value 必须是有限值；NaN/Inf 一律返回 false/0 项，避免 floor(NaN)
//      之后的未定义转换。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <limits>

namespace ASL::Mathematics
{
    namespace Implementation
    {
        /// <summary>
        /// 非负最大公约数，用于把结果化到最简；输入按绝对值参与计算。
        /// </summary>
        /// <param name="a">参数 <c>a</c>（可负）。</param>
        /// <param name="b">参数 <c>b</c>（可负）。</param>
        /// <returns>非负 gcd；gcd(0, 0) 定义为 0。</returns>
        /// <remarks>
        /// 用无符号幅度运算，因此不会在 Int64 最小值取负时触发 UB。
        /// </remarks>
        [[nodiscard]] inline Int64 RationalGcd(Int64 a, Int64 b) noexcept
        {
            UInt64 x = a < 0 ? UInt64(0) - static_cast<UInt64>(a) : static_cast<UInt64>(a);
            UInt64 y = b < 0 ? UInt64(0) - static_cast<UInt64>(b) : static_cast<UInt64>(b);
            while (y != 0)
            {
                const UInt64 remainder = x % y;
                x = y;
                y = remainder;
            }
            return static_cast<Int64>(x);
        }

        /// <summary>
        /// 计算 <c>factor * value + addend</c>，先验后算；溢出返回 false 且不写 <c>result</c>。
        /// </summary>
        /// <param name="factor">乘数，要求 >= 0（连分数中只有 a0 可能为负，由调用方单独处理）。</param>
        /// <param name="value">被乘数，可正可负（负 a0 会让所有 p_i 为负）。</param>
        /// <param name="addend">加数。</param>
        /// <param name="result">输出；仅在返回 true 时有效。</param>
        /// <returns>是否未溢出。</returns>
        /// <remarks>
        /// 先按幅度做乘法检查，再用 <c>max - product</c> / <c>min - product</c>
        /// 做加法检查，全程不产生有符号溢出（UB）。
        /// </remarks>
        [[nodiscard]] inline bool RationalMulAdd(Int64 factor, Int64 value, Int64 addend,
                                                 Int64& result) noexcept
        {
            constexpr Int64 kMaximum = std::numeric_limits<Int64>::max();
            constexpr Int64 kMinimum = std::numeric_limits<Int64>::min();

            if (factor < 0)
            {
                return false;   // 调用方保证 factor >= 0
            }
            if (factor == 0)
            {
                result = addend;
                return true;
            }

            const UInt64 magnitude =
                value < 0 ? UInt64(0) - static_cast<UInt64>(value) : static_cast<UInt64>(value);
            if (magnitude > static_cast<UInt64>(kMaximum) / static_cast<UInt64>(factor))
            {
                return false;
            }

            const UInt64 productMagnitude = magnitude * static_cast<UInt64>(factor);
            const Int64 product = value < 0 ? -static_cast<Int64>(productMagnitude)
                                            : static_cast<Int64>(productMagnitude);
            if (product > 0 && addend > kMaximum - product)
            {
                return false;
            }
            if (product < 0 && addend < kMinimum - product)
            {
                return false;
            }

            result = product + addend;
            return true;
        }

        /// <summary>计算 <c>a + b</c>，先验后算；溢出返回 false 且不写 <c>result</c>。</summary>
        /// <param name="a">加数。</param>
        /// <param name="b">加数。</param>
        /// <param name="result">输出；仅在返回 true 时有效。</param>
        /// <returns>是否未溢出。</returns>
        [[nodiscard]] inline bool RationalAdd(Int64 a, Int64 b, Int64& result) noexcept
        {
            constexpr Int64 kMaximum = std::numeric_limits<Int64>::max();
            constexpr Int64 kMinimum = std::numeric_limits<Int64>::min();

            if (b > 0 && a > kMaximum - b)
            {
                return false;
            }
            if (b < 0 && a < kMinimum - b)
            {
                return false;
            }

            result = a + b;
            return true;
        }
    }  // namespace Implementation

    /// <summary>
    /// 连分数展开与最佳有理逼近的静态门面：全部函数无状态、不分配、header-only。
    /// </summary>
    /// <remarks>
    /// 结果始终是既约分数且分母为正。所有“装不下”的情况（Int64 溢出、
    /// 非有限输入、maxDenominator == 0）都返回 false，不抛异常也不截断。
    /// </remarks>
    class RationalApproximation final
    {
    public:
        /// <summary>既约有理数；<c>Denominator</c> 恒为正。</summary>
        struct Fraction final
        {
            /// <summary>分子，可正可负可零。</summary>
            Int64 Numerator = 0;
            /// <summary>分母，恒 > 0 且与分子互质。</summary>
            Int64 Denominator = 1;
        };

        /// <summary>
        /// 计算 value 的正规简单连分数系数，最多写 <c>maxTerms</c> 项。
        /// </summary>
        /// <param name="value">有限实数；负数按 floor 展开（-0.75 → [-1, 4]）。</param>
        /// <param name="terms">输出缓冲，长度至少 <c>maxTerms</c>；可为空（此时返回 0）。</param>
        /// <param name="maxTerms">最多写入的项数。</param>
        /// <returns>实际写入的项数（截断、提前终止或输入非法时小于 <c>maxTerms</c>）。</returns>
        /// <remarks>
        /// 提前终止的三种情形：余项恰为 0（value 是有理数，展开有限）、
        /// 下一项超出 Int32（terms 装不下，且必然连带 q_i 溢出）、
        /// 渐近分数分母溢出 Int64。第三种情况让本函数与 TryConvergent
        /// 对“展开到哪一项为止”保持一致。
        /// </remarks>
        [[nodiscard]] static SizeType Expand(Float64 value, Int32* terms, SizeType maxTerms)
        {
            if (terms == nullptr || maxTerms == 0 || !std::isfinite(value))
            {
                return 0;
            }

            Int64 pPrevPrev = 0;   // p_{-2}
            Int64 pPrev = 1;       // p_{-1}
            Int64 qPrevPrev = 1;   // q_{-2}
            Int64 qPrev = 0;       // q_{-1}
            Float64 remainder = value;
            SizeType count = 0;

            while (count < maxTerms)
            {
                const Float64 floored = std::floor(remainder);
                if (!(floored > -TermLimit()) || !(floored < TermLimit()))
                {
                    break;   // |a_i| 无法放进 Int32，按分母爆炸处理
                }
                const Int64 term = static_cast<Int64>(floored);

                Int64 p = 0;
                Int64 q = 0;
                if (count == 0)
                {
                    // a0 可为负，不能走 factor >= 0 的乘法通道。
                    p = term;
                    q = 1;
                }
                else if (term < 1 ||
                         !Implementation::RationalMulAdd(term, pPrev, pPrevPrev, p) ||
                         !Implementation::RationalMulAdd(term, qPrev, qPrevPrev, q))
                {
                    break;
                }

                terms[count] = static_cast<Int32>(term);
                ++count;

                pPrevPrev = pPrev;
                pPrev = p;
                qPrevPrev = qPrev;
                qPrev = q;

                const Float64 fractional = remainder - floored;
                if (!(fractional > 0.0))
                {
                    break;   // 余项为 0：展开结束
                }
                remainder = 1.0 / fractional;
                if (!std::isfinite(remainder))
                {
                    break;
                }
            }

            return count;
        }

        /// <summary>
        /// 取第 <c>index</c> 个渐近分数（index 从 0 开始，第 0 个是 a0/1）。
        /// </summary>
        /// <param name="value">有限实数。</param>
        /// <param name="index">渐近分数序号，从 0 开始。</param>
        /// <param name="result">输出；仅在返回 true 时有效。</param>
        /// <returns>该序号存在且未溢出时为 true。</returns>
        /// <remarks>
        /// 与 Expand 使用同一套展开规则，因此 index 超过实际项数（例如
        /// 有理数的有限展开）时返回 false。递推 p_i = a_i*p_{i-1} + p_{i-2}
        /// 由 TAOCP 4.5.3 式 (3) 给出；中间量一旦超出 Int64 立即返回 false，
        /// 不做饱和处理——饱和出来的分子分母不再是最佳逼近。
        /// </remarks>
        [[nodiscard]] static bool TryConvergent(Float64 value, SizeType index, Fraction& result)
        {
            if (!std::isfinite(value))
            {
                return false;
            }

            Int64 pPrevPrev = 0;
            Int64 pPrev = 1;
            Int64 qPrevPrev = 1;
            Int64 qPrev = 0;
            Float64 remainder = value;

            for (SizeType i = 0; i <= index; ++i)
            {
                const Float64 floored = std::floor(remainder);
                if (!(floored > -TermLimit()) || !(floored < TermLimit()))
                {
                    return false;
                }
                const Int64 term = static_cast<Int64>(floored);

                Int64 p = 0;
                Int64 q = 0;
                if (qPrev == 0)
                {
                    p = term;
                    q = 1;
                }
                else if (term < 1 ||
                         !Implementation::RationalMulAdd(term, pPrev, pPrevPrev, p) ||
                         !Implementation::RationalMulAdd(term, qPrev, qPrevPrev, q))
                {
                    return false;
                }

                if (i == index)
                {
                    return TryMakeFraction(p, q, result);
                }

                pPrevPrev = pPrev;
                pPrev = p;
                qPrevPrev = qPrev;
                qPrev = q;

                const Float64 fractional = remainder - floored;
                if (!(fractional > 0.0))
                {
                    return false;   // 展开提前结束，没有第 index 个渐近分数
                }
                remainder = 1.0 / fractional;
                if (!std::isfinite(remainder))
                {
                    return false;
                }
            }

            return false;
        }

        /// <summary>
        /// 求分母不超过 <c>maxDenominator</c>、与 value 绝对误差最小的有理数。
        /// </summary>
        /// <param name="value">有限实数（可为负）。</param>
        /// <param name="maxDenominator">分母上限，必须 >= 1。</param>
        /// <param name="result">输出；仅在返回 true 时有效。</param>
        /// <returns>找到可表示的最优解时为 true。</returns>
        /// <remarks>
        /// 采用 Khinchin §1 定理 15 的结论：最优解只能是渐近分数或半收敛项，
        /// 于是沿展开走到分母即将超限处，再补试 k = floor((N - q0)/q1) 这一
        /// 个半收敛项，与最后一个渐近分数比较绝对误差即可。<c>maxDenominator
        /// == 0</c>、<c>maxDenominator</c> 超出 Int64 表示范围、非有限输入、
        /// 分子装不进 Int64 时返回 false。
        /// 误差用 long double 计算，避免两个候选分数很接近时被 double 舍入
        /// 误判（典型例子是 π 的 22/7 与 311/99）。
        /// </remarks>
        [[nodiscard]] static bool TryBestApproximation(Float64 value, UInt64 maxDenominator,
                                                       Fraction& result)
        {
            if (maxDenominator == 0 ||
                maxDenominator > static_cast<UInt64>(std::numeric_limits<Int64>::max()) ||
                !std::isfinite(value))
            {
                return false;
            }
            const Int64 limit = static_cast<Int64>(maxDenominator);

            Int64 pPrevPrev = 0;   // p_{-2}
            Int64 pPrev = 1;       // p_{-1}
            Int64 qPrevPrev = 1;   // q_{-2}
            Int64 qPrev = 0;       // q_{-1}
            Float64 remainder = value;

            for (;;)
            {
                const Float64 floored = std::floor(remainder);
                if (!(floored > -IntegerLimit()) || !(floored < IntegerLimit()))
                {
                    return false;   // 整数部分已无法用 Int64 表示
                }
                const Int64 term = static_cast<Int64>(floored);

                Int64 p = 0;
                Int64 q = 0;
                if (qPrev == 0)
                {
                    p = term;
                    q = 1;
                }
                else
                {
                    if (term < 1)
                    {
                        return false;
                    }
                    // 先判分母（q 单调递增，越界后继续算下去也没有意义）
                    if (term > (limit - qPrevPrev) / qPrev)
                    {
                        break;
                    }
                    if (!Implementation::RationalMulAdd(term, qPrev, qPrevPrev, q) ||
                        !Implementation::RationalMulAdd(term, pPrev, pPrevPrev, p))
                    {
                        break;   // 分子溢出：退回最后一个可表示的渐近分数
                    }
                }

                pPrevPrev = pPrev;
                pPrev = p;
                qPrevPrev = qPrev;
                qPrev = q;

                const Float64 fractional = remainder - floored;
                if (!(fractional > 0.0))
                {
                    break;
                }
                remainder = 1.0 / fractional;
                if (!std::isfinite(remainder))
                {
                    break;
                }
            }

            Int64 bestNumerator = pPrev;
            Int64 bestDenominator = qPrev;
            LongFloat bestError = AbsoluteError(value, pPrev, qPrev);

            // 半收敛项：q0 + k*q1 <= limit，k 取最大可能值。
            const Int64 steps = (limit - qPrevPrev) / qPrev;
            if (steps > 0)
            {
                Int64 semiNumerator = 0;
                Int64 semiDenominator = 0;
                if (Implementation::RationalMulAdd(steps, pPrev, pPrevPrev, semiNumerator) &&
                    Implementation::RationalMulAdd(steps, qPrev, qPrevPrev, semiDenominator))
                {
                    const LongFloat semiError = AbsoluteError(value, semiNumerator, semiDenominator);
                    if (semiError < bestError)
                    {
                        bestError = semiError;
                        bestNumerator = semiNumerator;
                        bestDenominator = semiDenominator;
                    }
                }
            }

            return TryMakeFraction(bestNumerator, bestDenominator, result);
        }

        /// <summary>
        /// 在 [0, +inf) 内用 Stern–Brocot 夹逼求分母不超过 <c>maxDenominator</c>
        /// 且最接近 value 的分数。
        /// </summary>
        /// <param name="value">有限且 &gt;= 0 的实数。</param>
        /// <param name="maxDenominator">分母上限，必须 &gt;= 1。</param>
        /// <param name="result">输出；仅在返回 true 时有效。</param>
        /// <returns>找到解时为 true；负数、非有限输入、分母上限 0 或超出 Int64 范围、分子溢出均返回 false。</returns>
        /// <remarks>
        /// 两端取 0/1 与 1/0（+inf），每步用中位分数 (p1+p2)/(q1+q2) 与 value
        /// 比较并替换一端；当 (q1+q2) &gt; N 时区间内已无分母 &lt;= N 的分数
        /// （TAOCP 4.5.3 图 10 的 Stern–Brocot 树性质），两端点中误差更小者
        /// 即最优。为避免 value 很大或很小时退化成 O(value) 或 O(N) 次单步，
        /// 这里按同一方向一次跳 k 步（仍是合法的 SB 路径，因为跳过的每一步
        /// 都在 value 的同一侧），k 的上界由分母约束与“不越过 value”共同决定。
        /// </remarks>
        [[nodiscard]] static bool TrySternBrocot(Float64 value, UInt64 maxDenominator,
                                                 Fraction& result)
        {
            if (maxDenominator == 0 ||
                maxDenominator > static_cast<UInt64>(std::numeric_limits<Int64>::max()) ||
                !std::isfinite(value) || !(value >= 0.0))
            {
                return false;
            }
            const Int64 limit = static_cast<Int64>(maxDenominator);
            if (value == 0.0)
            {
                return TryMakeFraction(0, 1, result);
            }

            const LongFloat target = static_cast<LongFloat>(value);

            Int64 pLow = 0;
            Int64 qLow = 1;    // 0/1
            Int64 pHigh = 1;
            Int64 qHigh = 0;   // 1/0 = +inf

            for (;;)
            {
                if (qHigh > limit - qLow)
                {
                    break;   // 中位分数分母必然超限
                }

                Int64 pMiddle = 0;
                Int64 qMiddle = 0;
                if (!Implementation::RationalAdd(pLow, pHigh, pMiddle) ||
                    !Implementation::RationalAdd(qLow, qHigh, qMiddle))
                {
                    return false;
                }

                const LongFloat middle = static_cast<LongFloat>(pMiddle) /
                                         static_cast<LongFloat>(qMiddle);
                if (middle == target)
                {
                    return TryMakeFraction(pMiddle, qMiddle, result);
                }

                if (middle < target)
                {
                    // 中位分数偏小：沿 low 方向一次推进 k 步，
                    // low_k = (pLow + k*pHigh) / (qLow + k*qHigh)。
                    const Int64 maximum = qHigh == 0
                                              ? std::numeric_limits<Int64>::max()
                                              : (limit - qLow) / qHigh;
                    const LongFloat room = static_cast<LongFloat>(pHigh) - target * qHigh;
                    if (!(room > 0))
                    {
                        return TryMakeFraction(pHigh, qHigh, result);   // high 恰为 value
                    }
                    const LongFloat slack = target * qLow - static_cast<LongFloat>(pLow);
                    LongFloat estimate = std::floor(slack / room);
                    if (!(estimate >= 1))
                    {
                        estimate = 1;
                    }
                    Int64 steps = estimate >= static_cast<LongFloat>(maximum)
                                      ? maximum
                                      : static_cast<Int64>(estimate);

                    // 浮点估计可能多算一步，回退到不越过 target 为止。
                    for (Int32 guard = 0; guard < 4 && steps > 1; ++guard)
                    {
                        Int64 probeNumerator = 0;
                        Int64 probeDenominator = 0;
                        if (!Implementation::RationalMulAdd(steps, pHigh, pLow, probeNumerator) ||
                            !Implementation::RationalMulAdd(steps, qHigh, qLow, probeDenominator))
                        {
                            return false;
                        }
                        if (static_cast<LongFloat>(probeNumerator) / probeDenominator <= target)
                        {
                            break;
                        }
                        --steps;
                    }

                    Int64 newNumerator = 0;
                    Int64 newDenominator = 0;
                    if (!Implementation::RationalMulAdd(steps, pHigh, pLow, newNumerator) ||
                        !Implementation::RationalMulAdd(steps, qHigh, qLow, newDenominator))
                    {
                        return false;
                    }
                    pLow = newNumerator;
                    qLow = newDenominator;
                }
                else
                {
                    // 中位分数偏大：沿 high 方向推进，
                    // high_k = (k*pLow + pHigh) / (k*qLow + qHigh)。
                    const Int64 maximum = (limit - qHigh) / qLow;
                    const LongFloat slack = target * qLow - static_cast<LongFloat>(pLow);
                    if (!(slack > 0))
                    {
                        return TryMakeFraction(pLow, qLow, result);   // low 恰为 value
                    }
                    const LongFloat room = static_cast<LongFloat>(pHigh) - target * qHigh;
                    LongFloat estimate = std::floor(room / slack);
                    if (!(estimate >= 1))
                    {
                        estimate = 1;
                    }
                    Int64 steps = estimate >= static_cast<LongFloat>(maximum)
                                      ? maximum
                                      : static_cast<Int64>(estimate);

                    for (Int32 guard = 0; guard < 4 && steps > 1; ++guard)
                    {
                        Int64 probeNumerator = 0;
                        Int64 probeDenominator = 0;
                        if (!Implementation::RationalMulAdd(steps, pLow, pHigh, probeNumerator) ||
                            !Implementation::RationalMulAdd(steps, qLow, qHigh, probeDenominator))
                        {
                            return false;
                        }
                        if (static_cast<LongFloat>(probeNumerator) / probeDenominator >= target)
                        {
                            break;
                        }
                        --steps;
                    }

                    Int64 newNumerator = 0;
                    Int64 newDenominator = 0;
                    if (!Implementation::RationalMulAdd(steps, pLow, pHigh, newNumerator) ||
                        !Implementation::RationalMulAdd(steps, qLow, qHigh, newDenominator))
                    {
                        return false;
                    }
                    pHigh = newNumerator;
                    qHigh = newDenominator;
                }

                // 已经精确命中（浮点意义下）就不必再细分。
                const LongFloat clamped = static_cast<LongFloat>(pLow) / static_cast<LongFloat>(qLow);
                if (clamped == target)
                {
                    return TryMakeFraction(pLow, qLow, result);
                }
            }

            Int64 bestNumerator = pLow;
            Int64 bestDenominator = qLow;
            if (qHigh > 0)
            {
                const LongFloat lowError = AbsoluteError(value, pLow, qLow);
                const LongFloat highError = AbsoluteError(value, pHigh, qHigh);
                if (highError < lowError)
                {
                    bestNumerator = pHigh;
                    bestDenominator = qHigh;
                }
            }

            return TryMakeFraction(bestNumerator, bestDenominator, result);
        }

    private:
        /// <summary>误差比较使用的宽浮点类型；MSVC 上 long double 等价 double，精度仍足够分辨候选解。</summary>
        using LongFloat = long double;

        /// <summary>连分数系数的上限：Int32 可表示，同时远离 Int64 溢出边界。</summary>
        /// <returns><c>2^31</c>（作为 Float64）。</returns>
        [[nodiscard]] static constexpr Float64 TermLimit() noexcept
        {
            return 2147483648.0;
        }

        /// <summary>整数部分的上限：远小于 2^62，留足递推的乘法余量。</summary>
        /// <returns><c>4e18</c>（作为 Float64）。</returns>
        [[nodiscard]] static constexpr Float64 IntegerLimit() noexcept
        {
            return 4.0e18;
        }

        /// <summary>计算 |value - numerator / denominator|，用于在两个候选解之间择优。</summary>
        /// <param name="value">目标实数。</param>
        /// <param name="numerator">候选分子。</param>
        /// <param name="denominator">候选分母（> 0）。</param>
        /// <returns>绝对误差。</returns>
        [[nodiscard]] static LongFloat AbsoluteError(Float64 value, Int64 numerator,
                                                     Int64 denominator) noexcept
        {
            return std::fabs(static_cast<LongFloat>(value) -
                             static_cast<LongFloat>(numerator) /
                                 static_cast<LongFloat>(denominator));
        }

        /// <summary>把 (numerator, denominator) 规范化成既约、分母为正的 Fraction。</summary>
        /// <param name="numerator">分子。</param>
        /// <param name="denominator">分母，不可为 0。</param>
        /// <param name="result">输出；仅在返回 true 时有效。</param>
        /// <returns>可表示时为 true。</returns>
        /// <remarks>
        /// 分母为负时把符号搬到分子；<c>-Int64::min</c> 会溢出，故该极端值直接拒绝。
        /// 渐近分数本来既约，但半收敛项与暴力路径都可能带公因子，统一在这里收口。
        /// </remarks>
        [[nodiscard]] static bool TryMakeFraction(Int64 numerator, Int64 denominator,
                                                  Fraction& result) noexcept
        {
            if (denominator == 0)
            {
                return false;
            }
            if (denominator < 0)
            {
                if (numerator == std::numeric_limits<Int64>::min() ||
                    denominator == std::numeric_limits<Int64>::min())
                {
                    return false;
                }
                numerator = -numerator;
                denominator = -denominator;
            }

            const Int64 divisor = Implementation::RationalGcd(numerator, denominator);
            if (divisor > 1)
            {
                numerator /= divisor;
                denominator /= divisor;
            }

            result.Numerator = numerator;
            result.Denominator = denominator;
            return true;
        }
    };
}  // namespace ASL::Mathematics
