#pragma once

// ============================================================================
//  ASL/Mathematics/BigFloat.h
//  任意精度浮点数
//
//  表示法：  value = (-1)^sign × mantissa × 2^exponent
//    * mantissa 是非负大整数（不显式存小数点，小数点位置由 exponent 决定）
//    * 精度 = mantissa 允许的有效位数；每次运算后按“四舍五入”裁剪到精度
//
//  提供两个版本：
//   1) BigFloat                 —— 动态精度版：精度可在运行时用 SetPrecision 调整
//   2) FixedBigFloat<Bits>      —— 精度写在模板参数里的定长版
//
//  精度以“比特”为单位：Precision 位二进制 ≈ 0.30103 × Precision 位十进制。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../String.h"
#include "BigInt.h"
#include "NumericTypes.h"

#include <cmath>
#include <string>

namespace ASL::Mathematics
{
    /// <summary>默认精度（比特）</summary>
    inline constexpr SizeType DefaultFloatPrecision = 256;

    // ========================================================================
    //  BigFloat —— 动态精度
    // ========================================================================
    /// <summary>类型 <c>BigFloat</c>：职责与用法见下列公开成员。</summary>
    class BigFloat final
    {
    private:
        BigInt mantissa;      // 非负
        Int64 exponent;       // 二进制指数
        bool negative;        // 符号（零恒为 false）
        SizeType precision;       // 有效位数（比特）

        /// <summary>提供 <c>Canonicalize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Canonicalize()
        {
            if (mantissa.IsZero())
            {
                negative = false;
                exponent = 0;
                return;
            }

            // 规整化：去掉尾部的 0 比特，让 mantissa 尽量短（指数相应增大）
            int guard = 0;
            while (mantissa.IsEven() && guard < 4096)
            {
                mantissa = mantissa >> 1;
                ++exponent;
                ++guard;
            }
            RoundToPrecision();
        }

        /// <summary>按当前精度四舍五入裁剪尾数</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void RoundToPrecision()
        {
            if (mantissa.IsZero() || precision == 0)
            {
                return;
            }

            SizeType bits = mantissa.BitLength();
            if (bits <= precision)
            {
                return;
            }

            SizeType drop = bits - precision;
            BigInt rounded = mantissa >> drop;

            // 四舍五入：被丢掉部分的最高位为 1 则进位
            if (drop > 0 && mantissa.GetBit(drop - 1))
            {
                rounded = rounded + BigInt(1);
            }

            mantissa = rounded;
            exponent += static_cast<Int64>(drop);

            // 进位可能使位数多出一位
            if (mantissa.BitLength() > precision)
            {
                mantissa = mantissa >> 1;
                exponent += 1;
            }
        }

        /// <summary>由整数尾数、指数、符号直接组装（跳过精度裁剪）</summary>
        /// <param name="mantissaValue">其类型与用途由方法签名决定。</param>
        /// <param name="exponentValue">其类型与用途由方法签名决定。</param>
        /// <param name="isNegative">其类型与用途由方法签名决定。</param>
        /// <param name="precisionValue">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        BigFloat(BigInt mantissaValue, Int64 exponentValue, bool isNegative, SizeType precisionValue) noexcept
            : mantissa(std::move(mantissaValue))
            , exponent(exponentValue)
            , negative(isNegative)
            , precision(precisionValue)
        {
            if (mantissa.IsZero())
            {
                negative = false;
                exponent = 0;
            }
        }

    public:
        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>提供 <c>BigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BigFloat()
            : mantissa()
            , exponent(0)
            , negative(false)
            , precision(DefaultFloatPrecision)
        {}

        /// <summary>提供 <c>BigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="precisionBits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BigFloat(SizeType precisionBits)
            : mantissa()
            , exponent(0)
            , negative(false)
            , precision(precisionBits == 0 ? DefaultFloatPrecision : precisionBits)
        {}

        /// <summary>提供 <c>BigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BigFloat(int value)
            : mantissa()
            , exponent(0)
            , negative(value < 0)
            , precision(DefaultFloatPrecision)
        {
            UInt64 magnitudeValue = value < 0 ? (0ULL - static_cast<UInt64>(value)) : static_cast<UInt64>(value);
            mantissa = BigInt(magnitudeValue);
            Canonicalize();
        }

        /// <summary>提供 <c>BigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BigFloat(Int64 value)
            : mantissa()
            , exponent(0)
            , negative(value < 0)
            , precision(DefaultFloatPrecision)
        {
            UInt64 magnitudeValue = value < 0 ? (0ULL - static_cast<UInt64>(value)) : static_cast<UInt64>(value);
            mantissa = BigInt(magnitudeValue);
            Canonicalize();
        }

        /// <summary>提供 <c>BigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BigFloat(double value)
            : mantissa()
            , exponent(0)
            , negative(std::signbit(value))
            , precision(DefaultFloatPrecision)
        {
            if (value == 0.0 || std::isnan(value) || std::isinf(value))
            {
                mantissa = BigInt();
                negative = false;
                exponent = 0;
                return;
            }

            int binaryExponent = 0;
            double fraction = std::frexp(std::fabs(value), &binaryExponent);   // fraction ∈ [0.5, 1)

            // 取 53 位尾数（double 的全部有效位）
            UInt64 bits = static_cast<UInt64>(std::ldexp(fraction, 53));
            mantissa = BigInt(bits);
            exponent = static_cast<Int64>(binaryExponent) - 53;
            Canonicalize();
        }

        /// <summary>提供 <c>BigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BigFloat(const BigInt& value)
            : mantissa(value.Abs())
            , exponent(0)
            , negative(value.Sign() < 0)
            , precision(DefaultFloatPrecision)
        {
            Canonicalize();
        }

        /// <summary>由十进制 / 科学计数法字符串构造（如 "3.14159"、"-1.25e10"）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BigFloat(const char* text)
            : mantissa()
            , exponent(0)
            , negative(false)
            , precision(DefaultFloatPrecision)
        {
            Parse(text, *this);
        }

        // --------------------------------------------------------------------
        // 解析
        // --------------------------------------------------------------------
        /// <summary>解析十进制字符串；支持 可选符号、小数点、e/E 指数</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Parse(const char* text, BigFloat& out)
        {
            out.mantissa = BigInt();
            out.negative = false;
            out.exponent = 0;

            if (text == nullptr)
            {
                return false;
            }

            SizeType index = 0;
            bool isNegative = false;
            if (text[0] == '-')
            {
                isNegative = true;
                index = 1;
            }
            else if (text[0] == '+')
            {
                index = 1;
            }

            // 整数部分
            Collections::List<char> integerDigits;
            while (text[index] >= '0' && text[index] <= '9')
            {
                integerDigits.PushBack(text[index]);
                ++index;
            }

            // 小数部分
            Collections::List<char> fractionDigits;
            if (text[index] == '.')
            {
                ++index;
                while (text[index] >= '0' && text[index] <= '9')
                {
                    fractionDigits.PushBack(text[index]);
                    ++index;
                }
            }

            if (integerDigits.IsEmpty() && fractionDigits.IsEmpty())
            {
                return false;
            }

            // 合并成一个整数：digits = intPart ++ fracPart
            Collections::List<char> allDigits;
            for (SizeType i = 0; i < integerDigits.Count(); ++i)
            {
                allDigits.PushBack(integerDigits[i]);
            }
            for (SizeType i = 0; i < fractionDigits.Count(); ++i)
            {
                allDigits.PushBack(fractionDigits[i]);
            }

            BigInt digits;
            BigInt::Parse(String(allDigits.Data(), allDigits.Count()), digits);

            Int64 scale = -static_cast<Int64>(fractionDigits.Count());   // × 10^scale

            // 十进制指数（e 记数法）
            if (text[index] == 'e' || text[index] == 'E')
            {
                ++index;
                bool exponentNegative = false;
                if (text[index] == '-')
                {
                    exponentNegative = true;
                    ++index;
                }
                else if (text[index] == '+')
                {
                    ++index;
                }
                Int64 decimalExponent = 0;
                bool hasExponent = false;
                bool exponentOverflow = false;
                while (text[index] >= '0' && text[index] <= '9')
                {
                    // 指数来自不可信文本：Int64 累积溢出是 UB，且超大指数会让
                    // 后续 BigInt::Power 申请天文数字的内存。钳制到 ±65535
                    //（远超任何实际用途），超限直接拒绝解析。
                    if (decimalExponent > 6553)
                    {
                        exponentOverflow = true;
                    }
                    decimalExponent = decimalExponent * 10 + (text[index] - '0');
                    ++index;
                    hasExponent = true;
                }
                if (!hasExponent || exponentOverflow || decimalExponent > 65535)
                {
                    return false;
                }
                scale += exponentNegative ? -decimalExponent : decimalExponent;
            }

            if (digits.IsZero())
            {
                return true;
            }

            // 目标：value = digits × 10^scale
            // 为了保住 precision 位有效数字，先把 digits 放大到足够多位
            SizeType currentBits = digits.BitLength();
            SizeType targetBits = out.precision + 32;
            Int64 extraBits = static_cast<Int64>(targetBits) - static_cast<Int64>(currentBits);
            if (extraBits < 0)
            {
                extraBits = 0;
            }
            BigInt scaled = digits << static_cast<SizeType>(extraBits);

            if (scale >= 0)
            {
                BigInt factor = BigInt::Power(BigInt(10), static_cast<UInt32>(scale));
                out.mantissa = scaled.Multiply(factor);
                out.exponent = -extraBits;
            }
            else
            {
                BigInt factor = BigInt::Power(BigInt(10), static_cast<UInt32>(-scale));
                out.mantissa = scaled.Divide(factor);
                out.exponent = -extraBits;
            }

            out.negative = isNegative;
            out.Canonicalize();
            return true;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static BigFloat Parse(const char* text)
        {
            BigFloat result;
            Parse(text, result);
            return result;
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Precision</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Precision() const noexcept
        {
            return precision;
        }

        /// <summary>调整精度（会立即按新精度裁剪尾数）</summary>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPrecision(SizeType bits)
        {
            precision = (bits == 0) ? DefaultFloatPrecision : bits;
            RoundToPrecision();
        }

        /// <summary>提供 <c>Exponent</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Exponent() const noexcept
        {
            return exponent;
        }

        /// <summary>提供 <c>Mantissa</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const BigInt& Mantissa() const noexcept
        {
            return mantissa;
        }

        /// <summary>提供 <c>Sign</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int Sign() const noexcept
        {
            if (mantissa.IsZero())
            {
                return 0;
            }
            return negative ? -1 : 1;
        }

        /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsZero() const noexcept
        {
            return mantissa.IsZero();
        }

        /// <summary>floor(log2(|value|))，零返回 0</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] Int64 BinaryExponent() const noexcept
        {
            if (IsZero())
            {
                return 0;
            }
            return static_cast<Int64>(mantissa.BitLength()) + exponent - 1;
        }

        // --------------------------------------------------------------------
        // 一元运算
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Abs</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Abs() const
        {
            BigFloat result = *this;
            result.negative = false;
            return result;
        }

        /// <summary>提供 <c>Negate</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Negate() const
        {
            BigFloat result = *this;
            if (!result.IsZero())
            {
                result.negative = !result.negative;
            }
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigFloat operator-() const
        {
            return Negate();
        }

        // --------------------------------------------------------------------
        // 加减乘除
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Add(const BigFloat& other) const
        {
            if (IsZero())
            {
                return other;
            }
            if (other.IsZero())
            {
                return *this;
            }

            SizeType workingPrecision = (precision > other.precision) ? precision : other.precision;

            // 对齐到较小的指数
            Int64 aligned = (exponent < other.exponent) ? exponent : other.exponent;
            Int64 shiftLeft = exponent - aligned;
            Int64 shiftRight = other.exponent - aligned;

            BigInt firstMantissa = mantissa;
            BigInt secondMantissa = other.mantissa;

            if (shiftLeft > 0)
            {
                firstMantissa = firstMantissa << static_cast<SizeType>(shiftLeft);
            }
            if (shiftRight > 0)
            {
                secondMantissa = secondMantissa << static_cast<SizeType>(shiftRight);
            }

            BigInt resultMantissa;
            bool resultNegative;

            if (negative == other.negative)
            {
                resultMantissa = firstMantissa + secondMantissa;
                resultNegative = negative;
            }
            else
            {
                int comparison = BigInt::Compare(firstMantissa, secondMantissa);
                if (comparison == 0)
                {
                    return BigFloat(workingPrecision);
                }
                if (comparison > 0)
                {
                    resultMantissa = firstMantissa - secondMantissa;
                    resultNegative = negative;
                }
                else
                {
                    resultMantissa = secondMantissa - firstMantissa;
                    resultNegative = other.negative;
                }
            }

            BigFloat result(resultMantissa, aligned, resultNegative, workingPrecision);
            result.Canonicalize();
            return result;
        }

        /// <summary>提供 <c>Subtract</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Subtract(const BigFloat& other) const
        {
            return Add(other.Negate());
        }

        /// <summary>提供 <c>Multiply</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Multiply(const BigFloat& other) const
        {
            if (IsZero() || other.IsZero())
            {
                return BigFloat((precision > other.precision) ? precision : other.precision);
            }

            SizeType workingPrecision = (precision > other.precision) ? precision : other.precision;
            BigInt resultMantissa = mantissa.Multiply(other.mantissa);

            BigFloat result(resultMantissa, exponent + other.exponent,
                            negative != other.negative, workingPrecision);
            result.Canonicalize();
            return result;
        }

        /// <summary>除法；除零返回 0</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Divide(const BigFloat& other) const
        {
            SizeType workingPrecision = (precision > other.precision) ? precision : other.precision;

            if (other.IsZero() || IsZero())
            {
                return BigFloat(workingPrecision);
            }

            // 让被除数的位数比除数多出 (precision + 2) 位，保证商的精度
            Int64 shift = static_cast<Int64>(workingPrecision + 2) +
                          static_cast<Int64>(other.mantissa.BitLength()) -
                          static_cast<Int64>(mantissa.BitLength());
            if (shift < 0)
            {
                shift = 0;
            }

            BigInt dividend = mantissa << static_cast<SizeType>(shift);
            BigInt quotient = dividend.Divide(other.mantissa);

            BigFloat result(quotient, exponent - other.exponent - shift,
                            negative != other.negative, workingPrecision);
            result.Canonicalize();
            return result;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigFloat operator+(const BigFloat& other) const { return Add(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigFloat operator-(const BigFloat& other) const { return Subtract(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigFloat operator*(const BigFloat& other) const { return Multiply(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] BigFloat operator/(const BigFloat& other) const { return Divide(other); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigFloat& operator+=(const BigFloat& other) { *this = Add(other); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigFloat& operator-=(const BigFloat& other) { *this = Subtract(other); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigFloat& operator*=(const BigFloat& other) { *this = Multiply(other); return *this; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BigFloat& operator/=(const BigFloat& other) { *this = Divide(other); return *this; }

        // --------------------------------------------------------------------
        // 数学函数
        // --------------------------------------------------------------------

        /// <summary>平方根（牛顿迭代的整数版，精确到当前精度）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat SquareRoot() const
        {
            if (Sign() < 0)
            {
                return BigFloat(precision);
            }
            if (IsZero())
            {
                return BigFloat(precision);
            }

            // 把指数调整为偶数：value = m × 2^e = (m×2) × 2^(e-1)
            BigInt adjusted = mantissa;
            Int64 adjustedExponent = exponent;
            if ((adjustedExponent % 2) != 0)
            {
                adjusted = adjusted << 1;
                --adjustedExponent;
            }

            // 为了保留 precision 位有效数字，先放大 2×precision 位
            SizeType extra = precision * 2 + 16;
            BigInt scaled = adjusted << extra;

            BigInt root;
            bool sqrtOk = BigInt::TrySquareRoot(scaled, root);
            if (!sqrtOk)
            {
                root = BigInt();
            }

            BigFloat result(root, (adjustedExponent - static_cast<Int64>(extra)) / 2, false, precision);
            result.Canonicalize();
            return result;
        }

        /// <summary>整数次幂（快速幂）</summary>
        /// <param name="exponentValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Power(UInt32 exponentValue) const
        {
            BigFloat result(1);
            result.SetPrecision(precision);
            BigFloat current = *this;

            while (exponentValue > 0)
            {
                if ((exponentValue & 1U) != 0)
                {
                    result = result.Multiply(current);
                }
                current = current.Multiply(current);
                exponentValue >>= 1;
            }
            return result;
        }

        /// <summary>向下取整为 BigInt</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigInt Floor() const
        {
            if (IsZero())
            {
                return BigInt();
            }
            BigInt magnitude;
            if (exponent >= 0)
            {
                magnitude = mantissa << static_cast<SizeType>(exponent);
            }
            else
            {
                SizeType drop = static_cast<SizeType>(-exponent);
                magnitude = mantissa >> drop;
            }
            return negative ? magnitude.Negate() : magnitude;
        }

        /// <summary>转为 double（超出范围时返回 ±inf）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double ToDouble() const
        {
            if (IsZero())
            {
                return 0.0;
            }

            // 取最高 53 位
            SizeType bits = mantissa.BitLength();
            BigInt top = mantissa;
            Int64 adjustedExponent = exponent;
            if (bits > 53)
            {
                SizeType drop = bits - 53;
                top = mantissa >> drop;
                adjustedExponent += static_cast<Int64>(drop);
            }

            UInt64 value = top.ToUInt64Truncated();
            if (adjustedExponent > 5000)
            {
                return negative ? -INFINITY : INFINITY;
            }
            if (adjustedExponent < -5000)
            {
                return 0.0;
            }
            double result = std::ldexp(static_cast<double>(value), static_cast<int>(adjustedExponent));
            return negative ? -result : result;
        }

        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Compare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="lhs">其类型与用途由方法签名决定。</param>
        /// <param name="rhs">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int Compare(const BigFloat& lhs, const BigFloat& rhs)
        {
            if (lhs.IsZero() && rhs.IsZero())
            {
                return 0;
            }
            if (lhs.IsZero())
            {
                return rhs.Sign() > 0 ? -1 : 1;
            }
            if (rhs.IsZero())
            {
                return lhs.Sign() > 0 ? 1 : -1;
            }
            if (lhs.negative != rhs.negative)
            {
                return lhs.negative ? -1 : 1;
            }

            // 先比二进制指数（量级）
            if (lhs.BinaryExponent() != rhs.BinaryExponent())
            {
                bool lhsLarger = lhs.BinaryExponent() > rhs.BinaryExponent();
                return lhs.negative ? (lhsLarger ? -1 : 1) : (lhsLarger ? 1 : -1);
            }

            // 量级相同：对齐指数后比较尾数
            Int64 aligned = (lhs.exponent < rhs.exponent) ? lhs.exponent : rhs.exponent;
            BigInt first = lhs.exponent > aligned ? (lhs.mantissa << static_cast<SizeType>(lhs.exponent - aligned)) : lhs.mantissa;
            BigInt second = rhs.exponent > aligned ? (rhs.mantissa << static_cast<SizeType>(rhs.exponent - aligned)) : rhs.mantissa;

            int comparison = BigInt::Compare(first, second);
            return lhs.negative ? -comparison : comparison;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const BigFloat& other) const
        {
            return Compare(*this, other) == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const BigFloat& other) const
        {
            return Compare(*this, other) != 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const BigFloat& other) const
        {
            return Compare(*this, other) < 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<=(const BigFloat& other) const
        {
            return Compare(*this, other) <= 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>(const BigFloat& other) const
        {
            return Compare(*this, other) > 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>=(const BigFloat& other) const
        {
            return Compare(*this, other) >= 0;
        }

        // --------------------------------------------------------------------
        // 字符串
        // --------------------------------------------------------------------

        /// <summary>
        /// 十进制表示。decimalDigits == 0 时按精度自动决定有效位数。
        /// 量级过大 / 过小时自动切换为科学计数法（d.dddd e±n）。
        /// 十进制文本。
        /// decimalDigits == 0 表示按当前精度自动选择位数；
        /// 小数部分末尾的 0 会被裁掉（0.5 输出 "0.5"）。
        /// </summary>
        /// <param name="decimalDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToString(SizeType decimalDigits = 0) const
        {
            if (IsZero())
            {
                return String("0");
            }

            SizeType digits = decimalDigits;
            if (digits == 0)
            {
                // 0.30103 ≈ log10(2)
                digits = static_cast<SizeType>((precision * 30103) / 100000) + 1;
            }

            // value = mantissa × 2^exponent
            // 计算 N = round(|value| × 10^digits)
            BigInt numerator = mantissa;
            BigInt denominator = BigInt(1);

            if (exponent > 0)
            {
                numerator = numerator << static_cast<SizeType>(exponent);
            }
            else if (exponent < 0)
            {
                denominator = BigInt(1) << static_cast<SizeType>(-exponent);
            }

            BigInt scaleFactor = BigInt::Power(BigInt(10), static_cast<UInt32>(digits));
            BigInt quotient;
            BigInt remainder;
            BigInt::DivRem(numerator.Multiply(scaleFactor), denominator, quotient, remainder);

            // 四舍五入：余数 ≥ 除数的一半时进位（否则会系统性低估末位）
            if ((remainder << 1) >= denominator)
            {
                quotient = quotient + BigInt(1);
            }
            BigInt scaled = quotient;

            String digitText = scaled.ToString();
            // 小数部分至少要有 digits 位，不足时在高位补 0
            while (digitText.Length() < digits)
            {
                digitText = String("0") + digitText;
            }

            // 十进制指数
            Int64 decimalExponent = static_cast<Int64>(digitText.Length()) - static_cast<Int64>(digits) - 1;

            bool useScientific = (decimalExponent > 24) || (decimalExponent < -12);

            StringBuilder builder;
            if (negative)
            {
                builder.Append('-');
            }

            if (!useScientific)
            {
                SizeType splitIndex = static_cast<SizeType>(decimalExponent + 1);
                if (decimalExponent < 0)
                {
                    builder.Append('0');
                    builder.Append('.');
                    for (Int64 i = 0; i < -decimalExponent - 1; ++i)
                    {
                        builder.Append('0');
                    }
                    AppendFraction(builder, digitText, digits);
                }
                else
                {
                    for (SizeType i = 0; i < digitText.Length(); ++i)
                    {
                        if (i == splitIndex)
                        {
                            builder.Append('.');
                        }
                        builder.Append(digitText[i]);
                    }
                }
                // 去掉小数部分末尾多余的 0（两种情况都要做）
                TrimTrailingZeros(builder, digits);
                return builder.ToStringMove();
            }

            // 科学计数法：d.ddddd e±X
            builder.Append(digitText[0]);
            if (digitText.Length() > 1)
            {
                builder.Append('.');
                for (SizeType i = 1; i < digitText.Length(); ++i)
                {
                    builder.Append(digitText[i]);
                }
                // 科学计数法下小数部分长度是 digitText.Length() - 1，不是 digits
                TrimTrailingZeros(builder, digitText.Length() - 1);
            }
            builder.Append('e');
            builder.Append(static_cast<Int64>(decimalExponent));
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>ToStdString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="decimalDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] std::string ToStdString(SizeType decimalDigits = 0) const
        {
            return ToString(decimalDigits).ToStdString();
        }

    private:
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="digits">其类型与用途由方法签名决定。</param>
        /// <param name="fractionDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendFraction(StringBuilder& builder, const String& digits, SizeType fractionDigits)
        {
            SizeType start = digits.Length() - fractionDigits;
            for (SizeType i = start; i < digits.Length(); ++i)
            {
                builder.Append(digits[i]);
            }
        }

        /// <summary>去掉小数部分末尾多余的 0；若小数全为 0，则连小数点一起去掉</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="fractionDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void TrimTrailingZeros(StringBuilder& builder, SizeType fractionDigits)
        {
            String text = builder.ToString();
            SizeType length = text.Length();
            if (length == 0)
            {
                return;
            }

            // 小数部分起始下标（小数点位于 fractionStart - 1）
            SizeType fractionStart = (length > fractionDigits) ? (length - fractionDigits) : 0;
            if (fractionStart == 0)
            {
                return;
            }

            SizeType end = length;
            while (end > fractionStart && text[end - 1] == '0')
            {
                --end;
            }
            if (end == fractionStart)
            {
                --end;   // 小数部分全为 0：连 '.' 一起删除
            }
            if (end < length)
            {
                builder.Remove(end, length - end);
            }
        }
    };

    // ========================================================================
    //  FixedBigFloat<Bits> —— 精度写在模板参数里的定长版
    //
    //  与 BigFloat 的唯一区别：精度不可在运行时更改（Bits 即有效位数）。
    //  这样编译器可以把精度作为常量内联，避免每次运算读取成员。
    // ========================================================================
    template <SizeType Bits>
    /// <summary>类型 <c>FixedBigFloat</c>：职责与用法见下列公开成员。</summary>
    class FixedBigFloat
    {
        static_assert(Bits > 0, "Precision bits must be greater than zero.");

    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        BigFloat value;

    public:
        /// <summary>保存 <c>PrecisionBits</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType PrecisionBits = Bits;

        /// <summary>提供 <c>FixedBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FixedBigFloat()
            : value(Bits)
        {}

        /// <summary>提供 <c>FixedBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="number">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FixedBigFloat(int number)
            : value(number)
        {
            value.SetPrecision(Bits);
        }

        /// <summary>提供 <c>FixedBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="number">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FixedBigFloat(Int64 number)
            : value(number)
        {
            value.SetPrecision(Bits);
        }

        /// <summary>提供 <c>FixedBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="number">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FixedBigFloat(double number)
            : value(number)
        {
            value.SetPrecision(Bits);
        }

        /// <summary>提供 <c>FixedBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="number">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FixedBigFloat(const BigInt& number)
            : value(number)
        {
            value.SetPrecision(Bits);
        }

        /// <summary>提供 <c>FixedBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FixedBigFloat(const char* text)
            : value(Bits)
        {
            BigFloat::Parse(text, value);
            value.SetPrecision(Bits);
        }

        /// <summary>提供 <c>FixedBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FixedBigFloat(const BigFloat& other)
            : value(other)
        {
            value.SetPrecision(Bits);
        }

        /// <summary>提供 <c>AsBigFloat</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const BigFloat& AsBigFloat() const noexcept
        {
            return value;
        }

        /// <summary>提供 <c>Precision</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr SizeType Precision() noexcept
        {
            return Bits;
        }

        /// <summary>提供 <c>Sign</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int Sign() const noexcept { return value.Sign(); }
        /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsZero() const noexcept { return value.IsZero(); }
        /// <summary>提供 <c>Abs</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Abs() const { return value.Abs(); }
        /// <summary>提供 <c>Negate</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat Negate() const { return value.Negate(); }
        /// <summary>提供 <c>SquareRoot</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigFloat SquareRoot() const { return value.SquareRoot(); }
        /// <summary>提供 <c>Floor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] BigInt Floor() const { return value.Floor(); }
        /// <summary>提供 <c>ToDouble</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] double ToDouble() const { return value.ToDouble(); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigFloat operator+(const FixedBigFloat& other) const
        {
            return FixedBigFloat(value.Add(other.value));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigFloat operator-(const FixedBigFloat& other) const
        {
            return FixedBigFloat(value.Subtract(other.value));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigFloat operator*(const FixedBigFloat& other) const
        {
            return FixedBigFloat(value.Multiply(other.value));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigFloat operator/(const FixedBigFloat& other) const
        {
            return FixedBigFloat(value.Divide(other.value));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] FixedBigFloat operator-() const
        {
            return FixedBigFloat(value.Negate());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const FixedBigFloat& other) const { return value == other.value; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const FixedBigFloat& other) const { return value != other.value; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const FixedBigFloat& other) const { return value < other.value; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<=(const FixedBigFloat& other) const { return value <= other.value; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>(const FixedBigFloat& other) const { return value > other.value; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>=(const FixedBigFloat& other) const { return value >= other.value; }

        /// <summary>
        /// 十进制文本。
        /// decimalDigits == 0 表示按当前精度自动选择位数；
        /// 小数部分末尾的 0 会被裁掉（0.5 输出 "0.5"）。
        /// </summary>
        /// <param name="decimalDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString(SizeType decimalDigits = 0) const
        {
            return value.ToString(decimalDigits);
        }

        /// <summary>提供 <c>ToStdString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="decimalDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] std::string ToStdString(SizeType decimalDigits = 0) const
        {
            return value.ToStdString(decimalDigits);
        }
    };

    // ------------------------------------------------------------------------
    // 常用别名
    // ------------------------------------------------------------------------
    /// <summary>别名 <c>Float128</c>：等价于声明中的目标类型。</summary>
    using Float128 = FixedBigFloat<128>;
    /// <summary>别名 <c>Float256</c>：等价于声明中的目标类型。</summary>
    using Float256 = FixedBigFloat<256>;
    /// <summary>别名 <c>Float512</c>：等价于声明中的目标类型。</summary>
    using Float512 = FixedBigFloat<512>;

}  // namespace ASL::Mathematics
