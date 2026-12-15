#pragma once

// ============================================================================
//  ASL/Mathematics/NumericTypes.h
//  数值类型特征：Integer / Float / FixedPointDecimal
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  三个类型描述「整数/浮点/定点数」的编译期属性与转换规则：位宽、最值、饱和与舍入。共享「无运行时状态 + constexpr」的前提。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"

#include <limits>
#include <type_traits>
#include <cmath>
#include <cstring>

namespace ASL::Mathematics
{
    // ========================================================================
    //  //  ASL/Mathematics/Integer.h
    //  //  整型数学：特性萃取 + 无溢出 / 可检测的算术 + 数论基础
    //  //
    //  //  本文件只保留 IntegerTraits（位宽、符号性、极值、对应无符号类型）。
    //  //  可检测溢出的 Checked* 算术、GCD/LCM、模幂、素性检测、位反转等都
    //  //  统一放在 ASL::Math（Core/Math.h）。
    // ========================================================================


    // ========================================================================
    //  整型特性
    // ========================================================================

    /// <summary>整型特性萃取：位宽、符号性、极值、对应无符号类型</summary>
    template <typename T>
    struct IntegerTraits
    {
        static_assert(std::is_integral_v<T>, "IntegerTraits requires an integral type.");

        /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
        using Type = T;
        /// <summary>别名 <c>UnsignedType</c>：等价于声明中的目标类型。</summary>
        using UnsignedType = std::make_unsigned_t<T>;
        /// <summary>别名 <c>SignedType</c>：等价于声明中的目标类型。</summary>
        using SignedType = std::make_signed_t<T>;

        /// <summary>保存 <c>IsSigned</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsSigned = std::is_signed_v<T>;
        /// <summary>保存 <c>BitWidth</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BitWidth = sizeof(T) * 8;
        static constexpr SizeType DecimalDigits = (BitWidth * 30103) / 100000 + 1;  // log10(2) ≈ 0.30103

        /// <summary>保存 <c>Min</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T Min = std::numeric_limits<T>::lowest();
        /// <summary>保存 <c>Max</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T Max = std::numeric_limits<T>::max();
        /// <summary>保存 <c>MaxUnsigned</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UnsignedType MaxUnsigned = static_cast<UnsignedType>(std::numeric_limits<UnsignedType>::max());
    };

    // 整型数论 / 可检测溢出 / 位操作等运算已统一收进 ASL::Math（Core/Math.h），
    // 这里只保留 IntegerTraits。

    // ========================================================================
    //  //  ASL/Mathematics/Float.h
    //  //  浮点数学：特性萃取、分类、容差比较、位级操作
    //  //
    //  //  浮点分类 / 容差比较 / ULP / 分解构造等操作在 ASL::Math（Core/Math.h）；
    //  //  本文件只保留 FloatTraits（位宽、尾数位数、位模式转换）与常量。
    // ========================================================================


    // ========================================================================
    //  浮点特性
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>FloatTraits</c>：职责与用法见下列公开成员。</summary>
    struct FloatTraits
    {
        static_assert(std::is_floating_point_v<T>, "FloatTraits requires a floating-point type.");

        /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
        using Type = T;
        /// <summary>别名 <c>BitsType</c>：等价于声明中的目标类型。</summary>
        using BitsType = std::conditional_t<sizeof(T) == 4, UInt32, UInt64>;

        /// <summary>保存 <c>BitWidth</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BitWidth = sizeof(T) * 8;
        /// <summary>字段 <c>MantissaBits</c>：保存所属类型的状态。</summary>
        static constexpr SizeType MantissaBits = std::numeric_limits<T>::digits - 1;   // 显式尾数位
        /// <summary>保存 <c>ExponentBits</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType ExponentBits = BitWidth - MantissaBits - 1;
        /// <summary>保存 <c>MaxExponent</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr int MaxExponent = std::numeric_limits<T>::max_exponent;
        /// <summary>保存 <c>MinExponent</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr int MinExponent = std::numeric_limits<T>::min_exponent;
        /// <summary>保存 <c>DecimalDigits</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr int DecimalDigits = std::numeric_limits<T>::max_digits10;

        /// <summary>保存 <c>Epsilon</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T Epsilon = std::numeric_limits<T>::epsilon();
        /// <summary>保存 <c>MinPositive</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T MinPositive = std::numeric_limits<T>::denorm_min();
        /// <summary>保存 <c>MaxValue</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T MaxValue = std::numeric_limits<T>::max();
        /// <summary>保存 <c>LowestValue</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T LowestValue = std::numeric_limits<T>::lowest();
        /// <summary>保存 <c>Infinity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T Infinity = std::numeric_limits<T>::infinity();
        /// <summary>保存 <c>NaN</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr T NaN = std::numeric_limits<T>::quiet_NaN();

        /// <summary>把浮点数的位模式取出（用于位级比较与排序）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static BitsType ToBits(T value) noexcept
        {
            BitsType bits;
            std::memcpy(&bits, &value, sizeof(T));
            return bits;
        }

        /// <summary>由位模式还原浮点数</summary>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T FromBits(BitsType bits) noexcept
        {
            T value;
            std::memcpy(&value, &bits, sizeof(T));
            return value;
        }
    };
    // 浮点分类 / 容差比较 / ULP / 分解构造等操作已统一收进 ASL::Math（Core/Math.h），
    // 这里只保留类型特性与常量。

    // ========================================================================
    //  常量
    // ========================================================================
    namespace Constants
    {
        /// <summary>保存 <c>Pi</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double Pi = 3.14159265358979323846;
        /// <summary>保存 <c>TwoPi</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double TwoPi = 6.28318530717958647692;
        /// <summary>保存 <c>HalfPi</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double HalfPi = 1.57079632679489661923;
        /// <summary>保存 <c>E</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double E = 2.71828182845904523536;
        /// <summary>保存 <c>GoldenRatio</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double GoldenRatio = 1.61803398874989484820;
        /// <summary>保存 <c>Sqrt2</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double Sqrt2 = 1.41421356237309504880;
        /// <summary>保存 <c>Ln2</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double Ln2 = 0.69314718055994530942;
        /// <summary>保存 <c>Ln10</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double Ln10 = 2.30258509299404568402;
        /// <summary>保存 <c>DegToRad</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double DegToRad = Pi / 180.0;
        /// <summary>保存 <c>RadToDeg</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr double RadToDeg = 180.0 / Pi;
    }

    // ========================================================================
    //  //  ASL/Mathematics/FixedPointDecimal.h
    //  //  Q16.16 定点数：加减乘除，整数精确、向零截断
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/ 下有 Decimal/Half/Rational，但定点数（Fixed-point）在嵌入式、
    //  //  游戏引擎、DSP 中仍广泛使用：比浮点确定、比 Rational 快。本文件实现
    //  //  Q16.16（16 位整数 + 16 位小数），全部用 Int64 运算，可向 Python
    //  //  Fraction 精确对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 加减：直接 raw 相加减（可能溢出由调用方约束）；
    //  //  * 乘法：(a*b)>>16，为避免 64 位溢出用 32 位分解：
    //  //    (a1*2^16+a0)*(b1*2^16+b0)>>16 = a1*b1*2^16 + (a1*b0+a0*b1) + (a0*b0)>>16；
    //  //  * 除法：(a<<16)/b，先判 b=0；同样用分解避免溢出。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  b=0 的除法返回 0；所有运算向零截断（与 C++ 整数除法一致）。
    // ========================================================================


    /// <summary>Q16.16 定点数运算（raw 为 Int64 存储的定点整数）。</summary>
    class FixedPointDecimal final
    {
    private:
        /// <summary>小数位数。</summary>
        static constexpr Int32 FractionalBits = 16;
        /// <summary>缩放因子。</summary>
        static constexpr Int64 Scale = 1i64 << FractionalBits;

    public:
        /// <summary>构造 <c>FixedPointDecimal</c>：按参数初始化实例。</summary>
        FixedPointDecimal() = delete;

        /// <summary>加法。</summary>
        /// <param name="a">操作数 a。</param>
        /// <param name="b">操作数 b。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static Int64 Add(Int64 a, Int64 b) noexcept { return a + b; }

        /// <summary>减法。</summary>
        /// <param name="a">操作数 a。</param>
        /// <param name="b">操作数 b。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static Int64 Sub(Int64 a, Int64 b) noexcept { return a - b; }

        /// <summary>乘法（向零截断）。</summary>
        /// <param name="a">操作数 a。</param>
        /// <param name="b">操作数 b。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static Int64 Multiply(Int64 a, Int64 b) noexcept
        {
            // 整数除法向零截断，与 Python int() 一致；
            // 用右移（floor）在负数时会差 1，故必须用 /
            return (a * b) / Scale;
        }

        /// <summary>除法（向零截断）。</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <returns>结果；b=0 返回 0。</returns>
        [[nodiscard]] static Int64 Divide(Int64 a, Int64 b) noexcept
        {
            if (b == 0)
            {
                return 0;
            }
            return (a * Scale) / b;   // 向零截断
        }

        /// <summary>缩放因子。</summary>
        [[nodiscard]] static constexpr Int64 ScaleFactor() noexcept { return Scale; }
    };

}  // namespace ASL::Mathematics
