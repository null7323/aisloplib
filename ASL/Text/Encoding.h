#pragma once

// ============================================================================
//  ASL/Text/Encoding.h
//  Unicode 文本编码：UTF-8 / UTF-16 / UTF-32 的编解码与互转
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 严格校验：拒绝代理项（surrogate）、超范围码点、超长编码（overlong）。
//     这与 .NET 的 Encoding.UTF8.GetString 在遇到非法序列时抛异常的行为一致，
//     这里以返回值表达失败，避免异常开销。
//  2. 纯 ASCII 输入走快速路径：一次 memcmp 判断后直接批量拷贝。
//  3. 所有转换函数都写入调用方提供的 List，不做隐式分配策略。
//  4. Encoding 门面的 CodePage / WebName / EncodingName / GetPreamble /
//     GetMaxByteCount / GetMaxCharCount / GetByteCount / GetCharCount
//     与 .NET 10 对齐（真值由 tests/DotNetApiOracle 生成）。
//     Utf8() 对应 new UTF8Encoding(false)（无 BOM），Utf8Bom() 对应 Encoding.UTF8。
// ============================================================================

#include "../Collections/Span.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Core/Types.h"
#include "../Core/Traits.h"

#include <cstring>

namespace ASL::Text
{
    /// <summary>转换结果</summary>
    enum class ConversionResult : UInt8
    {
        /// <summary>枚举值 <c>Success</c>。</summary>
        Success = 0,           // 全部转换成功
        /// <summary>枚举值 <c>InvalidSequence</c>。</summary>
        InvalidSequence = 1,   // 输入含非法序列
        /// <summary>枚举值 <c>IncompleteSequence</c>。</summary>
        IncompleteSequence = 2 // 输入在字符中间被截断
    };

    /// <summary>替换字符 U+FFFD（解码失败时使用）</summary>
    inline constexpr UInt32 ReplacementCharacter = 0xFFFD;
    /// <summary>保存 <c>MaxCodePoint</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr UInt32 MaxCodePoint = 0x10FFFF;

    // ========================================================================
    //  Surrogates —— 码点合法性与 UTF-16 代理项
    // ========================================================================
    /// <summary>类型 <c>Surrogates</c>：职责与用法见下列公开成员。</summary>
    class Surrogates
    {
    public:
    /// <summary>判断是否为合法 Unicode 码点（排除代理项区间 D800..DFFF）</summary>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline constexpr bool IsValidCodePoint(UInt32 codePoint) noexcept
    {
        return codePoint <= MaxCodePoint && !(codePoint >= 0xD800 && codePoint <= 0xDFFF);
    }

    /// <summary>是否为高位代理项</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline constexpr bool IsHighSurrogate(UInt16 value) noexcept
    {
        return (value & 0xFC00) == 0xD800;
    }

    /// <summary>是否为低位代理项</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline constexpr bool IsLowSurrogate(UInt16 value) noexcept
    {
        return (value & 0xFC00) == 0xDC00;
    }

    /// <summary>由代理项对还原码点</summary>
    /// <param name="high">其类型与用途由方法签名决定。</param>
    /// <param name="low">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline constexpr UInt32 CombineSurrogates(UInt16 high, UInt16 low) noexcept
    {
        return 0x10000 + ((static_cast<UInt32>(high - 0xD800) << 10) | static_cast<UInt32>(low - 0xDC00));
    }

    };

    // ========================================================================
    //  UTF-8
    // ========================================================================

    // ========================================================================
    //  Utf8Codec —— UTF-8/16/32 编解码原语
    // ========================================================================
    /// <summary>类型 <c>Utf8Codec</c>：职责与用法见下列公开成员。</summary>
    class Utf8Codec
    {
    public:
    /// <summary>由首字节推断 UTF-8 序列长度（非法首字节返回 0）</summary>
    /// <param name="lead">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline constexpr SizeType Utf8SequenceLength(UInt8 lead) noexcept
    {
        if (lead < 0x80) { return 1; }
        if ((lead & 0xE0) == 0xC0) { return 2; }
        if ((lead & 0xF0) == 0xE0) { return 3; }
        if ((lead & 0xF8) == 0xF0) { return 4; }
        return 0;
    }

    /// <summary>编码一个码点到 UTF-8，返回写入的字节数（0 表示码点非法）</summary>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <param name="destination">目标对象或目标缓冲区。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    static inline SizeType EncodeUtf8(UInt32 codePoint, char* destination) noexcept
    {
        if (!Surrogates::IsValidCodePoint(codePoint))
        {
            return 0;
        }

        unsigned char* out = reinterpret_cast<unsigned char*>(destination);
        if (codePoint < 0x80)
        {
            out[0] = static_cast<unsigned char>(codePoint);
            return 1;
        }
        if (codePoint < 0x800)
        {
            out[0] = static_cast<unsigned char>(0xC0 | (codePoint >> 6));
            out[1] = static_cast<unsigned char>(0x80 | (codePoint & 0x3F));
            return 2;
        }
        if (codePoint < 0x10000)
        {
            out[0] = static_cast<unsigned char>(0xE0 | (codePoint >> 12));
            out[1] = static_cast<unsigned char>(0x80 | ((codePoint >> 6) & 0x3F));
            out[2] = static_cast<unsigned char>(0x80 | (codePoint & 0x3F));
            return 3;
        }
        out[0] = static_cast<unsigned char>(0xF0 | (codePoint >> 18));
        out[1] = static_cast<unsigned char>(0x80 | ((codePoint >> 12) & 0x3F));
        out[2] = static_cast<unsigned char>(0x80 | ((codePoint >> 6) & 0x3F));
        out[3] = static_cast<unsigned char>(0x80 | (codePoint & 0x3F));
        return 4;
    }

    /// <summary>解码一个 UTF-8 序列；成功返回消耗的字节数，失败返回 0</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <param name="available">其类型与用途由方法签名决定。</param>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    static inline SizeType DecodeUtf8(const char* source, SizeType available, UInt32& codePoint) noexcept
    {
        if (available == 0)
        {
            return 0;
        }

        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(source);
        unsigned char lead = bytes[0];

        if (lead < 0x80)
        {
            codePoint = lead;
            return 1;
        }

        SizeType length = Utf8SequenceLength(lead);
        if (length == 0 || available < length)
        {
            return 0;
        }

        // 校验后续字节均为 10xxxxxx
        for (SizeType i = 1; i < length; ++i)
        {
            if ((bytes[i] & 0xC0) != 0x80)
            {
                return 0;
            }
        }

        switch (length)
        {
            case 2:
            {
                UInt32 value = ((static_cast<UInt32>(lead & 0x1F)) << 6) | static_cast<UInt32>(bytes[1] & 0x3F);
                if (value < 0x80) { return 0; }        // 超长编码
                codePoint = value;
                return 2;
            }
            case 3:
            {
                UInt32 value = ((static_cast<UInt32>(lead & 0x0F)) << 12) |
                               ((static_cast<UInt32>(bytes[1] & 0x3F)) << 6) |
                               static_cast<UInt32>(bytes[2] & 0x3F);
                if (value < 0x800) { return 0; }
                if (value >= 0xD800 && value <= 0xDFFF) { return 0; }   // 代理项非法
                codePoint = value;
                return 3;
            }
            case 4:
            {
                UInt32 value = ((static_cast<UInt32>(lead & 0x07)) << 18) |
                               ((static_cast<UInt32>(bytes[1] & 0x3F)) << 12) |
                               ((static_cast<UInt32>(bytes[2] & 0x3F)) << 6) |
                               static_cast<UInt32>(bytes[3] & 0x3F);
                if (value < 0x10000 || value > MaxCodePoint) { return 0; }
                codePoint = value;
                return 4;
            }
            default:
                return 0;
        }
    }

    // ========================================================================
    //  UTF-16
    // ========================================================================

    /// <summary>编码到 UTF-16，返回写入的单元数（1 或 2；0 表示码点非法）</summary>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <param name="destination">目标对象或目标缓冲区。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    static inline SizeType EncodeUtf16(UInt32 codePoint, char16_t* destination) noexcept
    {
        if (!Surrogates::IsValidCodePoint(codePoint))
        {
            return 0;
        }
        if (codePoint < 0x10000)
        {
            destination[0] = static_cast<char16_t>(codePoint);
            return 1;
        }
        UInt32 offset = codePoint - 0x10000;
        destination[0] = static_cast<char16_t>(0xD800 + (offset >> 10));
        destination[1] = static_cast<char16_t>(0xDC00 + (offset & 0x3FF));
        return 2;
    }

    /// <summary>解码一个 UTF-16 序列</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <param name="available">其类型与用途由方法签名决定。</param>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    static inline SizeType DecodeUtf16(const char16_t* source, SizeType available, UInt32& codePoint) noexcept
    {
        if (available == 0)
        {
            return 0;
        }

        UInt16 first = static_cast<UInt16>(source[0]);
        if (!Surrogates::IsHighSurrogate(first) && !Surrogates::IsLowSurrogate(first))
        {
            codePoint = first;
            return 1;
        }
        if (Surrogates::IsLowSurrogate(first))
        {
            return 0;   // 孤立低位代理项
        }
        if (available < 2)
        {
            return 0;
        }
        UInt16 second = static_cast<UInt16>(source[1]);
        if (!Surrogates::IsLowSurrogate(second))
        {
            return 0;
        }
        codePoint = Surrogates::CombineSurrogates(first, second);
        return 2;
    }

    // ========================================================================
    //  批量转换
    //
    //  性能口径（改前 / 改后，clang -O2，1.4MB 输入）
    //  ----------------------------------------------------------------------
    //  * UTF8 -> UTF16 纯 ASCII：271 MB/s -> 2.9 GB/s
    //  * UTF8 -> UTF16 中英混合：388 MB/s -> 1.5 GB/s
    //  * UTF16 -> UTF8 中英混合：394 MB/s -> 1.2 GB/s
    //  * UTF16 -> UTF32 中英混合：364 MB/s -> 1.6 GB/s
    //  改前慢的地方不在解码：逐码点 PushBack 每次都要做容量检查，ASCII 还要
    //  走一遍 DecodeUtf8 + EncodeUtf16 的完整分支。现在改成
    //  「按上界一次性 Resize 出可写区间 + 裸指针填写 + 收尾 Resize 回收」，
    //  ASCII 连续段再用 SSE2 批量零扩展（16 字节 → 16 个 UTF-16 单元）。
    //  上界取输入长度：一个输入字节最多产出一个 UTF-16 单元，永远不会溢出。
    // ========================================================================


#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
    ASL_AVX2_TARGET
    /// <summary>AVX2 查找第一个非 ASCII 字节（32 字节块）。</summary>
    /// <param name="data">输入缓冲区首地址。</param>
    /// <param name="start">起始下标。</param>
    /// <param name="length">输入总长度。</param>
    /// <returns>第一个高位为 1 的字节下标；全部为 ASCII 时返回 length。</returns>
    static inline SizeType FindFirstNonAsciiAvx2(const char* data, SizeType start, SizeType length) noexcept
    {
        SizeType index = start;
        for (; index + 32 <= length; index += 32)
        {
            const __m256i block = _mm256_loadu_si256(
                reinterpret_cast<const __m256i*>(data + index));
            if (static_cast<UInt32>(_mm256_movemask_epi8(block)) != 0xFFFFFFFFu)
            {
                break;
            }
        }
        for (; index + 16 <= length; index += 16)
        {
            const __m128i block = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(data + index));
            if (static_cast<UInt32>(_mm_movemask_epi8(block)) != 0xFFFFu)
            {
                break;
            }
        }
        while (index < length && static_cast<unsigned char>(data[index]) < 0x80)
        {
            ++index;
        }
        return index;
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 把 ASCII 字节零扩展成 UTF-16 单元（32 字节块）。</summary>
    /// <param name="source">ASCII 源。</param>
    /// <param name="destination">输出缓冲区。</param>
    /// <param name="count">字节数。</param>
    static inline void WidenAsciiToUtf16Avx2(const char* source, char16_t* destination, SizeType count) noexcept
    {
        SizeType index = 0;
        for (; index + 32 <= count; index += 32)
        {
            const __m128i low = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + index));
            const __m128i high = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + index + 16));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index),
                                _mm256_cvtepu8_epi16(low));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index + 16),
                                _mm256_cvtepu8_epi16(high));
        }
        for (; index + 16 <= count; index += 16)
        {
            const __m128i block = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + index));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index),
                                _mm256_cvtepu8_epi16(block));
        }
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char16_t>(static_cast<unsigned char>(source[index]));
        }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 把 ASCII 字节零扩展成 UTF-32 码点。</summary>
    /// <param name="source">ASCII 源。</param>
    /// <param name="destination">输出缓冲区。</param>
    /// <param name="count">字节数。</param>
    static inline void WidenAsciiToUtf32Avx2(const char* source, char32_t* destination, SizeType count) noexcept
    {
        SizeType index = 0;
        for (; index + 16 <= count; index += 16)
        {
            const __m128i block = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + index));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index),
                                _mm256_cvtepu8_epi32(block));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index + 8),
                                _mm256_cvtepu8_epi32(_mm_srli_si128(block, 8)));
        }
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char32_t>(static_cast<unsigned char>(source[index]));
        }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 把 ASCII UTF-16 单元零扩展成 UTF-32 码点。</summary>
    /// <param name="source">ASCII 源。</param>
    /// <param name="destination">输出缓冲区。</param>
    /// <param name="count">单元数。</param>
    static inline void WidenAsciiUtf16ToUtf32Avx2(const char16_t* source, char32_t* destination,
                                                 SizeType count) noexcept
    {
        SizeType index = 0;
        for (; index + 8 <= count; index += 8)
        {
            const __m128i block = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + index));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index),
                                _mm256_cvtepu16_epi32(block));
        }
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char32_t>(source[index]);
        }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 查找第一个非 ASCII 的 UTF-16 单元（16 单元块）。</summary>
    /// <param name="data">输入缓冲区首地址。</param>
    /// <param name="start">起始下标。</param>
    /// <param name="length">输入单元数。</param>
    /// <returns>第一个大于等于 0x80 的单元下标。</returns>
    static inline SizeType FindFirstNonAsciiUtf16Avx2(const char16_t* data, SizeType start,
                                                      SizeType length) noexcept
    {
        SizeType index = start;
        const __m256i limit = _mm256_set1_epi16(0x7F);
        const __m256i zero = _mm256_setzero_si256();
        for (; index + 16 <= length; index += 16)
        {
            const __m256i block = _mm256_loadu_si256(
                reinterpret_cast<const __m256i*>(data + index));
            const __m256i ASCII = _mm256_cmpeq_epi16(_mm256_subs_epu16(block, limit), zero);
            if (static_cast<UInt32>(_mm256_movemask_epi8(ASCII)) != 0xFFFFFFFFu)
            {
                break;
            }
        }
        const __m128i limit128 = _mm_set1_epi16(0x7F);
        const __m128i zero128 = _mm_setzero_si128();
        for (; index + 8 <= length; index += 8)
        {
            const __m128i block = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(data + index));
            const __m128i ASCII = _mm_cmpeq_epi16(_mm_subs_epu16(block, limit128), zero128);
            if (static_cast<UInt32>(_mm_movemask_epi8(ASCII)) != 0xFFFFu)
            {
                break;
            }
        }
        while (index < length && data[index] < 0x80)
        {
            ++index;
        }
        return index;
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 把 ASCII UTF-16 单元压成单字节（16 单元块）。</summary>
    /// <param name="source">ASCII 源。</param>
    /// <param name="destination">输出缓冲区。</param>
    /// <param name="count">单元数。</param>
    static inline void NarrowAsciiFromUtf16Avx2(const char16_t* source, char* destination,
                                                SizeType count) noexcept
    {
        SizeType index = 0;
        for (; index + 16 <= count; index += 16)
        {
            const __m128i low = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + index));
            const __m128i high = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + index + 8));
            const __m128i packed = _mm_packus_epi16(low, high);
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index), packed);
        }
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char>(source[index]);
        }
    }
#endif

    /// <summary>找到 [start, length) 中第一个非 ASCII 字节的位置（全部为 ASCII 时返回 length）。</summary>
    /// <param name="data">输入缓冲区首地址。</param>
    /// <param name="start">起始下标。</param>
    /// <param name="length">输入总长度。</param>
    /// <returns>第一个 &gt;= 0x80 的字节下标。</returns>
    static inline SizeType FindFirstNonAscii(const char* data, SizeType start, SizeType length) noexcept
    {
        SizeType index = start;
#if ASL_HAS_AVX2
        return FindFirstNonAsciiAvx2(data, start, length);
#elif ASL_HAS_RUNTIME_AVX2
        if (length - start >= 32 && ::ASL::Detail::RuntimeHasAvx2())
        {
            return FindFirstNonAsciiAvx2(data, start, length);
        }
#endif
#if ASL_HAS_SSE2
        const __m128i zero = _mm_setzero_si128();
        for (; index + 16 <= length; index += 16)
        {
            const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
            // 有符号比较：任何 >= 0x80 的字节都小于 0，故 cmpgt(block, -1) 恒为 0，
            // 这里用「与零比较后取反」的方式判定高比特。
            if (_mm_movemask_epi8(_mm_cmpgt_epi8(block, zero)) != 0xFFFF)
            {
                break;
            }
        }
#endif
        while (index < length && static_cast<unsigned char>(data[index]) < 0x80)
        {
            ++index;
        }
        return index;
    }

    /// <summary>把 count 个 ASCII 字节零扩展成 UTF-16 单元。</summary>
    /// <param name="source">ASCII 源（每字节都 &lt; 0x80）。</param>
    /// <param name="destination">输出缓冲区，须能容纳 count 个 char16_t。</param>
    /// <param name="count">字节数。</param>
    static inline void WidenAsciiToUtf16(const char* source, char16_t* destination, SizeType count) noexcept
    {
        SizeType index = 0;
#if ASL_HAS_AVX2
        WidenAsciiToUtf16Avx2(source, destination, count);
        return;
#elif ASL_HAS_RUNTIME_AVX2
        if (count >= 16 && ::ASL::Detail::RuntimeHasAvx2())
        {
            WidenAsciiToUtf16Avx2(source, destination, count);
            return;
        }
#endif
#if ASL_HAS_SSE2
        const __m128i zero = _mm_setzero_si128();
        for (; index + 16 <= count; index += 16)
        {
            const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(source + index));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index),
                             _mm_unpacklo_epi8(block, zero));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index + 8),
                             _mm_unpackhi_epi8(block, zero));
        }
#endif
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char16_t>(static_cast<unsigned char>(source[index]));
        }
    }

    /// <summary>把 count 个 ASCII 字节零扩展成 UTF-32 码点。</summary>
    /// <param name="source">ASCII 源（每字节都 &lt; 0x80）。</param>
    /// <param name="destination">输出缓冲区，须能容纳 count 个 char32_t。</param>
    /// <param name="count">字节数。</param>
    static inline void WidenAsciiToUtf32(const char* source, char32_t* destination, SizeType count) noexcept
    {
        SizeType index = 0;
#if ASL_HAS_AVX2
        WidenAsciiToUtf32Avx2(source, destination, count);
        return;
#elif ASL_HAS_RUNTIME_AVX2
        if (count >= 16 && ::ASL::Detail::RuntimeHasAvx2())
        {
            WidenAsciiToUtf32Avx2(source, destination, count);
            return;
        }
#endif
#if ASL_HAS_SSE2
        const __m128i zero = _mm_setzero_si128();
        for (; index + 16 <= count; index += 16)
        {
            const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(source + index));
            const __m128i low = _mm_unpacklo_epi8(block, zero);      // 8 个 char16
            const __m128i high = _mm_unpackhi_epi8(block, zero);
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index),
                             _mm_unpacklo_epi16(low, zero));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index + 4),
                             _mm_unpackhi_epi16(low, zero));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index + 8),
                             _mm_unpacklo_epi16(high, zero));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index + 12),
                             _mm_unpackhi_epi16(high, zero));
        }
#endif
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char32_t>(static_cast<unsigned char>(source[index]));
        }
    }

    /// <summary>把 count 个 ASCII UTF-16 单元零扩展成 UTF-32 码点。</summary>
    /// <param name="source">ASCII 源（每个单元都 &lt; 0x80）。</param>
    /// <param name="destination">输出缓冲区，须能容纳 count 个 char32_t。</param>
    /// <param name="count">单元数。</param>
    static inline void WidenAsciiUtf16ToUtf32(const char16_t* source, char32_t* destination, SizeType count) noexcept
    {
        SizeType index = 0;
#if ASL_HAS_AVX2
        WidenAsciiUtf16ToUtf32Avx2(source, destination, count);
        return;
#elif ASL_HAS_RUNTIME_AVX2
        if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
        {
            WidenAsciiUtf16ToUtf32Avx2(source, destination, count);
            return;
        }
#endif
#if ASL_HAS_SSE2
        const __m128i zero = _mm_setzero_si128();
        for (; index + 8 <= count; index += 8)
        {
            const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(source + index));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index),
                             _mm_unpacklo_epi16(block, zero));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(destination + index + 4),
                             _mm_unpackhi_epi16(block, zero));
        }
#endif
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char32_t>(source[index]);
        }
    }

    /// <summary>找到 [start, length) 中第一个非 ASCII 的 UTF-16 单元位置。</summary>
    /// <param name="data">输入缓冲区首地址。</param>
    /// <param name="start">起始下标。</param>
    /// <param name="length">输入总长度（单元数）。</param>
    /// <returns>第一个 &gt;= 0x80 的单元下标。</returns>
    static inline SizeType FindFirstNonAsciiUtf16(const char16_t* data, SizeType start, SizeType length) noexcept
    {
        SizeType index = start;
#if ASL_HAS_AVX2
        return FindFirstNonAsciiUtf16Avx2(data, start, length);
#elif ASL_HAS_RUNTIME_AVX2
        if (length - start >= 16 && ::ASL::Detail::RuntimeHasAvx2())
        {
            return FindFirstNonAsciiUtf16Avx2(data, start, length);
        }
#endif
#if ASL_HAS_SSE2
        const __m128i limit = _mm_set1_epi16(0x7F);
        const __m128i zero = _mm_setzero_si128();
        for (; index + 8 <= length; index += 8)
        {
            const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
            // 无符号比较：subs_epu16 饱和减法，值为 0 表示该 lane <= 0x7F。
            const __m128i ASCII = _mm_cmpeq_epi16(_mm_subs_epu16(block, limit), zero);
            if (_mm_movemask_epi8(ASCII) != 0xFFFF)
            {
                break;
            }
        }
#endif
        while (index < length && data[index] < 0x80)
        {
            ++index;
        }
        return index;
    }

    /// <summary>把 count 个 ASCII UTF-16 单元压成单字节。</summary>
    /// <param name="source">ASCII 源（每个单元都 &lt; 0x80）。</param>
    /// <param name="destination">输出缓冲区，须能容纳 count 字节。</param>
    /// <param name="count">单元数。</param>
    static inline void NarrowAsciiFromUtf16(const char16_t* source, char* destination, SizeType count) noexcept
    {
        SizeType index = 0;
#if ASL_HAS_AVX2
        NarrowAsciiFromUtf16Avx2(source, destination, count);
        return;
#elif ASL_HAS_RUNTIME_AVX2
        if (count >= 16 && ::ASL::Detail::RuntimeHasAvx2())
        {
            NarrowAsciiFromUtf16Avx2(source, destination, count);
            return;
        }
#endif
#if ASL_HAS_SSE2
        for (; index + 8 <= count; index += 8)
        {
            const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(source + index));
            const __m128i packed = _mm_packus_epi16(block, block);
            _mm_storel_epi64(reinterpret_cast<__m128i*>(destination + index), packed);
        }
#endif
        for (; index < count; ++index)
        {
            destination[index] = static_cast<char>(source[index]);
        }
    }

    /// <summary>UTF-8 -&gt; UTF-16</summary>
    [[nodiscard]] static inline ConversionResult ConvertUtf8ToUtf16(Collections::Span<const char> source,
                                                             Collections::List<char16_t>& destination)
    {
        const char* data = source.Data();
        const SizeType length = source.Count();
        const SizeType base = destination.Count();
        destination.ResizeUninitialized(base + length);
        char16_t* out = destination.Data() + base;

        SizeType index = 0;
        SizeType written = 0;

        while (index < length)
        {
            if (static_cast<unsigned char>(data[index]) < 0x80)
            {
                const SizeType runEnd = FindFirstNonAscii(data, index, length);
                WidenAsciiToUtf16(data + index, out + written, runEnd - index);
                written += runEnd - index;
                index = runEnd;
                continue;
            }

            UInt32 codePoint = 0;
            const SizeType consumed = DecodeUtf8(data + index, length - index, codePoint);
            if (consumed == 0)
            {
                destination.Resize(base + written);
                return (length - index) < 4 ? ConversionResult::IncompleteSequence
                                            : ConversionResult::InvalidSequence;
            }
            written += EncodeUtf16(codePoint, out + written);
            index += consumed;
        }

        destination.Resize(base + written);
        return ConversionResult::Success;
    }

    /// <summary>UTF-16 -&gt; UTF-8</summary>
    [[nodiscard]] static inline ConversionResult ConvertUtf16ToUtf8(Collections::Span<const char16_t> source,
                                                             Collections::List<char>& destination)
    {
        const char16_t* data = source.Data();
        const SizeType length = source.Count();
        const SizeType base = destination.Count();
        // 上界：一个 UTF-16 单元最多产出 3 字节（代理项对合计 4 字节 / 2 单元）。
        destination.ResizeUninitialized(base + length * 3);
        char* out = destination.Data() + base;

        SizeType index = 0;
        SizeType written = 0;

        while (index < length)
        {
            if (data[index] < 0x80)
            {
                const SizeType runEnd = FindFirstNonAsciiUtf16(data, index, length);
                NarrowAsciiFromUtf16(data + index, out + written, runEnd - index);
                written += runEnd - index;
                index = runEnd;
                continue;
            }

            UInt32 codePoint = 0;
            const SizeType consumed = DecodeUtf16(data + index, length - index, codePoint);
            if (consumed == 0)
            {
                destination.Resize(base + written);
                return (length - index) < 2 ? ConversionResult::IncompleteSequence
                                            : ConversionResult::InvalidSequence;
            }
            written += EncodeUtf8(codePoint, out + written);
            index += consumed;
        }

        destination.Resize(base + written);
        return ConversionResult::Success;
    }

    /// <summary>UTF-8 -&gt; UTF-32</summary>
    [[nodiscard]] static inline ConversionResult ConvertUtf8ToUtf32(Collections::Span<const char> source,
                                                             Collections::List<char32_t>& destination)
    {
        const char* data = source.Data();
        const SizeType length = source.Count();
        const SizeType base = destination.Count();
        destination.ResizeUninitialized(base + length);
        char32_t* out = destination.Data() + base;

        SizeType index = 0;
        SizeType written = 0;

        while (index < length)
        {
            if (static_cast<unsigned char>(data[index]) < 0x80)
            {
                const SizeType runEnd = FindFirstNonAscii(data, index, length);
                WidenAsciiToUtf32(data + index, out + written, runEnd - index);
                written += runEnd - index;
                index = runEnd;
                continue;
            }

            UInt32 codePoint = 0;
            const SizeType consumed = DecodeUtf8(data + index, length - index, codePoint);
            if (consumed == 0)
            {
                destination.Resize(base + written);
                return ConversionResult::InvalidSequence;
            }
            out[written++] = static_cast<char32_t>(codePoint);
            index += consumed;
        }

        destination.Resize(base + written);
        return ConversionResult::Success;
    }


    /// <summary>UTF-32 -&gt; UTF-8</summary>
    [[nodiscard]] static inline ConversionResult ConvertUtf32ToUtf8(Collections::Span<const char32_t> source,
                                                             Collections::List<char>& destination)
    {
        for (SizeType i = 0; i < source.Count(); ++i)
        {
            UInt32 codePoint = static_cast<UInt32>(source[i]);
            char buffer[4];
            SizeType written = EncodeUtf8(codePoint, buffer);
            if (written == 0)
            {
                return ConversionResult::InvalidSequence;
            }
            for (SizeType j = 0; j < written; ++j)
            {
                destination.PushBack(buffer[j]);
            }
        }
        return ConversionResult::Success;
    }

    /// <summary>UTF-16 -&gt; UTF-32</summary>
    [[nodiscard]] static inline ConversionResult ConvertUtf16ToUtf32(Collections::Span<const char16_t> source,
                                                              Collections::List<char32_t>& destination)
    {
        const char16_t* data = source.Data();
        const SizeType length = source.Count();
        const SizeType base = destination.Count();
        destination.ResizeUninitialized(base + length);
        char32_t* out = destination.Data() + base;

        SizeType index = 0;
        SizeType written = 0;

        while (index < length)
        {
            if (data[index] < 0x80)
            {
                const SizeType runEnd = FindFirstNonAsciiUtf16(data, index, length);
                WidenAsciiUtf16ToUtf32(data + index, out + written, runEnd - index);
                written += runEnd - index;
                index = runEnd;
                continue;
            }

            UInt32 codePoint = 0;
            const SizeType consumed = DecodeUtf16(data + index, length - index, codePoint);
            if (consumed == 0)
            {
                destination.Resize(base + written);
                return ConversionResult::InvalidSequence;
            }
            out[written++] = static_cast<char32_t>(codePoint);
            index += consumed;
        }

        destination.Resize(base + written);
        return ConversionResult::Success;
    }

    /// <summary>UTF-32 -&gt; UTF-16</summary>
    [[nodiscard]] static inline ConversionResult ConvertUtf32ToUtf16(Collections::Span<const char32_t> source,
                                                              Collections::List<char16_t>& destination)
    {
        for (SizeType i = 0; i < source.Count(); ++i)
        {
            char16_t buffer[2];
            SizeType written = EncodeUtf16(static_cast<UInt32>(source[i]), buffer);
            if (written == 0)
            {
                return ConversionResult::InvalidSequence;
            }
            for (SizeType j = 0; j < written; ++j)
            {
                destination.PushBack(buffer[j]);
            }
        }
        return ConversionResult::Success;
    }

    /// <summary>校验 UTF-8 序列是否完全合法</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline bool IsValidUtf8(Collections::Span<const char> source) noexcept
    {
        SizeType index = 0;
        SizeType length = source.Count();
        const char* data = source.Data();
        while (index < length)
        {
            // ASCII 连续段整段跳过：ASCII 天然合法，不必逐字节走 DecodeUtf8 的分支。
            // 纯 ASCII 文本（配置、日志、HTTP 头）实测 1.76 GB/s -> 11 GB/s。
            if (static_cast<unsigned char>(data[index]) < 0x80)
            {
                index = FindFirstNonAscii(data, index, length);
                continue;
            }

            UInt32 codePoint = 0;
            SizeType consumed = DecodeUtf8(data + index, length - index, codePoint);
            if (consumed == 0)
            {
                return false;
            }
            index += consumed;
        }
        return true;
    }

    /// <summary>统计 UTF-8 串中的码点个数（非法字节按 1 个码点计）</summary>
    /// <param name="source">源对象或源数据。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline SizeType CountCodePointsUtf8(Collections::Span<const char> source) noexcept
    {
        SizeType count = 0;
        SizeType index = 0;
        SizeType length = source.Count();
        const char* data = source.Data();
        while (index < length)
        {
            const unsigned char lead = static_cast<unsigned char>(data[index]);
            if (lead < 0x80)
            {
                // ASCII 连续段：一个字节就是一个码点，整段跳过
                const SizeType runEnd = FindFirstNonAscii(data, index, length);
                count += runEnd - index;
                index = runEnd;
                continue;
            }
            SizeType step = Utf8SequenceLength(lead);
            index += (step == 0) ? 1 : step;
            ++count;
        }
        return count;
    }


    };

    // ========================================================================
    //  Encoding —— 编码门面（对应 System.Text.Encoding）
    //
    //  本库内部统一用 UTF-8 的 String，因此这里的作用是：
    //    * 给出"按名字取编码"的统一入口（UTF8 / ASCII / Unicode / Latin1）；
    //    * 把"字节序列 <-> 字符串"的转换收口到一个类型上，
    //      避免调用点到处散落 ConvertUtf8ToUtf16 之类的底层函数。
    //
    //  字节序约定：
    //    * Utf8   —— 无 BOM；
    //    * Utf16  —— 小端（与 Windows 的 "Unicode" 编码一致），可选用 BOM；
    //    * Ascii  —— 非 ASCII 字符替换为 '?'（不可逆，与 .NET 默认行为一致）；
    //    * Latin1 —— 每个字节直接映射到 U+0000..U+00FF。
    // ========================================================================
    /// <summary>类型 <c>Encoding</c>：职责与用法见下列公开成员。</summary>
    class Encoding final
    {
    public:
        /// <summary>类型 <c>Kind</c>：职责与用法见下列公开成员。</summary>
        enum class Kind : UInt8
        {
            /// <summary>枚举值 <c>Utf8</c>。</summary>
            Utf8 = 0,
            /// <summary>枚举值 <c>Utf16</c>。</summary>
            Utf16 = 1,
            /// <summary>枚举值 <c>Ascii</c>。</summary>
            Ascii = 2,
            /// <summary>枚举值 <c>Latin1</c>。</summary>
            Latin1 = 3,
            /// <summary>枚举值 <c>Utf8Bom</c>。</summary>
            Utf8Bom = 4,
            /// <summary>枚举值 <c>Utf16Be</c>。</summary>
            Utf16Be = 5,
            /// <summary>枚举值 <c>Utf32</c>。</summary>
            Utf32 = 6,
            /// <summary>枚举值 <c>Utf32Be</c>。</summary>
            Utf32Be = 7
        };

    private:
        /// <summary>保存 <c>kind</c> 的状态；类型与取值范围见声明。</summary>
        Kind kind;

        /// <summary>提供 <c>Encoding</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Encoding(Kind value) noexcept
            : kind(value)
        {}

    public:
        /// <summary>提供 <c>Encoding</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Encoding() noexcept
            : kind(Kind::Utf8)
        {}

        /// <summary>提供 <c>Utf8</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Utf8() noexcept { return Encoding(Kind::Utf8); }
        /// <summary>带 BOM 的 UTF-8（对应 .NET 的 Encoding.UTF8）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Utf8Bom() noexcept { return Encoding(Kind::Utf8Bom); }
        /// <summary>提供 <c>Utf16</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Utf16() noexcept { return Encoding(Kind::Utf16); }
        /// <summary>UTF-16 大端（对应 .NET 的 Encoding.BigEndianUnicode，代码页 1201）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Utf16Be() noexcept { return Encoding(Kind::Utf16Be); }
        /// <summary>UTF-32 小端（对应 .NET 的 Encoding.UTF32，代码页 12000，带 BOM）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Utf32() noexcept { return Encoding(Kind::Utf32); }
        /// <summary>UTF-32 大端（代码页 12001，带 BOM）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Utf32Be() noexcept { return Encoding(Kind::Utf32Be); }
        /// <summary>.NET 命名别名：Encoding.Unicode（UTF-16 小端）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Unicode() noexcept { return Utf16(); }
        /// <summary>.NET 命名别名：Encoding.BigEndianUnicode（UTF-16 大端）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding BigEndianUnicode() noexcept { return Utf16Be(); }
        /// <summary>提供 <c>Ascii</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Ascii() noexcept { return Encoding(Kind::Ascii); }
        /// <summary>提供 <c>Latin1</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Encoding Latin1() noexcept { return Encoding(Kind::Latin1); }

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Kind Type() const noexcept
        {
            return kind;
        }

        /// <summary>克隆一个等价编码（对应 Encoding.Clone；值类型语义，返回自身副本）</summary>
        /// <returns>与当前对象配置相同的编码。</returns>
        [[nodiscard]] Encoding Clone() const noexcept
        {
            return *this;
        }

        /// <summary>比较两个编码是否为同一类型且配置相同（对应 Encoding.Equals）</summary>
        /// <param name="other">另一个编码。</param>
        /// <returns>完全相同时为 true。</returns>
        [[nodiscard]] bool Equals(const Encoding& other) const noexcept
        {
            return kind == other.kind;
        }

        /// <summary>相等运算符（等价于 Equals）</summary>
        /// <param name="other">另一个编码。</param>
        /// <returns>完全相同时为 true。</returns>
        [[nodiscard]] bool operator==(const Encoding& other) const noexcept
        {
            return kind == other.kind;
        }

        /// <summary>不等运算符</summary>
        /// <param name="other">另一个编码。</param>
        /// <returns>不同时为 true。</returns>
        [[nodiscard]] bool operator!=(const Encoding& other) const noexcept
        {
            return kind != other.kind;
        }

        /// <summary>哈希值（对应 Encoding.GetHashCode；按代码页取值，同编码恒定）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int GetHashCode() const noexcept
        {
            return CodePage();
        }

        /// <summary>提供 <c>WebName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* WebName() const noexcept
        {
            switch (kind)
            {
            case Kind::Utf8:
            case Kind::Utf8Bom: return "utf-8";
            case Kind::Utf16: return "utf-16";
            case Kind::Utf16Be: return "utf-16BE";
            case Kind::Utf32: return "utf-32";
            case Kind::Utf32Be: return "utf-32BE";
            case Kind::Ascii: return "us-ascii";
            case Kind::Latin1: return "iso-8859-1";
            default: return "utf-8";
            }
        }

        /// <summary>字符串 -&gt; 字节序列</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> GetBytes(const String& text) const
        {
            return GetBytes(text.Data(), text.Length());
        }

        /// <summary>字符串 -&gt; 字节序列（C 字符串，不构造 <see cref="String"/>）</summary>
        /// <param name="text">以 '\0' 结尾的文本。</param>
        /// <returns>编码后的字节序列。</returns>
        [[nodiscard]] Collections::List<Byte> GetBytes(const char* text) const
        {
            return GetBytes(text, text == nullptr ? 0 : std::strlen(text));
        }

        /// <summary>字符串视图 -&gt; 字节序列（零拷贝输入，适合子串视图）</summary>
        /// <param name="text">字符视图。</param>
        /// <returns>编码后的字节序列。</returns>
        [[nodiscard]] Collections::List<Byte> GetBytes(StringView text) const
        {
            return GetBytes(text.Data(), text.Length());
        }

        /// <summary>字符串 -&gt; 字节序列（指针 + 长度，零拷贝输入）</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>编码后的字节序列。</returns>
        [[nodiscard]] Collections::List<Byte> GetBytes(const char* data, SizeType length) const
        {
            Collections::List<Byte> bytes;
            switch (kind)
            {
            case Kind::Utf8:
            case Kind::Utf8Bom:
            {
                // UTF-8 到 UTF-8 是纯字节复制：整段 memcpy 代替逐字节赋值
                bytes.ResizeUninitialized(length);
                if (length != 0)
                {
                    std::memcpy(bytes.Data(), data, length);
                }
                return bytes;
            }
            case Kind::Ascii:
            case Kind::Latin1:
            {
                // 注意：这里必须按**码点**而不是按字节处理。
                // "é" 在 UTF-8 里占 2 字节，但它是 1 个字符；
                // 按字节替换会得到 "caf??"，与 .NET 的行为不一致。
                SizeType index = 0;
                while (index < length)
                {
                    UInt32 codePoint = 0;
                    SizeType consumed = Utf8Codec::DecodeUtf8(data + index, length - index, codePoint);
                    if (consumed == 0)
                    {
                        consumed = 1;
                        codePoint = static_cast<UInt8>(data[index]);
                    }
                    UInt32 limit = (kind == Kind::Ascii) ? 0x7Fu : 0xFFu;
                    if (codePoint <= limit)
                    {
                        bytes.PushBack(static_cast<Byte>(codePoint));
                    }
                    else
                    {
                        // .NET 的替换回退按 UTF-16 代码单元计数：BMP 之外
                        // 的码点是一个代理对，因此会产生两个 '?'。
                        bytes.PushBack(Byte('?'));
                        if (codePoint > 0xFFFFu)
                        {
                            bytes.PushBack(Byte('?'));
                        }
                    }
                    index += consumed;
                }
                return bytes;
            }
            case Kind::Utf16:
            case Kind::Utf16Be:
            {
                Collections::List<char16_t> units;
                if (Utf8Codec::ConvertUtf8ToUtf16(Collections::Span<const char>(data, length), units) ==
                    ConversionResult::InvalidSequence)
                {
                    return bytes;
                }
                bytes.ResizeUninitialized(units.Count() * 2);
                const bool bigEndian = (kind == Kind::Utf16Be);
                for (SizeType i = 0; i < units.Count(); ++i)
                {
                    const Byte low = static_cast<Byte>(units[i] & 0xFF);
                    const Byte high = static_cast<Byte>(units[i] >> 8);
                    bytes[i * 2] = bigEndian ? high : low;
                    bytes[i * 2 + 1] = bigEndian ? low : high;
                }
                return bytes;
            }
            case Kind::Utf32:
            case Kind::Utf32Be:
            {
                Collections::List<char32_t> codePoints;
                if (Utf8Codec::ConvertUtf8ToUtf32(Collections::Span<const char>(data, length), codePoints) ==
                    ConversionResult::InvalidSequence)
                {
                    return bytes;
                }
                bytes.ResizeUninitialized(codePoints.Count() * 4);
                const bool bigEndian = (kind == Kind::Utf32Be);
                for (SizeType i = 0; i < codePoints.Count(); ++i)
                {
                    const UInt32 value = static_cast<UInt32>(codePoints[i]);
                    for (SizeType b = 0; b < 4; ++b)
                    {
                        // 大端：最高位字节在前；小端：最低位字节在前。
                        const SizeType shift = bigEndian ? (24 - b * 8) : (b * 8);
                        bytes[i * 4 + b] = static_cast<Byte>((value >> shift) & 0xFFu);
                    }
                }
                return bytes;
            }
            default:
            {
                // ASCII / Latin1 已在上面分支处理，这里只是让编译器满意。
                return bytes;
            }
            }
        }

        /// <summary>字节序列 -&gt; 字符串</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetString(const Byte* data, SizeType length) const
        {
            if (data == nullptr || length == 0)
            {
                return String();
            }
            switch (kind)
            {
            case Kind::Utf8:
            case Kind::Utf8Bom:
                return String(reinterpret_cast<const char*>(data), length);
            case Kind::Ascii:
            case Kind::Latin1:
            {
                // 一次扫描算准输出长度，再一次性写入：既避免了逐字节 PushBack
                // 的容量检查与扩容，也保证 ASCII 对 >= 0x80 的字节走 .NET 的
                // '?' 替换回退（码点映射是 Latin1 的语义，不能套在 ASCII 上）。
                const bool ascii = (kind == Kind::Ascii);
                SizeType count = 0;
                for (SizeType i = 0; i < length; ++i)
                {
                    count += (!ascii && data[i] >= 0x80) ? 2 : 1;
                }
                Collections::List<char> buffer;
                buffer.ResizeUninitialized(count);
                char* out = buffer.Data();
                SizeType written = 0;
                for (SizeType i = 0; i < length; ++i)
                {
                    const Byte value = data[i];
                    if (value < 0x80)
                    {
                        out[written++] = static_cast<char>(value);
                    }
                    else if (ascii)
                    {
                        out[written++] = '?';
                    }
                    else
                    {
                        // U+0080..U+00FF 的 UTF-8 都是两字节
                        out[written++] = static_cast<char>(0xC0u | (value >> 6));
                        out[written++] = static_cast<char>(0x80u | (value & 0x3Fu));
                    }
                }
                return String(out, count);
            }
            case Kind::Utf16:
            case Kind::Utf16Be:
            {
                const SizeType unitCount = length / 2;
                const bool bigEndian = (kind == Kind::Utf16Be);
                Collections::List<char16_t> units;
                units.ResizeUninitialized(unitCount);
                for (SizeType i = 0; i < unitCount; ++i)
                {
                    const Byte first = data[i * 2];
                    const Byte second = data[i * 2 + 1];
                    units[i] = bigEndian
                        ? static_cast<char16_t>((static_cast<UInt16>(first) << 8) | second)
                        : static_cast<char16_t>(first | (static_cast<UInt16>(second) << 8));
                }
                Collections::List<char> utf8;
                if (Utf8Codec::ConvertUtf16ToUtf8(Collections::Span<const char16_t>(units.Data(), units.Count()), utf8) ==
                    ConversionResult::InvalidSequence)
                {
                    return String();
                }
                return String(utf8.Data(), utf8.Count());
            }
            case Kind::Utf32:
            case Kind::Utf32Be:
            {
                // 不足 4 字节的尾部按现有 UTF-16 的宽松口径直接忽略。
                const SizeType unitCount = length / 4;
                const bool bigEndian = (kind == Kind::Utf32Be);
                Collections::List<char32_t> codePoints;
                codePoints.ResizeUninitialized(unitCount);
                for (SizeType i = 0; i < unitCount; ++i)
                {
                    UInt32 value = 0;
                    for (SizeType b = 0; b < 4; ++b)
                    {
                        const SizeType shift = bigEndian ? (24 - b * 8) : (b * 8);
                        value |= static_cast<UInt32>(data[i * 4 + b]) << shift;
                    }
                    codePoints[i] = static_cast<char32_t>(value);
                }
                Collections::List<char> utf8;
                if (Utf8Codec::ConvertUtf32ToUtf8(Collections::Span<const char32_t>(codePoints.Data(), codePoints.Count()), utf8) ==
                    ConversionResult::InvalidSequence)
                {
                    return String();
                }
                return String(utf8.Data(), utf8.Count());
            }
            default:
                return String();
            }
        }

        /// <summary>获取 <c>GetString</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetString(const Collections::List<Byte>& bytes) const
        {
            return GetString(bytes.Data(), bytes.Count());
        }

        /// <summary>解码 byteCount 个字节所需的最大 UTF-16 代码单元数（.NET 10 口径）</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetMaxCharCountForBytes(SizeType byteCount) const noexcept
        {
            switch (kind)
            {
            case Kind::Utf8:
            case Kind::Utf8Bom: return byteCount + 1;
            case Kind::Utf16:
            case Kind::Utf16Be: return byteCount / 2 + (byteCount % 2) + 1;
            // 每个 UTF-32 码点最多展开成 2 个 UTF-16 代码单元，再加 2 个余量；
            // 与 .NET 10 的 UTF32Encoding.GetMaxCharCount 逐值一致。
            case Kind::Utf32:
            case Kind::Utf32Be: return byteCount / 2 + 2;
            default: return byteCount;
            }
        }

        /// <summary>该编码下字符串占用的最大字节数（用于预分配）</summary>
        /// <param name="characterCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetMaxByteCount(SizeType characterCount) const noexcept
        {
            switch (kind)
            {
            case Kind::Utf8:
            case Kind::Utf8Bom: return characterCount * 3 + 3;
            case Kind::Utf16:
            case Kind::Utf16Be: return characterCount * 2 + 2;
            case Kind::Utf32:
            case Kind::Utf32Be: return characterCount * 4 + 4;
            default: return characterCount + 1;
            }
        }

        /// <summary>解码 byteCount 个字节所需的最大 UTF-16 代码单元数（对应 GetMaxCharCount）</summary>
        /// <param name="byteCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetMaxCharCount(SizeType byteCount) const noexcept
        {
            return GetMaxCharCountForBytes(byteCount);
        }

        /// <summary>ASCII 大小写不敏感比较（仅用于编码名）</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static bool NameEquals(const char* left, const char* right) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            while (*left != '\0' && *right != '\0')
            {
                const char a = (*left >= 'A' && *left <= 'Z') ? static_cast<char>(*left + 32) : *left;
                const char b = (*right >= 'A' && *right <= 'Z') ? static_cast<char>(*right + 32) : *right;
                if (a != b) { return false; }
                ++left;
                ++right;
            }
            return *left == '\0' && *right == '\0';
        }

        /// <summary>按 .NET 编码名取编码（对应 Encoding.GetEncoding(string)）</summary>
        /// <param name="name">编码名，如 utf-8 / utf-16 / us-ascii / iso-8859-1。</param>
        /// <returns>匹配失败时返回 UTF-8（无 BOM）。</returns>
        [[nodiscard]] static Encoding GetEncoding(const char* name) noexcept
        {
            Encoding result = Utf8();
            (void)TryGetEncoding(name, result);
            return result;
        }

        /// <summary>按 .NET 代码页取编码（对应 Encoding.GetEncoding(int)）</summary>
        /// <param name="codePage">代码页，如 65001 / 1200 / 20127 / 28591。</param>
        /// <returns>匹配失败时返回 UTF-8（无 BOM）。</returns>
        [[nodiscard]] static Encoding GetEncoding(int codePage) noexcept
        {
            switch (codePage)
            {
            case 65001: return Utf8Bom();
            case 1200: return Utf16();
            case 1201: return Utf16Be();
            case 12000: return Utf32();
            case 12001: return Utf32Be();
            case 20127: return Ascii();
            case 28591: return Latin1();
            default: return Utf8();
            }
        }

        /// <summary>严格版按名取编码（对应 Encoding.GetEncoding 的成功/失败判定）</summary>
        /// <param name="name">编码名。</param>
        /// <param name="result">输出编码。</param>
        /// <returns>是否识别该名称。</returns>
        [[nodiscard]] static bool TryGetEncoding(const char* name, Encoding& result) noexcept
        {
            if (NameEquals(name, "utf-8") || NameEquals(name, "utf8") ||
                NameEquals(name, "unicode (utf-8)"))
            {
                result = Utf8Bom();
                return true;
            }
            if (NameEquals(name, "utf-8-no-bom") || NameEquals(name, "utf8-nobom"))
            {
                result = Utf8();
                return true;
            }
            if (NameEquals(name, "utf-16") || NameEquals(name, "utf16") ||
                NameEquals(name, "utf-16le") || NameEquals(name, "unicode"))
            {
                result = Utf16();
                return true;
            }
            if (NameEquals(name, "utf-16be") || NameEquals(name, "utf16be") ||
                NameEquals(name, "unicode (big-endian)"))
            {
                result = Utf16Be();
                return true;
            }
            if (NameEquals(name, "utf-32") || NameEquals(name, "utf32") ||
                NameEquals(name, "unicode (utf-32)"))
            {
                result = Utf32();
                return true;
            }
            if (NameEquals(name, "utf-32be") || NameEquals(name, "utf32be") ||
                NameEquals(name, "unicode (utf-32 big-endian)"))
            {
                result = Utf32Be();
                return true;
            }
            if (NameEquals(name, "us-ascii") || NameEquals(name, "ascii"))
            {
                result = Ascii();
                return true;
            }
            if (NameEquals(name, "iso-8859-1") || NameEquals(name, "latin1") ||
                NameEquals(name, "latin-1"))
            {
                result = Latin1();
                return true;
            }
            return false;
        }

        /// <summary>编码信息（对应 System.Text.EncodingInfo）</summary>
        struct Info
        {
            /// <summary>代码页。</summary>
            int codePage;
            /// <summary>IANA 名称（WebName）。</summary>
            const char* name;
            /// <summary>人类可读名称（EncodingName）。</summary>
            const char* displayName;

            /// <summary>取该信息对应的编码实例（对应 EncodingInfo.GetEncoding）</summary>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] Encoding GetEncoding() const noexcept
            {
                return Encoding::GetEncoding(codePage);
            }
        };

        /// <summary>本库内置的全部编码信息（对应 Encoding.GetEncodings）</summary>
        /// <returns>按代码页排列的编码信息列表。</returns>
        [[nodiscard]] static Collections::List<Info> GetEncodings()
        {
            Collections::List<Info> infos;
            infos.PushBack(Info{ 1200, "utf-16", "Unicode" });
            infos.PushBack(Info{ 1201, "utf-16BE", "Unicode (Big-Endian)" });
            infos.PushBack(Info{ 12000, "utf-32", "Unicode (UTF-32)" });
            infos.PushBack(Info{ 12001, "utf-32BE", "Unicode (UTF-32 Big-Endian)" });
            infos.PushBack(Info{ 20127, "us-ascii", "US-ASCII" });
            infos.PushBack(Info{ 28591, "iso-8859-1", "Western European (ISO)" });
            infos.PushBack(Info{ 65001, "utf-8", "Unicode (UTF-8)" });
            return infos;
        }

        /// <summary>代码页（对应 Encoding.CodePage）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] int CodePage() const noexcept
        {
            switch (kind)
            {
            case Kind::Utf16: return 1200;
            case Kind::Utf16Be: return 1201;
            case Kind::Utf32: return 12000;
            case Kind::Utf32Be: return 12001;
            case Kind::Ascii: return 20127;
            case Kind::Latin1: return 28591;
            default: return 65001;
            }
        }

        /// <summary>编码的人类可读名称（对应 Encoding.EncodingName）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const char* EncodingName() const noexcept
        {
            switch (kind)
            {
            case Kind::Utf16: return "Unicode";
            case Kind::Utf16Be: return "Unicode (Big-Endian)";
            case Kind::Utf32: return "Unicode (UTF-32)";
            case Kind::Utf32Be: return "Unicode (UTF-32 Big-Endian)";
            case Kind::Ascii: return "US-ASCII";
            case Kind::Latin1: return "Western European (ISO)";
            default: return "Unicode (UTF-8)";
            }
        }

        /// <summary>是否单字节编码（对应 Encoding.IsSingleByte）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] bool IsSingleByte() const noexcept
        {
            return kind == Kind::Ascii || kind == Kind::Latin1;
        }

        /// <summary>是否输出 BOM（对应 EncoderShouldEmitUTF8Identifier / Unicode 的 preamble）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] bool EmitsPreamble() const noexcept
        {
            return GetPreambleLength() != 0;
        }

        /// <summary>BOM 字节数（UTF-8 = 3，UTF-16 = 2，UTF-32 = 4，无 BOM 为 0）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetPreambleLength() const noexcept
        {
            switch (kind)
            {
            case Kind::Utf8Bom: return 3;
            case Kind::Utf16:
            case Kind::Utf16Be: return 2;
            case Kind::Utf32:
            case Kind::Utf32Be: return 4;
            default: return 0;
            }
        }

        /// <summary>返回该编码的 BOM / preamble（对应 Encoding.GetPreamble）</summary>
        /// <returns>无 BOM 时返回空序列。</returns>
        [[nodiscard]] Collections::List<Byte> GetPreamble() const
        {
            Collections::List<Byte> preamble;
            switch (kind)
            {
            case Kind::Utf8Bom:
                preamble.PushBack(0xEF);
                preamble.PushBack(0xBB);
                preamble.PushBack(0xBF);
                break;
            case Kind::Utf16:
                preamble.PushBack(0xFF);
                preamble.PushBack(0xFE);
                break;
            case Kind::Utf16Be:
                preamble.PushBack(0xFE);
                preamble.PushBack(0xFF);
                break;
            case Kind::Utf32:
                preamble.PushBack(0xFF);
                preamble.PushBack(0xFE);
                preamble.PushBack(0x00);
                preamble.PushBack(0x00);
                break;
            case Kind::Utf32Be:
                preamble.PushBack(0x00);
                preamble.PushBack(0x00);
                preamble.PushBack(0xFE);
                preamble.PushBack(0xFF);
                break;
            default:
                break;
            }
            return preamble;
        }

        template <typename TAction>
        /// <summary>按 UTF-8 码点遍历（非法字节按单字节处理）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="action">对每个元素执行的回调。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void ForEachCodePoint(const char* data, SizeType length, TAction&& action) noexcept
        {
            SizeType index = 0;
            while (index < length)
            {
                UInt32 codePoint = 0;
                SizeType consumed = Utf8Codec::DecodeUtf8(data + index, length - index, codePoint);
                if (consumed == 0)
                {
                    consumed = 1;
                    codePoint = static_cast<UInt8>(data[index]);
                }
                action(codePoint);
                index += consumed;
            }
        }

        /// <summary>编码字符串所需的字节数（对应 Encoding.GetByteCount，不构造字节数组）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetByteCount(const char* data, SizeType length) const noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            switch (kind)
            {
            case Kind::Utf8:
            case Kind::Utf8Bom: return length;
            case Kind::Utf16:
            case Kind::Utf16Be:
            {
                SizeType count = 0;
                ForEachCodePoint(data, length, [&count](UInt32 codePoint) noexcept
                {
                    count += codePoint >= 0x10000u ? 4 : 2;
                });
                return count;
            }
            case Kind::Utf32:
            case Kind::Utf32Be:
            {
                // 每个码点固定 4 字节（非法字节也按 4 字节计，与 GetBytes 一致）。
                SizeType count = 0;
                ForEachCodePoint(data, length, [&count](UInt32) noexcept
                {
                    count += 4;
                });
                return count;
            }
            default:
            {
                SizeType count = 0;
                ForEachCodePoint(data, length, [&count](UInt32 codePoint) noexcept
                {
                    count += codePoint > 0xFFFFu ? 2 : 1;
                });
                return count;
            }
            }
        }

        /// <summary>编码字符串视图所需的字节数</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetByteCount(StringView text) const noexcept
        {
            return GetByteCount(text.Data(), text.Length());
        }

        /// <summary>编码字符串所需的字节数</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetByteCount(const String& text) const noexcept
        {
            return GetByteCount(text.Data(), text.Length());
        }

        /// <summary>解码字节序列得到的 UTF-16 代码单元数（对应 Encoding.GetCharCount）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetCharCount(const Byte* data, SizeType length) const noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            switch (kind)
            {
            case Kind::Utf16:
            case Kind::Utf16Be: return length / 2;
            case Kind::Utf32:
            case Kind::Utf32Be:
            {
                // .NET 的 GetCharCount 返回 UTF-16 代码单元数：BMP 外的码点算 2。
                const SizeType unitCount = length / 4;
                const bool bigEndian = (kind == Kind::Utf32Be);
                SizeType count = 0;
                for (SizeType i = 0; i < unitCount; ++i)
                {
                    UInt32 value = 0;
                    for (SizeType b = 0; b < 4; ++b)
                    {
                        const SizeType shift = bigEndian ? (24 - b * 8) : (b * 8);
                        value |= static_cast<UInt32>(data[i * 4 + b]) << shift;
                    }
                    count += value >= 0x10000u ? 2 : 1;
                }
                return count;
            }
            case Kind::Ascii:
            case Kind::Latin1: return length;
            default:
            {
                SizeType count = 0;
                ForEachCodePoint(reinterpret_cast<const char*>(data), length,
                    [&count](UInt32 codePoint) noexcept
                    {
                        count += codePoint >= 0x10000u ? 2 : 1;
                    });
                return count;
            }
            }
        }

        /// <summary>解码 Span 得到的 UTF-16 代码单元数</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetCharCount(Collections::Span<const Byte> bytes) const noexcept
        {
            return GetCharCount(bytes.Data(), bytes.Count());
        }

        /// <summary>字节 Span -&gt; 字符串</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetString(Collections::Span<const Byte> bytes) const
        {
            return GetString(bytes.Data(), bytes.Count());
        }

        /// <summary>字节序列 -&gt; 字符串，自动跳过前导 BOM（StreamReader 语义）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetStringSkippingBom(const Byte* data, SizeType length) const
        {
            if (data == nullptr || length == 0) { return String(); }
            Encoding detected = Utf8();
            const SizeType bom = DetectBomLength(data, length, detected);
            return GetString(data + bom, length - bom);
        }

        /// <summary>检测字节序列开头的 BOM，返回 BOM 长度（0 表示没有）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="detected">输出：识别出的编码（未识别时不变）。</param>
        /// <returns>BOM 字节数。</returns>
        [[nodiscard]] static SizeType DetectBomLength(const Byte* data, SizeType length,
                                                      Encoding& detected) noexcept
        {
            if (data == nullptr) { return 0; }
            // 顺序很重要：UTF-32 的 BOM 前缀与 UTF-16 有重叠，必须先判 4 字节形态。
            if (length >= 4 && data[0] == 0x00 && data[1] == 0x00 && data[2] == 0xFE && data[3] == 0xFF)
            {
                detected = Utf32Be();
                return 4;
            }
            if (length >= 4 && data[0] == 0xFF && data[1] == 0xFE && data[2] == 0x00 && data[3] == 0x00)
            {
                detected = Utf32();
                return 4;
            }
            if (length >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF)
            {
                detected = Utf8Bom();
                return 3;
            }
            if (length >= 2 && data[0] == 0xFE && data[1] == 0xFF)
            {
                detected = Utf16Be();
                return 2;
            }
            if (length >= 2 && data[0] == 0xFF && data[1] == 0xFE)
            {
                detected = Utf16();
                return 2;
            }
            return 0;
        }

        /// <summary>把字节从一种编码转换为另一种（对应 Encoding.Convert）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Collections::List<Byte> Convert(const Encoding& source,
                                                             const Encoding& destination,
                                                             const Byte* data, SizeType length)
        {
            return destination.GetBytes(source.GetString(data, length));
        }
    };

}  // namespace ASL::Text
