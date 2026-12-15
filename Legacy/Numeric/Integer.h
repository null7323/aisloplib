#pragma once
#include <cstdint>
#include <type_traits>
#include <intrin.h>
#include <immintrin.h>
#include "String.h"

#pragma intrinsic(_addcarry_u64, _subborrow_u64, _umul128)

namespace ASL::Mathematics
{
	template <size_t N> struct Integer final
	{
	private:
		static_assert(N >= 64 && N == (N / 64) * 64, "N should be divided by 64.");
		static constexpr size_t WordCount = N / 64;

		alignas(8) uint64_t data[WordCount];
	public:
		/// <summary>
		/// Gets the bits of current integer.
		/// </summary>
		inline static constexpr size_t Bits = N;

		Integer()
		{
			for (size_t i = 1; i < WordCount; ++i)
			{
				data[i] = 0;
			}
		}

		template<typename T, typename = std::enable_if_t<std::is_integral_v<T>>> Integer(T val)
		{
			// 1. 初始化低位
			data[0] = static_cast<uint64_t>(val);

			// 2. 确定填充值
			// 如果 T 是有符号类型且 val < 0，填充 0xFF...FF，否则填充 0
			uint64_t fillValue = 0;
			if constexpr (std::is_signed_v<T>)
			{
				if (val < 0) {
					fillValue = 0xFFFFFFFFFFFFFFFF;
				}
			}

			// 3. 填充高位单词
			for (size_t i = 1; i < WordCount; ++i)
			{
				data[i] = fillValue;
			}
		}

		Integer operator-() const
		{
			Integer result;
			unsigned char carry = 1;

			for (size_t i = 0; i < WordCount; ++i) {
				carry = _addcarry_u64(carry, ~data[i], 0, &result.data[i]);
			}
			return result;
		}

		template<size_t M> explicit operator Integer<M>() const
		{
			return Integer<M>(*this);
		}

		template<size_t M> explicit Integer(const Integer<M>& other)
		{
			Integer<N> res(other);

			if constexpr (M < N)
			{
				constexpr size_t OTHER_WordCount = M / 64;
				// 检查原数 M 的最高位是否为 1 (符号位)
				bool isNegative = (other.data[OTHER_WordCount - 1] >> 63) & 1;

				if (isNegative)
				{
					// 如果是负数，高位补 0xFF...FF
					for (size_t i = OTHER_WordCount; i < WordCount; ++i)
					{
						res.data[i] = 0xFFFFFFFFFFFFFFFF;
					}
				}
			}
			return res;
		}
		friend Integer<N> operator+(const Integer<N>& lhs, const Integer<N>& rhs)
		{
			Integer res;
			AddInternal(res.data, lhs.data, rhs.data, WordCount);
			return res;
		}

		friend Integer<N> operator-(const Integer<N>& lhs, const Integer<N>& rhs)
		{
			Integer<N> res;
			SubInternal(res.data, lhs.data, rhs.data, WordCount);
			return res;
		}

		friend Integer<N> operator*(const Integer<N>& lhs, const Integer<N>& rhs)
		{
			Integer<N> res(0);
			// school algorithm (<= 512 bits) or Karatsuba

			if constexpr (N <= 512)
			{
				uint64_t full[2 * WordCount];
				SchoolMultiplication(full, lhs.data, WordCount, rhs.data, WordCount);
				for (size_t i = 0; i < WordCount; ++i)
				{
					res.data[i] = full[i];
				}
			}
			else
			{
				alignas(8) uint64_t full[2 * WordCount] = { 0 };
				KaratsubaInternal<WordCount>(full, lhs.data, rhs.data);
				for (size_t i = 0; i < WordCount; ++i)
				{
					res.data[i] = full[i];
				}
			}

			return res;
		}

		Integer<N> operator&(const Integer<N>& rhs) const
		{
			Integer res;
			for (size_t i = 0; i < WordCount; ++i) res.data[i] = data[i] & rhs.data[i];
			return res;
		}

		// 按位或
		Integer<N> operator|(const Integer<N>& rhs) const
		{
			Integer res;
			for (size_t i = 0; i < WordCount; ++i) res.data[i] = data[i] | rhs.data[i];
			return res;
		}

		// 按位异或
		Integer<N> operator^(const Integer<N>& rhs) const {
			Integer res;
			for (size_t i = 0; i < WordCount; ++i) res.data[i] = data[i] ^ rhs.data[i];
			return res;
		}

		// 按位取反
		Integer<N> operator~() const
		{
			Integer res;
			for (size_t i = 0; i < WordCount; ++i) res.data[i] = ~data[i];
			return res;
		}

		// left shift
		Integer<N> operator<<(size_t shift) const
		{
			if (shift >= N) return Integer<N>(0);
			Integer<N> res(0);

			size_t word_shift = shift / 64;
			size_t bit_shift = shift % 64;

			if (bit_shift == 0)
			{
				for (size_t i = word_shift; i < WordCount; ++i)
				{
					res.data[i] = data[i - word_shift];
				}
			}
			else
			{
				for (size_t i = WordCount - 1; i >= word_shift; --i)
				{
					uint64_t low = data[i - word_shift] << bit_shift;
					uint64_t high = 0;
					// 如果不是移动到第一个有效单词，则获取前一个单词溢出的位
					if (i - word_shift > 0)
					{
						high = data[i - word_shift - 1] >> (64 - bit_shift);
					}
					res.data[i] = low | high;
				}
			}
			return res;
		}

		Integer<N> operator>>(size_t shift) const
		{
			if (shift == 0) return *this;
			if (shift >= N)
			{
				// 如果位移超过总长度，根据符号位返回全0或全1
				uint64_t fill = ((data[WordCount - 1] >> 63) & 1) ? 0xFFFFFFFFFFFFFFFF : 0;
				Integer<N> res;
				for (size_t i = 0; i < WordCount; ++i) res.data[i] = fill;
				return res;
			}

			Integer<N> res;
			size_t WordCounthift = shift / 64;
			size_t bitShift = shift % 64;

			// 获取符号位填充值
			uint64_t signBit = (data[WordCount - 1] >> 63) & 1;
			uint64_t fillMask = signBit ? 0xFFFFFFFFFFFFFFFF : 0;

			if (bitShift == 0)
			{
				// 单词级移动
				for (size_t i = 0; i < WordCount - WordCounthift; ++i)
				{
					res.data[i] = data[i + WordCounthift];
				}
				// 高位单词填充符号位
				for (size_t i = WordCount - WordCounthift; i < WordCount; ++i)
				{
					res.data[i] = fillMask;
				}
			}
			else
			{
				for (size_t i = 0; i < WordCount - WordCounthift; ++i)
				{
					uint64_t current = data[i + WordCounthift] >> bitShift;
					uint64_t next = 0;

					if (i + WordCounthift + 1 < WordCount) {
						// 从更高一个单词借位
						next = data[i + WordCounthift + 1] << (64 - bitShift);
					}
					else {
						// 最后一个单词（最高位）需要用符号位填充
						next = fillMask << (64 - bitShift);
					}
					res.data[i] = current | next;
				}
				// 处理被移位完全覆盖的高位单词
				for (size_t i = WordCount - WordCounthift; i < WordCount; ++i)
				{
					res.data[i] = fillMask;
				}
			}
			return res;
		}
		Integer<N>& operator+=(const Integer<N>& rhs)
		{
			AddInternal(this->data, this->data, rhs.data, WordCount);
			return *this;
		}

		Integer<N>& operator-=(const Integer<N>& rhs)
		{
			SubtractInternal(this->data, this->data, rhs.data, WordCount);
			return *this;
		}

		static void DivMod(const Integer<N>& dividend, const Integer<N>& divisor, Integer<N>& quotient, Integer<N>& remainder)
		{
			quotient = Integer(0);
			remainder = Integer(0);

			// 检查除以 0
			bool isZero = true;
			for (size_t i = 0; i < WordCount; ++i)
			{
				if (divisor.data[i] != 0)
				{
					isZero = false;
					break;
				}
			}
			if (isZero)
			{
				return; // 实际开发中应抛出异常或处理错误
			}

			// 从最高位开始处理
			for (int i = static_cast<int>(N) - 1; i >= 0; --i)
			{
				// 1. 余数左移 1 位
				RawShiftLeft1(remainder.data, WordCount);

				// 2. 将被除数的当前位放入余数的最低位
				uint64_t bit = (dividend.data[i / 64] >> (i % 64)) & 1;
				remainder.data[0] |= bit;

				// 3. 如果余数 >= 除数
				if (CompareInternal(remainder.data, divisor.data, WordCount) >= 0)
				{
					// 余数 = 余数 - 除数
					SubtractInternal(remainder.data, remainder.data, divisor.data, WordCount);
					// 商的对应位置 1
					quotient.data[i / 64] |= (1ULL << (i % 64));
				}
			}
		}

		friend Integer<N> operator/(const Integer<N>& lhs, const Integer<N>& rhs)
		{
			Integer<N> q, r;
			DivMod(lhs, rhs, q, r);
			return q;
		}

		friend Integer<N> operator/(const Integer<N>& lhs, long long rhs)
		{
			Integer<N> q;
			Divide(lhs, rhs, q);
			return q;
		}

		friend Integer<N> operator%(const Integer<N>& lhs, const Integer<N>& rhs)
		{
			Integer q, r;
			DivMod(lhs, rhs, q, r);
			return r;
		}
		bool operator==(const Integer<N>& other) const
		{
			// 从低位向高位（或反之）逐个 uint64_t 比较
			for (size_t i = 0; i < WordCount; ++i)
			{
				if (this->data[i] != other.data[i])
				{
					return false;
				}
			}
			return true;
		}
		bool operator!=(const Integer<N>& other) const
		{
			// 直接复用 == 的结果
			return !(*this == other);
		}
		bool operator==(long long other) const
		{
			if (data[0] != other)
			{
				return false;
			}
			for (size_t i = 1; i < WordCount; ++i)
			{
				if (this->data[i] != 0)
				{
					return false;
				}
			}
		}
		bool operator!=(long long other) const
		{
			return !(*this == other);
		}
		bool IsZero() const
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
		bool IsNegative() const
		{
			// 检查最高位字的最高位 (MSB)
			return (data[WordCount - 1] >> 63) != 0;
		}
		String ToString()
		{
			return ToDecimalString();
		}
		operator unsigned long long() const
		{
			return data[0];
		}
	private:
		static uint64_t AddInternal(uint64_t* res, const uint64_t* a, const uint64_t* b, size_t WordCount)
		{
			unsigned char carry = 0;
			for (size_t i = 0; i < WordCount; ++i)
			{
				carry = _addcarry_u64(carry, a[i], b[i], &res[i]);
			}
			return carry;
		}
		static uint64_t SubtractInternal(uint64_t* res, const uint64_t* a, const uint64_t* b, size_t WordCount)
		{
			unsigned char borrow = 0;
			for (size_t i = 0; i < WordCount; ++i)
			{
				borrow = _subborrow_u64(borrow, a[i], b[i], &res[i]);
			}
			return borrow;
		}
		template<size_t W> static void KaratsubaInternal(uint64_t* res, const uint64_t* a, const uint64_t* b)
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
				alignas(8) uint64_t p3[W + 1];
				alignas(8) uint64_t tA[H + 1], tB[H + 1];

				KaratsubaInternal<H>(p2, a, b);
				KaratsubaInternal<H>(p1, a + H, b + H);

				tA[H] = AddInternal(tA, a, a + H, H);
				tB[H] = AddInternal(tB, b, b + H, H);
				SchoolMultiplication(p3, tA, H + 1, tB, H + 1);

				alignas(8) uint64_t mid[W + 1];
				SubtractInternal(mid, p3, p1, W);
				SubtractInternal(mid, mid, p2, W);

				unsigned char carry = 0;
				for (size_t i = 0; i < W; ++i)
				{
					carry = _addcarry_u64(carry, res[i + H], mid[i], &res[i + H]);
				}
				size_t idx = H + W;
				while (carry != 0 && idx < 2 * W)
				{
					carry = _addcarry_u64(carry, res[idx], 0, &res[idx]);
					idx++;
				}
			}
		}
		static void SchoolMultiplication(uint64_t* res, const uint64_t* a, size_t a_w, const uint64_t* b, size_t b_w)
		{
			for (size_t i = 0; i < a_w + b_w; ++i)
			{
				res[i] = 0;
			}
			for (size_t i = 0; i < a_w; ++i)
			{
				uint64_t carry = 0;
				for (size_t j = 0; j < b_w; ++j)
				{
					uint64_t high, low;
					low = _umul128(a[i], b[j], &high);
					unsigned char c = 0;
					c = _addcarry_u64(c, res[i + j], low, &res[i + j]);
					_addcarry_u64(c, carry, high, &carry);
				}
				res[i + b_w] = carry;
			}
		}
		static int CompareInternal(const uint64_t* a, const uint64_t* b, size_t WordCount)
		{
			for (int i = static_cast<int>(WordCount) - 1; i >= 0; --i)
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
		static uint64_t RawShiftLeft1(uint64_t* data, size_t WordCount)
		{
			uint64_t carry = 0;
			for (size_t i = 0; i < WordCount; ++i)
			{
				uint64_t next_carry = data[i] >> 63;
				data[i] = (data[i] << 1) | carry;
				carry = next_carry;
			}
			return carry;
		}
		static uint64_t Divide(const Integer<N>& dividend, uint64_t divisor, Integer<N>& quotient)
		{
			if (divisor == 0)
			{
				return 0;
			}

			uint64_t remainder = 0;

			for (int i = static_cast<int>(WordCount) - 1; i >= 0; --i)
			{
				uint64_t currentWord = dividend.data[i];

#if defined(_M_X64) && !defined(_M_ARM64) && 0
				// 路径 A: x64 环境，直接使用原生指令
				quotient.data[i] = _udiv128(remainder, currentWord, divisor, &remainder);
#else
				// 路径 B: 兼容性回退 (模拟 128 / 64)
				// 将 128 位被除数视为: [remainder (64bit) : currentWord (64bit)]
				// 我们通过将 64 位 divisor 拆分或使用更精细的长除法来模拟
				// 下面是一个基于 32 位拆分的经典长除法实现

				uint64_t result = 0;
				// 1. 处理高 64 位 (即上一轮的余数)
				// 2. 处理当前 word 的高 32 位
				// 3. 处理当前 word 的低 32 位

				// 为了保持高性能且不使用 __int128，我们采用双步 64/64 模拟
				// 这里演示一种简化的 64 位分段处理逻辑：
				for (int bit = 63; bit >= 0; --bit)
				{
					remainder = (remainder << 1) | ((currentWord >> bit) & 1);
					if (remainder >= divisor)
					{
						remainder -= divisor;
						result |= (1ULL << bit);
					}
				}
				quotient.data[i] = result;
#endif
			}

			return remainder;
		}

		String ToDecimalString() const
		{
			bool negative = IsNegative();

			// 1. 获取绝对值进行除法计算
			// 如果是负数，则取其相反数
			Integer<N> temp = negative ? (-(*this)) : (*this);

			StringBuilder sb(static_cast<size_t>(N * 0.31) + 2);
			const uint64_t radix = 10000000000000000000ULL;

			while (!temp.IsZero())
			{
				uint64_t rem = Integer<N>::Divide(temp, radix, temp);

				for (int i = 0; i < 19; ++i)
				{
					sb.Append(static_cast<String::CharacterType>('0' + (rem % 10)));
					rem /= 10;
					if (rem == 0 && temp.IsZero())
					{
						break;
					}
				}
			}

			// 2. 如果原始数值是负数，追加符号
			if (negative)
			{
				sb.Append('-');
			}

			// 3. 零拷贝反转输出
			return sb.ToImmutableAndClear().Reverse();
		}
	};
}
