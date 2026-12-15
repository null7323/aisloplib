#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>

#if defined(_M_X64) || defined(__x86_64__)
    #include <intrin.h>
    #include <immintrin.h>
    #pragma intrinsic(_addcarry_u64, _subborrow_u64, _umul128)
    #define ASL_HAS_X64_INTRINSICS 1
#else
    #define ASL_HAS_X64_INTRINSICS 0
#endif

namespace ASL::Mathematics
{
    // ============================================================================
    // Integer<N>：固定位宽的有符号大整数（N 为位数，须为 64 的倍数）
    // 采用补码表示，支持算术、位运算、比较与转换。
    // ============================================================================

    template <size_t N>
    class Integer final
    {
    private:
        static_assert(N >= 64 && N == (N / 64) * 64, "N must be a multiple of 64 and >= 64.");
        static constexpr size_t WordCount = N / 64;

        alignas(8) uint64_t data[WordCount];

        static uint64_t AddInternal(uint64_t* res, const uint64_t* a, const uint64_t* b, size_t words)
        {
#if ASL_HAS_X64_INTRINSICS
            unsigned char carry = 0;
            for (size_t i = 0; i < words; ++i)
            {
                carry = _addcarry_u64(carry, a[i], b[i], &res[i]);
            }
            return carry;
#else
            uint64_t carry = 0;
            for (size_t i = 0; i < words; ++i)
            {
                uint64_t sum = a[i] + carry;
                carry = (sum < carry) ? 1 : 0;
                sum += b[i];
                if (sum < b[i])
                {
                    ++carry;
                }
                res[i] = sum;
            }
            return carry;
#endif
        }

        static uint64_t SubtractInternal(uint64_t* res, const uint64_t* a, const uint64_t* b, size_t words)
        {
#if ASL_HAS_X64_INTRINSICS
            unsigned char borrow = 0;
            for (size_t i = 0; i < words; ++i)
            {
                borrow = _subborrow_u64(borrow, a[i], b[i], &res[i]);
            }
            return borrow;
#else
            uint64_t borrow = 0;
            for (size_t i = 0; i < words; ++i)
            {
                uint64_t diff = a[i] - borrow;
                borrow = (diff > a[i]) ? 1 : 0;
                uint64_t tmp = diff - b[i];
                if (tmp > diff)
                {
                    ++borrow;
                }
                res[i] = tmp;
            }
            return borrow;
#endif
        }

        static void SchoolMultiplication(uint64_t* res, const uint64_t* a, size_t aWords, const uint64_t* b, size_t bWords)
        {
            for (size_t i = 0; i < aWords + bWords; ++i)
            {
                res[i] = 0;
            }
            for (size_t i = 0; i < aWords; ++i)
            {
                uint64_t carry = 0;
                for (size_t j = 0; j < bWords; ++j)
                {
#if ASL_HAS_X64_INTRINSICS
                    uint64_t high = 0;
                    uint64_t low = _umul128(a[i], b[j], &high);
#else
                    uint64_t aLow = a[i] & 0xFFFFFFFFULL;
                    uint64_t aHigh = a[i] >> 32;
                    uint64_t bLow = b[j] & 0xFFFFFFFFULL;
                    uint64_t bHigh = b[j] >> 32;
                    uint64_t low = aLow * bLow;
                    uint64_t mid1 = aHigh * bLow;
                    uint64_t mid2 = aLow * bHigh;
                    uint64_t high = aHigh * bHigh;
                    uint64_t mid = (low >> 32) + (mid1 & 0xFFFFFFFFULL) + (mid2 & 0xFFFFFFFFULL);
                    high += (mid1 >> 32) + (mid2 >> 32) + (mid >> 32);
                    low = (low & 0xFFFFFFFFULL) | (mid << 32);
#endif
                    uint64_t sum = res[i + j] + low;
                    uint64_t c1 = (sum < res[i + j]) ? 1 : 0;
                    res[i + j] = sum;
                    uint64_t c2 = 0;
                    uint64_t sum2 = res[i + j + 1] + high + c1;
                    if (sum2 < res[i + j + 1])
                    {
                        c2 = 1;
                    }
                    res[i + j + 1] = sum2;
                    carry += c2;
                }
                res[i + bWords] = carry;
            }
        }

        template <size_t W>
        static void KaratsubaInternal(uint64_t* res, const uint64_t* a, const uint64_t* b)
        {
            if constexpr (W <= 8)
            {
                SchoolMultiplication(res, a, W, b, W);
            }
            else
            {
                constexpr size_t H = W / 2;
                uint64_t* p1 = res + W;
                uint64_t* p2 = res;
                uint64_t p3[2 * H + 1];
                uint64_t tA[H + 1];
                uint64_t tB[H + 1];

                for (size_t i = 0; i < 2 * W; ++i)
                {
                    res[i] = 0;
                }

                KaratsubaInternal<H>(p2, a, b);
                KaratsubaInternal<H>(p1, a + H, b + H);

                AddInternal(tA, a, a + H, H);
                tA[H] = 0;
                AddInternal(tB, b, b + H, H);
                tB[H] = 0;
                SchoolMultiplication(p3, tA, H + 1, tB, H + 1);

                uint64_t mid[2 * W];
                for (size_t i = 0; i < 2 * W; ++i)
                {
                    mid[i] = 0;
                }
                SubtractInternal(mid, p3, p1, W);
                SubtractInternal(mid, mid, p2, W);

                uint64_t carry = 0;
                for (size_t i = 0; i < W; ++i)
                {
                    uint64_t sum = res[i + H] + mid[i] + carry;
                    carry = (sum < res[i + H] || (sum == res[i + H] && carry > 0)) ? 1 : 0;
                    res[i + H] = sum;
                }
                size_t idx = H + W;
                while (carry != 0 && idx < 2 * W)
                {
                    uint64_t sum = res[idx] + carry;
                    carry = (sum < res[idx]) ? 1 : 0;
                    res[idx] = sum;
                    ++idx;
                }
            }
        }

        static int CompareInternal(const uint64_t* a, const uint64_t* b, size_t words)
        {
            for (size_t i = words; i-- > 0;)
            {
                if (a[i] > b[i])
                {
                    return 1;
                }
                if (a[i] < b[i])
                {
                    return -1;
                }
            }
            return 0;
        }

        static void RawShiftLeft1(uint64_t* data, size_t words)
        {
            uint64_t carry = 0;
            for (size_t i = 0; i < words; ++i)
            {
                uint64_t next = data[i] >> 63;
                data[i] = (data[i] << 1) | carry;
                carry = next;
            }
        }

        static uint64_t DivideByUInt64(const uint64_t* dividend, uint64_t divisor, uint64_t* quotient, size_t words)
        {
            if (divisor == 0)
            {
                return 0;
            }
            uint64_t remainder = 0;
            for (size_t i = words; i-- > 0;)
            {
#if ASL_HAS_X64_INTRINSICS && !defined(_M_ARM64)
                quotient[i] = _udiv128(remainder, dividend[i], divisor, &remainder);
#else
                // 128/64 除法的可移植实现
                uint64_t result = 0;
                uint64_t rem = remainder;
                for (int bit = 63; bit >= 0; --bit)
                {
                    rem = (rem << 1) | ((dividend[i] >> bit) & 1);
                    if (rem >= divisor)
                    {
                        rem -= divisor;
                        result |= (1ULL << bit);
                    }
                }
                quotient[i] = result;
                remainder = rem;
#endif
            }
            return remainder;
        }

    public:
        static constexpr size_t Bits = N;

        Integer() noexcept
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                data[i] = 0;
            }
        }

        Integer(uint64_t val) noexcept
        {
            data[0] = val;
            for (size_t i = 1; i < WordCount; ++i)
            {
                data[i] = 0;
            }
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        Integer(T val) noexcept
        {
            data[0] = static_cast<uint64_t>(val);
            uint64_t fill = 0;
            if constexpr (std::is_signed_v<T>)
            {
                if (val < 0)
                {
                    fill = 0xFFFFFFFFFFFFFFFFULL;
                }
            }
            for (size_t i = 1; i < WordCount; ++i)
            {
                data[i] = fill;
            }
        }

        Integer(const Integer& other) noexcept
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                data[i] = other.data[i];
            }
        }

        Integer& operator=(const Integer& other) noexcept
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                data[i] = other.data[i];
            }
            return *this;
        }

        // --- 转换 ---

        explicit operator bool() const noexcept
        {
            return !IsZero();
        }

        operator uint64_t() const noexcept
        {
            return data[0];
        }

        int64_t ToInt64() const noexcept
        {
            return static_cast<int64_t>(data[0]);
        }

        uint64_t ToLowUInt64() const noexcept
        {
            return data[0];
        }

        bool IsZero() const noexcept
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                if (data[i] != 0)
                {
                    return false;
                }
            }
            return true;
        }

        bool IsNegative() const noexcept
        {
            return (data[WordCount - 1] >> 63) != 0;
        }

        bool IsPositive() const noexcept
        {
            return !IsNegative() && !IsZero();
        }

        size_t GetLastSetBit() const noexcept
        {
            for (size_t i = WordCount; i-- > 0;)
            {
                if (data[i] != 0)
                {
                    return i * 64 + 63 - static_cast<size_t>(__builtin_clzll(data[i]));
                }
            }
            return 0;
        }

        Integer operator-() const
        {
            Integer res;
            unsigned char carry = 1;
            for (size_t i = 0; i < WordCount; ++i)
            {
                carry = _addcarry_u64(carry, ~data[i], 0, &res.data[i]);
            }
            return res;
        }

        Integer operator~() const
        {
            Integer res;
            for (size_t i = 0; i < WordCount; ++i)
            {
                res.data[i] = ~data[i];
            }
            return res;
        }

        Integer operator&(const Integer& rhs) const
        {
            Integer res;
            for (size_t i = 0; i < WordCount; ++i)
            {
                res.data[i] = data[i] & rhs.data[i];
            }
            return res;
        }

        Integer operator|(const Integer& rhs) const
        {
            Integer res;
            for (size_t i = 0; i < WordCount; ++i)
            {
                res.data[i] = data[i] | rhs.data[i];
            }
            return res;
        }

        Integer operator^(const Integer& rhs) const
        {
            Integer res;
            for (size_t i = 0; i < WordCount; ++i)
            {
                res.data[i] = data[i] ^ rhs.data[i];
            }
            return res;
        }

        Integer operator<<(size_t shift) const
        {
            if (shift >= N)
            {
                return Integer(0);
            }
            Integer res(0);
            size_t wordShift = shift / 64;
            size_t bitShift = shift % 64;

            if (bitShift == 0)
            {
                for (size_t i = wordShift; i < WordCount; ++i)
                {
                    res.data[i] = data[i - wordShift];
                }
            }
            else
            {
                for (size_t i = WordCount; i-- > wordShift;)
                {
                    uint64_t low = data[i - wordShift] << bitShift;
                    uint64_t high = (i - wordShift > 0)
                        ? data[i - wordShift - 1] >> (64 - bitShift)
                        : 0;
                    res.data[i] = low | high;
                }
            }
            return res;
        }

        Integer operator>>(size_t shift) const
        {
            if (shift == 0)
            {
                return *this;
            }
            if (shift >= N)
            {
                uint64_t fill = IsNegative() ? 0xFFFFFFFFFFFFFFFFULL : 0;
                Integer res;
                for (size_t i = 0; i < WordCount; ++i)
                {
                    res.data[i] = fill;
                }
                return res;
            }
            Integer res(0);
            size_t wordShift = shift / 64;
            size_t bitShift = shift % 64;
            uint64_t fill = IsNegative() ? 0xFFFFFFFFFFFFFFFFULL : 0;

            if (bitShift == 0)
            {
                for (size_t i = 0; i + wordShift < WordCount; ++i)
                {
                    res.data[i] = data[i + wordShift];
                }
                for (size_t i = WordCount - wordShift; i < WordCount; ++i)
                {
                    res.data[i] = fill;
                }
            }
            else
            {
                for (size_t i = 0; i + wordShift < WordCount; ++i)
                {
                    uint64_t cur = data[i + wordShift] >> bitShift;
                    uint64_t next = (i + wordShift + 1 < WordCount)
                        ? data[i + wordShift + 1] << (64 - bitShift)
                        : fill << (64 - bitShift);
                    res.data[i] = cur | next;
                }
                for (size_t i = WordCount - wordShift; i < WordCount; ++i)
                {
                    res.data[i] = fill;
                }
            }
            return res;
        }

        Integer operator+(const Integer& rhs) const
        {
            Integer res;
            AddInternal(res.data, data, rhs.data, WordCount);
            return res;
        }

        Integer operator-(const Integer& rhs) const
        {
            Integer res;
            SubtractInternal(res.data, data, rhs.data, WordCount);
            return res;
        }

        Integer operator*(const Integer& rhs) const
        {
            Integer res(0);
            if constexpr (N <= 512)
            {
                uint64_t full[2 * WordCount];
                SchoolMultiplication(full, data, WordCount, rhs.data, WordCount);
                for (size_t i = 0; i < WordCount; ++i)
                {
                    res.data[i] = full[i];
                }
            }
            else
            {
                uint64_t full[2 * WordCount];
                KaratsubaInternal<WordCount>(full, data, rhs.data);
                for (size_t i = 0; i < WordCount; ++i)
                {
                    res.data[i] = full[i];
                }
            }
            return res;
        }

        // 完整乘积（2*WordCount 位宽），供 Float 使用
        void FullMultiply(const Integer& rhs, uint64_t* out) const
        {
            if constexpr (N <= 512)
            {
                SchoolMultiplication(out, data, WordCount, rhs.data, WordCount);
            }
            else
            {
                KaratsubaInternal<WordCount>(out, data, rhs.data);
            }
        }

        Integer operator/(const Integer& rhs) const
        {
            Integer q, r;
            DivMod(*this, rhs, q, r);
            return q;
        }

        Integer operator%(const Integer& rhs) const
        {
            Integer q, r;
            DivMod(*this, rhs, q, r);
            return r;
        }

        Integer& operator+=(const Integer& rhs)
        {
            AddInternal(data, data, rhs.data, WordCount);
            return *this;
        }

        Integer& operator-=(const Integer& rhs)
        {
            SubtractInternal(data, data, rhs.data, WordCount);
            return *this;
        }

        Integer& operator*=(const Integer& rhs)
        {
            uint64_t full[2 * WordCount];
            if constexpr (N <= 512)
            {
                SchoolMultiplication(full, data, WordCount, rhs.data, WordCount);
            }
            else
            {
                KaratsubaInternal<WordCount>(full, data, rhs.data);
            }
            for (size_t i = 0; i < WordCount; ++i)
            {
                data[i] = full[i];
            }
            return *this;
        }

        Integer& operator<<=(size_t shift)
        {
            *this = *this << shift;
            return *this;
        }

        Integer& operator>>=(size_t shift)
        {
            *this = *this >> shift;
            return *this;
        }

        Integer& operator&=(const Integer& rhs)
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                data[i] &= rhs.data[i];
            }
            return *this;
        }

        Integer& operator|=(const Integer& rhs)
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                data[i] |= rhs.data[i];
            }
            return *this;
        }

        Integer& operator^=(const Integer& rhs)
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                data[i] ^= rhs.data[i];
            }
            return *this;
        }

        bool operator==(const Integer& rhs) const
        {
            for (size_t i = 0; i < WordCount; ++i)
            {
                if (data[i] != rhs.data[i])
                {
                    return false;
                }
            }
            return true;
        }

        bool operator!=(const Integer& rhs) const
        {
            return !(*this == rhs);
        }

        bool operator<(const Integer& rhs) const
        {
            return CompareInternal(data, rhs.data, WordCount) < 0;
        }

        bool operator>(const Integer& rhs) const
        {
            return CompareInternal(data, rhs.data, WordCount) > 0;
        }

        bool operator<=(const Integer& rhs) const
        {
            return CompareInternal(data, rhs.data, WordCount) <= 0;
        }

        bool operator>=(const Integer& rhs) const
        {
            return CompareInternal(data, rhs.data, WordCount) >= 0;
        }

        // 与内建整型比较
        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        bool operator==(T val) const
        {
            return *this == Integer(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        bool operator!=(T val) const
        {
            return *this != Integer(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        bool operator<(T val) const
        {
            return *this < Integer(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        bool operator>(T val) const
        {
            return *this > Integer(val);
        }

        // 与内建整型的算术
        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        Integer operator+(T val) const
        {
            return *this + Integer(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        Integer operator-(T val) const
        {
            return *this - Integer(val);
        }

        template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
        Integer operator*(T val) const
        {
            return *this * Integer(val);
        }

        // 从更大的整数截取（供 Float 使用）
        template <size_t M>
        static Integer<N> FromLarge(const Integer<M>& other)
        {
            Integer<N> res;
            constexpr size_t otherWords = M / 64;
            if constexpr (M <= N)
            {
                for (size_t i = 0; i < otherWords; ++i)
                {
                    res.data[i] = other.data[i];
                }
                // 符号扩展
                if (other.IsNegative())
                {
                    for (size_t i = otherWords; i < WordCount; ++i)
                    {
                        res.data[i] = 0xFFFFFFFFFFFFFFFFULL;
                    }
                }
            }
            else
            {
                for (size_t i = 0; i < WordCount; ++i)
                {
                    res.data[i] = other.data[i];
                }
            }
            return res;
        }

        static Integer<N> FromInt64(int64_t val) noexcept
        {
            return Integer<N>(val);
        }

        static Integer<N> FromUInt64(uint64_t val) noexcept
        {
            return Integer<N>(val);
        }

        // 除法：被除数 / uint64_t
        static uint64_t Divide(const Integer& dividend, uint64_t divisor, Integer& quotient)
        {
            uint64_t rem = DivideByUInt64(dividend.data, divisor, quotient.data, WordCount);
            return rem;
        }

        // 整数除法（静态，返回商与余数）
        static void DivMod(const Integer& dividend, const Integer& divisor, Integer& quotient, Integer& remainder)
        {
            quotient = Integer(0);
            remainder = Integer(0);

            if (divisor.IsZero())
            {
                return;
            }

            for (size_t i = N; i-- > 0;)
            {
                RawShiftLeft1(remainder.data, WordCount);
                uint64_t bit = (dividend.data[i / 64] >> (i % 64)) & 1;
                remainder.data[0] |= bit;

                if (CompareInternal(remainder.data, divisor.data, WordCount) >= 0)
                {
                    SubtractInternal(remainder.data, remainder.data, divisor.data, WordCount);
                    quotient.data[i / 64] |= (1ULL << (i % 64));
                }
            }
        }

        // 十进制字符串转换
        Integer& operator++()
        {
            uint64_t carry = 1;
            for (size_t i = 0; i < WordCount && carry; ++i)
            {
                uint64_t sum = data[i] + carry;
                carry = (sum < data[i]) ? 1 : 0;
                data[i] = sum;
            }
            return *this;
        }

        Integer operator++(int)
        {
            Integer tmp(*this);
            ++(*this);
            return tmp;
        }

        Integer& operator--()
        {
            uint64_t borrow = 1;
            for (size_t i = 0; i < WordCount && borrow; ++i)
            {
                uint64_t diff = data[i] - borrow;
                borrow = (diff > data[i]) ? 1 : 0;
                data[i] = diff;
            }
            return *this;
        }

        Integer operator--(int)
        {
            Integer tmp(*this);
            --(*this);
            return tmp;
        }

        const uint64_t* Data() const noexcept
        {
            return data;
        }

        uint64_t* Data() noexcept
        {
            return data;
        }

        std::string ToString() const
        {
            bool negative = IsNegative();
            Integer<N> temp = negative ? (-(*this)) : (*this);

            if (temp.IsZero())
            {
                return negative ? "-0" : "0";
            }

            std::string result;
            while (!temp.IsZero())
            {
                uint64_t rem = DivideByUInt64(temp.data, 10000000000000000000ULL, temp.data, WordCount);
                for (int i = 0; i < 19; ++i)
                {
                    result.push_back(static_cast<char>('0' + (rem % 10)));
                    rem /= 10;
                    if (rem == 0 && temp.IsZero())
                    {
                        break;
                    }
                }
            }

            if (negative)
            {
                result.push_back('-');
            }
            std::reverse(result.begin(), result.end());
            return result;
        }
    };

    // 与内建类型的输出运算符（在 String 头中提供完整实现）
    template <size_t N>
    Integer<N> operator+(int64_t lhs, const Integer<N>& rhs)
    {
        return Integer<N>(lhs) + rhs;
    }

    template <size_t N>
    Integer<N> operator-(int64_t lhs, const Integer<N>& rhs)
    {
        return Integer<N>(lhs) - rhs;
    }

}  // namespace ASL::Mathematics