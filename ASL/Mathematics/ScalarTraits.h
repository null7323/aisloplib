#pragma once

// ============================================================================
//  ASL/Mathematics/ScalarTraits.h
//  标量特征（ScalarTraits）—— 数值算法泛型化的统一入口
//
//  背景
//  --------------------------------------------------------------------------
//  Mathematics 下的算法最初只面向 Float64 编写。要让同一份算法同时接受
//  int / long double / BigInt / BigFloat / Rational<T>，必须把"零、一、
//  绝对值、开方、机器精度、无穷"这些概念从具体类型里抽出来，否则处处都会
//  出现 T(0)、std::numeric_limits<T>::epsilon()、std::sqrt 这类硬编码。
//
//  本文件定义：
//    * ScalarTraits<T>   —— 标量能力查询与构造/转换（可特化）
//    * 五个分类常量      —— IsNumeric / IsExact / IsFloatingScalar /
//                           SupportsDivision / HasInfinity
//    * 四个概念          —— NumericScalar / DivisionScalar / FloatingScalar /
//                           InfiniteScalar
//
//  语义约定
//  --------------------------------------------------------------------------
//  * SupportsDivision 表示"可以做除法并把结果留在同一类型里"。
//    整数不满足（3/2 丢精度），BigInt 不满足（整除截断），
//    Rational / BigFloat / Decimal / 浮点满足。
//    线性代数里需要除主元的算法只对 SupportsDivision 为真的类型开放；
//    整数环上的行列式走 Bareiss 无除法消元，秩走交叉相乘消元。
//  * HasInfinity 表示存在"比任何有限值都大"的可表示值。
//    BigInt / BigFloat / Rational / Decimal 都没有，最短路径这类需要
//    "不可达"哨兵的算法因此只对这些类型禁用，而不是拿零或最大值冒充。
//  * FromDouble / ToDouble 是"值语义中转"，对精确类型可能有损；
//    调用点都只把它用在"求根、打印、与外部接口对接"这类显式需要
//    浮点的位置，不参与精确计算。
// ============================================================================

#include "../Core/Types.h"
#include "../Decimal.h"
#include "BigFloat.h"
#include "BigInt.h"
#include "Rational.h"

#include <cmath>
#include <limits>
#include <type_traits>

namespace ASL::Mathematics
{
    /// <summary>
    /// 标量能力与构造工具。主模板覆盖内置算术类型；
    /// 大数、有理数与定点类型通过特化接入。
    /// </summary>
    /// <typeparam name="T">标量类型。</typeparam>
    template <typename T>
    struct ScalarTraits
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = std::is_arithmetic_v<T>;
        /// <summary>是否为精确（无舍入）类型；整数为真，浮点为假。</summary>
        static constexpr bool IsExact = std::is_integral_v<T>;
        /// <summary>是否具备浮点语义（有开方与无穷）。</summary>
        static constexpr bool IsFloatingScalar = std::is_floating_point_v<T>;
        /// <summary>除法是否封闭在本类型内。</summary>
        static constexpr bool SupportsDivision = std::is_floating_point_v<T>;
        /// <summary>
        /// 是否存在可表示的"不可达"哨兵：浮点为 +∞，整数退化为
        /// numeric_limits::max()（因此整数权重的最短路可用 max 表示不可达）。
        /// </summary>
        static constexpr bool HasInfinity = true;
        /// <summary>是否有专门实现的平方根（否则经 double 中转）。</summary>
        static constexpr bool HasExactSqrt = std::is_floating_point_v<T>;

        /// <summary>加法单位元。</summary>
        /// <returns>零。</returns>
        [[nodiscard]] static constexpr T Zero() noexcept { return static_cast<T>(0); }

        /// <summary>乘法单位元。</summary>
        /// <returns>一。</returns>
        [[nodiscard]] static constexpr T One() noexcept { return static_cast<T>(1); }

        /// <summary>由 64 位有符号整数构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>同类型标量。</returns>
        [[nodiscard]] static constexpr T FromInt(Int64 value) noexcept
        {
            return static_cast<T>(value);
        }

        /// <summary>由无符号大小构造（用于把元素个数转成标量）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>同类型标量。</returns>
        [[nodiscard]] static constexpr T FromSize(SizeType value) noexcept
        {
            return static_cast<T>(value);
        }

        /// <summary>由 double 构造（可能有损）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>同类型标量。</returns>
        [[nodiscard]] static T FromDouble(double value) noexcept
        {
            return static_cast<T>(value);
        }

        /// <summary>转换为 double（可能有损）。</summary>
        /// <param name="value">源标量。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const T& value) noexcept
        {
            return static_cast<double>(value);
        }

        /// <summary>绝对值。</summary>
        /// <param name="value">源标量。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static T Abs(const T& value) noexcept
        {
            if constexpr (std::is_signed_v<T>)
            {
                return value < static_cast<T>(0) ? static_cast<T>(-value) : value;
            }
            else
            {
                return value;
            }
        }

        /// <summary>平方根；整数类型会截断。</summary>
        /// <param name="value">非负标量。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static T Sqrt(const T& value)
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                return std::sqrt(value);
            }
            else
            {
                return static_cast<T>(std::sqrt(static_cast<double>(value)));
            }
        }

        /// <summary>机器精度（整数类型为零）。</summary>
        /// <returns>可用于容差计算的极小值。</returns>
        [[nodiscard]] static constexpr T Epsilon() noexcept
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                return std::numeric_limits<T>::epsilon();
            }
            else
            {
                return static_cast<T>(0);
            }
        }

        /// <summary>不可达哨兵：浮点为 +∞，整数为类型最大值。</summary>
        /// <returns>哨兵值。</returns>
        [[nodiscard]] static constexpr T Infinity() noexcept
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                return std::numeric_limits<T>::infinity();
            }
            else
            {
                return std::numeric_limits<T>::max();
            }
        }

        /// <summary>是否为零。</summary>
        /// <param name="value">源标量。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static constexpr bool IsZero(const T& value) noexcept
        {
            return value == static_cast<T>(0);
        }
    };

    // ========================================================================
    //  BigInt —— 任意精度整数（精确环，除法截断，因此不算可除域）
    // ========================================================================
    template <>
    /// <summary>类型 <c>ScalarTraits</c>：职责与用法见下列公开成员。</summary>
    struct ScalarTraits<BigInt>
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = true;
        /// <summary>是否为精确类型。</summary>
        static constexpr bool IsExact = true;
        /// <summary>是否具备浮点语义。</summary>
        static constexpr bool IsFloatingScalar = false;
        /// <summary>除法是否封闭（BigInt 整除截断，故为假）。</summary>
        static constexpr bool SupportsDivision = false;
        /// <summary>是否存在可表示的无穷大。</summary>
        static constexpr bool HasInfinity = false;
        /// <summary>是否有专门实现的平方根（整数牛顿迭代）。</summary>
        static constexpr bool HasExactSqrt = true;

        /// <summary>零。</summary>
        /// <returns>BigInt(0)。</returns>
        [[nodiscard]] static BigInt Zero() { return BigInt(); }

        /// <summary>一。</summary>
        /// <returns>BigInt(1)。</returns>
        [[nodiscard]] static BigInt One() { return BigInt(1); }

        /// <summary>由 64 位整数构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>大整数。</returns>
        [[nodiscard]] static BigInt FromInt(Int64 value) { return BigInt(value); }

        /// <summary>由无符号大小构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>大整数。</returns>
        [[nodiscard]] static BigInt FromSize(SizeType value)
        {
            return BigInt(static_cast<UInt64>(value));
        }

        /// <summary>由 double 构造（截断取整）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>大整数。</returns>
        [[nodiscard]] static BigInt FromDouble(double value)
        {
            return BigInt(static_cast<Int64>(value));
        }

        /// <summary>转换为 double（超出 64 位时经十进制串中转）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const BigInt& value)
        {
            Int64 small = 0;
            if (value.TryToInt64(small))
            {
                return static_cast<double>(small);
            }
            return std::strtod(value.ToString().CStr(), nullptr);
        }

        /// <summary>绝对值。</summary>
        /// <param name="value">源值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static BigInt Abs(const BigInt& value) { return value.Abs(); }

        /// <summary>整数平方根（牛顿迭代，向下取整）。</summary>
        /// <param name="value">非负整数。</param>
        /// <returns>floor(sqrt(value))。</returns>
        [[nodiscard]] static BigInt Sqrt(const BigInt& value)
        {
            BigInt result;
            if (!BigInt::TrySquareRoot(value, result)) { return BigInt(); }
            return result;
        }

        /// <summary>机器精度（整数为零）。</summary>
        /// <returns>BigInt(0)。</returns>
        [[nodiscard]] static BigInt Epsilon() { return BigInt(); }

        /// <summary>无穷大（不可表示，返回零占位）。</summary>
        /// <returns>BigInt(0)。</returns>
        [[nodiscard]] static BigInt Infinity() { return BigInt(); }

        /// <summary>是否为零。</summary>
        /// <param name="value">源值。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static bool IsZero(const BigInt& value) { return value.IsZero(); }
    };

    // ========================================================================
    //  BigFloat —— 任意精度浮点（可除，但没有无穷大）
    // ========================================================================
    template <>
    /// <summary>类型 <c>ScalarTraits</c>：职责与用法见下列公开成员。</summary>
    struct ScalarTraits<BigFloat>
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = true;
        /// <summary>是否为精确类型。</summary>
        static constexpr bool IsExact = false;
        /// <summary>是否具备浮点语义（无无穷，故为假）。</summary>
        static constexpr bool IsFloatingScalar = false;
        /// <summary>除法是否封闭。</summary>
        static constexpr bool SupportsDivision = true;
        /// <summary>是否存在可表示的无穷大。</summary>
        static constexpr bool HasInfinity = false;
        /// <summary>是否有专门实现的平方根。</summary>
        static constexpr bool HasExactSqrt = true;

        /// <summary>零。</summary>
        /// <returns>BigFloat(0)。</returns>
        [[nodiscard]] static BigFloat Zero() { return BigFloat(0); }

        /// <summary>一。</summary>
        /// <returns>BigFloat(1)。</returns>
        [[nodiscard]] static BigFloat One() { return BigFloat(1); }

        /// <summary>由 64 位整数构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>大浮点。</returns>
        [[nodiscard]] static BigFloat FromInt(Int64 value) { return BigFloat(value); }

        /// <summary>由无符号大小构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>大浮点。</returns>
        [[nodiscard]] static BigFloat FromSize(SizeType value)
        {
            return BigFloat(static_cast<Int64>(value));
        }

        /// <summary>由 double 构造（精确表示 53 位尾数）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>大浮点。</returns>
        [[nodiscard]] static BigFloat FromDouble(double value) { return BigFloat(value); }

        /// <summary>转换为 double。</summary>
        /// <param name="value">源值。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const BigFloat& value) { return value.ToDouble(); }

        /// <summary>绝对值。</summary>
        /// <param name="value">源值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static BigFloat Abs(const BigFloat& value) { return value.Abs(); }

        /// <summary>平方根。</summary>
        /// <param name="value">非负值。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static BigFloat Sqrt(const BigFloat& value) { return value.SquareRoot(); }

        /// <summary>精度对应的机器精度（2^-p）。</summary>
        /// <returns>eps。</returns>
        [[nodiscard]] static BigFloat Epsilon()
        {
            return FromDouble(std::ldexp(1.0, -static_cast<int>(DefaultFloatPrecision)));
        }

        /// <summary>无穷大（不可表示，返回零占位）。</summary>
        /// <returns>BigFloat(0)。</returns>
        [[nodiscard]] static BigFloat Infinity() { return BigFloat(0); }

        /// <summary>是否为零。</summary>
        /// <param name="value">源值。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static bool IsZero(const BigFloat& value) { return value.IsZero(); }
    };

    // ========================================================================
    //  FixedBigInt<Bits> —— 定长大整数（补码回绕，精确环）
    // ========================================================================
    template <SizeType Bits>
    /// <summary>类型 <c>ScalarTraits</c>：职责与用法见下列公开成员。</summary>
    struct ScalarTraits<FixedBigInt<Bits>>
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = true;
        /// <summary>是否为精确类型。</summary>
        static constexpr bool IsExact = true;
        /// <summary>是否具备浮点语义。</summary>
        static constexpr bool IsFloatingScalar = false;
        /// <summary>除法是否封闭（回绕整除，故为假）。</summary>
        static constexpr bool SupportsDivision = false;
        /// <summary>是否存在可表示的无穷大。</summary>
        static constexpr bool HasInfinity = false;
        /// <summary>是否有专门实现的平方根。</summary>
        static constexpr bool HasExactSqrt = false;

        /// <summary>零。</summary>
        /// <returns>FixedBigInt(0)。</returns>
        [[nodiscard]] static FixedBigInt<Bits> Zero() { return FixedBigInt<Bits>(0); }

        /// <summary>一。</summary>
        /// <returns>FixedBigInt(1)。</returns>
        [[nodiscard]] static FixedBigInt<Bits> One() { return FixedBigInt<Bits>(1); }

        /// <summary>由 64 位整数构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定长大整数。</returns>
        [[nodiscard]] static FixedBigInt<Bits> FromInt(Int64 value)
        {
            return FixedBigInt<Bits>(value);
        }

        /// <summary>由无符号大小构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定长大整数。</returns>
        [[nodiscard]] static FixedBigInt<Bits> FromSize(SizeType value)
        {
            return FixedBigInt<Bits>(static_cast<UInt64>(value));
        }

        /// <summary>由 double 构造（截断）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定长大整数。</returns>
        [[nodiscard]] static FixedBigInt<Bits> FromDouble(double value)
        {
            return FixedBigInt<Bits>(static_cast<Int64>(value));
        }

        /// <summary>转换为 double。</summary>
        /// <param name="value">源值。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const FixedBigInt<Bits>& value)
        {
            return ScalarTraits<BigInt>::ToDouble(value.ToBigInt());
        }

        /// <summary>绝对值。</summary>
        /// <param name="value">源值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static FixedBigInt<Bits> Abs(const FixedBigInt<Bits>& value)
        {
            return value < FixedBigInt<Bits>(0) ? -value : value;
        }

        /// <summary>平方根（经 double 中转）。</summary>
        /// <param name="value">非负值。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static FixedBigInt<Bits> Sqrt(const FixedBigInt<Bits>& value)
        {
            return FixedBigInt<Bits>(static_cast<Int64>(std::sqrt(ToDouble(value))));
        }

        /// <summary>机器精度（整数为零）。</summary>
        /// <returns>FixedBigInt(0)。</returns>
        [[nodiscard]] static FixedBigInt<Bits> Epsilon() { return FixedBigInt<Bits>(0); }

        /// <summary>无穷大（不可表示，返回零占位）。</summary>
        /// <returns>FixedBigInt(0)。</returns>
        [[nodiscard]] static FixedBigInt<Bits> Infinity() { return FixedBigInt<Bits>(0); }

        /// <summary>是否为零。</summary>
        /// <param name="value">源值。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static bool IsZero(const FixedBigInt<Bits>& value)
        {
            return value.IsZero();
        }
    };

    // ========================================================================
    //  FixedBigFloat<Bits> —— 定长精度浮点
    // ========================================================================
    template <SizeType Bits>
    /// <summary>类型 <c>ScalarTraits</c>：职责与用法见下列公开成员。</summary>
    struct ScalarTraits<FixedBigFloat<Bits>>
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = true;
        /// <summary>是否为精确类型。</summary>
        static constexpr bool IsExact = false;
        /// <summary>是否具备浮点语义（无无穷，故为假）。</summary>
        static constexpr bool IsFloatingScalar = false;
        /// <summary>除法是否封闭。</summary>
        static constexpr bool SupportsDivision = true;
        /// <summary>是否存在可表示的无穷大。</summary>
        static constexpr bool HasInfinity = false;
        /// <summary>是否有专门实现的平方根。</summary>
        static constexpr bool HasExactSqrt = true;

        /// <summary>零。</summary>
        /// <returns>FixedBigFloat(0)。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> Zero() { return FixedBigFloat<Bits>(0); }

        /// <summary>一。</summary>
        /// <returns>FixedBigFloat(1)。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> One() { return FixedBigFloat<Bits>(1); }

        /// <summary>由 64 位整数构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定长浮点。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> FromInt(Int64 value)
        {
            return FixedBigFloat<Bits>(value);
        }

        /// <summary>由无符号大小构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定长浮点。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> FromSize(SizeType value)
        {
            return FixedBigFloat<Bits>(static_cast<Int64>(value));
        }

        /// <summary>由 double 构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定长浮点。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> FromDouble(double value)
        {
            return FixedBigFloat<Bits>(value);
        }

        /// <summary>转换为 double。</summary>
        /// <param name="value">源值。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const FixedBigFloat<Bits>& value)
        {
            return value.ToDouble();
        }

        /// <summary>绝对值。</summary>
        /// <param name="value">源值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> Abs(const FixedBigFloat<Bits>& value)
        {
            return FixedBigFloat<Bits>(value.Abs());
        }

        /// <summary>平方根。</summary>
        /// <param name="value">非负值。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> Sqrt(const FixedBigFloat<Bits>& value)
        {
            return FixedBigFloat<Bits>(value.SquareRoot());
        }

        /// <summary>精度对应的机器精度（2^-Bits）。</summary>
        /// <returns>eps。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> Epsilon()
        {
            return FixedBigFloat<Bits>(std::ldexp(1.0, -static_cast<int>(Bits)));
        }

        /// <summary>无穷大（不可表示，返回零占位）。</summary>
        /// <returns>FixedBigFloat(0)。</returns>
        [[nodiscard]] static FixedBigFloat<Bits> Infinity() { return FixedBigFloat<Bits>(0); }

        /// <summary>是否为零。</summary>
        /// <param name="value">源值。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static bool IsZero(const FixedBigFloat<Bits>& value)
        {
            return value.IsZero();
        }
    };

    // ========================================================================
    //  Rational<T> —— 精确有理数（可除，无无穷）
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ScalarTraits</c>：职责与用法见下列公开成员。</summary>
    struct ScalarTraits<Rational<T>>
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = true;
        /// <summary>是否为精确类型。</summary>
        static constexpr bool IsExact = true;
        /// <summary>是否具备浮点语义。</summary>
        static constexpr bool IsFloatingScalar = false;
        /// <summary>除法是否封闭。</summary>
        static constexpr bool SupportsDivision = true;
        /// <summary>是否存在可表示的无穷大。</summary>
        static constexpr bool HasInfinity = false;
        /// <summary>是否有专门实现的平方根。</summary>
        static constexpr bool HasExactSqrt = false;

        /// <summary>零。</summary>
        /// <returns>0/1。</returns>
        [[nodiscard]] static Rational<T> Zero() { return Rational<T>(0, 1); }

        /// <summary>一。</summary>
        /// <returns>1/1。</returns>
        [[nodiscard]] static Rational<T> One() { return Rational<T>(1, 1); }

        /// <summary>由 64 位整数构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>有理数。</returns>
        [[nodiscard]] static Rational<T> FromInt(Int64 value)
        {
            return Rational<T>(static_cast<T>(value), static_cast<T>(1));
        }

        /// <summary>由无符号大小构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>有理数。</returns>
        [[nodiscard]] static Rational<T> FromSize(SizeType value)
        {
            return Rational<T>(static_cast<T>(value), static_cast<T>(1));
        }

        /// <summary>由 double 构造（按 2^-20 近似，保持分母可控）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>有理数。</returns>
        [[nodiscard]] static Rational<T> FromDouble(double value)
        {
            constexpr Int64 scale = 1048576;   // 2^20
            return Rational<T>(static_cast<T>(std::llround(value * scale)),
                               static_cast<T>(scale));
        }

        /// <summary>转换为 double。</summary>
        /// <param name="value">源值。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const Rational<T>& value)
        {
            return value.ToDouble();
        }

        /// <summary>绝对值。</summary>
        /// <param name="value">源值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Rational<T> Abs(const Rational<T>& value) { return value.Abs(); }

        /// <summary>平方根（经 double 中转）。</summary>
        /// <param name="value">非负值。</param>
        /// <returns>近似平方根。</returns>
        [[nodiscard]] static Rational<T> Sqrt(const Rational<T>& value)
        {
            return FromDouble(std::sqrt(value.ToDouble()));
        }

        /// <summary>机器精度（有理数为零）。</summary>
        /// <returns>0/1。</returns>
        [[nodiscard]] static Rational<T> Epsilon() { return Zero(); }

        /// <summary>无穷大（不可表示，返回零占位）。</summary>
        /// <returns>0/1。</returns>
        [[nodiscard]] static Rational<T> Infinity() { return Zero(); }

        /// <summary>是否为零。</summary>
        /// <param name="value">源值。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static bool IsZero(const Rational<T>& value) { return value.IsZero(); }
    };

    // ========================================================================
    //  Decimal —— 十进制定点（可除，精度约 28 位有效数字）
    // ========================================================================
    template <>
    /// <summary>类型 <c>ScalarTraits</c>：职责与用法见下列公开成员。</summary>
    struct ScalarTraits<Decimal>
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = true;
        /// <summary>是否精确（除法有舍入，故为假）。</summary>
        static constexpr bool IsExact = false;
        /// <summary>是否具备浮点语义。</summary>
        static constexpr bool IsFloatingScalar = false;
        /// <summary>除法是否封闭。</summary>
        static constexpr bool SupportsDivision = true;
        /// <summary>是否存在可表示的无穷大。</summary>
        static constexpr bool HasInfinity = false;
        /// <summary>是否有专门实现的平方根。</summary>
        static constexpr bool HasExactSqrt = false;

        /// <summary>零。</summary>
        /// <returns>Decimal 零。</returns>
        [[nodiscard]] static Decimal Zero() { return Decimal::Zero; }

        /// <summary>一。</summary>
        /// <returns>Decimal 一。</returns>
        [[nodiscard]] static Decimal One() { return Decimal::One; }

        /// <summary>由 64 位整数构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定点数。</returns>
        [[nodiscard]] static Decimal FromInt(Int64 value) { return Decimal(value); }

        /// <summary>由无符号大小构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定点数。</returns>
        [[nodiscard]] static Decimal FromSize(SizeType value)
        {
            return Decimal(static_cast<Int64>(value));
        }

        /// <summary>由 double 构造。</summary>
        /// <param name="value">源值。</param>
        /// <returns>定点数。</returns>
        [[nodiscard]] static Decimal FromDouble(double value) { return Decimal(value); }

        /// <summary>转换为 double。</summary>
        /// <param name="value">源值。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const Decimal& value) { return value.ToDouble(); }

        /// <summary>绝对值。</summary>
        /// <param name="value">源值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Decimal Abs(const Decimal& value) { return Decimal::Abs(value); }

        /// <summary>平方根（经 double 中转）。</summary>
        /// <param name="value">非负值。</param>
        /// <returns>近似平方根。</returns>
        [[nodiscard]] static Decimal Sqrt(const Decimal& value)
        {
            return Decimal(std::sqrt(value.ToDouble()));
        }

        /// <summary>机器精度（10^-28）。</summary>
        /// <returns>eps。</returns>
        [[nodiscard]] static Decimal Epsilon()
        {
            static const Decimal epsilon = Decimal::Parse("0.0000000000000000000000000001");
            return epsilon;
        }

        /// <summary>无穷大（不可表示，返回零占位）。</summary>
        /// <returns>Decimal 零。</returns>
        [[nodiscard]] static Decimal Infinity() { return Decimal::Zero; }

        /// <summary>是否为零。</summary>
        /// <param name="value">源值。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static bool IsZero(const Decimal& value) { return value.IsZero(); }
    };

    // ========================================================================
    //  概念
    // ========================================================================
    /// <summary>可参与数值算法的标量。</summary>
    /// <typeparam name="T">候选类型。</typeparam>
    template <typename T>
    concept NumericScalar =
        ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::IsNumeric;

    /// <summary>除法封闭在本类型内的标量（可做需要主元除法的消元）。</summary>
    /// <typeparam name="T">候选类型。</typeparam>
    template <typename T>
    concept DivisionScalar =
        NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::SupportsDivision;

    /// <summary>具备浮点语义（开方 + 无穷）的标量。</summary>
    /// <typeparam name="T">候选类型。</typeparam>
    template <typename T>
    concept FloatingScalar =
        NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::IsFloatingScalar;

    /// <summary>存在可表示无穷大的标量（可用于"不可达"哨兵）。</summary>
    /// <typeparam name="T">候选类型。</typeparam>
    template <typename T>
    concept InfiniteScalar =
        NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::HasInfinity;

    /// <summary>精确标量（整数、大整数、有理数）。</summary>
    /// <typeparam name="T">候选类型。</typeparam>
    template <typename T>
    concept ExactScalar =
        NumericScalar<T> && ScalarTraits<std::remove_cv_t<std::remove_reference_t<T>>>::IsExact;
} // namespace ASL::Mathematics
