#pragma once

#include "BigInt.h"
#include "../String.h"
#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>

namespace ASL::Mathematics
{
    // ============================================================================
    // BigFloat：动态位宽的大浮点数（符号 + 动态 BigInt 尾数 + BigInt 指数）
    // 表示：(-1)^sign * mantissa * 2^(exponent - mantissaBitLength)
    // ============================================================================

    class BigFloat
    {
    private:
        BigInt mantissa;
        BigInt exponent;
        bool isNegative;
        size_t mantissaBits;

        static int64_t ToInt64(const BigInt& e)
        {
            if (e.IsNegative())
            {
                BigInt abs = -e;
                return -static_cast<int64_t>(abs.ToLowUInt64());
            }
            return static_cast<int64_t>(e.ToLowUInt64());
        }

        static BigInt FromInt64(int64_t v)
        {
            return BigInt(v);
        }

        static size_t GetShift(const BigInt& a, const BigInt& b)
        {
            int64_t diff = ToInt64(a) - ToInt64(b);
            if (diff < 0)
            {
                diff = -diff;
            }
            if (diff >= static_cast<int64_t>(mantissaBits + 64))
            {
                return mantissaBits + 64;
            }
            return static_cast<size_t>(diff);
        }

        static bool AbsGreater(const BigFloat& a, const BigFloat& b)
        {
            if (a.mantissa.IsZero())
            {
                return false;
            }
            if (b.mantissa.IsZero())
            {
                return true;
            }
            int64_t ea = ToInt64(a.exponent);
            int64_t eb = ToInt64(b.exponent);
            if (ea != eb)
            {
                return ea > eb;
            }
            return a.mantissa > b.mantissa;
        }

        void Normalize()
        {
            if (mantissa.IsZero())
            {
                exponent = FromInt64(0);
                return;
            }

            size_t msb = mantissa.BitLength();
            int64_t shift = static_cast<int64_t>(msb) - static_cast<int64_t>(mantissaBits);

            if (shift > 0)
            {
                mantissa = mantissa >> static_cast<size_t>(shift);
                exponent = exponent + FromInt64(shift);
            }
            else if (shift < 0)
            {
                mantissa = mantissa << static_cast<size_t>(-shift);
                exponent = exponent - FromInt64(-shift);
            }
        }

        static BigFloat AddAbsolute(const BigFloat& a, const BigFloat& b, bool resultSign)
        {
            const BigFloat* max = &a;
            const BigFloat* min = &b;
            if (ToInt64(a.exponent) < ToInt64(b.exponent))
            {
                max = &b;
                min = &a;
            }

            BigFloat res;
            res.isNegative = resultSign;
            res.exponent = max->exponent;
            res.mantissaBits = a.mantissaBits;

            size_t shift = GetShift(max->exponent, min->exponent);
            res.mantissa = max->mantissa + (min->mantissa >> shift);

            res.Normalize();
            return res;
        }

        static BigFloat SubAbsolute(const BigFloat& a, const BigFloat& b, bool signA)
        {
            bool aGreater = AbsGreater(a, b);
            const BigFloat& max = aGreater ? a : b;
            const BigFloat& min = aGreater ? b : a;

            BigFloat res;
            res.isNegative = aGreater ? signA : !signA;
            res.exponent = max.exponent;
            res.mantissaBits = a.mantissaBits;

            size_t shift = GetShift(max.exponent, min.exponent);
            res.mantissa = max.mantissa - (min.mantissa >> shift);

            res.Normalize();
            return res;
        }

    public:
        BigFloat() noexcept
            : mantissa(0)
            , exponent(0)
            , isNegative(false)
            , mantissaBits(128)
        {}

        explicit BigFloat(size_t mantissaBits) noexcept
            : mantissa(0)
            , exponent(0)
            , isNegative(false)
            , mantissaBits(mantissaBits == 0 ? 128 : mantissaBits)
        {}

        BigFloat(int64_t val, size_t mantissaBits = 128) noexcept
            : mantissa(val)
            , exponent(0)
            , isNegative(val < 0)
            , mantissaBits(mantissaBits == 0 ? 128 : mantissaBits)
        {}

        BigFloat(uint64_t val, size_t mantissaBits = 128) noexcept
            : mantissa(val)
            , exponent(0)
            , isNegative(false)
            , mantissaBits(mantissaBits == 0 ? 128 : mantissaBits)
        {}

        BigFloat(const BigFloat& other) noexcept
            : mantissa(other.mantissa)
            , exponent(other.exponent)
            , isNegative(other.isNegative)
            , mantissaBits(other.mantissaBits)
        {}

        BigFloat(BigFloat&& other) noexcept
            : mantissa(std::move(other.mantissa))
            , exponent(std::move(other.exponent))
            , isNegative(other.isNegative)
            , mantissaBits(other.mantissaBits)
        {}

        BigFloat& operator=(const BigFloat& other) noexcept
        {
            if (this != &other)
            {
                mantissa = other.mantissa;
                exponent = other.exponent;
                isNegative = other.isNegative;
                mantissaBits = other.mantissaBits;
            }
            return *this;
        }

        BigFloat& operator=(BigFloat&& other) noexcept
        {
            if (this != &other)
            {
                mantissa = std::move(other.mantissa);
                exponent = std::move(other.exponent);
                isNegative = other.isNegative;
                mantissaBits = other.mantissaBits;
            }
            return *this;
        }

        BigFloat operator+(const BigFloat& other) const
        {
            if (isNegative == other.isNegative)
            {
                return AddAbsolute(*this, other, isNegative);
            }
            return SubAbsolute(*this, other, isNegative);
        }

        BigFloat operator-(const BigFloat& other) const
        {
            if (isNegative != other.isNegative)
            {
                return AddAbsolute(*this, other, isNegative);
            }
            return SubAbsolute(*this, other, isNegative);
        }

        BigFloat operator*(const BigFloat& other) const
        {
            BigFloat result;
            result.isNegative = isNegative != other.isNegative;
            result.exponent = exponent + other.exponent;
            result.mantissaBits = mantissaBits;

            result.mantissa = mantissa * other.mantissa;
            result.mantissa = result.mantissa >> mantissaBits;

            result.Normalize();
            return result;
        }

        BigFloat operator/(const BigFloat& other) const
        {
            if (other.mantissa.IsZero())
            {
                return BigFloat();
            }

            BigFloat result;
            result.isNegative = isNegative != other.isNegative;
            result.exponent = exponent - other.exponent;
            result.mantissaBits = mantissaBits;

            BigInt dividend = mantissa << mantissaBits;
            BigInt divisor = other.mantissa;

            BigInt quotient;
            BigInt remainder;
            BigInt::DivMod(dividend, divisor, quotient, remainder);

            result.mantissa = quotient;
            result.Normalize();
            return result;
        }

        BigFloat operator-() const
        {
            BigFloat res = *this;
            res.isNegative = !res.isNegative;
            return res;
        }

        bool operator==(const BigFloat& other) const
        {
            return isNegative == other.isNegative && mantissa == other.mantissa && exponent == other.exponent;
        }

        bool operator!=(const BigFloat& other) const
        {
            return !(*this == other);
        }

        bool operator<(const BigFloat& other) const
        {
            if (isNegative != other.isNegative)
            {
                return isNegative;
            }
            if (mantissa.IsZero() && other.mantissa.IsZero())
            {
                return false;
            }
            if (isNegative)
            {
                return AbsGreater(*this, other);
            }
            return AbsGreater(other, *this);
        }

        bool operator>(const BigFloat& other) const
        {
            return other < *this;
        }

        bool operator<=(const BigFloat& other) const
        {
            return !(other < *this);
        }

        bool operator>=(const BigFloat& other) const
        {
            return !(*this < other);
        }

        bool IsZero() const
        {
            return mantissa.IsZero();
        }

        BigFloat Abs() const
        {
            BigFloat res = *this;
            res.isNegative = false;
            return res;
        }

        size_t MantissaBits() const noexcept
        {
            return mantissaBits;
        }

        static BigFloat FromDouble(double value, size_t mantissaBits = 128)
        {
            if (value == 0.0)
            {
                return BigFloat(0, mantissaBits);
            }

            uint64_t bits;
            std::memcpy(&bits, &value, sizeof(double));

            bool sign = (bits >> 63) & 1;
            int64_t rawExponent = static_cast<int64_t>((bits >> 52) & 0x7FF);
            uint64_t rawMantissa = bits & 0xFFFFFFFFFFFFFULL;

            BigFloat result(mantissaBits);
            result.isNegative = sign;

            if (rawExponent == 0)
            {
                result.exponent = FromInt64(-1022);
                result.mantissa = BigInt(rawMantissa);
            }
            else if (rawExponent == 0x7FF)
            {
                result.exponent = FromInt64(1024);
                result.mantissa = BigInt(0);
            }
            else
            {
                result.exponent = FromInt64(rawExponent - 1023);
                result.mantissa = BigInt(rawMantissa | (1ULL << 52));
            }

            result.Normalize();
            return result;
        }

        U8String ToString() const
        {
            if (mantissa.IsZero())
            {
                return U8String("0.0");
            }

            U8StringBuilder sb;
            if (isNegative)
            {
                sb.Append('-');
            }

            int64_t realExp = ToInt64(exponent) - static_cast<int64_t>(mantissaBits);

            if (realExp >= 0)
            {
                BigInt val = mantissa << static_cast<size_t>(realExp);
                std::string s = val.ToString();
                sb.Append(U8String(s.c_str()));
                sb.Append(".0");
            }
            else
            {
                size_t shift = static_cast<size_t>(-realExp);
                BigInt bigM = mantissa;

                BigInt integerPart = bigM >> shift;
                std::string is = integerPart.ToString();
                sb.Append(U8String(is.c_str()));
                sb.Append('.');

                BigInt mask = (BigInt(1) << shift) - BigInt(1);
                BigInt fracPart = bigM & mask;

                for (int i = 0; i < 20; ++i)
                {
                    fracPart = fracPart * BigInt(10);
                    BigInt digit = fracPart >> shift;
                    sb.Append(static_cast<char>('0' + digit.ToLowUInt64()));
                    fracPart = fracPart & mask;
                }
            }

            return sb.ToImmutableAndClear();
        }
    };

}  // namespace ASL::Mathematics