#pragma once

// ============================================================================
//  ASL/Core/MathF.h
//  MathF —— 对应 System.MathF（.NET Core 2.0 起，单精度数学门面）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 与 ASL::Math（double 版）一一对应，但参数与返回值都是 Float32，
//     不会像 Math::Sqrt(static_cast<double>(x)) 那样把 float 先提升再截断。
//  2. Max/Min/MaxMagnitude/MinMagnitude 显式传播 NaN —— std::fmaxf 会把
//     NaN 当成"缺失值"直接丢掉，与 .NET 语义相反。
//  3. Round 支持 MidpointRounding（定义在 Core/Types.h），默认银行家舍入；
//     Sign(NaN) 按 .NET 抛 Runtime::ArithmeticException。
//  4. BitIncrement / BitDecrement 用位模式推进，处理 ±0、±Infinity 与 NaN。
// ============================================================================

#include "Types.h"
#include "Tuple.h"
#include "../Runtime/Exceptions.h"

#include <cmath>
#include <cstring>
#include <limits>

namespace ASL
{
    /// <summary>类型 <c>MathF</c>：职责与用法见下列公开成员。</summary>
    class MathF final
    {
    public:
        // ---- 常量 ----
        /// <summary>保存 <c>E</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Float32 E        = 2.71828175f;
        /// <summary>保存 <c>PI</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Float32 PI       = 3.14159274f;
        /// <summary>保存 <c>Tau</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Float32 Tau      = 6.28318548f;
        /// <summary>保存 <c>Epsilon</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Float32 Epsilon  = std::numeric_limits<Float32>::epsilon();
        /// <summary>保存 <c>PositiveInfinity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Float32 PositiveInfinity = std::numeric_limits<Float32>::infinity();
        /// <summary>保存 <c>NegativeInfinity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Float32 NegativeInfinity = -std::numeric_limits<Float32>::infinity();
        /// <summary>保存 <c>NaN</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Float32 NaN      = std::numeric_limits<Float32>::quiet_NaN();

        // ---- 绝对值 / 符号 ----
        /// <summary>提供 <c>Abs</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Float32 Abs(Float32 value) noexcept
        {
            return value < 0.0f ? -value : value;
        }

        /// <summary>提供 <c>Sign</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 Sign(Float32 value)
        {
            if (std::isnan(value))
            {
                ASL_THROW(Runtime::ArithmeticException,
                          String("MathF.Sign: cannot determine the sign of NaN."));
            }
            return value > 0.0f ? 1 : (value < 0.0f ? -1 : 0);
        }

        /// <summary>提供 <c>CopySign</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="sign">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 CopySign(Float32 value, Float32 sign) noexcept
        {
            return std::copysign(value, sign);
        }

        // ---- 三角 / 反三角 / 双曲 ----
        /// <summary>提供 <c>Sin</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Sin(Float32 value) noexcept { return std::sin(value); }
        /// <summary>提供 <c>Cos</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Cos(Float32 value) noexcept { return std::cos(value); }
        /// <summary>提供 <c>Tan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Tan(Float32 value) noexcept { return std::tan(value); }
        /// <summary>提供 <c>Asin</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Asin(Float32 value) noexcept { return std::asin(value); }
        /// <summary>提供 <c>Acos</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Acos(Float32 value) noexcept { return std::acos(value); }
        /// <summary>提供 <c>Atan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Atan(Float32 value) noexcept { return std::atan(value); }
        /// <summary>提供 <c>Atan2</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="x">横坐标（列）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Atan2(Float32 y, Float32 x) noexcept { return std::atan2(y, x); }
        /// <summary>提供 <c>Sinh</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Sinh(Float32 value) noexcept { return std::sinh(value); }
        /// <summary>提供 <c>Cosh</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Cosh(Float32 value) noexcept { return std::cosh(value); }
        /// <summary>提供 <c>Tanh</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Tanh(Float32 value) noexcept { return std::tanh(value); }
        /// <summary>提供 <c>Asinh</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Asinh(Float32 value) noexcept { return std::asinh(value); }
        /// <summary>提供 <c>Acosh</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Acosh(Float32 value) noexcept { return std::acosh(value); }
        /// <summary>提供 <c>Atanh</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Atanh(Float32 value) noexcept { return std::atanh(value); }

        /// <summary>对应 .NET 的 (float Sin, float Cos) 元组</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ValueTuple<Float32, Float32> SinCos(Float32 value) noexcept
        {
            return ValueTuple<Float32, Float32>{std::sin(value), std::cos(value)};
        }

        // ---- 指数 / 对数 / 幂 ----
        /// <summary>提供 <c>Exp</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Exp(Float32 value) noexcept { return std::exp(value); }
        /// <summary>2 的幂（对应 <c>MathF.Exp2</c>）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Exp2(Float32 value) noexcept { return std::exp2(value); }
        /// <summary>输出 <c>Log</c> 对应的日志级别消息。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Log(Float32 value) noexcept { return std::log(value); }
        /// <summary>输出 <c>Log</c> 对应的日志级别消息。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="base">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Log(Float32 value, Float32 base) noexcept
        {
            return std::log(value) / std::log(base);
        }
        /// <summary>提供 <c>Log2</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Log2(Float32 value) noexcept { return std::log2(value); }
        /// <summary>提供 <c>Log10</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Log10(Float32 value) noexcept { return std::log10(value); }
        /// <summary>提供 <c>Pow</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="power">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Pow(Float32 value, Float32 power) noexcept
        {
            return std::pow(value, power);
        }
        /// <summary>提供 <c>Sqrt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Sqrt(Float32 value) noexcept { return std::sqrt(value); }
        /// <summary>提供 <c>Cbrt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Cbrt(Float32 value) noexcept { return std::cbrt(value); }
        /// <summary>提供 <c>FusedMultiplyAdd</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="z">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 FusedMultiplyAdd(Float32 x, Float32 y, Float32 z) noexcept
        {
            return std::fma(x, y, z);
        }
        /// <summary>提供 <c>IEEERemainder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="divisor">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 IEEERemainder(Float32 value, Float32 divisor) noexcept
        {
            return std::remainder(value, divisor);
        }
        /// <summary>提供 <c>ILogB</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 ILogB(Float32 value) noexcept
        {
            return std::ilogb(value);
        }
        /// <summary>提供 <c>ScaleB</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="exponent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 ScaleB(Float32 value, Int32 exponent) noexcept
        {
            return std::ldexp(value, exponent);
        }
        /// <summary>提供 <c>ReciprocalEstimate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 ReciprocalEstimate(Float32 value) noexcept
        {
            return 1.0f / value;
        }
        /// <summary>提供 <c>ReciprocalSqrtEstimate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 ReciprocalSqrtEstimate(Float32 value) noexcept
        {
            return 1.0f / std::sqrt(value);
        }

        // ---- 取整 ----
        /// <summary>提供 <c>Floor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Floor(Float32 value) noexcept { return std::floor(value); }
        /// <summary>提供 <c>Ceiling</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Ceiling(Float32 value) noexcept { return std::ceil(value); }
        /// <summary>提供 <c>Truncate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Truncate(Float32 value) noexcept { return std::trunc(value); }

        /// <summary>函数 <c>Round</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="digits">输入参数 <c>digits</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Float32 Round(Float32 value, int digits,
                                           MidpointRounding mode) noexcept
        {
            // .NET 在 digits 越界时抛 ArgumentOutOfRangeException；这里与
            // ASL::Math::Round(double, digits) 保持一致，返回原值不抛异常。
            if (digits < 0 || digits > 6) { return value; }
            if (std::isnan(value) || std::isinf(value) || value == 0.0f) { return value; }

            Float32 factor = 1.0f;
            for (int i = 0; i < digits; ++i) { factor *= 10.0f; }
            const Float32 scaled = value * factor;

            Float32 rounded = 0.0f;
            switch (mode)
            {
                case MidpointRounding::ToEven:
                {
                    const Float32 floored = std::floor(scaled);
                    const Float32 fraction = scaled - floored;
                    if (fraction > 0.5f) { rounded = floored + 1.0f; }
                    else if (fraction < 0.5f) { rounded = floored; }
                    else
                    {
                        rounded = (std::fmod(floored, 2.0f) == 0.0f) ? floored : floored + 1.0f;
                    }
                    break;
                }
                case MidpointRounding::AwayFromZero:
                    rounded = (scaled < 0.0f) ? -std::floor(-scaled + 0.5f)
                                              : std::floor(scaled + 0.5f);
                    break;
                case MidpointRounding::ToZero:
                    rounded = std::trunc(scaled);
                    break;
                case MidpointRounding::ToNegativeInfinity:
                    rounded = std::floor(scaled);
                    break;
                case MidpointRounding::ToPositiveInfinity:
                    rounded = std::ceil(scaled);
                    break;
                default:
                    rounded = std::round(scaled);
                    break;
            }
            return rounded / factor;
        }

        /// <summary>提供 <c>Round</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="digits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Round(Float32 value, int digits) noexcept
        {
            return Round(value, digits, MidpointRounding::ToEven);
        }
        /// <summary>提供 <c>Round</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Round(Float32 value, MidpointRounding mode) noexcept
        {
            return Round(value, 0, mode);
        }
        /// <summary>提供 <c>Round</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Round(Float32 value) noexcept
        {
            return Round(value, 0, MidpointRounding::ToEven);
        }

        // ---- 极值（显式传播 NaN）----
        /// <summary>提供 <c>Max</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Max(Float32 left, Float32 right) noexcept
        {
            if (std::isnan(left) || std::isnan(right)) { return NaN; }
            return left >= right ? left : right;
        }
        /// <summary>提供 <c>Min</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 Min(Float32 left, Float32 right) noexcept
        {
            if (std::isnan(left) || std::isnan(right)) { return NaN; }
            return left <= right ? left : right;
        }

        /// <summary>把值限制在 [minimum, maximum] 内（对应 MathF.Clamp；NaN 传播）。</summary>
        /// <param name="value">待限制的值。</param>
        /// <param name="minimum">下界。</param>
        /// <param name="maximum">上界。</param>
        /// <returns>限制后的值。</returns>
        [[nodiscard]] static Float32 Clamp(Float32 value, Float32 minimum, Float32 maximum) noexcept
        {
            if (std::isnan(value) || std::isnan(minimum) || std::isnan(maximum)) { return NaN; }
            return value < minimum ? minimum : (value > maximum ? maximum : value);
        }

        /// <summary>提供 <c>MaxMagnitude</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 MaxMagnitude(Float32 left, Float32 right) noexcept
        {
            if (std::isnan(left) || std::isnan(right)) { return NaN; }
            const Float32 a = Abs(left);
            const Float32 b = Abs(right);
            if (a > b) { return left; }
            if (b > a) { return right; }
            return Max(left, right);
        }
        /// <summary>提供 <c>MinMagnitude</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 MinMagnitude(Float32 left, Float32 right) noexcept
        {
            if (std::isnan(left) || std::isnan(right)) { return NaN; }
            const Float32 a = Abs(left);
            const Float32 b = Abs(right);
            if (a < b) { return left; }
            if (b < a) { return right; }
            return Min(left, right);
        }

        // ---- 相邻可表示值 ----
        /// <summary>提供 <c>BitIncrement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 BitIncrement(Float32 value) noexcept
        {
            if (std::isnan(value) || value == PositiveInfinity) { return value; }
            if (value == 0.0f) { return std::numeric_limits<Float32>::denorm_min(); }
            UInt32 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            bits += (value > 0.0f) ? 1u : 0xFFFFFFFFu;
            Float32 result = 0.0f;
            std::memcpy(&result, &bits, sizeof(result));
            return result;
        }

        /// <summary>提供 <c>BitDecrement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 BitDecrement(Float32 value) noexcept
        {
            if (std::isnan(value) || value == NegativeInfinity) { return value; }
            if (value == 0.0f) { return -std::numeric_limits<Float32>::denorm_min(); }
            UInt32 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            bits += (value > 0.0f) ? 0xFFFFFFFFu : 1u;
            Float32 result = 0.0f;
            std::memcpy(&result, &bits, sizeof(result));
            return result;
        }

        /// <summary>稳定计算 sqrt(x²+y²)（单精度版，对应 <c>std::hypot(float,float)</c> / Boost.Math）。</summary>
        /// <param name="x">直角边 x。</param>
        /// <param name="y">直角边 y。</param>
        /// <returns>斜边长度。</returns>
        [[nodiscard]] static Float32 Hypot(Float32 x, Float32 y) noexcept
        {
            return std::hypot(x, y);
        }

        /// <summary>计算 10 的 value 次幂（单精度版，对应 C/POSIX <c>exp10f</c> / Boost.Math）。</summary>
        /// <param name="value">指数。</param>
        /// <returns>10^value。</returns>
        [[nodiscard]] static Float32 Exp10(Float32 value) noexcept
        {
            return std::pow(10.0f, value);
        }

        // ---- 位级工具（与 Math 门面一致）----
        /// <summary>提供 <c>ToBits</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static UInt32 ToBits(Float32 value) noexcept
        {
            UInt32 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        /// <summary>从输入构造或解析出 <c>FromBits</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Float32 FromBits(UInt32 bits) noexcept
        {
            Float32 result = 0.0f;
            std::memcpy(&result, &bits, sizeof(result));
            return result;
        }
    };
}  // namespace ASL
