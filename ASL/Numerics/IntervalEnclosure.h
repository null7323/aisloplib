#pragma once

// ============================================================================
//  ASL/Numerics/IntervalEnclosure.h
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里所有数值模块（Quadrature、OdeSolver、RootFinding、LinearAlgebra……）都返回
//  「一个数」，误差只能靠事后估计，而估计本身往往又是猜测。区间算术把误差变成
//  **结果的一部分**：每个运算返回一个保证包含真值的区间，于是「答案可靠吗」
//  这个问题有一个可判定的回答 —— 检查区间宽度。
//
//  这与已有的 FixedPoint / Decimal / BigFloat 不冲突：那些是「用更多位数算同一个数」，
//  本模块是「用固定位数算一个可证明的外包络」。两者可以叠加。
//
//  正确性做法：误差无损变换（error-free transformation）
//  --------------------------------------------------------------------------
//  本实现**不依赖** `fesetround` 与 `-frounding-math`。那是一类常见做法，但它要求
//  整个编译单元都开着舍入模式敏感开关，否则编译器会按「默认就近舍入」优化，
//  得到静默错误的界 —— 这种依赖一旦漏掉，库会给出一张**看起来正常但已经不包含真值**
//  的区间，比没有区间更危险。
//
//  改用误差无损变换，只用「就近舍入」即可精确得到舍入误差本身：
//
//  * 加减：TwoSum   s = a+b，e = (a-(s-b)) + (b-(s-a))，Knuth 定理保证 a+b = s+e 精确成立。
//  * 乘：   用 fma  r = fma(a,b,-s)，a·b = s+r 精确成立（fma 只有一次舍入，标准要求精确）。
//  * 除：   没有直接的无损变换。取残差 r = fma(-s,b,a)，真值 = s + r/b；
//           r ≠ 0 时把区间向两侧各扩 1 ulp（正确舍入保证误差 < 0.5 ulp）。
//  * sqrt：IEEE-754 规定正确舍入，误差 < 0.5 ulp，扩 1 ulp 即可。
//
//  这样做的好处是**结果精确时区间仍是点**：2.0 + 3.0 得到 [5,5] 而不是
//  被无谓地撑宽 2 ulp 的 [5−ε, 5+ε]。宽化只发生在真的发生了舍入的时候。
//
//  超越函数（Exp / Log / Sin / Cos）的界
//  --------------------------------------------------------------------------
//  C 标准库不保证这些函数正确舍入。本模块按「libm 相对误差 ≤ TranscendentalUlps ulp」
//  处理，默认 2 ulp（glibc 声称多数函数 < 1 ulp）。**这是本文件唯一一条无法自证的假设**，
//  已在类的静态常量处标注。若目标平台 libm 更差，调大该常量即可。
//
//  明确不支持
//  --------------------------------------------------------------------------
//  * 复区间、矩阵区间：不提供。
//  * 任意精度：T 必须是浮点类型（fma 与 TwoSum 的正确性依赖 IEEE-754）。
//  * 除以含零区间：返回空区间而不是 ±∞。静默给出 ∞ 会让上层把「无定义」当成
//    「很大」，是更危险的失败方式。
//  * 依赖舍入模式的实现路径：见上，刻意不用。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <limits>
#include <type_traits>

namespace ASL
{
namespace Numerics
{
    /// <summary>
    /// 一个闭区间 [Lower, Upper]，保证包含对应的精确实数结果。
    /// </summary>
    /// <typeparam name="T">底层浮点类型。</typeparam>
    /// <remarks>
    /// 空区间用 Lower &gt; Upper 表示（例如除以含零区间时产生），此时 IsEmpty() 为真，
    /// 任何参与空区间的运算结果也是空。这条约定让「无定义」沿表达式传播，
    /// 而不是退化成某个看起来合法的数。
    /// </remarks>
    template <typename T = Float64>
    class Enclosure final
    {
        static_assert(std::is_floating_point_v<T>,
                      "Enclosure requires a floating-point type; the error-free transforms "
                      "used here rely on IEEE-754 semantics.");

    public:
        /// <summary>底层标量类型。</summary>
        using ValueType = T;

        /// <summary>
        /// 超越函数外扩的 ulp 数。这是本模块唯一的外来假设：
        /// C 标准库不保证 exp/log/sin/cos 正确舍入，这里按「相对误差 ≤ 该值」处理。
        /// 默认 2；目标平台 libm 更差时调大。
        /// </summary>
        static constexpr Int32 TranscendentalUlps = 2;

        /// <summary>下界。</summary>
        T Lower = static_cast<T>(0);

        /// <summary>上界。</summary>
        T Upper = static_cast<T>(0);

        /// <summary>构造退化为单点的区间 [0, 0]。</summary>
        Enclosure() = default;

        /// <summary>构造单点区间 [value, value]。</summary>
        /// <param name="value">取值；NaN 会产生空区间。</param>
        explicit Enclosure(T value)
            : Lower(value)
            , Upper(value)
        {
            if (!(Lower <= Upper)) { MakeEmpty(); }
        }

        /// <summary>构造区间 [lower, upper]。</summary>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界；小于下界时得到空区间。</param>
        Enclosure(T lower, T upper)
            : Lower(lower)
            , Upper(upper)
        {
            if (!(Lower <= Upper)) { MakeEmpty(); }
        }

        /// <summary>全实数轴 (-∞, +∞)。</summary>
        /// <returns>无界区间。</returns>
        [[nodiscard]] static Enclosure Entire()
        {
            Enclosure result;
            result.Lower = -std::numeric_limits<T>::infinity();
            result.Upper = std::numeric_limits<T>::infinity();
            return result;
        }

        /// <summary>空区间（Lower &gt; Upper）。</summary>
        /// <returns>空区间。</returns>
        [[nodiscard]] static Enclosure Empty()
        {
            Enclosure result;
            result.MakeEmpty();
            return result;
        }

        /// <summary>是否为空区间。</summary>
        /// <returns>Lower 大于 Upper（含 NaN 情形）时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return !(Lower <= Upper); }

        /// <summary>是否为单点区间。</summary>
        /// <returns>上下界相等时返回 true。</returns>
        [[nodiscard]] bool IsPoint() const noexcept { return Lower == Upper && !IsEmpty(); }

        /// <summary>是否为无界区间。</summary>
        /// <returns>区间真实且任一端为无穷时返回 true；空区间返回 false。</returns>
        /// <remarks>
        /// 空区间用 Lower=+∞、Upper=−∞ 编码，两端都是无穷，但它表达的是「无定义」而不是
        /// 「覆盖整个实轴」。若这里返回 true，调用方把 Infinite/Entire 与 Empty 混为一谈，
        /// 就会把「除零导致无解」当成「结果很大」继续算下去。因此必须先排除空区间。
        /// </remarks>
        [[nodiscard]] bool IsUnbounded() const noexcept
        {
            if (IsEmpty()) { return false; }
            return std::isinf(Lower) || std::isinf(Upper);
        }

        /// <summary>区间宽度（上界 − 下界）。</summary>
        /// <returns>宽度；空区间返回 0，无界返回 +∞。</returns>
        [[nodiscard]] T Width() const noexcept
        {
            if (IsEmpty()) { return static_cast<T>(0); }
            return Upper - Lower;
        }

        /// <summary>区间中点。</summary>
        /// <returns>中点；非有限区间返回 0。</returns>
        /// <remarks>
        /// 用 Lower + (Upper − Lower)/2 而不是 (Lower+Upper)/2：后者在两端同号且
        /// 接近极值时会溢出成 ±∞。
        /// </remarks>
        [[nodiscard]] T Midpoint() const noexcept
        {
            if (IsEmpty()) { return static_cast<T>(0); }
            if (!std::isfinite(Lower) || !std::isfinite(Upper)) { return static_cast<T>(0); }
            return Lower + (Upper - Lower) / static_cast<T>(2);
        }

        /// <summary>区间的相对宽度（宽度 / 量级）。</summary>
        /// <returns>相对宽度；区间含 0 或无界时返回 +∞。</returns>
        [[nodiscard]] T RelativeWidth() const noexcept
        {
            if (IsEmpty()) { return static_cast<T>(0); }
            const T magnitude = std::fmax(std::fabs(Lower), std::fabs(Upper));
            if (!(magnitude > static_cast<T>(0))) { return std::numeric_limits<T>::infinity(); }
            return Width() / magnitude;
        }

        /// <summary>是否包含某个值。</summary>
        /// <param name="value">待检查的值。</param>
        /// <returns>Lower ≤ value ≤ Upper 时返回 true；空区间恒为 false。</returns>
        [[nodiscard]] bool Contains(T value) const noexcept
        {
            if (IsEmpty()) { return false; }
            return Lower <= value && value <= Upper;
        }

        /// <summary>是否包含另一个区间。</summary>
        /// <param name="other">待检查的区间。</param>
        /// <returns>other 完全落在本区间内时返回 true。</returns>
        [[nodiscard]] bool Contains(const Enclosure& other) const noexcept
        {
            if (IsEmpty() || other.IsEmpty()) { return false; }
            return Lower <= other.Lower && other.Upper <= Upper;
        }

        /// <summary>两个区间是否有交。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>存在公共点时返回 true。</returns>
        [[nodiscard]] bool Intersects(const Enclosure& other) const noexcept
        {
            if (IsEmpty() || other.IsEmpty()) { return false; }
            return !(Upper < other.Lower || other.Upper < Lower);
        }

        /// <summary>交集。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>交集；无交时为空区间。</returns>
        [[nodiscard]] Enclosure Intersection(const Enclosure& other) const noexcept
        {
            if (!Intersects(other)) { return Empty(); }
            Enclosure result;
            result.Lower = Lower > other.Lower ? Lower : other.Lower;
            result.Upper = Upper < other.Upper ? Upper : other.Upper;
            return result;
        }

        /// <summary>并的凸包（最小包含区间）。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>同时包含两者的最小区间；任一为空时返回另一个。</returns>
        [[nodiscard]] Enclosure Hull(const Enclosure& other) const noexcept
        {
            if (IsEmpty()) { return other; }
            if (other.IsEmpty()) { return *this; }
            Enclosure result;
            result.Lower = Lower < other.Lower ? Lower : other.Lower;
            result.Upper = Upper > other.Upper ? Upper : other.Upper;
            return result;
        }

        /// <summary>把区间两侧各外扩若干 ulp。</summary>
        /// <param name="ulps">外扩的 ulp 数；0 表示不扩。</param>
        /// <returns>外扩后的区间。</returns>
        [[nodiscard]] Enclosure Widen(Int32 ulps) const noexcept
        {
            if (IsEmpty() || ulps <= 0) { return *this; }
            Enclosure result = *this;
            for (Int32 step = 0; step < ulps; ++step)
            {
                result.Lower = std::nextafter(result.Lower, -std::numeric_limits<T>::infinity());
                result.Upper = std::nextafter(result.Upper, std::numeric_limits<T>::infinity());
            }
            return result;
        }

        /// <summary>加法。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>包含所有 a+b 的区间。</returns>
        /// <remarks>
        /// 四个端点加法各用一次 TwoSum：舍入误差 e 是**精确**算出来的，
        /// 只按 e 扩界，因此精确结果（如 2+3）仍是点区间。
        /// </remarks>
        [[nodiscard]] Enclosure operator+(const Enclosure& other) const noexcept
        {
            if (IsEmpty() || other.IsEmpty()) { return Empty(); }
            T sumLow = 0;
            const T errorLow = SumWithError(Lower, other.Lower, sumLow);
            T sumHigh = 0;
            const T errorHigh = SumWithError(Upper, other.Upper, sumHigh);

            Enclosure result;
            result.Lower = errorLow < static_cast<T>(0)
                ? std::nextafter(sumLow, -std::numeric_limits<T>::infinity())
                : sumLow;
            result.Upper = errorHigh > static_cast<T>(0)
                ? std::nextafter(sumHigh, std::numeric_limits<T>::infinity())
                : sumHigh;
            return result;
        }

        /// <summary>减法。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>包含所有 a−b 的区间。</returns>
        [[nodiscard]] Enclosure operator-(const Enclosure& other) const noexcept
        {
            if (IsEmpty() || other.IsEmpty()) { return Empty(); }
            T sumLow = 0;
            const T errorLow = SumWithError(Lower, -other.Upper, sumLow);
            T sumHigh = 0;
            const T errorHigh = SumWithError(Upper, -other.Lower, sumHigh);

            Enclosure result;
            result.Lower = errorLow < static_cast<T>(0)
                ? std::nextafter(sumLow, -std::numeric_limits<T>::infinity())
                : sumLow;
            result.Upper = errorHigh > static_cast<T>(0)
                ? std::nextafter(sumHigh, std::numeric_limits<T>::infinity())
                : sumHigh;
            return result;
        }

        /// <summary>乘法。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>包含所有 a·b 的区间。</returns>
        /// <remarks>
        /// 取四个端点积的最小/最大值（对实数域是精确外包络），
        /// 每个积用 fma 残差修正。0·∞ 产生 NaN 时退回全轴。
        /// </remarks>
        [[nodiscard]] Enclosure operator*(const Enclosure& other) const noexcept
        {
            if (IsEmpty() || other.IsEmpty()) { return Empty(); }
            // 每个端点积都要按方向取界：下界朝 −∞、上界朝 +∞。
            // 只用一个「朝真值外侧」的返回值是不够的：当残差恰好为 0 时
            // （例如 (1/3)·3 在 double 里舍入成 1.0，但真实积略小于 1），
            // 那个值就是精确的邻点，把它同时当上下界会造出一个不包含真值的区间。
            const T leftEnds[2] = { Lower, Upper };
            const T rightEnds[2] = { other.Lower, other.Upper };
            T low = 0;
            T high = 0;
            bool first = true;
            for (int a = 0; a < 2; ++a)
            {
                for (int b = 0; b < 2; ++b)
                {
                    const T lowerBound = ProductBound(leftEnds[a], rightEnds[b], true);
                    const T upperBound = ProductBound(leftEnds[a], rightEnds[b], false);
                    if (first)
                    {
                        low = lowerBound;
                        high = upperBound;
                        first = false;
                    }
                    else
                    {
                        if (lowerBound < low) { low = lowerBound; }
                        if (upperBound > high) { high = upperBound; }
                    }
                }
            }
            if (!(low <= high)) { return Entire(); }
            Enclosure result;
            result.Lower = low;
            result.Upper = high;
            return result;
        }

        /// <summary>除法。</summary>
        /// <param name="other">除数区间。</param>
        /// <returns>包含所有 a/b 的区间；除数含 0 时返回空区间。</returns>
        /// <remarks>
        /// 除法没有误差无损变换。这里对每个端点商取残差 r = fma(-s, b, a)：
        /// 真值 = s + r/b。r ≠ 0 时把该端外扩 1 ulp；r = 0 时商是精确的，不扩。
        /// </remarks>
        [[nodiscard]] Enclosure operator/(const Enclosure& other) const noexcept
        {
            if (IsEmpty() || other.IsEmpty()) { return Empty(); }
            if (other.Contains(static_cast<T>(0))) { return Empty(); }

            // 分别求下界与上界：四个商都算两遍（带方向），取最外的那个。
            // 代价是 8 次除法，相对正确性可以接受。
            const T numerators[2] = { Lower, Upper };
            const T denominators[2] = { other.Lower, other.Upper };
            T low = 0;
            T high = 0;
            bool first = true;
            for (int a = 0; a < 2; ++a)
            {
                for (int b = 0; b < 2; ++b)
                {
                    const T lowerBound = QuotientWithBound(numerators[a], denominators[b], true);
                    const T upperBound = QuotientWithBound(numerators[a], denominators[b], false);
                    if (first)
                    {
                        low = lowerBound;
                        high = upperBound;
                        first = false;
                    }
                    else
                    {
                        if (lowerBound < low) { low = lowerBound; }
                        if (upperBound > high) { high = upperBound; }
                    }
                }
            }
            if (!(low <= high)) { return Empty(); }
            Enclosure result;
            result.Lower = low;
            result.Upper = high;
            return result;
        }

        /// <summary>取负（精确，不需扩界）。</summary>
        /// <returns>[−Upper, −Lower]。</returns>
        [[nodiscard]] Enclosure operator-() const noexcept
        {
            if (IsEmpty()) { return Empty(); }
            Enclosure result;
            result.Lower = -Upper;
            result.Upper = -Lower;
            return result;
        }

        /// <summary>平方根。</summary>
        /// <returns>包含所有 √x 的区间；区间含负数时把定义域截到 0。</returns>
        /// <remarks>
        /// sqrt 在 IEEE-754 下正确舍入（误差 &lt; 0.5 ulp）。这里只在结果不是精确平方数时
        /// 扩 1 ulp，因此 sqrt([4,4]) 仍是点区间 [2,2]。
        /// </remarks>
        [[nodiscard]] Enclosure Sqrt() const noexcept
        {
            if (IsEmpty()) { return Empty(); }

            // 定义域截断：负半轴不在 sqrt 的定义域里，截到 0 而不是报错——
            // 调用方传进来的区间常常是「中间结果可能略微跨零」的过近似。
            const T zero = static_cast<T>(0);
            const bool lowClamped = !(Lower > zero);
            const T lowInput = lowClamped ? zero : Lower;
            const T highInput = Upper > zero ? Upper : zero;

            const T rootLow = std::sqrt(lowInput);
            const T rootHigh = std::sqrt(highInput);
            if (!(rootLow <= rootHigh)) { return Empty(); }

            Enclosure result;
            result.Lower = rootLow;
            result.Upper = rootHigh;

            // sqrt 在 IEEE-754 下正确舍入（误差 ≤ 0.5 ulp），但「正确舍入」不等于
            // 「落在真值同侧」，所以两侧都要朝外。这里不用 nextafter：ulp 在次正规区
            // 极不均匀，固定退 1 ulp 并不总能覆盖 0.5 ulp 的误差。
            // 步长取「相对 2ε」并带绝对兜底 2·denorm_min。
            const T relStep = std::fabs(rootHigh) * std::numeric_limits<T>::epsilon()
                * static_cast<T>(2);
            const T floorStep = std::numeric_limits<T>::denorm_min() * static_cast<T>(2);
            const T step = (relStep > floorStep) ? relStep : floorStep;

            if (lowClamped)
            {
                // 0 在定义域内且 sqrt(0) = 0 精确，下界就是 0。
                result.Lower = zero;
            }
            else
            {
                const T widened = rootLow - step;
                result.Lower = (widened < rootLow) ? widened : rootLow;
                if (result.Lower < zero) { result.Lower = zero; }
            }

            const T widenedHigh = rootHigh + step;
            result.Upper = (widenedHigh > rootHigh) ? widenedHigh : rootHigh;

            // 精确平方根（sqrt(4) = 2、sqrt(9) = 3）可以收窄成点。
            //
            // 判据不能用 `r*r == x`：那只说明「浮点平方再舍入后恰好相等」。
            // 也不能直接用 fma(r, r, -x)：残差可能**下溢成 0**，把非精确情形
            // 伪装成精确。实测反例 sqrt(2.225073858507201e-308)：真值
            // 1.491668146240041183…e-154 比浮点结果小，fma 残差却是 0。
            //
            // 做法：把输入按 2 的偶次幂缩放到 [1, 4) 再判。缩放本身精确
            // （乘 2 的幂不引入舍入），而缩放后的平方根落在 [1, 2)，fma 残差
            // 有完整的正规精度，不会被下溢吞掉。
            if (lowInput == highInput && lowInput > zero)
            {
                int exponent = 0;
                std::frexp(lowInput, &exponent);          // lowInput = m·2^exponent, m∈[0.5,1)
                int half = exponent / 2;
                if (exponent < 0 && (exponent % 2) != 0) { --half; }
                const T scaled = std::ldexp(lowInput, -2 * half);   // ∈ [1, 4)
                if (scaled >= static_cast<T>(1) && scaled < static_cast<T>(4))
                {
                    const T scaledRoot = std::sqrt(scaled);          // ∈ [1, 2)
                    if (std::fma(scaledRoot, scaledRoot, -scaled) == zero)
                    {
                        result.Lower = rootLow;
                        result.Upper = rootLow;
                    }
                }
            }
            else if (lowClamped && !(highInput > zero))
            {
                result.Lower = zero;
                result.Upper = zero;
            }
            return result;
        }

        /// <summary>指数函数。</summary>
        /// <returns>包含所有 e^x 的区间。</returns>
        [[nodiscard]] Enclosure Exp() const noexcept
        {
            if (IsEmpty()) { return Empty(); }
            Enclosure result;
            result.Lower = std::exp(Lower);
            result.Upper = std::exp(Upper);
            if (!(result.Lower <= result.Upper)) { return Empty(); }
            return result.Widen(TranscendentalUlps);
        }

        /// <summary>自然对数。</summary>
        /// <returns>包含所有 ln x 的区间；区间含非正数时按最小正数截断。</returns>
        [[nodiscard]] Enclosure Log() const noexcept
        {
            if (IsEmpty()) { return Empty(); }

            // 定义域下界必须用「最小正数」而不是 numeric_limits::min()：
            // 后者是最小**正规**数 2.2e-308，比它更小的次正规正数（小到 4.9e-324）
            // 是合法输入，log 它们得到 −744.44 而不是 −708.40。
            // 用 min() 截断会把真实结果整个抬出区间 —— 实测 Log(4.94e-324)
            // 报下界 −708.396，而真值 −744.440 在区间之外。
            const T smallest = std::numeric_limits<T>::denorm_min() > static_cast<T>(0)
                ? std::numeric_limits<T>::denorm_min()
                : std::numeric_limits<T>::min();
            const T lowInput = Lower > static_cast<T>(0) ? Lower : smallest;
            const T highInput = Upper > static_cast<T>(0) ? Upper : smallest;

            Enclosure result;
            result.Lower = std::log(lowInput);
            result.Upper = std::log(highInput);
            if (!(result.Lower <= result.Upper)) { return Empty(); }
            return result.Widen(TranscendentalUlps);
        }

        /// <summary>正弦。</summary>
        /// <returns>包含所有 sin x 的区间。</returns>
        /// <remarks>
        /// 宽度 ≥ 2π 直接返回 [−1,1]；否则取端点值并检查区间内是否含
        /// (2k+1)π/2 型极值点，含则把对应一侧扩到 ±1。极值点检测用一次 floor，
        /// 不会漏掉跨周期的情况（宽度已先被 2π 上界拦住）。
        /// </remarks>
        [[nodiscard]] Enclosure Sin() const noexcept
        {
            if (IsEmpty()) { return Empty(); }
            constexpr T pi = static_cast<T>(3.14159265358979323846264338327950288L);

            // 一个完整周期必然覆盖 [-1, 1]，不需要任何扫描。
            if (Width() >= static_cast<T>(2) * pi)
            {
                Enclosure full;
                full.Lower = static_cast<T>(-1);
                full.Upper = static_cast<T>(1);
                return full.Widen(TranscendentalUlps);
            }

            const T lowValue = std::sin(Lower);
            const T highValue = std::sin(Upper);
            T low = lowValue < highValue ? lowValue : highValue;
            T high = lowValue < highValue ? highValue : lowValue;

            // 极值点在 π/2 + kπ。
            //
            // 绝不能写成 `for (T k = first; k <= last; k += 1)`：当 |Lower| 远大于
            // 2^52 时，T 的表示精度已经超过 1，k += 1 不再改变 k，循环永不终止
            // （1e300 就能触发）。即使不挂死，用浮点除法算 π 的整数倍在
            // |x| ~ 1e16 以上也已完全丢失相位，扫出来的「极值点」是假的。
            //
            // 做法：先在整数层面上定出候选序号，再用「是否真的落在区间内」筛选，
            // 全程只用整数步进，绝不让浮点做循环变量。
            {
                // 只有当区间内确实可能含极值点时才进入：区间宽度 < 2π 保证
                // 候选序号只有至多 2 个。
                const T firstReal = std::floor((Lower - pi / static_cast<T>(2)) / pi);
                const T lastReal = std::floor((Upper - pi / static_cast<T>(2)) / pi);

                // 序号超过 2^52 时浮点已不能表示相邻整数，此时用浮点算出的
                // 「极值点」位置误差可与周期同量级，只能退回保守的全范围。
                const T magnitudeLimit = static_cast<T>(4503599627370496.0);  // 2^52
                if (std::fabs(firstReal) >= magnitudeLimit ||
                    std::fabs(lastReal) >= magnitudeLimit)
                {
                    Enclosure conservative;
                    conservative.Lower = static_cast<T>(-1);
                    conservative.Upper = static_cast<T>(1);
                    return conservative;
                }

                // 至多两个候选（宽度 < 2π），用整数序号逐一验证。
                const long long firstIndex = static_cast<long long>(firstReal);
                const long long lastIndex = static_cast<long long>(lastReal);
                for (long long index = firstIndex; index <= lastIndex; ++index)
                {
                    const T peak = pi / static_cast<T>(2) +
                                   static_cast<T>(index) * pi;
                    if (peak < Lower || peak > Upper) { continue; }
                    if ((index % 2) == 0) { high = static_cast<T>(1); }
                    else { low = static_cast<T>(-1); }
                }
            }

            Enclosure result;
            result.Lower = low;
            result.Upper = high;
            return result.Widen(TranscendentalUlps);
        }

        /// <summary>余弦。</summary>
        /// <returns>包含所有 cos x 的区间。</returns>
        /// <remarks>极值点在 kπ；其余逻辑与 Sin 相同，包括「绝不用浮点做循环变量」这条。</remarks>
        [[nodiscard]] Enclosure Cos() const noexcept
        {
            if (IsEmpty()) { return Empty(); }
            constexpr T pi = static_cast<T>(3.14159265358979323846264338327950288L);
            if (Width() >= static_cast<T>(2) * pi)
            {
                Enclosure full;
                full.Lower = static_cast<T>(-1);
                full.Upper = static_cast<T>(1);
                return full.Widen(TranscendentalUlps);
            }

            const T lowValue = std::cos(Lower);
            const T highValue = std::cos(Upper);
            T low = lowValue < highValue ? lowValue : highValue;
            T high = lowValue < highValue ? highValue : lowValue;

            const T firstReal = std::floor(Lower / pi);
            const T lastReal = std::floor(Upper / pi);
            const T magnitudeLimit = static_cast<T>(4503599627370496.0);  // 2^52
            if (std::fabs(firstReal) >= magnitudeLimit ||
                std::fabs(lastReal) >= magnitudeLimit)
            {
                Enclosure conservative;
                conservative.Lower = static_cast<T>(-1);
                conservative.Upper = static_cast<T>(1);
                return conservative;
            }

            const long long firstIndex = static_cast<long long>(firstReal);
            const long long lastIndex = static_cast<long long>(lastReal);
            for (long long index = firstIndex; index <= lastIndex; ++index)
            {
                const T peak = static_cast<T>(index) * pi;
                if (peak < Lower || peak > Upper) { continue; }
                if ((index % 2) == 0) { high = static_cast<T>(1); }
                else { low = static_cast<T>(-1); }
            }

            Enclosure result;
            result.Lower = low;
            result.Upper = high;
            return result.Widen(TranscendentalUlps);
        }

        /// <summary>绝对值的区间（精确，不需扩界）。</summary>
        /// <returns>包含所有 |x| 的区间。</returns>
        [[nodiscard]] Enclosure Abs() const noexcept
        {
            if (IsEmpty()) { return Empty(); }
            if (Lower >= static_cast<T>(0)) { return *this; }
            if (Upper <= static_cast<T>(0)) { return -(*this); }
            Enclosure result;
            result.Lower = static_cast<T>(0);
            result.Upper = std::fmax(-Lower, Upper);
            return result;
        }

    private:
        /// <summary>把区间标记为空。</summary>
        void MakeEmpty() noexcept
        {
            Lower = std::numeric_limits<T>::infinity();
            Upper = -std::numeric_limits<T>::infinity();
        }

        /// <summary>
        /// TwoSum：算出 sum = a + b 的舍入结果，返回相加的精确误差。
        /// </summary>
        /// <param name="a">加数。</param>
        /// <param name="b">被加数。</param>
        /// <param name="sum">输出：就近舍入后的和。</param>
        /// <returns>精确误差 e，满足 a + b = sum + e（Knuth 6.1.3 定理）。</returns>
        /// <remarks>
        /// 只在 |a| ≥ |b| 时才成立的 FastTwoSum 更快，但区间端点没有大小保证，
        /// 因此用无条件正确的 TwoSum。
        /// </remarks>
        [[nodiscard]] static T SumWithError(T a, T b, T& sum) noexcept
        {
            sum = a + b;
            const T bVirtual = sum - a;
            const T aVirtual = sum - bVirtual;
            const T bRoundoff = b - bVirtual;
            const T aRoundoff = a - aVirtual;
            return aRoundoff + bRoundoff;
        }

        /// <summary>乘法的 fma 残差：返回 a·b 的精确误差，并把就近舍入的积写进 product。</summary>
        /// <param name="a">因子。</param>
        /// <param name="b">因子。</param>
        /// <returns>精确误差 r，满足 a·b = product + r。</returns>
        /// <remarks>
        /// 按方向返回：下界要朝 −∞、上界要朝 +∞，不能只给一个「更外侧」的值。
        /// </remarks>
        [[nodiscard]] static T ProductBound(T a, T b, bool wantLower) noexcept
        {
            const T product = a * b;
            const T direction = wantLower
                ? -std::numeric_limits<T>::infinity()
                : std::numeric_limits<T>::infinity();

            // 次正规／下溢区：真实积可能落在 [0, 2^-1022) 里，而 product 已经
            // 被舍入成 0 或 ±4.94e-324。此时 fma(a, b, -product) 的残差**不等于**
            // 真实误差的相对量（它自己也是一个次正规数，甚至直接等于 -product），
            // 靠 residual 的符号判断方向会给出不包含真值的端点。实测反例：
            //   1e-300 * 4.94e-324 -> product = 0，真值 = 4.94e-324/2 ≈ 2.5e-324
            //   区间上界若是 0，就漏掉了真值。
            // 所以这里只要检测到「积的量级进入次正规区或变成 0」，
            // 就无条件朝需要的一侧退 1 ulp（0 的邻点正是 ±4.94e-324）。
            const T tiny = std::numeric_limits<T>::min();          // 最小正规数 2^-1022
            if (!(std::fabs(product) >= tiny) || !std::isfinite(product))
            {
                if (!std::isfinite(product)) { return product; }
                return std::nextafter(product, direction);
            }

            const T residual = std::fma(a, b, -product);
            // residual == 0 表示这次乘法**没有舍入**，product 就是精确积，
            // 无需扩界。注意 residual != 0 时即使 product 看起来「像个整数」
            // 也必须退 1 ulp：真实积在 product 的另一侧。
            if (residual == static_cast<T>(0)) { return product; }
            T bound = std::nextafter(product, direction);
            // 真值 = product + residual。若它落在需要的一侧之外，再退一步。
            const bool needMore = wantLower ? (residual < static_cast<T>(0))
                                            : (residual > static_cast<T>(0));
            if (needMore) { bound = std::nextafter(bound, direction); }
            return bound;
        }

        /// <summary>除法的方向性残差界：返回落在真值外侧的保守商。</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <param name="wantLower">true 求下界（朝 −∞），false 求上界（朝 +∞）。</param>
        /// <returns>商；不可整除时朝指定方向外扩至少 1 ulp。</returns>
        /// <remarks>
        /// 关键在于「方向」必须由调用方给出，而不是按商的符号推。按符号推会写错：
        /// 负商的下界要朝 −∞ 走，而「远离 0」对负数是朝 −∞、对正数才是朝 +∞，
        /// 两者只在正半轴重合。这一处曾经写成按符号判断，导致负商的区间塌成单点
        /// 且不再包含真值 —— 由精确有理数 oracle 抓出。
        /// </remarks>
        [[nodiscard]] static T QuotientWithBound(T a, T b, bool wantLower) noexcept
        {
            const T zero = static_cast<T>(0);
            const T quotient = a / b;
            if (!std::isfinite(quotient)) { return quotient; }

            const T tiny = std::numeric_limits<T>::min();
            const T relStep = std::fabs(quotient) * std::numeric_limits<T>::epsilon()
                * static_cast<T>(2);
            const T floorStep = std::numeric_limits<T>::denorm_min() * static_cast<T>(2);
            const T step = (relStep > floorStep) ? relStep : floorStep;

            // 次正规区里 fma 残差不可信（会被舍入成 0 或带着巨大的相对误差），
            // 一律按相对步长朝外扩。
            if (!(std::fabs(quotient) >= tiny) ||
                !(std::fabs(a) >= tiny) ||
                !(std::fabs(b) >= tiny))
            {
                return wantLower ? (quotient - step) : (quotient + step);
            }

            // 真值相对商在哪一侧？用 fma 残差 r = a − quotient·b 判断符号：
            //   真值 = quotient + r/b，所以 sign(真值 − quotient) = sign(r) ^ sign(b)。
            //
            // fma 只有一次舍入，但**残差本身可能下溢成 0**，那时 fma 的 0 只表示
            // 「差量小于最小次正规数」，并不表示整除。实测反例：
            //   −2.2250738585072014e-308 / 3.33e-2 的精确商比浮点商略小，
            //   fma 残差却是 0。
            //
            // 兜底：用尾数重建差值。a = ma·2^ea、b = mb·2^eb、q = mq·2^eq，
            // 则 a − q·b = 2^ea·(ma − mq·mb·2^s)，s = eq+eb−ea。
            // 三个尾数都在 [0.5,1)，乘积与差都远离次正规区，符号可靠。
            T residual = std::fma(-quotient, b, a);
            if (residual == zero)
            {
                // 用 frexp 把 a、b、q 都缩放成「尾数绝对值 ∈ [1,2)」再算同号差。
                //
                // 为什么不能直接把 frexp 的尾数相减：frexp 的尾数落在 [0.5,1)，
                // 当 a 的尾数恰为 −0.5（即 a 是最小正规数的负值 −2.2250738585072014e-308）
                // 与 mq·mb·2^s 数量级相同时，同号相减会**灾难性抵消**，
                // 结果只剩 1~2 位有效数字，符号都可能翻。整成 [1,2) 并保持差值的
                // 数量级之后，参与相减的两个量仍然接近，但差值至少有一个完整的
                // 二进制位落在 [0.5,1) 里，符号是可靠的。
                //
                // 更稳妥的做法是直接比较精确有理数乘积：只有当 |a|·1 与
                // |q·b| 在 2 的幂尺度上可区分时，才用尾数法；否则按不精确处理。
                int ea = 0;
                int eb = 0;
                int eq = 0;
                std::frexp(a, &ea);
                std::frexp(b, &eb);
                std::frexp(quotient, &eq);
                const int shift = eq + eb - ea;
                // 把三个数都写成同一个 2^ea 尺度下的值
                const T scaledA = std::ldexp(a, -ea);
                const T scaledQ = std::ldexp(quotient, -ea);
                if (std::isfinite(scaledA) && std::isfinite(scaledQ) &&
                    shift >= -1100 && shift <= 1100)
                {
                    // |q·b| = |scaledQ| · |b| · 2^ea；同除以 2^ea 得 |scaledQ·b|
                    // 但 scaledQ·b 可能上溢/下溢，所以改成用 fma 在缩放域里求差：
                    //   a − q·b = 2^ea · (scaledA − scaledQ·b)
                    // scaledQ 与 b 相乘的量级就是 |a| 的量级，乘法安全。
                    residual = std::fma(-scaledQ, b, scaledA);
                }
                if (residual == zero) { return quotient; }
            }

            const bool truthAbove = (residual > zero) == (b > zero);
            T bound = wantLower ? (quotient - step) : (quotient + step);
            // 商本身已朝正确方向覆盖了 |r/b| ≤ 0.5 ulp 的量；只有当真实商落在
            // 更外侧时才需要再扩一个步长（保守）。
            const bool needMore = wantLower ? truthAbove : !truthAbove;
            if (needMore) { bound = wantLower ? (bound - step) : (bound + step); }
            return bound;
        }
    };
}
}
