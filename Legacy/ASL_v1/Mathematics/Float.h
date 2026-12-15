#pragma once

#include "Integer.h"
#include "../String.h"
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace ASL::Mathematics
{
    // ============================================================================
    // Float<ExponentBits, MantissaBits>：固定位宽的大浮点数
    // 表示：(-1)^sign * mantissa * 2^(exponent - MantissaBits)
    // ============================================================================

    template <size_t ExponentBits, size_t MantissaBits>
    class Float final
    {
    private:
        static_assert(ExponentBits >= 4 && MantissaBits >= 16, "ExponentBits and MantissaBits too small.");

        static constexpr size_t RoundedMantissa = ((MantissaBits + 64 + 63) / 64) * 64;
        static constexpr size_t RoundedExponent = ((ExponentBits + 63) / 64) * 64;

        Integer<RoundedMantissa> mantissa;
        Integer<RoundedExponent> exponent;
        bool isNegative;

        static int64_t ExponentToInt64(const Integer<ExponentBits>& e)
        {
            // 将补码指数转为 int64_t
            if (e.IsNegative())
            {
                Integer<ExponentBits> abs = -e;
                return -static_cast<int64_t>(abs.ToLowUInt64());
            }
            return static_cast<int64_t>(e.ToLowUInt64());
        }

        static Integer<ExponentBits> Int64ToExponent(int64_t v)
        {
            return Integer<ExponentBits>(v);
        }

        static size_t GetShift(const Integer<ExponentBits>& a, const Integer<ExponentBits>& b)
        {
            int64_t diff = ExponentToInt64(a) - ExponentToInt64(b);
            if (diff < 0)
            {
                diff = -diff;
            }
            if (diff >= static_cast<int64_t>(MantissaBits + 64))
            {
                return MantissaBits + 64;
            }
            return static_cast<size_t>(diff);
        }

        static bool AbsGreater(const Float& a, const Float& b)
        {
            if (a.mantissa.IsZero())
            {
                return false;
            }
            if (b.mantissa.IsZero())
            {
                return true;
            }
            int64_t ea = ExponentToInt64(a.exponent);
            int64_t eb = ExponentToInt64(b.exponent);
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
                exponent = Int64ToExponent(0);
                return;
            }

            size_t msb = mantissa.GetLastSetBit();
            int64_t shift = static_cast<int64_t>(msb) - static_cast<int64_t>(MantissaBits);

            if (shift > 0)
            {
                mantissa = mantissa >> static_cast<size_t>(shift);
                exponent = exponent + Int64ToExponent(shift);
            }
            else if (shift < 0)
            {
                mantissa = mantissa << static_cast<size_t>(-shift);
                exponent = exponent - Int64ToExponent(-shift);
            }
        }

        static Float AddAbsolute(const Float& a, const Float& b, bool resultSign)
        {
            const Float* max = &a;
            const Float* min = &b;
            if (ExponentToInt64(a.exponent) < ExponentToInt64(b.exponent))
            {
                max = &b;
                min = &a;
            }

            Float res;
            res.isNegative = resultSign;
            res.exponent = max->exponent;

            size_t shift = GetShift(max->exponent, min->exponent);
            res.mantissa = max->mantissa + (min->mantissa >> shift);

            res.Normalize();
            return res;
        }

        static Float SubAbsolute(const Float& a, const Float& b, bool signA)
        {
            bool aGreater = AbsGreater(a, b);
            const Float& max = aGreater ? a : b;
            const Float& min = aGreater ? b : a;

            Float res;
            res.isNegative = aGreater ? signA : !signA;
            res.exponent = max.exponent;

            size_t shift = GetShift(max.exponent, min.exponent);
            res.mantissa = max.mantissa - (min.mantissa >> shift);

            res.Normalize();
            return res;
        }

    public:
        Float() noexcept
            : isNegative(false)
        {}

        Float(const Float& other) noexcept
            : mantissa(other.mantissa)
            , exponent(other.exponent)
            , isNegative(other.isNegative)
        {}

        Float(Float&& other) noexcept
            : mantissa(std::move(other.mantissa))
            , exponent(std::move(other.exponent))
            , isNegative(other.isNegative)
        {}

        Float& operator=(const Float& other) noexcept
        {
            if (this != &other)
            {
                mantissa = other.mantissa;
                exponent = other.exponent;
                isNegative = other.isNegative;
            }
            return *this;
        }

        Float& operator=(Float&& other) noexcept
        {
            if (this != &other)
            {
                mantissa = std::move(other.mantissa);
                exponent = std::move(other.exponent);
                isNegative = other.isNegative;
            }
            return *this;
        }

        Float operator+(const Float& other) const
        {
            if (isNegative == other.isNegative)
            {
                return AddAbsolute(*this, other, isNegative);
            }
            return SubAbsolute(*this, other, isNegative);
        }

        Float operator-(const Float& other) const
        {
            if (isNegative != other.isNegative)
            {
                return AddAbsolute(*this, other, isNegative);
            }
            return SubAbsolute(*this, other, isNegative);
        }

        Float operator*(const Float& other) const
        {
            Float result;
            result.isNegative = isNegative != other.isNegative;
            result.exponent = exponent + other.exponent;

            constexpr size_t MWords = (MantissaBits + 64) / 64;
            constexpr size_t FullWords = 2 * MWords;
            uint64_t full[FullWords];
            mantissa.FullMultiply(other.mantissa, full);

            // 取 (full >> MantissaBits) 的低 MWords 个词
            size_t bitShift = MantissaBits % 64;
            size_t wordShift = MantissaBits / 64;
            uint64_t res[MWords];
            if (bitShift == 0)
            {
                for (size_t i = 0; i < MWords; ++i)
                {
                    res[i] = full[wordShift + i];
                }
            }
            else
            {
                for (size_t i = 0; i < MWords; ++i)
                {
                    uint64_t low = full[wordShift + i] >> bitShift;
                    uint64_t high = (wordShift + i + 1 < FullWords)
                        ? full[wordShift + i + 1] << (64 - bitShift)
                        : 0;
                    res[i] = low | high;
                }
            }
            for (size_t i = 0; i < MWords; ++i)
            {
                result.mantissa.Data()[i] = res[i];
            }

            result.Normalize();
            return result;
        }

        Float operator/(const Float& other) const
        {
            if (other.mantissa.IsZero())
            {
                return Float();
            }

            Float result;
            result.isNegative = isNegative != other.isNegative;
            result.exponent = exponent - other.exponent;

            constexpr size_t DivBits = MantissaBits * 2 + 128;
            Integer<DivBits> dividend = Integer<DivBits>::FromLarge(mantissa) << (MantissaBits + 64);
            Integer<DivBits> divisor = Integer<DivBits>::FromLarge(other.mantissa);

            Integer<DivBits> quotient;
            Integer<DivBits> remainder;
            Integer<DivBits>::DivMod(dividend, divisor, quotient, remainder);

            result.mantissa = Integer<MantissaBits + 64>::FromLarge(quotient);
            result.Normalize();
            return result;
        }

        Float operator-() const
        {
            Float res = *this;
            res.isNegative = !res.isNegative;
            return res;
        }

        bool operator==(const Float& other) const
        {
            return isNegative == other.isNegative && mantissa == other.mantissa && exponent == other.exponent;
        }

        bool operator!=(const Float& other) const
        {
            return !(*this == other);
        }

        bool operator<(const Float& other) const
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

        bool operator>(const Float& other) const
        {
            return other < *this;
        }

        bool operator<=(const Float& other) const
        {
            return !(*this > other);
        }

        bool operator>=(const Float& other) const
        {
            return !(*this < other);
        }

        bool IsZero() const
        {
            return mantissa.IsZero();
        }

        Float Abs() const
        {
            Float res = *this;
            res.isNegative = false;
            return res;
        }

        static Float FromDouble(double value)
        {
            if (value == 0.0)
            {
                return Float();
            }

            uint64_t bits;
            std::memcpy(&bits, &value, sizeof(double));

            bool sign = (bits >> 63) & 1;
            int64_t rawExponent = static_cast<int64_t>((bits >> 52) & 0x7FF);
            uint64_t rawMantissa = bits & 0xFFFFFFFFFFFFFULL;

            Float result;
            result.isNegative = sign;

            if (rawExponent == 0)
            {
                result.exponent = Int64ToExponent(-1022);
                result.mantissa = Integer<MantissaBits + 64>(rawMantissa);
            }
            else if (rawExponent == 0x7FF)
            {
                result.exponent = Int64ToExponent(1024);
                result.mantissa = Integer<MantissaBits + 64>(0);
            }
            else
            {
                result.exponent = Int64ToExponent(rawExponent - 1023);
                result.mantissa = Integer<MantissaBits + 64>(rawMantissa | (1ULL << 52));
            }

            constexpr int64_t ieeeMantissaWidth = 52;
            if (MantissaBits > ieeeMantissaWidth)
            {
                result.mantissa = result.mantissa << static_cast<size_t>(MantissaBits - ieeeMantissaWidth);
            }
            else if (MantissaBits < ieeeMantissaWidth)
            {
                result.mantissa = result.mantissa >> static_cast<size_t>(ieeeMantissaWidth - MantissaBits);
            }

            result.Normalize();
            return result;
        }

        double ToDouble() const
        {
            if (mantissa.IsZero())
            {
                return 0.0;
            }

            int64_t realExp = ExponentToInt64(exponent) - static_cast<int64_t>(MantissaBits);
            uint64_t mant = mantissa.ToLowUInt64();
            bool sign = isNegative;

            if (realExp > 1023)
            {
                return sign ? -std::numeric_limits<double>::infinity()
                            : std::numeric_limits<double>::infinity();
            }
            if (realExp < -1074)
            {
                return sign ? -0.0 : 0.0;
            }

            uint64_t bits;
            if (realExp >= -1022)
            {
                int64_t shift = 52 - static_cast<int64_t>(MantissaBits);
                uint64_t m = mant;
                if (shift > 0)
                {
                    m = mant << static_cast<size_t>(shift);
                }
                else if (shift < 0)
                {
                    m = mant >> static_cast<size_t>(-shift);
                }
                bits = (static_cast<uint64_t>(sign) << 63)
                    | (static_cast<uint64_t>(realExp + 1023) << 52)
                    | (m & 0xFFFFFFFFFFFFFULL);
            }
            else
            {
                int64_t shift = -1022 - realExp + 52 - static_cast<int64_t>(MantissaBits);
                uint64_t m = shift < 64 ? (mant >> static_cast<size_t>(shift)) : 0;
                bits = (static_cast<uint64_t>(sign) << 63) | (m & 0xFFFFFFFFFFFFFULL);
            }

            double value;
            std::memcpy(&value, &bits, sizeof(double));
            return value;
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

            int64_t realExp = ExponentToInt64(exponent) - static_cast<int64_t>(MantissaBits);

            if (realExp >= 0)
            {
                Integer<MantissaBits + 1024> val = Integer<MantissaBits + 1024>::FromLarge(mantissa)
                    << static_cast<size_t>(realExp);
                sb.Append(val.ToString().c_str());
                sb.Append(".0");
            }
            else
            {
                size_t shift = static_cast<size_t>(-realExp);
                Integer<MantissaBits + 2048> bigM = Integer<MantissaBits + 2048>::FromLarge(mantissa);

                Integer<MantissaBits + 2048> integerPart = bigM >> shift;
                sb.Append(integerPart.ToString().c_str());
                sb.Append('.');

                Integer<MantissaBits + 2048> mask =
                    (Integer<MantissaBits + 2048>::FromUInt64(1) << shift)
                    - Integer<MantissaBits + 2048>::FromUInt64(1);
                Integer<MantissaBits + 2048> fracPart = bigM & mask;

                for (int i = 0; i < 20; ++i)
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

}  // namespace ASL::Mathematics