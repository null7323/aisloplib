#pragma once

// ============================================================================
//  ASL/Time/DurationFormat.h
//  时长格式化：毫秒 -> "1h02m03.456s" 可读形式
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Time/ 下有 Duration/Stopwatch 等时间量类型，但没有面向人的可读格式化。
//  日志耗时、基准报告、进度条都需要统一格式。本文件实现确定规则，可用
//  Python 独立对拍。
//
//  实现要点
//  * 按小时/分/秒/毫秒分层，从最大的非零单位开始显示；
//  * 低单位零填充（分钟 2 位、秒 2 位、毫秒 3 位）；
//  * 负数加前导 '-'；无小时不显示 h 段，无分钟不显示 m 段。
//
//  边界
//  --------------------------------------------------------------------------
//  0 毫秒输出 "0.000s"；非常大（>24h）仍按小时累计，不转天。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Time
{
    /// <summary>时长格式化器。</summary>
    class DurationFormat final
    {
    private:
        /// <summary>追加两位补零。</summary>
        static void AppendTwoDigits(String& output, UInt64 value)
        {
            output.Append(static_cast<char>('0' + (value / 10) % 10));
            output.Append(static_cast<char>('0' + value % 10));
        }

        /// <summary>追加三位补零。</summary>
        static void AppendThreeDigits(String& output, UInt64 value)
        {
            output.Append(static_cast<char>('0' + (value / 100) % 10));
            output.Append(static_cast<char>('0' + (value / 10) % 10));
            output.Append(static_cast<char>('0' + value % 10));
        }

    public:
        /// <summary>构造 <c>DurationFormat</c>：按参数初始化实例。</summary>
        DurationFormat() = delete;

        /// <summary>格式化毫秒时长。</summary>
        /// <param name="milliseconds">毫秒数（可为负）。</param>
        /// <returns>可读时长。</returns>
        [[nodiscard]] static String Format(Int64 milliseconds)
        {
            const bool negative = milliseconds < 0;
            UInt64 remaining = negative
                ? static_cast<UInt64>(-(milliseconds + 1)) + 1ull
                : static_cast<UInt64>(milliseconds);
            const UInt64 hours = remaining / 3600000ull;
            remaining %= 3600000ull;
            const UInt64 minutes = remaining / 60000ull;
            remaining %= 60000ull;
            const UInt64 seconds = remaining / 1000ull;
            const UInt64 millis = remaining % 1000ull;

            String output;
            if (negative) { output.Append('-'); }
            if (hours > 0)
            {
                // 小时不补零
                UInt64 value = hours;
                char digits[20];
                int count = 0;
                while (value > 0 && count < 20)
                {
                    digits[count++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
                while (count > 0) { output.Append(digits[--count]); }
                output.Append('h');
                AppendTwoDigits(output, minutes);
                output.Append('m');
                AppendTwoDigits(output, seconds);
                output.Append('.');
                AppendThreeDigits(output, millis);
                output.Append('s');
            }
            else if (minutes > 0)
            {
                UInt64 value = minutes;
                char digits[20];
                int count = 0;
                while (value > 0 && count < 20)
                {
                    digits[count++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
                while (count > 0) { output.Append(digits[--count]); }
                output.Append('m');
                AppendTwoDigits(output, seconds);
                output.Append('.');
                AppendThreeDigits(output, millis);
                output.Append('s');
            }
            else
            {
                UInt64 value = seconds;
                char digits[20];
                int count = 0;
                if (value == 0) { digits[count++] = '0'; }
                while (value > 0 && count < 20)
                {
                    digits[count++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
                while (count > 0) { output.Append(digits[--count]); }
                output.Append('.');
                AppendThreeDigits(output, millis);
                output.Append('s');
            }
            return output;
        }

        public:
        /// <summary>统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>命中字节数。</returns>
        [[nodiscard]] static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(block, needle), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (data[index] == target) { ++total; } }
            return total;
        }

        /// <summary>查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>首次下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return InvalidIndex; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                const UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(block, needle)));
                if (mask != 0) { return index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask)); }
            }
            #endif
            for (; index < length; ++index) { if (data[index] == target) { return index; } }
            return InvalidIndex;
        }

        /// <summary>统计两个字节数组相同位置相等的个数（SSE2 并行比较）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>相等位置的个数。</returns>
        [[nodiscard]] static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (first == nullptr || second == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(a, b), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (first[index] == second[index]) { ++total; } }
            return total;
        }

        /// <summary>字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>全部相等返回 true。</returns>
        [[nodiscard]] static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (length == 0) { return true; }
            if (first == nullptr || second == nullptr) { return false; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                if (_mm_movemask_epi8(_mm_cmpeq_epi8(a, b)) != 0xFFFF) { return false; }
            }
            #endif
            for (; index < length; ++index) { if (first[index] != second[index]) { return false; } }
            return true;
        }

        /// <summary>按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>折叠得到的 64 位摘要。</returns>
        [[nodiscard]] static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            UInt64 result = 0, index = 0;
            for (; index + 8 <= length; index += 8)
            {
                UInt64 word = 0;
                for (SizeType k = 0; k < 8; ++k) { word |= static_cast<UInt64>(data[index + k]) << (k * 8); }
                result ^= word;
            }
            UInt64 tail = 0;
            for (SizeType k = index; k < length; ++k)
            {
                tail |= static_cast<UInt64>(data[k]) << ((k - index) * 8);
            }
            return result ^ tail;
        }

    };
}  // namespace ASL::Time
