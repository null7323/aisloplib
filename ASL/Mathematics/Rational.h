#pragma once

// ============================================================================
//  ASL/Mathematics/Rational.h
//  Rational<T> —— Boost.Rational 风格的精确有理数
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 始终规范化：分子分母约去最大公约数、分母恒为正、0 统一写成 0/1。
//    这样 operator== 可以退化成两次整数比较，哈希/容器键也稳定。
//  * 加减先约掉两个分母的 gcd 再交叉相乘，相比直接 a.n*b.d + b.n*a.d
//    能显著推迟溢出（boost::rational 也是这个思路）。
//  * 分母为 0 抛 DivideByZeroException（与 Runtime 的异常体系一致）。
//  * 与 boost::rational 一致，T 为有符号整型即可；极值输入下的交叉相乘
//    仍可能溢出，需要无溢出保证请换用 Mathematics/BigInt 自行组合。
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <type_traits>
#include <utility>

namespace ASL::Mathematics
{
    template <typename T = Int64>
    /// <summary>类型 <c>Rational</c>：职责与用法见下列公开成员。</summary>
    class Rational
    {
        static_assert(std::is_integral_v<T> && std::is_signed_v<T>,
                      "Rational<T> requires a signed integral type");

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>UnsignedType</c>：等价于声明中的目标类型。</summary>
        using UnsignedType = std::make_unsigned_t<T>;

    private:
        /// <summary>字段 <c>numeratorValue</c>（规范化后的分子）。</summary>
        T numeratorValue = 0;
        /// <summary>字段 <c>denominatorValue</c>（规范化后的分母，恒为正）。</summary>
        T denominatorValue = 1;

        /// <summary>取绝对值但不触发有符号最小值取负的 UB。</summary>
        /// <param name="value">待取绝对值的整数。</param>
        /// <returns>无符号幅度。</returns>
        [[nodiscard]] static UnsignedType Magnitude(T value) noexcept
        {
            const UnsignedType bits = static_cast<UnsignedType>(value);
            return value < 0 ? static_cast<UnsignedType>(UnsignedType(0) - bits) : bits;
        }

        /// <summary>把无符号幅度还原成带符号整数（避免 -min 溢出）。</summary>
        /// <param name="magnitude">幅度。</param>
        /// <param name="negative">是否为负。</param>
        /// <returns>带符号整数。</returns>
        [[nodiscard]] static T Signed(UnsignedType magnitude, bool negative) noexcept
        {
            if (!negative)
            {
                return static_cast<T>(magnitude);
            }
            return static_cast<T>(static_cast<UnsignedType>(UnsignedType(0) - magnitude));
        }

        /// <summary>无符号最大公约数（二进制安全的欧几里得算法）。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UnsignedType Gcd(UnsignedType left, UnsignedType right) noexcept
        {
            while (right != 0)
            {
                const UnsignedType remainder = static_cast<UnsignedType>(left % right);
                left = right;
                right = remainder;
            }
            return left == 0 ? 1 : left;
        }

        /// <summary>规范化：约分、符号归一、分母恒正。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Normalize()
        {
            if (denominatorValue == 0)
            {
                Runtime::ThrowHelpers::ThrowDivideByZero();
            }
            const bool negative = (numeratorValue < 0) != (denominatorValue < 0);
            const UnsignedType n = Magnitude(numeratorValue);
            const UnsignedType d = Magnitude(denominatorValue);
            const UnsignedType divisor = Gcd(n, d);
            numeratorValue = Signed(static_cast<UnsignedType>(n / divisor), negative);
            denominatorValue = static_cast<T>(d / divisor);
        }

    public:
        /// <summary>构造有理数并立即规范化（分母默认 1，不能为 0）。</summary>
        /// <param name="numerator">分子。</param>
        /// <param name="denominator">分母。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Rational(T numerator = 0, T denominator = 1)
            : numeratorValue(numerator)
            , denominatorValue(denominator)
        {
            Normalize();
        }

        /// <summary>构造并立即规范化（与构造函数等价，便于泛型代码显式表达意图）。</summary>
        /// <param name="numerator">分子。</param>
        /// <param name="denominator">分母。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Rational Create(T numerator, T denominator)
        {
            return Rational(numerator, denominator);
        }

        /// <summary>分子（规范化后）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Numerator() const noexcept { return numeratorValue; }

        /// <summary>分母（规范化后，恒为正）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Denominator() const noexcept { return denominatorValue; }

        /// <summary>是否为 0。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsZero() const noexcept { return numeratorValue == 0; }

        /// <summary>是否为整数（分母为 1）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInteger() const noexcept { return denominatorValue == 1; }

        /// <summary>符号：-1 / 0 / 1。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Sign() const noexcept
        {
            return numeratorValue < 0 ? -1 : (numeratorValue > 0 ? 1 : 0);
        }

        /// <summary>转成 double（可能损失精度）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double ToDouble() const noexcept
        {
            return static_cast<double>(numeratorValue) / static_cast<double>(denominatorValue);
        }

        /// <summary>取绝对值（对应 boost::abs）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational Abs() const noexcept
        {
            Rational result = *this;
            if (result.numeratorValue < 0)
            {
                result.numeratorValue = Signed(Magnitude(result.numeratorValue), false);
            }
            return result;
        }

        /// <summary>倒数；0 的倒数抛 DivideByZeroException。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational Reciprocal() const
        {
            if (numeratorValue == 0)
            {
                Runtime::ThrowHelpers::ThrowDivideByZero();
            }
            return Create(denominatorValue, numeratorValue);
        }

        /// <summary>向下取整。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Floor() const noexcept
        {
            const bool negative = numeratorValue < 0;
            const UnsignedType n = Magnitude(numeratorValue);
            const UnsignedType d = static_cast<UnsignedType>(denominatorValue);
            const UnsignedType quotient = static_cast<UnsignedType>(n / d);
            const UnsignedType remainder = static_cast<UnsignedType>(n % d);
            T result = Signed(quotient, negative);
            if (negative && remainder != 0) { --result; }
            return result;
        }

        /// <summary>向上取整。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Ceiling() const noexcept
        {
            const bool negative = numeratorValue < 0;
            const UnsignedType n = Magnitude(numeratorValue);
            const UnsignedType d = static_cast<UnsignedType>(denominatorValue);
            const UnsignedType quotient = static_cast<UnsignedType>(n / d);
            const UnsignedType remainder = static_cast<UnsignedType>(n % d);
            T result = Signed(quotient, negative);
            if (!negative && remainder != 0) { ++result; }
            return result;
        }

        /// <summary>向零取整。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Truncate() const noexcept
        {
            const UnsignedType n = Magnitude(numeratorValue);
            const UnsignedType d = static_cast<UnsignedType>(denominatorValue);
            return Signed(static_cast<UnsignedType>(n / d), numeratorValue < 0);
        }

        /// <summary>格式化成 "分子/分母"。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(static_cast<Int64>(numeratorValue));
            builder.Append('/');
            builder.Append(static_cast<Int64>(denominatorValue));
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational operator-() const noexcept
        {
            Rational result = *this;
            result.numeratorValue = Signed(Magnitude(numeratorValue), numeratorValue > 0);
            return result;
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational operator+() const noexcept { return *this; }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational operator+(const Rational& other) const
        {
            const UnsignedType common = Gcd(static_cast<UnsignedType>(denominatorValue),
                                           static_cast<UnsignedType>(other.denominatorValue));
            const T leftScale = static_cast<T>(other.denominatorValue / static_cast<T>(common));
            const T rightScale = denominatorValue / static_cast<T>(common);
            return Create(numeratorValue * leftScale + other.numeratorValue * rightScale,
                          denominatorValue * leftScale);
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational operator-(const Rational& other) const
        {
            return *this + (-other);
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational operator*(const Rational& other) const
        {
            return Create(numeratorValue * other.numeratorValue,
                          denominatorValue * other.denominatorValue);
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Rational operator/(const Rational& other) const
        {
            if (other.numeratorValue == 0)
            {
                Runtime::ThrowHelpers::ThrowDivideByZero();
            }
            return Create(numeratorValue * other.denominatorValue,
                          denominatorValue * other.numeratorValue);
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Rational& operator+=(const Rational& other) { return *this = *this + other; }
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Rational& operator-=(const Rational& other) { return *this = *this - other; }
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Rational& operator*=(const Rational& other) { return *this = *this * other; }
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Rational& operator/=(const Rational& other) { return *this = *this / other; }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator==(const Rational& other) const noexcept
        {
            return numeratorValue == other.numeratorValue &&
                   denominatorValue == other.denominatorValue;
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator!=(const Rational& other) const noexcept { return !(*this == other); }

        /// <summary>提供 <c>CompareTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 CompareTo(const Rational& other) const noexcept
        {
            const T left = numeratorValue * other.denominatorValue;
            const T right = other.numeratorValue * denominatorValue;
            return left < right ? -1 : (left > right ? 1 : 0);
        }

        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator<(const Rational& other) const noexcept { return CompareTo(other) < 0; }
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator>(const Rational& other) const noexcept { return CompareTo(other) > 0; }
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator<=(const Rational& other) const noexcept { return CompareTo(other) <= 0; }
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator>=(const Rational& other) const noexcept { return CompareTo(other) >= 0; }
    };

    template <typename T>
    /// <summary>Boost 风格的自由函数：取绝对值。</summary>
    /// <param name="value">待处理的有理数。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Rational<T> Abs(const Rational<T>& value) noexcept
    {
        return value.Abs();
    }
}  // namespace ASL::Mathematics

namespace ASL
{
    /// <summary>Rational&lt;T&gt; 的哈希特化（规范化后可安全按分量组合）。</summary>
    template <typename T>
    struct Hash<Mathematics::Rational<T>>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType operator()(const Mathematics::Rational<T>& value) const noexcept
        {
            return static_cast<SizeType>(Hashing::HashCombineAll(value.Numerator(), value.Denominator()));
        }
    };
}  // namespace ASL
