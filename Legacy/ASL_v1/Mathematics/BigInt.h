#pragma once

#include "Integer.h"
#include "../Containers/Vector.h"
#include <algorithm>
#include <cstdint>
#include <string>
#include <type_traits>

namespace ASL::Mathematics
{
    // ============================================================================
    // BigInt：动态位宽的大整数（符号 + 任意长度的 uint64_t 向量）
    // 特性：按需扩容、补码语义、支持算术/比较/转换。
    // ============================================================================

    class BigInt final
    {
    private:
        ASL::Containers::Vector<uint64_t> words;
        bool isNegative;

        void Trim()
        {
            while (words.Size() > 1)
            {
                uint64_t top = words[words.Size() - 1];
                uint64_t signExt = isNegative ? 0xFFFFFFFFFFFFFFFFULL : 0;
                if (top == signExt)
                {
                    words.Pop_back();
                }
                else
                {
                    break;
                }
            }
        }

        static void SubRaw(const uint64_t* a, size_t aLen, const uint64_t* b, size_t bLen, ASL::Containers::Vector<uint64_t>& out)
        {
            out.Clear();
            uint64_t borrow = 0;
            for (size_t i = 0; i < aLen; ++i)
            {
                uint64_t bv = i < bLen ? b[i] : 0;
                uint64_t diff = a[i] - borrow;
                borrow = (diff > a[i]) ? 1 : 0;
                uint64_t tmp = diff - bv;
                if (tmp > diff)
                {
                    ++borrow;
                }
                out.Push_back(tmp);
            }
        }

        static bool AbsGreater(const BigInt& a, const BigInt& b)
        {
            if (a.words.Size() != b.words.Size())
            {
                return a.words.Size() > b.words.Size();
            }
            for (size_t i = a.words.Size(); i-- > 0;)
            {
                if (a.words[i] != b.words[i])
                {
                    return a.words[i] > b.words[i];
                }
            }
            return false;
        }

    public:
        BigInt() noexcept
            : isNegative(false)
        {
            words.Push_back(0);
        }

        BigInt(int64_t val) noexcept
            : isNegative(val < 0)
        {
            uint64_t u = static_cast<uint64_t>(val);
            if (val == INT64_MIN)
            {
                u = static_cast<uint64_t>(INT64_MAX) + 1;
            }
            words.Push_back(u);
        }

        BigInt(int val) noexcept
            : BigInt(static_cast<int64_t>(val))
        {}

        BigInt(uint64_t val) noexcept
            : isNegative(false)
        {
            words.Push_back(val);
        }

        explicit BigInt(const std::string& decimal)
            : isNegative(false)
        {
            words.Push_back(0);
            size_t start = 0;
            if (!decimal.empty() && decimal[0] == '-')
            {
                isNegative = true;
                start = 1;
            }
            for (size_t i = start; i < decimal.size(); ++i)
            {
                char c = decimal[i];
                if (c < '0' || c > '9')
                {
                    continue;
                }
                *this = *this * BigInt(10) + BigInt(static_cast<uint64_t>(c - '0'));
            }
            if (words.Size() == 1 && words[0] == 0)
            {
                isNegative = false;
            }
        }

        BigInt(const BigInt& other) = default;
        BigInt(BigInt&& other) noexcept = default;
        BigInt& operator=(const BigInt&) = default;
        BigInt& operator=(BigInt&&) noexcept = default;

        bool IsZero() const noexcept
        {
            return words.Size() == 1 && words[0] == 0;
        }

        bool IsNegative() const noexcept
        {
            return isNegative;
        }

        bool IsPositive() const noexcept
        {
            return !isNegative && !IsZero();
        }

        size_t BitLength() const noexcept
        {
            if (IsZero())
            {
                return 0;
            }
            uint64_t top = words[words.Size() - 1];
            size_t bits = (words.Size() - 1) * 64;
            while (top > 0)
            {
                bits++;
                top >>= 1;
            }
            return bits;
        }

        BigInt operator-() const
        {
            if (IsZero())
            {
                return *this;
            }
            BigInt res = *this;
            res.isNegative = !res.isNegative;
            return res;
        }

        BigInt operator~() const
        {
            BigInt res = *this;
            for (size_t i = 0; i < res.words.Size(); ++i)
            {
                res.words[i] = ~res.words[i];
            }
            return res;
        }

        BigInt Abs() const
        {
            BigInt res = *this;
            res.isNegative = false;
            return res;
        }

        int Sign() const noexcept
        {
            if (IsZero())
            {
                return 0;
            }
            return isNegative ? -1 : 1;
        }

        BigInt operator+(const BigInt& rhs) const
        {
            if (isNegative == rhs.isNegative)
            {
                BigInt res;
                res.isNegative = isNegative;
                res.words.Clear();
                size_t maxLen = std::max(words.Size(), rhs.words.Size());
                uint64_t carry = 0;
                for (size_t i = 0; i < maxLen || carry; ++i)
                {
                    uint64_t av = i < words.Size() ? words[i] : 0;
                    uint64_t bv = i < rhs.words.Size() ? rhs.words[i] : 0;
                    uint64_t sum = av + carry;
                    carry = (sum < av) ? 1 : 0;
                    sum += bv;
                    if (sum < bv)
                    {
                        ++carry;
                    }
                    res.words.Push_back(sum);
                }
                res.Trim();
                return res;
            }

            // 符号不同：|a| - |b|
            if (AbsGreater(*this, rhs))
            {
                BigInt res;
                res.isNegative = isNegative;
                res.words.Clear();
                SubRaw(words.Data(), words.Size(), rhs.words.Data(), rhs.words.Size(), res.words);
                res.Trim();
                return res;
            }
            BigInt res;
            res.isNegative = rhs.isNegative;
            res.words.Clear();
            SubRaw(rhs.words.Data(), rhs.words.Size(), words.Data(), words.Size(), res.words);
            res.Trim();
            return res;
        }

        BigInt operator-(const BigInt& rhs) const
        {
            return *this + (-rhs);
        }

        BigInt operator*(const BigInt& rhs) const
        {
            if (IsZero() || rhs.IsZero())
            {
                return BigInt(0);
            }
            BigInt res;
            res.isNegative = isNegative != rhs.isNegative;
            res.words.Clear();
            for (size_t i = 0; i < words.Size() + rhs.words.Size(); ++i)
            {
                res.words.Push_back(0);
            }

            for (size_t i = 0; i < words.Size(); ++i)
            {
                uint64_t carry = 0;
                for (size_t j = 0; j < rhs.words.Size(); ++j)
                {
                    uint64_t a = words[i];
                    uint64_t b = rhs.words[j];
                    uint64_t low = 0, high = 0;
                    Multiply64(a, b, low, high);
                    uint64_t idx = i + j;
                    uint64_t sum = res.words[idx] + low;
                    uint64_t c1 = (sum < res.words[idx]) ? 1 : 0;
                    res.words[idx] = sum;
                    uint64_t sum2 = res.words[idx + 1] + high + c1;
                    uint64_t c2 = (sum2 < res.words[idx + 1] || (sum2 == res.words[idx + 1] && (high + c1) < high)) ? 1 : 0;
                    res.words[idx + 1] = sum2;
                    carry += c2;
                }
                size_t idx = i + rhs.words.Size();
                while (carry)
                {
                    uint64_t sum = res.words[idx] + carry;
                    carry = (sum < res.words[idx]) ? 1 : 0;
                    res.words[idx] = sum;
                    ++idx;
                }
            }
            res.Trim();
            return res;
        }

        BigInt operator/(const BigInt& rhs) const
        {
            BigInt q, r;
            DivMod(*this, rhs, q, r);
            return q;
        }

        BigInt operator%(const BigInt& rhs) const
        {
            BigInt q, r;
            DivMod(*this, rhs, q, r);
            return r;
        }

        bool operator==(const BigInt& rhs) const
        {
            return isNegative == rhs.isNegative && words == rhs.words;
        }

        bool operator!=(const BigInt& rhs) const
        {
            return !(*this == rhs);
        }

        bool operator<(const BigInt& rhs) const
        {
            if (isNegative != rhs.isNegative)
            {
                return isNegative;
            }
            if (isNegative)
            {
                return AbsGreater(*this, rhs);
            }
            return AbsGreater(rhs, *this);
        }

        bool operator>(const BigInt& rhs) const
        {
            return rhs < *this;
        }

        bool operator<=(const BigInt& rhs) const
        {
            return !(*this > rhs);
        }

        bool operator>=(const BigInt& rhs) const
        {
            return !(*this < rhs);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        bool operator==(T val) const
        {
            return *this == BigInt(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        bool operator<(T val) const
        {
            return *this < BigInt(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        BigInt operator+(T val) const
        {
            return *this + BigInt(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        BigInt operator-(T val) const
        {
            return *this - BigInt(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        BigInt operator*(T val) const
        {
            return *this * BigInt(val);
        }

        BigInt& operator++()
        {
            *this = *this + BigInt(1);
            return *this;
        }

        BigInt operator++(int)
        {
            BigInt tmp(*this);
            ++(*this);
            return tmp;
        }

        BigInt& operator--()
        {
            *this = *this - BigInt(1);
            return *this;
        }

        BigInt operator--(int)
        {
            BigInt tmp(*this);
            --(*this);
            return tmp;
        }

        BigInt operator&(const BigInt& rhs) const
        {
            BigInt res;
            res.isNegative = isNegative && rhs.isNegative;
            res.words.Clear();
            size_t minLen = std::min(words.Size(), rhs.words.Size());
            for (size_t i = 0; i < minLen; ++i)
            {
                res.words.Push_back(words[i] & rhs.words[i]);
            }
            res.Trim();
            return res;
        }

        BigInt operator|(const BigInt& rhs) const
        {
            BigInt res;
            res.isNegative = isNegative || rhs.isNegative;
            res.words.Clear();
            size_t maxLen = std::max(words.Size(), rhs.words.Size());
            for (size_t i = 0; i < maxLen; ++i)
            {
                uint64_t av = i < words.Size() ? words[i] : 0;
                uint64_t bv = i < rhs.words.Size() ? rhs.words[i] : 0;
                res.words.Push_back(av | bv);
            }
            res.Trim();
            return res;
        }

        BigInt operator^(const BigInt& rhs) const
        {
            BigInt res;
            res.words.Clear();
            size_t maxLen = std::max(words.Size(), rhs.words.Size());
            for (size_t i = 0; i < maxLen; ++i)
            {
                uint64_t av = i < words.Size() ? words[i] : 0;
                uint64_t bv = i < rhs.words.Size() ? rhs.words[i] : 0;
                res.words.Push_back(av ^ bv);
            }
            res.Trim();
            return res;
        }

        BigInt operator<<(size_t shift) const
        {
            if (IsZero())
            {
                return BigInt(0);
            }
            size_t wordShift = shift / 64;
            size_t bitShift = shift % 64;
            BigInt res;
            res.isNegative = isNegative;
            res.words.Clear();
            for (size_t i = 0; i < wordShift; ++i)
            {
                res.words.Push_back(0);
            }
            uint64_t carry = 0;
            for (size_t i = 0; i < words.Size(); ++i)
            {
                uint64_t low = words[i] << bitShift;
                uint64_t high = bitShift ? (words[i] >> (64 - bitShift)) : 0;
                res.words.Push_back(low | carry);
                carry = high;
            }
            if (carry)
            {
                res.words.Push_back(carry);
            }
            res.Trim();
            return res;
        }

        BigInt operator>>(size_t shift) const
        {
            size_t wordShift = shift / 64;
            size_t bitShift = shift % 64;
            BigInt res;
            res.isNegative = isNegative;
            res.words.Clear();
            if (wordShift >= words.Size())
            {
                res.words.Push_back(0);
                return res;
            }
            uint64_t signExt = isNegative ? 0xFFFFFFFFFFFFFFFFULL : 0;
            for (size_t i = wordShift; i < words.Size(); ++i)
            {
                uint64_t cur = words[i] >> bitShift;
                uint64_t next = (i + 1 < words.Size())
                    ? words[i + 1] << (64 - bitShift)
                    : signExt << (64 - bitShift);
                res.words.Push_back(cur | next);
            }
            res.Trim();
            return res;
        }

        std::string ToString() const
        {
            if (IsZero())
            {
                return "0";
            }
            BigInt tmp = Abs();
            std::string result;
            while (!tmp.IsZero())
            {
                uint64_t rem = DivideByUInt64(tmp);
                result.push_back(static_cast<char>('0' + rem));
            }
            if (isNegative)
            {
                result.push_back('-');
            }
            std::reverse(result.begin(), result.end());
            return result;
        }

        static BigInt FromString(const std::string& decimal)
        {
            return BigInt(decimal);
        }

        static void DivMod(const BigInt& dividend, const BigInt& divisor, BigInt& quotient, BigInt& remainder)
        {
            quotient = BigInt(0);
            remainder = BigInt(0);
            if (divisor.IsZero())
            {
                return;
            }

            size_t bits = dividend.BitLength();
            for (size_t i = bits; i-- > 0;)
            {
                remainder = remainder << 1;
                uint64_t bit = (dividend.words[i / 64] >> (i % 64)) & 1;
                if (bit)
                {
                    remainder = remainder | BigInt(1);
                }
                if (remainder >= divisor)
                {
                    remainder = remainder - divisor;
                    quotient = quotient | (BigInt(1) << i);
                }
            }
        }

        const uint64_t* Data() const noexcept
        {
            return words.Data();
        }

        size_t WordCount() const noexcept
        {
            return words.Size();
        }

    private:
        static void Multiply64(uint64_t a, uint64_t b, uint64_t& low, uint64_t& high)
        {
#if defined(_M_X64) && !defined(_M_ARM64)
            low = _umul128(a, b, &high);
#else
            uint64_t aLow = a & 0xFFFFFFFFULL;
            uint64_t aHigh = a >> 32;
            uint64_t bLow = b & 0xFFFFFFFFULL;
            uint64_t bHigh = b >> 32;
            low = aLow * bLow;
            uint64_t mid1 = aHigh * bLow;
            uint64_t mid2 = aLow * bHigh;
            high = aHigh * bHigh;
            uint64_t mid = (low >> 32) + (mid1 & 0xFFFFFFFFULL) + (mid2 & 0xFFFFFFFFULL);
            high += (mid1 >> 32) + (mid2 >> 32) + (mid >> 32);
            low = (low & 0xFFFFFFFFULL) | (mid << 32);
#endif
        }

        uint64_t DivideByUInt64(BigInt& dividend, uint64_t divisor = 10)
        {
            if (divisor == 0)
            {
                return 0;
            }
            uint64_t remainder = 0;
            for (size_t i = dividend.words.Size(); i-- > 0;)
            {
#if defined(_M_X64) && !defined(_M_ARM64)
                dividend.words[i] = _udiv128(remainder, dividend.words[i], divisor, &remainder);
#else
                uint64_t result = 0;
                uint64_t rem = remainder;
                for (int bit = 63; bit >= 0; --bit)
                {
                    rem = (rem << 1) | ((dividend.words[i] >> bit) & 1);
                    if (rem >= divisor)
                    {
                        rem -= divisor;
                        result |= (1ULL << bit);
                    }
                }
                dividend.words[i] = result;
                remainder = rem;
#endif
            }
            dividend.Trim();
            return remainder;
        }
    };

}  // namespace ASL::Mathematics