#pragma once
#include <type_traits>
#include "Integer.h"

namespace ASL::Mathematics
{
    template <size_t ExponentBits, size_t MantissaBits> struct Float final
    {
    private:
        // 尾数使用 MantissaBits + 1 (包含隐藏位)
        Integer<MantissaBits + 64> mantissa;
        // 指数使用补码存储
        Integer<ExponentBits> exponent;
        // 符号位
        bool isNegative;

    public:
        Float() : isNegative(false)
        {

        }
        // --- 拷贝构造 ---
        Float(const Float& other) : mantissa(other.mantissa), exponent(other.exponent), isNegative(other.isNegative)
        {

        }

        // --- 移动构造 ---
        // 对于 Integer<N> 这种静态位宽数组，移动语义等同于拷贝
        Float(Float&& other) noexcept : mantissa(std::move(other.mantissa)), exponent(std::move(other.exponent)), isNegative(other.isNegative)
        {

        }

        Float& operator=(const Float& other)
        {
            if (this != &other)
            {
                this->mantissa = other.mantissa;
                this->exponent = other.exponent;
                this->isNegative = other.isNegative;
            }
            return *this;
        }

        // --- 移动赋值 ---
        Float& operator=(Float&& other) noexcept
        {
            if (this != &other)
            {
                this->mantissa = std::move(other.mantissa);
                this->exponent = std::move(other.exponent);
                this->isNegative = other.isNegative;
            }
            return *this;
        }

        Float operator+(const Float& other) const
        {
            if (this->isNegative == other.isNegative)
            {
                // 符号相同：直接绝对值加法，保持原符号
                return AddAbsolute(*this, other, this->isNegative);
            }
            else
            {
                // 符号不同：转化为绝对值减法
                // a + (-b) => a - b
                return SubAbsolute(*this, other, this->isNegative);
            }
        }

        // --- 优化后的减法 ---
        Float operator-(const Float& other) const
        {
            if (this->isNegative != other.isNegative)
            {
                // 符号不同：a - (-b) => a + b
                return AddAbsolute(*this, other, this->isNegative);
            }
            else
            {
                // 符号相同：a - b => 绝对值减法
                return SubAbsolute(*this, other, this->isNegative);
            }
        }

        // --- 乘法逻辑 ---
        Float operator*(const Float& other) const
        {
            Float result;
            result.isNegative = this->isNegative != other.isNegative;
            // 指数相加
            result.exponent = this->exponent + other.exponent;

            // 尾数相乘：需要处理中间结果位宽翻倍
            // 逻辑：(M1 * M2) >> MantissaBits
            Integer<(MantissaBits + 32) * 2> fullM = this->mantissa.FullMultiply(other.mantissa);
            result.mantissa = Integer<MantissaBits + 1>::FromLarge(fullM >> MantissaBits);

            result.Normalize();
            return result;
        }

        // --- 除法运算 ---
        Float operator/(const Float& other) const
        {
            if (other.mantissa.IsZero())
            {
                // 此处应抛出异常或处理无穷大
                return Float();
            }

            Float result;
            result.isNegative = this->isNegative != other.isNegative;
            result.exponent = this->exponent - other.exponent;

            // 逻辑：(M1 << MantissaBits) / M2
            // 为了保持精度，我们需要将分子左移尾数位宽
            Integer<MantissaBits * 2 + 64> dividend = Integer<MantissaBits * 2 + 1>::FromLarge(this->mantissa) << MantissaBits;
            Integer<MantissaBits * 2 + 64> divisor = Integer<MantissaBits * 2 + 1>::FromLarge(other.mantissa);

            Integer<MantissaBits * 2 + 64> quotient;
            Integer<MantissaBits * 2 + 64> remainder;

            // 调用 Integer 库的长除法
            Integer<MantissaBits * 2 + 64>::Divide(dividend, divisor, quotient, remainder);

            result.mantissa = Integer<MantissaBits + 64>::FromLarge(quotient);
            result.Normalize();
            return result;
        }

        // --- 转换为字符串 ---
        ImmutableString<char> ToString() const
        {
            // 逻辑：M * 2^E 转化为十进制字符串
            // 这通常涉及大数幂运算
            return ToDecimalString();
        }
        static Float FromDouble(double value)
        {
            if (value == 0.0)
            {
                return Float();
            }

            // 1. 将 double 转换为位表示
            uint64_t bits;
            std::memcpy(&bits, &value, sizeof(double));

            // 2. 解析 IEEE 754 组件
            bool sign = (bits >> 63) & 1;
            int64_t rawExponent = (bits >> 52) & 0x7FF;
            uint64_t rawMantissa = bits & 0xFFFFFFFFFFFFFULL; // 52 bits

            Float result;
            result.isNegative = sign;

            if (rawExponent == 0)
            {
                // 处理非规格化数 (Denormal numbers)
                result.exponent = Integer<ExponentBits>(-1022);
                result.mantissa = Integer<MantissaBits + 64>(rawMantissa);
            }
            else if (rawExponent == 0x7FF)
            {
                // 处理无穷大或 NaN (在此简化为最大值)
                result.exponent = Integer<ExponentBits>(1024);
                result.mantissa = Integer<MantissaBits + 64>(0);
            }
            else
            {
                // 处理规格化数: 加上隐含的第 53 位 (1.0)
                result.exponent = Integer<ExponentBits>(rawExponent - 1023);
                result.mantissa = Integer<MantissaBits + 64>(rawMantissa | (1ULL << 52));
            }

            // 3. 对齐到自定义的 MantissaBits
            // 如果自定义尾数比 52 位长，则向左移位
            constexpr int64_t ieeeMantissaWidth = 52;
            if (MantissaBits > ieeeMantissaWidth)
            {
                result.mantissa = result.mantissa << (MantissaBits - ieeeMantissaWidth);
            }
            else if (MantissaBits < ieeeMantissaWidth)
            {
                result.mantissa = result.mantissa >> (ieeeMantissaWidth - MantissaBits);
            }

            // 调整指数：因为我们的 Float 定义中尾数被视为 1.xxxx * 2^E
            // 而上述解析直接保留了整数形态，所以不再额外偏移
            result.Normalize();
            return result;
        }
    private:
        // --- 核心规范化逻辑 ---
// 浮点数要求尾数的第一位必须为 1 (1.xxxx)
        void Normalize()
        {
            if (mantissa.IsZero())
            {
                exponent = Integer<ExponentBits>::FromInt64(0);
                return;
            }

            // 寻找最高位 1 的位置
            size_t msb = mantissa.GetLastSetBit();
            int64_t shift = static_cast<int64_t>(msb) - static_cast<int64_t>(MantissaBits);

            if (shift > 0)
            {
                mantissa = mantissa >> static_cast<size_t>(shift);
                exponent = exponent + Integer<ExponentBits>(shift);
            }
            else if (shift < 0)
            {
                mantissa = mantissa << static_cast<size_t>(-shift);
                exponent = exponent - Integer<ExponentBits>(-shift);
            }
        }
        // 内部静态辅助函数：处理 |a| + |b|
        static Float AddAbsolute(const Float& a, const Float& b, bool resultSign)
        {
            const Float* max = &a;
            const Float* min = &b;
            if (a.exponent < b.exponent)
            {
                max = &b;
                min = &a;
            }

            Float res;
            res.isNegative = resultSign;
            res.exponent = max->exponent;

            size_t shift = GetShift(max->exponent, min->exponent);
            // 直接运算，避免中间拷贝
            res.mantissa = max->mantissa + (min->mantissa >> shift);

            res.Normalize();
            return res;
        }

        // 内部静态辅助函数：处理 |a| - |b|
        static Float SubAbsolute(const Float& a, const Float& b, bool signA)
        {
            // 1. 比较绝对值大小，确定结果符号和减数顺序
            bool aGreater = AbsGreater(a, b);
            const Float& max = aGreater ? a : b;
            const Float& min = aGreater ? b : a;

            Float res;
            // 如果 |a| > |b|，符号随 a；否则符号随 b 的相反数
            res.isNegative = aGreater ? signA : !signA;
            res.exponent = max.exponent;

            size_t shift = GetShift(max.exponent, min.exponent);
            res.mantissa = max.mantissa - (min.mantissa >> shift);

            res.Normalize();
            return res;
        }

        // 逻辑：V = M * 2^(E - MantissaBits)
        ImmutableString<char> ToDecimalString() const
        {
            if (mantissa.IsZero())
            {
                return ImmutableString<char>("0.0");
            }

            // 1. 将浮点数转换为 整数部分 + 小数部分
            // 这一步需要高精度整数库支持大规模的 2^n 计算
            // 简单实现逻辑：使用 Integer<N> 模拟定点数大数
            StringBuilder sb;
            if (isNegative)
            {
                sb.Append('-');
            }

            // 获取真实的指数
            int64_t realExp = exponent.ToInt64() - static_cast<int64_t>(MantissaBits);

            if (realExp >= 0)
            {
                // 结果 = mantissa * 2^realExp，直接是整数
                Integer<MantissaBits + 1024> val = Integer<MantissaBits + 1024>::FromLarge(mantissa) << static_cast<size_t>(realExp);
                sb.Append(val.ToDecimalString());
                sb.Append(".0");
            }
            else
            {
                // 结果 = mantissa / 2^(-realExp)，产生小数
                // 需要缩放后再除法来获取十进制位
                size_t shift = static_cast<size_t>(-realExp);
                Integer<MantissaBits + 2048> bigM = Integer<MantissaBits + 2048>::FromLarge(mantissa);

                // 整数部分
                Integer<MantissaBits + 2048> integerPart = bigM >> shift;
                sb.Append(integerPart.ToDecimalString());
                sb.Append('.');

                // 小数部分：取出余数，重复乘以 10
                Integer<MantissaBits + 2048> mask = (Integer<MantissaBits + 2048>::FromUInt64(1) << shift) - Integer<MantissaBits + 2048>::FromUInt64(1);
                Integer<MantissaBits + 2048> fracPart = bigM & mask;

                for (int i = 0; i < 20; ++i) // 默认输出20位小数
                {
                    fracPart = fracPart * Integer<MantissaBits + 2048>::FromUInt64(10);
                    Integer<MantissaBits + 2048> digit = fracPart >> shift;
                    sb.Append(static_cast<char>('0' + digit.ToLowUInt64()));
                    fracPart = fracPart & mask;
                }
            }

            return sb.ToImmutableAndClear();
        }
    };
}
