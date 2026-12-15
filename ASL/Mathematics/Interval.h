#pragma once

// ============================================================================
//  ASL/Mathematics/Interval.h
//  Interval<T> —— Boost.Numeric.Interval / Boost.ICL 风格的数值区间
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 显式保存开闭性：[a,b] / (a,b) / [a,b) / (a,b]，避免 ICL 默认半开区间
//    对浮点类型造成的语义困惑；空区间用一个独立标志表示。
//  * Contains / Intersects / Intersection / Hull 都同时考虑端点开闭；
//    两个区间相切于开端点时视为不相交。
//  * 支持闵可夫斯基加减（Boost.Interval 的区间算术），不做除法——
//    含 0 的区间除法会退化成两个不连通区间，用 Union 表达更清楚。
//  * 全部 constexpr / noexcept，可在编译期用于静态断言。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Math.h"

namespace ASL::Mathematics
{
    /// <summary>区间端点的开闭性。</summary>
    enum class IntervalBound : UInt8
    {
        /// <summary>开端点（不含该值）。</summary>
        Open = 0,
        /// <summary>闭端点（包含该值）。</summary>
        Closed = 1
    };

    template <typename T>
    /// <summary>类型 <c>Interval</c>：职责与用法见下列公开成员。</summary>
    class Interval
    {
    private:
        /// <summary>保存 <c>lowerValue</c> 的状态；类型与取值范围见声明。</summary>
        T lowerValue;
        /// <summary>保存 <c>upperValue</c> 的状态；类型与取值范围见声明。</summary>
        T upperValue;
        /// <summary>保存 <c>lowerBound</c> 的状态；类型与取值范围见声明。</summary>
        IntervalBound lowerBound;
        /// <summary>保存 <c>upperBound</c> 的状态；类型与取值范围见声明。</summary>
        IntervalBound upperBound;
        /// <summary>保存 <c>empty</c> 的状态；类型与取值范围见声明。</summary>
        bool empty;

        /// <summary>用完整状态构造区间。</summary>
        /// <param name="lower">下界值。</param>
        /// <param name="upper">上界值。</param>
        /// <param name="lowerKind">下界开闭性。</param>
        /// <param name="upperKind">上界开闭性。</param>
        /// <param name="isEmpty">是否为空区间。</param>
        constexpr Interval(T lower, T upper, IntervalBound lowerKind,
                           IntervalBound upperKind, bool isEmpty) noexcept
            : lowerValue(lower)
            , upperValue(upper)
            , lowerBound(lowerKind)
            , upperBound(upperKind)
            , empty(isEmpty)
        {}

        /// <summary>判断某个值是否满足指定端点的包含关系。</summary>
        /// <param name="value">待比较值。</param>
        /// <param name="endpoint">端点值。</param>
        /// <param name="kind">端点开闭性。</param>
        /// <param name="isLower">为 true 时表示下界（value 需 ≥ endpoint）。</param>
        /// <returns>满足时返回 true。</returns>
        [[nodiscard]] static constexpr bool Satisfies(T value, T endpoint,
                                                      IntervalBound kind,
                                                      bool isLower) noexcept
        {
            if (kind == IntervalBound::Closed)
            {
                return isLower ? !(value < endpoint) : !(endpoint < value);
            }
            return isLower ? endpoint < value : value < endpoint;
        }

    public:
        /// <summary>构造空区间。</summary>
        constexpr Interval() noexcept
            : lowerValue()
            , upperValue()
            , lowerBound(IntervalBound::Open)
            , upperBound(IntervalBound::Open)
            , empty(true)
        {}

        /// <summary>构造闭区间 [lower, upper]；lower &gt; upper 时得到空区间。</summary>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>闭区间。</returns>
        [[nodiscard]] static constexpr Interval Closed(T lower, T upper) noexcept
        {
            return Interval(lower, upper, IntervalBound::Closed,
                            IntervalBound::Closed, upper < lower);
        }

        /// <summary>构造开区间 (lower, upper)；退化时得到空区间。</summary>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>开区间。</returns>
        [[nodiscard]] static constexpr Interval Open(T lower, T upper) noexcept
        {
            return Interval(lower, upper, IntervalBound::Open,
                            IntervalBound::Open, !(lower < upper));
        }

        /// <summary>构造左闭右开区间 [lower, upper)（Boost.ICL 的默认口径）。</summary>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>半开区间。</returns>
        [[nodiscard]] static constexpr Interval ClosedOpen(T lower, T upper) noexcept
        {
            return Interval(lower, upper, IntervalBound::Closed,
                            IntervalBound::Open, !(lower < upper));
        }

        /// <summary>构造左开右闭区间 (lower, upper]。</summary>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>半开区间。</returns>
        [[nodiscard]] static constexpr Interval OpenClosed(T lower, T upper) noexcept
        {
            return Interval(lower, upper, IntervalBound::Open,
                            IntervalBound::Closed, !(lower < upper));
        }

        /// <summary>构造只含一个点的闭区间 [value, value]。</summary>
        /// <param name="value">点值。</param>
        /// <returns>退化区间。</returns>
        [[nodiscard]] static constexpr Interval Degenerate(T value) noexcept
        {
            return Closed(value, value);
        }

        /// <summary>构造空区间。</summary>
        /// <returns>空区间。</returns>
        [[nodiscard]] static constexpr Interval Empty() noexcept
        {
            return Interval();
        }

        /// <summary>是否为空区间。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept
        {
            return empty;
        }

        /// <summary>下界值。</summary>
        /// <returns>下界。</returns>
        [[nodiscard]] constexpr T Lower() const noexcept
        {
            return lowerValue;
        }

        /// <summary>上界值。</summary>
        /// <returns>上界。</returns>
        [[nodiscard]] constexpr T Upper() const noexcept
        {
            return upperValue;
        }

        /// <summary>下界是否为闭端点。</summary>
        /// <returns>闭端点时返回 true。</returns>
        [[nodiscard]] constexpr bool IsLowerClosed() const noexcept
        {
            return lowerBound == IntervalBound::Closed;
        }

        /// <summary>上界是否为闭端点。</summary>
        /// <returns>闭端点时返回 true。</returns>
        [[nodiscard]] constexpr bool IsUpperClosed() const noexcept
        {
            return upperBound == IntervalBound::Closed;
        }

        /// <summary>是否只含一个点（闭端点且上下界相等）。</summary>
        /// <returns>是单点时返回 true。</returns>
        [[nodiscard]] constexpr bool IsDegenerate() const noexcept
        {
            return !empty && IsLowerClosed() && IsUpperClosed() &&
                   !(lowerValue < upperValue) && !(upperValue < lowerValue);
        }

        /// <summary>判断 value 是否落在区间内（同时考虑端点开闭）。</summary>
        /// <param name="value">待判断值。</param>
        /// <returns>包含时返回 true。</returns>
        [[nodiscard]] constexpr bool Contains(T value) const noexcept
        {
            return !empty &&
                   Satisfies(value, lowerValue, lowerBound, true) &&
                   Satisfies(value, upperValue, upperBound, false);
        }

        /// <summary>判断另一个区间是否完全被本区间包含（空区间视为任意区间的子集）。</summary>
        /// <param name="other">被判断区间。</param>
        /// <returns>包含时返回 true。</returns>
        [[nodiscard]] constexpr bool Contains(const Interval& other) const noexcept
        {
            if (other.empty)
            {
                return true;
            }
            if (empty)
            {
                return false;
            }
            return ContainsLowerEndpoint(other) && ContainsUpperEndpoint(other);
        }

        /// <summary>比较两个区间的下界关系：本区间不晚于 other 的下界且包含其下界。</summary>
        /// <param name="other">被比较区间。</param>
        /// <returns>满足时返回 true。</returns>
        [[nodiscard]] constexpr bool ContainsLowerEndpoint(const Interval& other) const noexcept
        {
            if (lowerValue < other.lowerValue)
            {
                return true;
            }
            if (other.lowerValue < lowerValue)
            {
                return false;
            }
            return !(other.lowerBound == IntervalBound::Closed &&
                     lowerBound == IntervalBound::Open);
        }

        /// <summary>比较两个区间的上界关系：本区间不早于 other 的上界且包含其上界。</summary>
        /// <param name="other">被比较区间。</param>
        /// <returns>满足时返回 true。</returns>
        [[nodiscard]] constexpr bool ContainsUpperEndpoint(const Interval& other) const noexcept
        {
            if (other.upperValue < upperValue)
            {
                return true;
            }
            if (upperValue < other.upperValue)
            {
                return false;
            }
            return !(other.upperBound == IntervalBound::Closed &&
                     upperBound == IntervalBound::Open);
        }

        /// <summary>两个区间是否有公共点：下界最大值 &lt; 上界最小值，或相等且两端都闭合。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>相交时返回 true。</returns>
        [[nodiscard]] constexpr bool Intersects(const Interval& other) const noexcept
        {
            if (empty || other.empty)
            {
                return false;
            }
            const T low = (lowerValue < other.lowerValue) ? other.lowerValue : lowerValue;
            const T high = (upperValue < other.upperValue) ? upperValue : other.upperValue;
            if (low < high)
            {
                return true;
            }
            if (high < low)
            {
                return false;
            }
            const IntervalBound lowKind =
                (lowerValue < other.lowerValue)
                    ? other.lowerBound
                    : ((other.lowerValue < lowerValue)
                           ? lowerBound
                           : ((lowerBound == IntervalBound::Open ||
                               other.lowerBound == IntervalBound::Open)
                                  ? IntervalBound::Open
                                  : IntervalBound::Closed));
            const IntervalBound highKind =
                (upperValue < other.upperValue)
                    ? upperBound
                    : ((other.upperValue < upperValue)
                           ? other.upperBound
                           : ((upperBound == IntervalBound::Open ||
                               other.upperBound == IntervalBound::Open)
                                  ? IntervalBound::Open
                                  : IntervalBound::Closed));
            return lowKind == IntervalBound::Closed &&
                   highKind == IntervalBound::Closed;
        }

        /// <summary>求交集；不相交时返回空区间。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>交集。</returns>
        [[nodiscard]] constexpr Interval Intersection(const Interval& other) const noexcept
        {
            if (!Intersects(other))
            {
                return Empty();
            }
            const bool otherLowerWins = lowerValue < other.lowerValue;
            const T newLower = otherLowerWins ? other.lowerValue : lowerValue;
            const IntervalBound newLowerKind =
                otherLowerWins
                    ? other.lowerBound
                    : ((other.lowerValue < lowerValue)
                           ? lowerBound
                           : ((lowerBound == IntervalBound::Open ||
                               other.lowerBound == IntervalBound::Open)
                                  ? IntervalBound::Open
                                  : IntervalBound::Closed));
            const bool otherUpperWins = other.upperValue < upperValue;
            const T newUpper = otherUpperWins ? other.upperValue : upperValue;
            const IntervalBound newUpperKind =
                otherUpperWins
                    ? other.upperBound
                    : ((upperValue < other.upperValue)
                           ? upperBound
                           : ((upperBound == IntervalBound::Open ||
                               other.upperBound == IntervalBound::Open)
                                  ? IntervalBound::Open
                                  : IntervalBound::Closed));
            return Interval(newLower, newUpper, newLowerKind, newUpperKind, false);
        }

        /// <summary>求包含两个区间的最小区间（凸包）；空区间返回另一个区间。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>凸包。</returns>
        [[nodiscard]] constexpr Interval Hull(const Interval& other) const noexcept
        {
            if (empty) { return other; }
            if (other.empty) { return *this; }
            const bool takeOtherLower = other.lowerValue < lowerValue;
            const T newLower = takeOtherLower ? other.lowerValue : lowerValue;
            const IntervalBound newLowerKind =
                takeOtherLower
                    ? other.lowerBound
                    : (lowerValue < other.lowerValue
                           ? lowerBound
                           : (lowerBound == IntervalBound::Closed ||
                                      other.lowerBound == IntervalBound::Closed
                                  ? IntervalBound::Closed
                                  : IntervalBound::Open));
            const bool takeOtherUpper = upperValue < other.upperValue;
            const T newUpper = takeOtherUpper ? other.upperValue : upperValue;
            const IntervalBound newUpperKind =
                takeOtherUpper
                    ? other.upperBound
                    : (other.upperValue < upperValue
                           ? upperBound
                           : (upperBound == IntervalBound::Closed ||
                                      other.upperBound == IntervalBound::Closed
                                  ? IntervalBound::Closed
                                  : IntervalBound::Open));
            return Interval(newLower, newUpper, newLowerKind, newUpperKind, false);
        }

        /// <summary>区间宽度（空区间返回 0）。</summary>
        /// <returns>upper - lower。</returns>
        [[nodiscard]] constexpr T Width() const noexcept
        {
            return empty ? T() : static_cast<T>(upperValue - lowerValue);
        }

        /// <summary>区间中点（空区间返回默认值）。</summary>
        /// <returns>中点。</returns>
        [[nodiscard]] constexpr T Midpoint() const noexcept
        {
            return empty ? T() : static_cast<T>(lowerValue + (upperValue - lowerValue) / 2);
        }

        /// <summary>平移区间（闵可夫斯基加一个标量）。</summary>
        /// <param name="offset">偏移量。</param>
        /// <returns>平移后的区间。</returns>
        [[nodiscard]] constexpr Interval Translate(T offset) const noexcept
        {
            if (empty) { return Empty(); }
            return Interval(static_cast<T>(lowerValue + offset),
                            static_cast<T>(upperValue + offset),
                            lowerBound, upperBound, false);
        }

        /// <summary>闵可夫斯基和：[a,b] + [c,d] = [a+c, b+d]（开闭性按「有开则开」）。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>和区间。</returns>
        [[nodiscard]] constexpr Interval operator+(const Interval& other) const noexcept
        {
            if (empty || other.empty) { return Empty(); }
            const IntervalBound lowerKind =
                (lowerBound == IntervalBound::Open || other.lowerBound == IntervalBound::Open)
                    ? IntervalBound::Open
                    : IntervalBound::Closed;
            const IntervalBound upperKind =
                (upperBound == IntervalBound::Open || other.upperBound == IntervalBound::Open)
                    ? IntervalBound::Open
                    : IntervalBound::Closed;
            return Interval(static_cast<T>(lowerValue + other.lowerValue),
                            static_cast<T>(upperValue + other.upperValue),
                            lowerKind, upperKind, false);
        }

        /// <summary>闵可夫斯基差：[a,b] - [c,d] = [a-d, b-c]。</summary>
        /// <param name="other">另一个区间。</param>
        /// <returns>差区间。</returns>
        [[nodiscard]] constexpr Interval operator-(const Interval& other) const noexcept
        {
            if (empty || other.empty) { return Empty(); }
            const IntervalBound lowerKind =
                (lowerBound == IntervalBound::Open || other.upperBound == IntervalBound::Open)
                    ? IntervalBound::Open
                    : IntervalBound::Closed;
            const IntervalBound upperKind =
                (upperBound == IntervalBound::Open || other.lowerBound == IntervalBound::Open)
                    ? IntervalBound::Open
                    : IntervalBound::Closed;
            return Interval(static_cast<T>(lowerValue - other.upperValue),
                            static_cast<T>(upperValue - other.lowerValue),
                            lowerKind, upperKind, false);
        }

        /// <summary>区间相等比较（两个空区间视为相等）。</summary>
        /// <param name="other">被比较区间。</param>
        /// <returns>相等时返回 true。</returns>
        [[nodiscard]] constexpr bool operator==(const Interval& other) const noexcept
        {
            if (empty || other.empty) { return empty == other.empty; }
            return !(lowerValue < other.lowerValue) && !(other.lowerValue < lowerValue) &&
                   !(upperValue < other.upperValue) && !(other.upperValue < upperValue) &&
                   lowerBound == other.lowerBound && upperBound == other.upperBound;
        }

        /// <summary>区间不等比较。</summary>
        /// <param name="other">被比较区间。</param>
        /// <returns>不等时返回 true。</returns>
        [[nodiscard]] constexpr bool operator!=(const Interval& other) const noexcept
        {
            return !(*this == other);
        }
    };
}  // namespace ASL::Mathematics
