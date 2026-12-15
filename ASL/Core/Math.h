#pragma once

// ============================================================================
//  ASL/Core/Math.h
//  数学门面（对应 System.Math；命名空间是 ASL，不在 Mathematics 之下）
//
//  为什么单独一层：
//    * C++ 的 <cmath> 对整型参数会走到 double 重载，Math::Abs(int) 容易产生
//      隐式转换；这里用重载把整型与浮点分开；
//    * Min / Max / Clamp 支持任意可比较类型（.NET 的 Math.Clamp 只支持数值，
//      这里放宽到"有 < 的类型"，对 String、DateTime 同样可用）；
//    * Round 默认采用 .NET 的"四舍六入五取偶"（银行家舍入），
//      另提供 RoundAwayFromZero 明确表达"四舍五入"；
//    * 浮点分类 / 容差比较 / ULP、整型的可检测溢出、GCD / 模幂 / 素性检测
//      也统一收在这里，避免数学工具散落在多个命名空间里。
//
//  设计约束
//  --------------------------------------------------------------------------
//  * 全部是 static 函数，没有状态、可以内联；
//  * 只依赖 Core/Types.h 与 Core/Traits.h，任何模块都能安全包含；
//  * Mathematics 下的 FloatTraits / IntegerTraits 仍然是类型特性，不搬过来。
// ============================================================================

#include "Traits.h"
#include "Types.h"

#include <cmath>
#include <cstring>
#include <limits>
#include <type_traits>
#include <utility>

namespace ASL
{
    /// <summary>类型 <c>Math</c>：职责与用法见下列公开成员。</summary>
    class Math final
    {
    private:
        template <typename T>
        [[nodiscard]] static typename std::conditional_t<sizeof(T) == 4, UInt32, UInt64>
        /// <summary>按位读取浮点数（严格别名安全）</summary>
        /// <param name="value">待读取的浮点数，支持 float 与 double；只解释其对象表示，不做数值转换。</param>
        /// <returns>与 T 等宽的无符号位模式：4 字节类型返回 UInt32，8 字节类型返回 UInt64。</returns>
        ToBits(T value) noexcept
        {
            using Bits = std::conditional_t<sizeof(T) == 4, UInt32, UInt64>;
            Bits bits = 0;
            std::memcpy(&bits, &value, sizeof(T));
            return bits;
        }

        /// <summary>由位模式还原浮点数</summary>
        template <typename T>
        [[nodiscard]] static T FromBits(typename std::conditional_t<sizeof(T) == 4, UInt32, UInt64> bits) noexcept
        {
            T value{};
            std::memcpy(&value, &bits, sizeof(T));
            return value;
        }

        /// <summary>64 位模乘（俄罗斯农夫乘法，避免 128 位除法）</summary>
        /// <param name="a">被乘数，先对 modulus 取模后参与累加，可为任意 UInt64 值。</param>
        /// <param name="b">乘数，按二进制位逐位决定是否累加已取模的 a。</param>
        /// <param name="modulus">模数，必须大于 0；为 0 时不执行循环直接返回 0。</param>
        /// <returns>(a * b) mod modulus；modulus 为 0 时返回 0。全程以 64 位加法完成，不会溢出。</returns>
        [[nodiscard]] static constexpr UInt64 MultiplyMod64(UInt64 a, UInt64 b, UInt64 modulus) noexcept
        {
            if (modulus == 0)
            {
                return 0;
            }
            UInt64 result = 0;
            UInt64 addend = a % modulus;
            UInt64 multiplier = b;
            while (multiplier != 0)
            {
                if ((multiplier & 1) != 0)
                {
                    result = (result >= modulus - addend) ? (result - (modulus - addend)) : (result + addend);
                }
                addend = (addend >= modulus - addend) ? (addend - (modulus - addend)) : (addend + addend);
                multiplier >>= 1;
            }
            return result;
        }

    public:
        // --------------------------------------------------------------------
        //  常量
        // --------------------------------------------------------------------
        /// <summary>圆周率 π（约 3.14159）；用于圆面积、弧度换算及三角函数计算。</summary>
        static constexpr double PI = 3.14159265358979323846;
        /// <summary>自然对数的底 e（约 2.71828）；是指数函数 Exp 与自然对数 Log 的基底。</summary>
        static constexpr double E = 2.71828182845904523536;
        /// <summary>一整圈的弧度数 2π（约 6.28319），等于 PI 的两倍；适合按周角表达旋转。</summary>
        static constexpr double Tau = 6.28318530717958647692;
        /// <summary>每弧度对应的角度数 180/π（约 57.2958）；供 RadiansToDegrees 使用。</summary>
        static constexpr double DegreesPerRadian = 57.2957795130823208768;
        /// <summary>每度对应的弧度数 π/180（约 0.0174533）；供 DegreesToRadians 使用。</summary>
        static constexpr double RadiansPerDegree = 0.01745329251994329577;

        /// <summary>默认构造函数已删除：Math 是纯静态工具类，不允许实例化。</summary>
        /// <remarks>全部成员均为 static，直接以类名限定调用即可，无需也不能创建实例。</remarks>
        Math() = delete;

        // --------------------------------------------------------------------
        //  绝对值 / 符号
        // --------------------------------------------------------------------
        /// <summary>返回 32 位有符号整数的绝对值；非负数原样返回。</summary>
        /// <param name="value">待取绝对值的 32 位整数，可正可负。</param>
        /// <returns>value 的绝对值 |value|，正常情形下非负。</returns>
        /// <remarks>Int32.MinValue 没有可表示的正数对应值，对其取负会溢出；需要覆盖该值时应先转为 Int64 再调用。</remarks>
        [[nodiscard]] static constexpr Int32 Abs(Int32 value) noexcept
        {
            return value < 0 ? -value : value;
        }

        /// <summary>返回 64 位有符号整数的绝对值；非负数原样返回。</summary>
        /// <param name="value">待取绝对值的 64 位整数，可正可负。</param>
        /// <returns>value 的绝对值 |value|，正常情形下非负。</returns>
        /// <remarks>Int64.MinValue 没有可表示的正数对应值，对其取负会溢出；这是整型绝对值的固有限制。</remarks>
        [[nodiscard]] static constexpr Int64 Abs(Int64 value) noexcept
        {
            return value < 0 ? -value : value;
        }

        /// <summary>返回双精度浮点数的绝对值，包括 -0.0 与无穷大的符号处理。</summary>
        /// <param name="value">待取绝对值的 double，可为负数、NaN 或无穷大。</param>
        /// <returns>去掉负号后的 value；NaN 仍返回 NaN，负无穷返回正无穷。注意 -0.0 不满足小于 0 的条件，会原样返回。</returns>
        [[nodiscard]] static constexpr double Abs(double value) noexcept
        {
            return value < 0.0 ? -value : value;
        }

        /// <summary>返回单精度浮点数的绝对值。</summary>
        /// <param name="value">待取绝对值的 float，可为负数、NaN 或无穷大。</param>
        /// <returns>去掉负号后的 value；NaN 仍返回 NaN。注意 -0.0f 不满足小于 0 的条件，会原样返回。</returns>
        [[nodiscard]] static constexpr float Abs(float value) noexcept
        {
            return value < 0.0f ? -value : value;
        }

        template <IntegralType T>
            /// <summary>函数 <c>requires</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>!std::is_same_v&lt;RemoveCv&lt;T&gt;, Int32&gt; &amp;&amp; !std::is_same_v&lt;RemoveCv&lt;T&gt;, Int64&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            requires (!std::is_same_v<RemoveCv<T>, Int32> && !std::is_same_v<RemoveCv<T>, Int64>)
        /// <summary>其他整型宽度：对最小负数按位取补（避免 UB）</summary>
        /// <param name="value">待取绝对值的整型值，适用除 Int32/Int64 外的所有 IntegralType（如 Int8、Int16、UInt32 等）。</param>
        /// <returns>value 的绝对值；无符号类型原样返回，有符号类型返回其非负值。</returns>
        [[nodiscard]] static constexpr T Abs(T value) noexcept
        {
            if constexpr (std::is_signed_v<T>)
            {
                if (value < T(0))
                {
                    return static_cast<T>(-(static_cast<std::make_unsigned_t<T>>(value)));
                }
            }
            return value;
        }

        /// <summary>判断 32 位整数的符号方向，用于归一化为 -1/0/+1 的比较结果。</summary>
        /// <param name="value">待判断的 32 位整数。</param>
        /// <returns>value 大于 0 返回 1，小于 0 返回 -1，等于 0 返回 0。</returns>
        [[nodiscard]] static constexpr Int32 Sign(Int32 value) noexcept
        {
            return (value > 0) - (value < 0);
        }

        /// <summary>判断 64 位整数的符号方向。</summary>
        /// <param name="value">待判断的 64 位整数。</param>
        /// <returns>value 大于 0 返回 1，小于 0 返回 -1，等于 0 返回 0。</returns>
        [[nodiscard]] static constexpr Int64 Sign(Int64 value) noexcept
        {
            return (value > 0) - (value < 0);
        }

        /// <summary>判断双精度浮点数的符号，保留 NaN 传播语义。</summary>
        /// <param name="value">待判断的 double，可为 NaN、无穷大或 ±0.0。</param>
        /// <returns>大于 0 返回 1.0，小于 0 返回 -1.0，±0.0 返回 0.0，NaN 返回 NaN。</returns>
        [[nodiscard]] static double Sign(double value) noexcept
        {
            if (std::isnan(value))
            {
                return std::numeric_limits<double>::quiet_NaN();
            }
            return (value > 0.0) ? 1.0 : ((value < 0.0) ? -1.0 : 0.0);
        }

        // --------------------------------------------------------------------
        //  幂、对数、开方
        // --------------------------------------------------------------------
        /// <summary>计算非负实数的平方根，常用于距离、范数与方差计算。</summary>
        /// <param name="value">被开方数；仅非负数有实数结果，负数与 NaN 按 IEEE-754 传播。</param>
        /// <returns>value 的非负平方根；负数和 NaN 返回 NaN，正无穷返回正无穷。</returns>
        [[nodiscard]] static double Sqrt(double value) noexcept { return std::sqrt(value); }
        /// <summary>计算立方根；与 Sqrt 不同，负数同样有实数结果。</summary>
        /// <param name="value">被开方数，可为任意实数，包括负数。</param>
        /// <returns>value 的立方根，符号与 value 相同；±0 与 ±∞ 原样返回。</returns>
        [[nodiscard]] static double Cbrt(double value) noexcept { return std::cbrt(value); }
        /// <summary>计算 value 的 power 次幂，支持浮点指数。</summary>
        /// <param name="value">底数；负底数搭配非整数指数会得到 NaN。</param>
        /// <param name="power">指数，可为负数或小数；传 0 时结果为 1。</param>
        /// <returns>value^power；具体定义域与溢出行为遵循 std::pow。</returns>
        [[nodiscard]] static double Pow(double value, double power) noexcept { return std::pow(value, power); }
        /// <summary>计算自然指数 e^value，用于增长模型、概率密度与指数分布。</summary>
        /// <param name="value">指数，可为任意实数；过大时结果溢出为正无穷。</param>
        /// <returns>e 的 value 次幂，恒为正；value 为 -∞ 返回 0，+∞ 返回 +∞，NaN 返回 NaN。</returns>
        [[nodiscard]] static double Exp(double value) noexcept { return std::exp(value); }
        /// <summary>2 的幂（对应 <c>Math.Exp2</c>）</summary>
        /// <param name="value">以 2 为底的指数，可为负数或小数。</param>
        /// <returns>2^value；value 为 -∞ 返回 0，+∞ 返回 +∞。</returns>
        [[nodiscard]] static double Exp2(double value) noexcept { return std::exp2(value); }
        /// <summary>计算自然对数 ln(value)，是 Exp 的反函数。</summary>
        /// <param name="value">真数，必须大于 0。</param>
        /// <returns>ln(value)；value 为 0 返回 -∞，负数与 NaN 返回 NaN。</returns>
        [[nodiscard]] static double Log(double value) noexcept { return std::log(value); }
        /// <summary>计算以 base 为底的 value 的对数，按 ln(value)/ln(base) 实现。</summary>
        /// <param name="value">真数，必须大于 0。</param>
        /// <param name="base">对数的底，必须大于 0 且不等于 1；取 1 会触发除零。</param>
        /// <returns>log_base(value)；参数不合法时返回 ±∞ 或 NaN，遵循浮点除零规则。</returns>
        [[nodiscard]] static double Log(double value, double base) noexcept { return std::log(value) / std::log(base); }
        /// <summary>计算以 2 为底的对数，适合分析二分次数与整数位宽。</summary>
        /// <param name="value">真数，必须大于 0。</param>
        /// <returns>log2(value)；0 返回 -∞，负数与 NaN 返回 NaN。</returns>
        [[nodiscard]] static double Log2(double value) noexcept { return std::log2(value); }
        /// <summary>计算以 10 为底的对数，适合十进制数量级与科学计数。</summary>
        /// <param name="value">真数，必须大于 0。</param>
        /// <returns>log10(value)；0 返回 -∞，负数与 NaN 返回 NaN。</returns>
        [[nodiscard]] static double Log10(double value) noexcept { return std::log10(value); }

        // --------------------------------------------------------------------
        //  三角
        // --------------------------------------------------------------------
        /// <summary>计算以弧度为单位的角度的正弦值，用于波形与旋转计算。</summary>
        /// <param name="value">弧度角，单位为弧度而非角度；可用 DegreesToRadians 先做转换。</param>
        /// <returns>[-1, 1] 区间内的正弦值；±∞ 与 NaN 返回 NaN。</returns>
        [[nodiscard]] static double Sin(double value) noexcept { return std::sin(value); }
        /// <summary>计算以弧度为单位的角度的余弦值。</summary>
        /// <param name="value">弧度角，单位为弧度而非角度。</param>
        /// <returns>[-1, 1] 区间内的余弦值；±∞ 与 NaN 返回 NaN。</returns>
        [[nodiscard]] static double Cos(double value) noexcept { return std::cos(value); }
        /// <summary>计算以弧度为单位的角度的正切值；在 π/2 + kπ 处有极点。</summary>
        /// <param name="value">弧度角；接近极点时结果绝对值急剧增大。</param>
        /// <returns>sin(value)/cos(value)；±∞ 与 NaN 返回 NaN。</returns>
        [[nodiscard]] static double Tan(double value) noexcept { return std::tan(value); }
        /// <summary>反正弦，是 Sin 在区间 [-π/2, π/2] 上的反函数。</summary>
        /// <param name="value">正弦值，定义域为 [-1, 1]。</param>
        /// <returns>[-π/2, π/2] 弧度；|value| 大于 1 或为 NaN 时返回 NaN。</returns>
        [[nodiscard]] static double Asin(double value) noexcept { return std::asin(value); }
        /// <summary>反余弦，是 Cos 在区间 [0, π] 上的反函数。</summary>
        /// <param name="value">余弦值，定义域为 [-1, 1]。</param>
        /// <returns>[0, π] 弧度；|value| 大于 1 或为 NaN 时返回 NaN。</returns>
        [[nodiscard]] static double Acos(double value) noexcept { return std::acos(value); }
        /// <summary>反正切，是 Tan 在区间 (-π/2, π/2) 上的反函数。</summary>
        /// <param name="value">任意实数正切值。</param>
        /// <returns>(-π/2, π/2) 弧度；±∞ 分别趋近 ±π/2。</returns>
        [[nodiscard]] static double Atan(double value) noexcept { return std::atan(value); }
        /// <summary>由直角坐标求极角，能根据 y/x 的符号判定所在象限，优于单独使用 Atan(y/x)。</summary>
        /// <param name="y">纵坐标（正弦分量）。</param>
        /// <param name="x">横坐标（余弦分量）。</param>
        /// <returns>(-π, π] 弧度；两参数同为 0 时返回 0（由实现定义）。</returns>
        [[nodiscard]] static double Atan2(double y, double x) noexcept { return std::atan2(y, x); }
        /// <summary>双曲正弦，定义为 (e^x - e^-x)/2。</summary>
        /// <param name="value">双曲角，可为任意实数。</param>
        /// <returns>与 value 同号的实数；±∞ 原样返回，NaN 返回 NaN。</returns>
        [[nodiscard]] static double Sinh(double value) noexcept { return std::sinh(value); }
        /// <summary>双曲余弦，定义为 (e^x + e^-x)/2，恒不小于 1。</summary>
        /// <param name="value">双曲角，可为任意实数。</param>
        /// <returns>不小于 1 的实数；±∞ 返回 +∞，NaN 返回 NaN。</returns>
        [[nodiscard]] static double Cosh(double value) noexcept { return std::cosh(value); }
        /// <summary>双曲正切，定义为 sinh(value)/cosh(value)。</summary>
        /// <param name="value">双曲角，可为任意实数。</param>
        /// <returns>(-1, 1) 区间内的值；±∞ 分别趋近 ±1。</returns>
        [[nodiscard]] static double Tanh(double value) noexcept { return std::tanh(value); }
        /// <summary>反双曲正弦，在全体实数上有定义。</summary>
        /// <param name="value">任意实数。</param>
        /// <returns>与 value 同号的双曲角；NaN 返回 NaN。</returns>
        [[nodiscard]] static double Asinh(double value) noexcept { return std::asinh(value); }
        /// <summary>反双曲余弦，是 Cosh 在 [0, ∞) 上的反函数。</summary>
        /// <param name="value">定义域为 [1, ∞)，小于 1 时无实数结果。</param>
        /// <returns>非负双曲角；value 小于 1 或为 NaN 时返回 NaN。</returns>
        [[nodiscard]] static double Acosh(double value) noexcept { return std::acosh(value); }
        /// <summary>反双曲正切，是 Tanh 的反函数。</summary>
        /// <param name="value">定义域为 (-1, 1)，端点与区间外均超出定义域。</param>
        /// <returns>任意实数；±1 分别返回 ±∞，|value| 大于 1 返回 NaN。</returns>
        [[nodiscard]] static double Atanh(double value) noexcept { return std::atanh(value); }

        /// <summary>同时求正弦与余弦（比分别调用省一次范围归约）</summary>
        /// <param name="value">弧度角，单位为弧度；±∞ 与 NaN 时两个分量均为 NaN。</param>
        /// <returns>first 为 sin、second 为 cos；用 std::pair 是为了让 Math.h 不依赖 Tuple.h（后者会拉进 String.h）。</returns>
        [[nodiscard]] static std::pair<double, double> SinCos(double value) noexcept
        {
            return std::pair<double, double>{std::sin(value), std::cos(value)};
        }

        /// <summary>把角度换算为弧度，供三角函数使用；换算系数为 π/180。</summary>
        /// <param name="degrees">以度为单位的角度，可为任意实数。</param>
        /// <returns>degrees * π/180；即对应的弧度数，360 度换算为 2π。</returns>
        [[nodiscard]] static double DegreesToRadians(double degrees) noexcept
        {
            return degrees * RadiansPerDegree;
        }

        /// <summary>把弧度换算为角度；换算系数为 180/π，是 DegreesToRadians 的逆运算。</summary>
        /// <param name="radians">以弧度为单位的角度，可为任意实数。</param>
        /// <returns>radians * 180/π；即对应的度数，2π 弧度换算为 360 度。</returns>
        [[nodiscard]] static double RadiansToDegrees(double radians) noexcept
        {
            return radians * DegreesPerRadian;
        }

        // --------------------------------------------------------------------
        //  取整
        // --------------------------------------------------------------------
        /// <summary>向下取整，返回不大于 value 的最大整数，结果仍以 double 表示。</summary>
        /// <param name="value">任意实数，可为负数、无穷大或 NaN。</param>
        /// <returns>不大于 value 的最大整数；value 已是整数、±∞ 或 NaN 时原样返回。</returns>
        [[nodiscard]] static double Floor(double value) noexcept { return std::floor(value); }
        /// <summary>向上取整，返回不小于 value 的最小整数，结果仍以 double 表示。</summary>
        /// <param name="value">任意实数，可为负数、无穷大或 NaN。</param>
        /// <returns>不小于 value 的最小整数；value 已是整数、±∞ 或 NaN 时原样返回。</returns>
        [[nodiscard]] static double Ceiling(double value) noexcept { return std::ceil(value); }
        /// <summary>向零截断小数部分，正数向下、负数向上取整。</summary>
        /// <param name="value">任意实数，可为负数、无穷大或 NaN。</param>
        /// <returns>去掉小数部分后的值；±∞ 与 NaN 原样返回。</returns>
        [[nodiscard]] static double Truncate(double value) noexcept { return std::trunc(value); }

        /// <summary>银行家舍入：.NET Math.Round 的默认行为（0.5 舍到偶数）</summary>
        /// <param name="value">待舍入的实数，应为有限值；NaN 与无穷大会传播为 NaN。</param>
        /// <returns>最接近 value 的整数（以 double 表示）；小数部分恰为 0.5 时舍到偶数。</returns>
        /// <remarks>与 RoundAwayFromZero 的区别仅在 0.5 的处理：2.5 舍为 2，3.5 舍为 4。</remarks>
        [[nodiscard]] static double Round(double value) noexcept
        {
            double floorValue = std::floor(value);
            double fraction = value - floorValue;
            if (fraction < 0.5)
            {
                return floorValue;
            }
            if (fraction > 0.5)
            {
                return floorValue + 1.0;
            }
            return std::fmod(floorValue, 2.0) == 0.0 ? floorValue : floorValue + 1.0;
        }

        /// <summary>保留指定小数位（银行家舍入）</summary>
        /// <param name="value">待舍入的实数，先乘以 10^digits 再舍入后还原。</param>
        /// <param name="digits">保留的小数位数，可为负数（对十位、百位取整）；过大时缩放因子会溢出为无穷大。</param>
        /// <returns>按 10^digits 缩放后舍入再还原的值。</returns>
        /// <remarks>与 .NET 不同，本实现不校验 digits 范围（.NET 要求 0~15）。</remarks>
        [[nodiscard]] static double Round(double value, int digits) noexcept
        {
            double scale = std::pow(10.0, digits);
            return Round(value * scale) / scale;
        }

        /// <summary>四舍五入（0.5 一律远离零）</summary>
        /// <param name="value">待舍入的实数；NaN 与无穷大会传播为 NaN。</param>
        /// <returns>最接近 value 的整数；2.5 返回 3，-2.5 返回 -3。</returns>
        [[nodiscard]] static double RoundAwayFromZero(double value) noexcept
        {
            return value >= 0.0 ? std::floor(value + 0.5) : std::ceil(value - 0.5);
        }

        /// <summary>四舍五入并保留指定小数位，0.5 一律朝远离零的方向舍入。</summary>
        /// <param name="value">待舍入的实数，按 10^digits 缩放后处理。</param>
        /// <param name="digits">保留的小数位数，可为负数；绝对值过大时缩放因子溢出。</param>
        /// <returns>按 10^digits 缩放、舍入后再还原的值。</returns>
        [[nodiscard]] static double RoundAwayFromZero(double value, int digits) noexcept
        {
            double scale = std::pow(10.0, digits);
            return RoundAwayFromZero(value * scale) / scale;
        }

        template <FloatingPointType T>
        /// <summary>保留 digits 位有效数字</summary>
        /// <param name="value">待处理的浮点数，支持 float/double；0 与非有限值不参与舍入。</param>
        /// <param name="digits">保留的有效数字位数，作用于 [0.5, 1) 区间的二进制尾数；值越大保留的精度越高。</param>
        /// <returns>保留指定有效数字后的 value；value 为 0、无穷大或 NaN 时原样返回。</returns>
        [[nodiscard]] static T RoundToSignificantDigits(T value, int digits) noexcept
        {
            if (value == T(0) || !IsFinite(value))
            {
                return value;
            }
            int exponent = 0;
            T mantissa = std::frexp(value, &exponent);
            T scale = std::pow(T(2), static_cast<T>(digits));
            mantissa = std::round(mantissa * scale) / scale;
            return std::ldexp(mantissa, exponent);
        }

        // --------------------------------------------------------------------
        //  比较与插值
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>返回两个值中较小者；仅依赖 <c>operator&lt;</c>，因此适用于 String、DateTime 等任意可比较类型。</summary>
        /// <param name="left">候选值之一，通过小于运算与 right 比较。</param>
        /// <param name="right">候选值之一。</param>
        /// <returns>较小者的常量引用；两者相等时返回 left 的引用。</returns>
        /// <remarks>不特殊处理 NaN：任一操作数为 NaN 时比较均为 false，结果是 left。这与 .NET Math.Min 的 NaN 语义不同。</remarks>
        [[nodiscard]] static constexpr const T& Min(const T& left, const T& right) noexcept
        {
            return (right < left) ? right : left;
        }

        template <typename T>
        /// <summary>返回两个值中较大者；同样只要求类型支持 <c>operator&lt;</c>。</summary>
        /// <param name="left">候选值之一，通过小于运算与 right 比较。</param>
        /// <param name="right">候选值之一。</param>
        /// <returns>较大者的常量引用；两者相等时返回 left 的引用。</returns>
        /// <remarks>任一操作数为 NaN 时所有比较均为 false，结果是 left，与 .NET Math.Max 不同。</remarks>
        [[nodiscard]] static constexpr const T& Max(const T& left, const T& right) noexcept
        {
            return (left < right) ? right : left;
        }

        template <typename T>
        /// <summary>把 value 限制在 [minimum, maximum] 闭区间内，适用于任意可比较类型。</summary>
        /// <param name="value">待限制的值。</param>
        /// <param name="minimum">区间下界。</param>
        /// <param name="maximum">区间上界；调用方须保证 minimum 不大于 maximum，本函数不校验边界顺序。</param>
        /// <returns>value 在区间内时返回其引用；小于下界返回 minimum 的引用，大于上界返回 maximum 的引用。</returns>
        /// <remarks>任一参数为 NaN 时比较失败，直接返回 value 的引用；若 minimum 大于 maximum，结果不符合常规区间语义。</remarks>
        [[nodiscard]] static constexpr const T& Clamp(const T& value, const T& minimum, const T& maximum) noexcept
        {
            return (value < minimum) ? minimum : ((maximum < value) ? maximum : value);
        }

        /// <summary>按绝对值取较大者，NaN 传播（对应 <c>Math.MaxMagnitude</c>）</summary>
        /// <param name="left">第一个 double 操作数，可为负数或 ±∞。</param>
        /// <param name="right">第二个 double 操作数，可为负数或 ±∞。</param>
        /// <returns>绝对值更大的那个参数（保留其原始符号）。</returns>
        /// <remarks>绝对值相等时返回两者中数值较大者；任一参数为 NaN 时返回 NaN。</remarks>
        [[nodiscard]] static double MaxMagnitude(double left, double right) noexcept
        {
            if (std::isnan(left) || std::isnan(right))
            {
                return std::numeric_limits<double>::quiet_NaN();
            }
            const double a = std::fabs(left);
            const double b = std::fabs(right);
            if (a > b) { return left; }
            if (b > a) { return right; }
            return Max(left, right);
        }

        /// <summary>按绝对值取较小者，NaN 传播（对应 <c>Math.MinMagnitude</c>）</summary>
        /// <param name="left">第一个 double 操作数，可为负数或 ±∞。</param>
        /// <param name="right">第二个 double 操作数，可为负数或 ±∞。</param>
        /// <returns>绝对值更小的那个参数（保留其原始符号）。</returns>
        /// <remarks>绝对值相等时返回两者中数值较小者；任一参数为 NaN 时返回 NaN。</remarks>
        [[nodiscard]] static double MinMagnitude(double left, double right) noexcept
        {
            if (std::isnan(left) || std::isnan(right))
            {
                return std::numeric_limits<double>::quiet_NaN();
            }
            const double a = std::fabs(left);
            const double b = std::fabs(right);
            if (a < b) { return left; }
            if (b < a) { return right; }
            return Min(left, right);
        }

        template <FloatingPointType T>
        /// <summary>线性插值，按 a + (b - a) * t 计算；常用于渐变、动画与数值平滑。</summary>
        /// <param name="a">插值起点，t 为 0 时取该值。</param>
        /// <param name="b">插值终点，t 为 1 时取该值。</param>
        /// <param name="t">插值系数，通常取 [0, 1]；本函数不裁剪，超出范围会外推。</param>
        /// <returns>a + (b - a) * t；任一参数为 NaN 时结果为 NaN。</returns>
        [[nodiscard]] static constexpr T Lerp(T a, T b, T t) noexcept
        {
            return a + (b - a) * t;
        }

        /// <summary>容差比较：先做绝对容差（处理接近 0 的情况），再做相对容差</summary>
        template <FloatingPointType T>
        [[nodiscard]] static bool ApproximatelyEqual(T a, T b, T relativeTolerance = T(1e-9),
                                                     T absoluteTolerance = T(1e-30)) noexcept
        {
            if (IsNaN(a) || IsNaN(b))
            {
                return false;
            }
            T difference = (a > b) ? (a - b) : (b - a);
            if (difference <= absoluteTolerance)
            {
                return true;
            }
            T magnitude = ((a > b) ? a : b);
            magnitude = (magnitude < T(0)) ? -magnitude : magnitude;
            return difference <= magnitude * relativeTolerance;
        }

        template <FloatingPointType T>
        /// <summary>ULP 距离：两个浮点数之间相差多少个可表示值，用于评估浮点精度误差。</summary>
        /// <param name="a">第一个浮点数，支持 float/double。</param>
        /// <param name="b">第二个浮点数，须与 a 同类型。</param>
        /// <returns>从 b 到 a 的有符号距离：a 大于 b 为正，小于为负，相等为 0。</returns>
        /// <remarks>按位模式计算并处理符号位，因此 +0 与 -0 的距离为 0。</remarks>
        [[nodiscard]] static Int64 UlpDistance(T a, T b) noexcept
        {
            using Bits = std::conditional_t<sizeof(T) == 4, UInt32, UInt64>;
            Bits bitsA = ToBits(a);
            Bits bitsB = ToBits(b);
            constexpr Bits signMask = static_cast<Bits>(Bits(1) << (sizeof(Bits) * 8 - 1));
            if ((bitsA & signMask) != 0)
            {
                bitsA = static_cast<Bits>(signMask - bitsA);
            }
            if ((bitsB & signMask) != 0)
            {
                bitsB = static_cast<Bits>(signMask - bitsB);
            }
            return (bitsA >= bitsB) ? static_cast<Int64>(bitsA - bitsB)
                                    : -static_cast<Int64>(bitsB - bitsA);
        }

        // --------------------------------------------------------------------
        //  浮点分解 / 分类
        // --------------------------------------------------------------------
        template <FloatingPointType T>
        /// <summary>分解为尾数（[0.5, 1)）与二进制指数：value = mantissa * 2^exponent</summary>
        /// <param name="value">待分解的浮点数，支持 float/double；传 0 时尾数为 0、指数为 0。</param>
        /// <param name="mantissa">输出参数，接收 [0.5, 1) 区间的尾数，须为有效引用。</param>
        /// <param name="exponent">输出参数，接收二进制指数，满足 value = mantissa * 2^exponent。</param>
        /// <remarks>本质是 std::frexp；结果通过两个输出参数返回，函数本身不返回值。</remarks>
        static void Decompose(T value, T& mantissa, int& exponent) noexcept
        {
            mantissa = std::frexp(value, &exponent);
        }

        template <FloatingPointType T>
        /// <summary>由尾数与指数构造：result = mantissa * 2^exponent</summary>
        /// <param name="mantissa">尾数，通常位于 [0.5, 1) 区间，可带符号。</param>
        /// <param name="exponent">二进制指数，可正可负。</param>
        /// <returns>mantissa * 2^exponent；本质是 std::ldexp。</returns>
        /// <remarks>指数过大时结果溢出为 ±∞，过小时下溢为 0。</remarks>
        [[nodiscard]] static T Compose(T mantissa, int exponent) noexcept
        {
            return std::ldexp(mantissa, exponent);
        }

        template <FloatingPointType T>
        /// <summary>取相邻可表示值（朝 to 的方向前进一个 ULP）</summary>
        /// <param name="from">起始浮点数。</param>
        /// <param name="to">目标浮点数，决定推进方向；与 from 相等时不移动。</param>
        /// <returns>从 from 朝 to 方向移动一个可表示值后的结果：to 较大则增大，较小则减小。</returns>
        [[nodiscard]] static T NextAfter(T from, T to) noexcept
        {
            return std::nextafter(from, to);
        }

        /// <summary>快速平方根倒数（Quake III 算法，精度要求不高的场合）</summary>
        /// <param name="value">待求倒平方根的正数，必须大于 0；0 或负数会得到无意义结果。</param>
        /// <returns>1 / sqrt(value) 的近似值，相对误差约千分之一。</returns>
        /// <remarks>适合图形与游戏等性能敏感场景；需要精确结果时请改用 1.0f / Sqrt(value)。</remarks>
        [[nodiscard]] static float FastInverseSqrt(float value) noexcept
        {
            UInt32 bits = ToBits(value);
            bits = 0x5F3759DFu - (bits >> 1);
            float result = FromBits<float>(bits);
            result = result * (1.5f - (value * 0.5f * result * result));
            return result;
        }

        template <FloatingPointType T>
        /// <summary>判断浮点数是否为 NaN（非数），是检测无效计算结果的标准方式。</summary>
        /// <param name="value">待检测的浮点数，支持 float/double。</param>
        /// <returns>仅当 value 为 NaN 时返回 true。</returns>
        /// <remarks>实现为 value != value（NaN 不与自身相等），不依赖 cmath，因此可用于 constexpr。</remarks>
        [[nodiscard]] static constexpr bool IsNaN(T value) noexcept
        {
            return value != value;
        }

        template <FloatingPointType T>
        /// <summary>判断浮点数是否为正无穷或负无穷。</summary>
        /// <param name="value">待检测的浮点数，可为有限值、无穷大或 NaN。</param>
        /// <returns>value 等于该类型的正或负无穷大时返回 true；有限值与 NaN 返回 false。</returns>
        [[nodiscard]] static constexpr bool IsInfinity(T value) noexcept
        {
            return value == std::numeric_limits<T>::infinity() ||
                   value == -std::numeric_limits<T>::infinity();
        }

        template <FloatingPointType T>
        /// <summary>判断浮点数是否为有限值，即既不是 NaN 也不是无穷大。</summary>
        /// <param name="value">待检测的浮点数。</param>
        /// <returns>value 为有限值（含 ±0 与次正规数）时返回 true，NaN 或 ±∞ 返回 false。</returns>
        [[nodiscard]] static constexpr bool IsFinite(T value) noexcept
        {
            return !IsNaN(value) && !IsInfinity(value);
        }

        template <FloatingPointType T>
        /// <summary>判断浮点数是否为规格化数：非 0、非次正规、非无穷、非 NaN。</summary>
        /// <param name="value">待检测的浮点数。</param>
        /// <returns>std::fpclassify(value) 为 FP_NORMAL 时返回 true，否则返回 false。</returns>
        [[nodiscard]] static bool IsNormal(T value) noexcept
        {
            return std::fpclassify(value) == FP_NORMAL;
        }

        template <FloatingPointType T>
        /// <summary>判断浮点数是否为次正规数：绝对值小于最小规格化数但不为 0。</summary>
        /// <param name="value">待检测的浮点数。</param>
        /// <returns>std::fpclassify(value) 为 FP_SUBNORMAL 时返回 true，否则返回 false。</returns>
        [[nodiscard]] static bool IsSubnormal(T value) noexcept
        {
            return std::fpclassify(value) == FP_SUBNORMAL;
        }

        /// <summary>IEEE 754 余数：结果符号跟随被除数，|结果| &lt; |除数|</summary>
        /// <param name="value">被除数，可为任意实数。</param>
        /// <param name="divisor">除数，必须非 0；为 0 时返回 NaN。</param>
        /// <returns>value - n*divisor，其中 n 是距 value/divisor 最近的整数（平局取偶数），结果绝对值不超过 |divisor|/2。</returns>
        /// <remarks>与 % 运算符不同：本函数按最近整数取余，% 按向零截断的整数取余。</remarks>
        [[nodiscard]] static double IEEERemainder(double value, double divisor) noexcept
        {
            return std::remainder(value, divisor);
        }

        /// <summary>融合乘加：只做一次舍入（对应 <c>Math.FusedMultiplyAdd</c>）</summary>
        /// <param name="x">第一个乘数。</param>
        /// <param name="y">第二个乘数。</param>
        /// <param name="z">加数；先算 x * y 再与 z 相加，中间不单独舍入。</param>
        /// <returns>x * y + z。</returns>
        [[nodiscard]] static double FusedMultiplyAdd(double x, double y, double z) noexcept
        {
            return std::fma(x, y, z);
        }

        /// <summary>提取二进制指数（对应 <c>Math.ILogB</c>）</summary>
        /// <param name="value">正浮点数；0、无穷大与 NaN 按 std::ilogb 的特殊返回值处理。</param>
        /// <returns>以 2 为底的指数（截断为整数）。</returns>
        [[nodiscard]] static Int32 ILogB(double value) noexcept
        {
            return std::ilogb(value);
        }

        /// <summary>乘以 2 的整数次幂（对应 <c>Math.ScaleB</c>，不产生溢出中间值）</summary>
        /// <param name="value">待缩放的浮点数。</param>
        /// <param name="exponent">2 的整数次幂指数，可负；过大或过小会使结果溢出为 ±∞ 或下溢为 0。</param>
        /// <returns>value * 2^exponent。</returns>
        [[nodiscard]] static double ScaleB(double value, Int32 exponent) noexcept
        {
            return std::ldexp(value, exponent);
        }

        /// <summary>倒数估计（对应 <c>Math.ReciprocalEstimate</c>）</summary>
        /// <param name="value">非零实数；传 0 时按浮点除零规则返回 ±∞。</param>
        /// <returns>1 / value。</returns>
        [[nodiscard]] static double ReciprocalEstimate(double value) noexcept
        {
            return 1.0 / value;
        }

        /// <summary>平方根倒数估计（对应 <c>Math.ReciprocalSqrtEstimate</c>）</summary>
        /// <param name="value">正实数；0 返回 +∞，负数返回 NaN。</param>
        /// <returns>1 / sqrt(value)。</returns>
        [[nodiscard]] static double ReciprocalSqrtEstimate(double value) noexcept
        {
            return 1.0 / std::sqrt(value);
        }

        /// <summary>把 sign 的符号位复制到 value（对应 <c>Math.CopySign</c>）</summary>
        /// <param name="value">提供绝对值大小的浮点数。</param>
        /// <param name="sign">提供符号位的浮点数；其数值大小被忽略，只取正负号。</param>
        /// <returns>符号取自 sign 的 value。</returns>
        [[nodiscard]] static double CopySign(double value, double sign) noexcept
        {
            return std::copysign(value, sign);
        }

        /// <summary>下一个可表示的更大/更小浮点数（按位模式推进）</summary>
        /// <param name="value">起始浮点数；NaN 与 +∞ 原样返回，+0 返回最小次正规正数。</param>
        /// <returns>向 +∞ 方向的最小增量。</returns>
        [[nodiscard]] static double BitIncrement(double value) noexcept
        {
            if (std::isnan(value) || value == std::numeric_limits<double>::infinity())
            {
                return value;
            }
            if (value == 0.0)
            {
                return std::numeric_limits<double>::denorm_min();
            }
            UInt64 bits = ToBits(value);
            bits += (value > 0.0) ? 1u : 0xFFFFFFFFFFFFFFFFull;
            return FromBits<double>(bits);
        }

        /// <summary>下一个可表示的更小浮点数（按位模式递减）</summary>
        /// <param name="value">起始浮点数；NaN 与 -∞ 原样返回，+0 返回负的最小次正规数。</param>
        /// <returns>向 -∞ 方向的最小增量。</returns>
        [[nodiscard]] static double BitDecrement(double value) noexcept
        {
            if (std::isnan(value) || value == -std::numeric_limits<double>::infinity())
            {
                return value;
            }
            if (value == 0.0)
            {
                return -std::numeric_limits<double>::denorm_min();
            }
            UInt64 bits = ToBits(value);
            bits += (value > 0.0) ? 0xFFFFFFFFFFFFFFFFull : 1u;
            return FromBits<double>(bits);
        }

        // --------------------------------------------------------------------
        //  整型宽结果乘除
        // --------------------------------------------------------------------
        /// <summary>32 位有符号乘法，结果不溢出（对应 <c>Math.BigMul(int, int)</c>）</summary>
        /// <param name="a">第一个 32 位有符号因数。</param>
        /// <param name="b">第二个 32 位有符号因数。</param>
        /// <returns>64 位乘积，可容纳两因数全部取值组合而不会溢出。</returns>
        [[nodiscard]] static constexpr Int64 BigMul(Int32 a, Int32 b) noexcept
        {
            return static_cast<Int64>(a) * static_cast<Int64>(b);
        }

        /// <summary>32 位无符号乘法，结果不溢出（对应 <c>Math.BigMul(uint, uint)</c>）</summary>
        /// <param name="a">第一个 32 位无符号因数。</param>
        /// <param name="b">第二个 32 位无符号因数。</param>
        /// <returns>64 位乘积，无符号计算，不会发生溢出。</returns>
        [[nodiscard]] static constexpr UInt64 BigMul(UInt32 a, UInt32 b) noexcept
        {
            return static_cast<UInt64>(a) * static_cast<UInt64>(b);
        }

        /// <summary>64 位无符号乘法的高 64 位，低 64 位写回 low（对应 <c>Math.BigMul(ulong, ulong, out ulong)</c>）</summary>
        /// <param name="a">第一个 64 位无符号因数。</param>
        /// <param name="b">第二个 64 位无符号因数。</param>
        /// <param name="low">接收乘积低 64 位。</param>
        /// <returns>乘积的高 64 位。</returns>
        [[nodiscard]] static constexpr UInt64 BigMul(UInt64 a, UInt64 b, UInt64& low) noexcept
        {
            // 拆成 32 位半字：只依赖 64 位运算，MSVC / 无 __int128 的配置同样可用
            const UInt64 aLow = a & 0xFFFFFFFFull;
            const UInt64 aHigh = a >> 32;
            const UInt64 bLow = b & 0xFFFFFFFFull;
            const UInt64 bHigh = b >> 32;

            const UInt64 p0 = aLow * bLow;
            const UInt64 p1 = aLow * bHigh;
            const UInt64 p2 = aHigh * bLow;
            const UInt64 p3 = aHigh * bHigh;

            const UInt64 middle = (p0 >> 32) + (p1 & 0xFFFFFFFFull) + (p2 & 0xFFFFFFFFull);
            low = (p0 & 0xFFFFFFFFull) | (middle << 32);
            return p3 + (p1 >> 32) + (p2 >> 32) + (middle >> 32);
        }

        /// <summary>64 位有符号乘法的高 64 位（按绝对值求积再按符号取补，避免补码高位符号扩展）</summary>
        /// <param name="a">第一个 64 位有符号因数。</param>
        /// <param name="b">第二个 64 位有符号因数。</param>
        /// <param name="low">接收乘积低 64 位。</param>
        /// <returns>乘积的高 64 位。</returns>
        [[nodiscard]] static constexpr Int64 BigMul(Int64 a, Int64 b, Int64& low) noexcept
        {
            // 注意：不能直接把两个操作数转成 UInt64 相乘。那相当于把 -3 当成
            // 2^64-3 参与 128 位运算，高位会算成 4 而不是 -1。必须先取绝对值，
            // 得到 |a| * |b| 的无符号 128 位积，再按符号做 128 位取负。
            const bool negative = (a < 0) != (b < 0);
            const UInt64 magnitudeA = (a < 0) ? (static_cast<UInt64>(-(a + 1)) + 1u) : static_cast<UInt64>(a);
            const UInt64 magnitudeB = (b < 0) ? (static_cast<UInt64>(-(b + 1)) + 1u) : static_cast<UInt64>(b);

            UInt64 lowBits = 0;
            UInt64 highBits = BigMul(magnitudeA, magnitudeB, lowBits);
            if (negative && (lowBits != 0 || highBits != 0))
            {
                const UInt64 carry = (lowBits == 0) ? 1u : 0u;
                lowBits = ~lowBits + 1u;
                highBits = ~highBits + carry;
            }
            low = static_cast<Int64>(lowBits);
            return static_cast<Int64>(highBits);
        }

        /// <summary>一次除法返回 (商, 余数)（对应 .NET Math.DivRem 的元组重载，32 位有符号）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <returns>first 为商，second 为余数。</returns>
        [[nodiscard]] static constexpr std::pair<Int32, Int32> DivRem(Int32 a, Int32 b) noexcept
        {
            return { a / b, a % b };
        }

        /// <summary>一次除法返回 (商, 余数)（64 位有符号）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <returns>first 为商，second 为余数。</returns>
        [[nodiscard]] static constexpr std::pair<Int64, Int64> DivRem(Int64 a, Int64 b) noexcept
        {
            return { a / b, a % b };
        }

        /// <summary>一次除法返回 (商, 余数)（32 位无符号）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <returns>first 为商，second 为余数。</returns>
        [[nodiscard]] static constexpr std::pair<UInt32, UInt32> DivRem(UInt32 a, UInt32 b) noexcept
        {
            return { a / b, a % b };
        }

        /// <summary>一次除法返回 (商, 余数)（64 位无符号）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <returns>first 为商，second 为余数。</returns>
        [[nodiscard]] static constexpr std::pair<UInt64, UInt64> DivRem(UInt64 a, UInt64 b) noexcept
        {
            return { a / b, a % b };
        }

        /// <summary>一次除法同时得到商与余数（对应 <c>Math.DivRem(int, int, out int)</c>）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <param name="result">接收余数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] static constexpr Int32 DivRem(Int32 a, Int32 b, Int32& result) noexcept
        {
            // 两个运算符写在一起，编译器会合并成单条 idiv
            const Int32 quotient = a / b;
            result = a % b;
            return quotient;
        }

        /// <summary>一次除法同时得到商与余数（64 位）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <param name="result">接收余数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] static constexpr Int64 DivRem(Int64 a, Int64 b, Int64& result) noexcept
        {
            const Int64 quotient = a / b;
            result = a % b;
            return quotient;
        }

        /// <summary>一次除法同时得到商与余数（无符号 32 位）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <param name="result">接收余数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] static constexpr UInt32 DivRem(UInt32 a, UInt32 b, UInt32& result) noexcept
        {
            const UInt32 quotient = a / b;
            result = a % b;
            return quotient;
        }

        /// <summary>一次除法同时得到商与余数（无符号 64 位）</summary>
        /// <param name="a">被除数。</param>
        /// <param name="b">除数。</param>
        /// <param name="result">接收余数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] static constexpr UInt64 DivRem(UInt64 a, UInt64 b, UInt64& result) noexcept
        {
            const UInt64 quotient = a / b;
            result = a % b;
            return quotient;
        }

        // --------------------------------------------------------------------
        //  2 的幂 / 整数对数
        // --------------------------------------------------------------------
        /// <summary>判断无符号整数是否为 2 的整数次幂；按约定 0 不是 2 的幂。</summary>
        /// <param name="value">待检测的 64 位无符号整数。</param>
        /// <returns>value 非零且二进制中恰有一个置位时返回 true，例如 1、2、4、8。</returns>
        /// <remarks>依据 value &amp; (value - 1) == 0 实现，为常数时间运算。</remarks>
        [[nodiscard]] static constexpr bool IsPowerOfTwo(UInt64 value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }

        /// <summary>向上取整到 2 的整数次幂，常用于哈希表和内存池的容量对齐。</summary>
        /// <param name="value">待取整的无符号整数；不大于 1 时直接返回 1。</param>
        /// <returns>不小于 value 的最小 2 的整数次幂；value 本身为 2 的幂时返回自身。</returns>
        /// <remarks>当 value 大于 2^63 时结果溢出为 0，调用方需自行约束上限。</remarks>
        [[nodiscard]] static constexpr UInt64 RoundUpToPowerOfTwo(UInt64 value) noexcept
        {
            if (value <= 1)
            {
                return 1;
            }
            --value;
            value |= value >> 1;
            value |= value >> 2;
            value |= value >> 4;
            value |= value >> 8;
            value |= value >> 16;
            value |= value >> 32;
            return value + 1;
        }

        /// <summary>以 2 为底的整数对数（向下取整；0 返回 0）</summary>
        /// <param name="value">待取整的 64 位无符号整数，0 按约定处理。</param>
        /// <returns>不超过 log2(value) 的最大整数，即最高置位位的序号；value 为 0 时返回 0。</returns>
        /// <remarks>常量求值时走循环以保证 constexpr，运行时改用 CountLeadingZeros。</remarks>
        [[nodiscard]] static constexpr UInt32 FloorLog2(UInt64 value) noexcept
        {
            // 常量求值走循环（CountLeadingZeros 依赖内建函数，不是 constexpr）
            if (std::is_constant_evaluated())
            {
                UInt32 result = 0;
                while (value > 1)
                {
                    value >>= 1;
                    ++result;
                }
                return result;
            }
            return (value == 0) ? 0 : static_cast<UInt32>(63 - BitOperations::CountLeadingZeros(value));
        }

        /// <summary>以 2 为底的整数对数（向上取整）</summary>
        /// <param name="value">待取整的 64 位无符号整数。</param>
        /// <returns>不小于 log2(value) 的最小整数；value 不大于 1 时返回 0。</returns>
        /// <remarks>常用于计算容纳 value 个槽位所需的二进制位数。</remarks>
        [[nodiscard]] static constexpr UInt32 CeilLog2(UInt64 value) noexcept
        {
            return (value <= 1) ? 0 : (FloorLog2(value - 1) + 1);
        }

        /// <summary>向上取整到下一个 2 的幂（与 RoundUpToPowerOfTwo 等价，语义更直白）</summary>
        /// <param name="value">待取整的无符号整数；不大于 1 时返回 1。</param>
        /// <returns>不小于 value 的最小 2 的整数次幂。</returns>
        [[nodiscard]] static constexpr UInt64 NextPowerOfTwo(UInt64 value) noexcept
        {
            return RoundUpToPowerOfTwo(value);
        }

        // --------------------------------------------------------------------
        //  整型数论 / 可检测溢出
        // --------------------------------------------------------------------
        template <IntegralType T>
        /// <summary>最大公约数（欧几里得，迭代版）</summary>
        /// <param name="a">第一个整数，符号被忽略，按绝对值参与计算。</param>
        /// <param name="b">第二个整数，符号被忽略。</param>
        /// <returns>a 与 b 绝对值的最大公约数，恒为非负；两者都为 0 时返回 0。</returns>
        /// <remarks>时间复杂度为 O(log min(|a|, |b|))。</remarks>
        [[nodiscard]] static constexpr T GreatestCommonDivisor(T a, T b) noexcept
        {
            using U = std::make_unsigned_t<T>;
            U ua = static_cast<U>(Abs(a));
            U ub = static_cast<U>(Abs(b));
            while (ub != 0)
            {
                U temp = ub;
                ub = ua % ub;
                ua = temp;
            }
            return static_cast<T>(ua);
        }

        template <IntegralType T>
        /// <summary>最小公倍数（先除后乘，降低溢出概率）</summary>
        /// <param name="a">第一个整数，为 0 时结果是 0。</param>
        /// <param name="b">第二个整数，为 0 时结果是 0。</param>
        /// <returns>a 与 b 的最小公倍数（非负）；任一为 0 时返回 0。</returns>
        /// <remarks>先除后乘只降低溢出概率，若最终结果超出 T 的范围仍会回绕，本函数不检测溢出。</remarks>
        [[nodiscard]] static constexpr T LeastCommonMultiple(T a, T b) noexcept
        {
            if (a == T(0) || b == T(0))
            {
                return T(0);
            }
            return static_cast<T>(Abs(a) / GreatestCommonDivisor(a, b) * Abs(b));
        }

        template <IntegralType T>
        /// <summary>加法；溢出返回 false</summary>
        /// <param name="a">第一个操作数。</param>
        /// <param name="b">第二个操作数。</param>
        /// <param name="result">输出参数，仅当未溢出时写入和；失败时保持原值。</param>
        /// <returns>a + b 可由 T 表示时写入 result 并返回 true，否则返回 false。</returns>
        /// <remarks>有符号类型分别检查上溢与下溢，无符号类型仅检查上溢，不依赖编译器扩展。</remarks>
        [[nodiscard]] static constexpr bool CheckedAdd(T a, T b, T& result) noexcept
        {
            if constexpr (std::is_signed_v<T>)
            {
                if ((b > T(0)) && (a > std::numeric_limits<T>::max() - b))
                {
                    return false;
                }
                if ((b < T(0)) && (a < std::numeric_limits<T>::lowest() - b))
                {
                    return false;
                }
            }
            else
            {
                if (a > std::numeric_limits<T>::max() - b)
                {
                    return false;
                }
            }
            result = static_cast<T>(a + b);
            return true;
        }

        template <IntegralType T>
        /// <summary>减法；溢出返回 false</summary>
        /// <param name="a">被减数。</param>
        /// <param name="b">减数。</param>
        /// <param name="result">输出参数，仅当未溢出时写入差；失败时保持原值。</param>
        /// <returns>a - b 可由 T 表示时写入 result 并返回 true；无符号下溢或有符号越界时返回 false。</returns>
        [[nodiscard]] static constexpr bool CheckedSubtract(T a, T b, T& result) noexcept
        {
            if constexpr (std::is_signed_v<T>)
            {
                if ((b < T(0)) && (a > std::numeric_limits<T>::max() + b))
                {
                    return false;
                }
                if ((b > T(0)) && (a < std::numeric_limits<T>::lowest() + b))
                {
                    return false;
                }
            }
            else
            {
                if (a < b)
                {
                    return false;
                }
            }
            result = static_cast<T>(a - b);
            return true;
        }

        template <IntegralType T>
        /// <summary>乘法；溢出返回 false</summary>
        /// <param name="a">第一个因数。</param>
        /// <param name="b">第二个因数。</param>
        /// <param name="result">输出参数，仅当未溢出时写入乘积；失败时保持原值。</param>
        /// <returns>a * b 可由 T 表示时写入 result 并返回 true，否则返回 false。</returns>
        /// <remarks>对 -1 乘以最小负数等特殊组合做了显式判断，避免除法检查失效。</remarks>
        [[nodiscard]] static constexpr bool CheckedMultiply(T a, T b, T& result) noexcept
        {
            if constexpr (std::is_signed_v<T>)
            {
                if (a == T(0) || b == T(0))
                {
                    result = T(0);
                    return true;
                }
                if (a == T(-1) && b == std::numeric_limits<T>::lowest())
                {
                    return false;
                }
                if (b == T(-1) && a == std::numeric_limits<T>::lowest())
                {
                    return false;
                }
                if (a > T(0))
                {
                    if (b > T(0))
                    {
                        if (a > std::numeric_limits<T>::max() / b) { return false; }
                    }
                    else
                    {
                        if (b < std::numeric_limits<T>::lowest() / a) { return false; }
                    }
                }
                else
                {
                    if (b > T(0))
                    {
                        if (a < std::numeric_limits<T>::lowest() / b) { return false; }
                    }
                    else if (a < std::numeric_limits<T>::max() / b)
                    {
                        return false;
                    }
                }
            }
            else
            {
                if (b != T(0) && a > std::numeric_limits<T>::max() / b)
                {
                    return false;
                }
            }
            result = static_cast<T>(a * b);
            return true;
        }

        template <UnsignedIntegralType U>
        /// <summary>快速幂取模：(base ^ exponent) mod modulus</summary>
        /// <param name="base">底数，先对 modulus 取模再参与运算。</param>
        /// <param name="exponent">非负整数指数，采用平方求幂，复杂度 O(log exponent)。</param>
        /// <param name="modulus">模数，应大于 1；为 0 或 1 时不进入循环直接返回 0。</param>
        /// <returns>(base ^ exponent) mod modulus；modulus 为 0 或 1 时返回 0。</returns>
        [[nodiscard]] static U ModPower(U base, U exponent, U modulus) noexcept
        {
            if (modulus == U(0) || modulus == U(1))
            {
                return U(0);
            }
            UInt64 result = 1 % static_cast<UInt64>(modulus);
            UInt64 current = static_cast<UInt64>(base) % static_cast<UInt64>(modulus);
            UInt64 power = static_cast<UInt64>(exponent);
            UInt64 mod = static_cast<UInt64>(modulus);
            while (power > 0)
            {
                if ((power & 1ULL) != 0)
                {
                    result = MultiplyMod64(result, current, mod);
                }
                current = MultiplyMod64(current, current, mod);
                power >>= 1;
            }
            return static_cast<U>(result);
        }

        /// <summary>素性检测：对 64 位无符号整数是确定性的（Miller-Rabin，固定基）</summary>
        /// <param name="value">待检测的 64 位无符号整数；小于 2 时直接返回 false。</param>
        /// <returns>value 为素数时返回 true，合数或小于 2 时返回 false。</returns>
        /// <remarks>先用小素数试除，再以固定见证集做 Miller-Rabin，对整个 UInt64 范围无概率误判。</remarks>
        [[nodiscard]] static bool IsPrime(UInt64 value) noexcept
        {
            if (value < 2)
            {
                return false;
            }
            static constexpr UInt64 SmallPrimes[] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 };
            for (UInt64 prime : SmallPrimes)
            {
                if (value == prime)
                {
                    return true;
                }
                if (value % prime == 0)
                {
                    return false;
                }
            }

            UInt64 d = value - 1;
            int s = 0;
            while ((d & 1) == 0)
            {
                d >>= 1;
                ++s;
            }

            static constexpr UInt64 Witnesses[] = { 2, 325, 9375, 28178, 450775, 9780504, 1795265022 };
            for (UInt64 witness : Witnesses)
            {
                if (witness % value == 0)
                {
                    continue;
                }
                UInt64 x = 1;
                UInt64 base = witness % value;
                UInt64 exponent = d;
                while (exponent > 0)
                {
                    if ((exponent & 1) != 0)
                    {
                        x = MultiplyMod64(x, base, value);
                    }
                    base = MultiplyMod64(base, base, value);
                    exponent >>= 1;
                }
                if (x == 1 || x == value - 1)
                {
                    continue;
                }
                bool composite = true;
                for (int r = 1; r < s; ++r)
                {
                    x = MultiplyMod64(x, x, value);
                    if (x == value - 1)
                    {
                        composite = false;
                        break;
                    }
                }
                if (composite)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>整数平方根（牛顿迭代，向下取整）</summary>
        /// <param name="value">非负 64 位整数；小于 2 时直接返回自身。</param>
        /// <returns>不超过 sqrt(value) 的最大整数，保证 result * result &lt;= value。</returns>
        /// <remarks>牛顿迭代收敛快，结果满足 result^2 &lt;= value &lt; (result+1)^2。</remarks>
        [[nodiscard]] static UInt64 IntegerSquareRoot(UInt64 value) noexcept
        {
            if (value < 2)
            {
                return value;
            }
            UInt64 x = value;
            UInt64 y = (x + 1) / 2;
            while (y < x)
            {
                x = y;
                y = (x + value / x) / 2;
            }
            return x;
        }

        /// <summary>判断是否为完全平方数</summary>
        /// <param name="value">非负 64 位整数。</param>
        /// <returns>存在整数 r 满足 r * r == value 时返回 true；0 与 1 视为完全平方数。</returns>
        [[nodiscard]] static bool IsPerfectSquare(UInt64 value) noexcept
        {
            UInt64 root = IntegerSquareRoot(value);
            return root * root == value;
        }

        /// <summary>阶乘（溢出返回 false）</summary>
        /// <param name="n">阶数，支持 0 与 1（阶乘为 1）。</param>
        /// <param name="result">输出参数，成功时接收 n 的阶乘；失败时其值不确定。</param>
        /// <returns>n! 能用 UInt64 表示时写入 result 并返回 true，溢出时返回 false。</returns>
        /// <remarks>n 大于 20 时 n! 必然超出 UInt64，函数会在累乘过程中检测到并返回 false。</remarks>
        [[nodiscard]] static bool CheckedFactorial(UInt32 n, UInt64& result) noexcept
        {
            result = 1;
            for (UInt32 i = 2; i <= n; ++i)
            {
                UInt64 next = 0;
                if (!CheckedMultiply(result, static_cast<UInt64>(i), next))
                {
                    return false;
                }
                result = next;
            }
            return true;
        }

        /// <summary>组合数 C(n, k)（溢出返回 false）</summary>
        /// <param name="n">总元素个数。</param>
        /// <param name="k">选取个数，大于 n 时返回 false。</param>
        /// <param name="result">输出参数，成功时接收 C(n, k)；失败时其值不确定。</param>
        /// <returns>C(n, k) 可用 UInt64 表示时写入 result 并返回 true，否则返回 false。</returns>
        /// <remarks>先用 C(n, k) = C(n, n-k) 缩小 k，再以先乘后除的方式累乘并检测溢出。</remarks>
        [[nodiscard]] static bool CheckedBinomial(UInt32 n, UInt32 k, UInt64& result) noexcept
        {
            if (k > n)
            {
                return false;
            }
            if (k > n - k)
            {
                k = n - k;
            }
            result = 1;
            for (UInt32 i = 1; i <= k; ++i)
            {
                UInt64 numerator = 0;
                if (!CheckedMultiply(result, static_cast<UInt64>(n - k + i), numerator))
                {
                    return false;
                }
                result = numerator / i;
            }
            return true;
        }

        /// <summary>稳定计算 sqrt(x²+y²)（对应 <c>std::hypot</c> / Boost.Math 的 <c>hypot</c>；避免中间平方溢出）。</summary>
        /// <param name="x">直角边 x。</param>
        /// <param name="y">直角边 y。</param>
        /// <returns>斜边长度；出现无穷大/NaN 时遵循 IEEE-754 传播规则。</returns>
        [[nodiscard]] static double Hypot(double x, double y) noexcept
        {
            return std::hypot(x, y);
        }

        /// <summary>计算 10 的 value 次幂（对应 C/POSIX <c>exp10</c> / Boost.Math 的 <c>pow(10, x)</c>）。</summary>
        /// <param name="value">指数。</param>
        /// <returns>10^value。</returns>
        [[nodiscard]] static double Exp10(double value) noexcept
        {
            return std::pow(10.0, value);
        }

        /// <summary>位反转（用于 FFT 等）</summary>
        /// <param name="value">待反转的 32 位无符号整数。</param>
        /// <returns>二进制位序完全颠倒后的值：最低位变为最高位，依此类推。</returns>
        /// <remarks>通过分治掩码交换完成，为常数时间操作，常用于 FFT 的位反转置换。</remarks>
        [[nodiscard]] static constexpr UInt32 ReverseBits32(UInt32 value) noexcept
        {
            value = ((value >> 1) & 0x55555555u) | ((value & 0x55555555u) << 1);
            value = ((value >> 2) & 0x33333333u) | ((value & 0x33333333u) << 2);
            value = ((value >> 4) & 0x0F0F0F0Fu) | ((value & 0x0F0F0F0Fu) << 4);
            value = ((value >> 8) & 0x00FF00FFu) | ((value & 0x00FF00FFu) << 8);
            return (value >> 16) | (value << 16);
        }
    };
}  // namespace ASL
