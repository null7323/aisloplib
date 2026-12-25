#pragma once

/// <summary>
/// ASL/Cryptography/ConstantTime.h —— 常量时间原语：防时序泄露的比较、无分支选择与异或。
/// </summary>
/// <remarks>
/// 设计要点：
/// 1. <c>Equals</c> 无论两端长度是否相同都遍历 max(len)，缺失一侧按 0 字节配对，
///    用无符号累加 OR 汇总差异，循环结束后再统一判定长度与内容，杜绝早退。
/// 2. <c>Select</c> / <c>SelectByte</c> 用「任意非零归一化为 1 → 全 1 掩码」的
///    算术变换实现，不依赖条件跳转，选择结果与布尔值同源。
/// 3. <c>Xor</c> 逐字节读出两源后再写目的，原地（目的与某一源重叠）与分离缓冲均安全。
/// 4. 自包含：仅依赖 <c>Core/Types.h</c> 与 <c>String.h</c>，header-only，无对应 .cpp。
/// 5. 空指针配合 count == 0 时所有循环零次迭代，不产生任何解引用。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>常量时间原语工具类，全部为静态函数。</summary>
    /// <remarks>不可实例化；所有函数均为 <c>noexcept</c>。</remarks>
    class ConstantTime final
    {
    public:
        /// <summary>禁用实例化，所有操作都是静态函数。</summary>
        ConstantTime() = delete;

        /// <summary>常量时间比较两个字符串视图的内容与长度。</summary>
        /// <param name="left">左视图；允许为空视图（内部 Data() 可为 nullptr）。</param>
        /// <param name="right">右视图；允许为空视图。</param>
        /// <returns>仅当长度相同且逐字节内容一致时为 true。</returns>
        /// <remarks>
        /// 循环上界固定为 max(left.Length(), right.Length())：长度不同也照常走满整个区间，
        /// 越界一侧读位置 0 并用掩码清成 0（即与 0 配对），不因发现差异而提前退出。
        /// 差异用 <c>UInt32</c> 累加 OR，任一字节不同都会置位且不会被后续字节清除。
        /// 长度是否相等只在循环之后参与一次合并判定，避免通过提前返回泄露长度信息。
        /// </remarks>
        [[nodiscard]] static bool Equals(StringView left, StringView right) noexcept
        {
            const SizeType leftLength = left.Length();
            const SizeType rightLength = right.Length();
            const SizeType maxLength = leftLength > rightLength ? leftLength : rightLength;

            const char* leftChars = left.Data() != nullptr ? left.Data() : "";
            const char* rightChars = right.Data() != nullptr ? right.Data() : "";

            UInt32 difference = 0;
            for (SizeType index = 0; index < maxLength; ++index)
            {
                const UInt32 leftPresent = Normalize(static_cast<UInt32>(index < leftLength));
                const UInt32 rightPresent = Normalize(static_cast<UInt32>(index < rightLength));

                const SizeType leftIndex = index & (static_cast<SizeType>(0) - static_cast<SizeType>(leftPresent));
                const SizeType rightIndex = index & (static_cast<SizeType>(0) - static_cast<SizeType>(rightPresent));
                const UInt32 leftValue = static_cast<UInt32>(static_cast<unsigned char>(leftChars[leftIndex])) & Mask(leftPresent);
                const UInt32 rightValue = static_cast<UInt32>(static_cast<unsigned char>(rightChars[rightIndex])) & Mask(rightPresent);

                difference |= leftValue ^ rightValue;
            }

            const UInt32 lengthMismatch = static_cast<UInt32>(leftLength == rightLength) ^ 1u;
            return (difference | lengthMismatch) == 0u;
        }

        /// <summary>常量时间比较 count 个字节。</summary>
        /// <param name="left">左缓冲；count == 0 时可为 nullptr。</param>
        /// <param name="right">右缓冲；count == 0 时可为 nullptr。</param>
        /// <param name="count">比较的字节数。</param>
        /// <returns>仅当全部 count 个字节一致时为 true。</returns>
        /// <remarks>无符号累加 OR 汇总差异，遇差异不早退；循环次数只由 count 决定。</remarks>
        [[nodiscard]] static bool Equals(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            UInt32 difference = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                difference |= static_cast<UInt32>(left[index] ^ right[index]);
            }
            return difference == 0u;
        }

        /// <summary>无分支选择：条件非零返回 a，条件为零返回 b。</summary>
        /// <param name="conditionNonZero">任意 UInt32 条件值，非 0 视为真。</param>
        /// <param name="a">条件非 0 时选中的值。</param>
        /// <param name="b">条件为 0 时选中的值。</param>
        /// <returns>a 或 b，取决于条件是否为 0。</returns>
        /// <remarks>先把任意非零条件归一化为 1，再取 0u - 1 得到全 1 掩码，全程无分支。</remarks>
        [[nodiscard]] static UInt32 Select(UInt32 conditionNonZero, UInt32 a, UInt32 b) noexcept
        {
            const UInt32 mask = Mask(Normalize(conditionNonZero));
            return (a & mask) | (b & ~mask);
        }

        /// <summary>无分支选择单字节：条件非零返回 a，条件为零返回 b。</summary>
        /// <param name="conditionNonZero">任意 UInt32 条件值，非 0 视为真。</param>
        /// <param name="a">条件非 0 时选中的字节。</param>
        /// <param name="b">条件为 0 时选中的字节。</param>
        /// <returns>a 或 b，取决于条件是否为 0。</returns>
        /// <remarks>复用 <see cref="Select"/> 的掩码逻辑，运算在 UInt32 上完成后收窄为 Byte。</remarks>
        [[nodiscard]] static Byte SelectByte(UInt32 conditionNonZero, Byte a, Byte b) noexcept
        {
            return static_cast<Byte>(Select(conditionNonZero, static_cast<UInt32>(a), static_cast<UInt32>(b)));
        }

        /// <summary>逐字节异或：destination[i] = left[i] ^ right[i]。</summary>
        /// <param name="destination">目的缓冲；可与 left 或 right 相同（原地）。</param>
        /// <param name="left">左源缓冲。</param>
        /// <param name="right">右源缓冲。</param>
        /// <param name="count">异或的字节数；为 0 时三个指针均可为 nullptr。</param>
        /// <remarks>每个字节先完整读出两个源再写目的，故原地与分离缓冲都安全；count == 0 时不解引用。</remarks>
        static void Xor(Byte* destination, const Byte* left, const Byte* right, SizeType count) noexcept
        {
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = static_cast<Byte>(left[index] ^ right[index]);
            }
        }

        /// <summary>常量时间判断字节缓冲是否全部为 0。</summary>
        /// <param name="data">字节数组；length 为 0 时可为空。</param>
        /// <param name="length">字节数。</param>
        /// <returns>全部为 0 返回 true（空缓冲返回 true）。</returns>
        [[nodiscard]] static bool IsZero(const UInt8* data, SizeType length) noexcept
        {
            UInt32 accumulated = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                accumulated |= data == nullptr ? 0u : static_cast<UInt32>(data[index]);
            }
            return accumulated == 0;
        }

        /// <summary>原地异或：dst[i] ^= src[i]。</summary>
        /// <param name="dst">目标可写缓冲。</param>
        /// <param name="src">源字节数组。</param>
        /// <param name="length">字节数。</param>
        static void XorInto(UInt8* dst, const UInt8* src, SizeType length) noexcept
        {
            for (SizeType index = 0; index < length; ++index) { dst[index] ^= src[index]; }
        }

        /// <summary>无分支按布尔开关从两个等长数组选择字节写入目标。</summary>
        /// <param name="dst">目标缓冲。</param>
        /// <param name="first">pickSecond 为 false 时选取的数组。</param>
        /// <param name="second">pickSecond 为 true 时选取的数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="pickSecond">选择开关。</param>
        static void SelectBytes(UInt8* dst, const UInt8* first,
                                 const UInt8* second, SizeType length,
                                 bool pickSecond) noexcept
        {
            const UInt32 mask = static_cast<UInt32>(-static_cast<Int32>(pickSecond ? 1 : 0)) & 0xFFu;
            const UInt32 inverse = mask ^ 0xFFu;
            for (SizeType index = 0; index < length; ++index)
            {
                dst[index] = static_cast<UInt8>(
                    (static_cast<UInt32>(first[index]) & inverse) |
                    (static_cast<UInt32>(second[index]) & mask));
            }
        }

        /// <summary>使用 volatile 写入把缓冲清零，避免被优化器消除。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="length">字节数。</param>
        static void Zeroize(void* buffer, SizeType length) noexcept
        {
            if (buffer == nullptr) { return; }
            volatile UInt8* bytes = static_cast<volatile UInt8*>(buffer);
            for (SizeType index = 0; index < length; ++index) { bytes[index] = 0; }
        }

    private:
        /// <summary>把任意 UInt32 值归一化为 0 或 1：值为 0 得 0，非 0 得 1。</summary>
        /// <param name="value">待归一化的值。</param>
        /// <returns>0 或 1。</returns>
        /// <remarks>
        /// 对非 0 的 value，value 与 0u - value 中必有一个最高位为 1，
        /// 故 (value | (0u - value)) &gt;&gt; 31 恰为「是否非 0」，无分支。
        /// </remarks>
        [[nodiscard]] static UInt32 Normalize(UInt32 value) noexcept
        {
            return (value | (0u - value)) >> 31;
        }

        /// <summary>由归一化后的 0/1 生成全 0 或全 1 掩码。</summary>
        /// <param name="normalized">必须为 0 或 1。</param>
        /// <returns>normalized 为 1 时返回 0xFFFFFFFF，为 0 时返回 0。</returns>
        [[nodiscard]] static UInt32 Mask(UInt32 normalized) noexcept
        {
            return 0u - normalized;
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
}
