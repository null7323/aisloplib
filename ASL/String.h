#pragma once

#include "Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/String.h
//  不可变字符串 BasicString / 可变构建器 StringBuilder
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 不可变 + 引用计数共享缓冲：
//     尾部切片（SubString 到串末尾）与原串共享同一块内存；
//     零拷贝、零分配（.NET 的 String 亦是如此）。
//  2. CharTraits 负责所有字符级原语，并在 char / char16_t 上启用 AVX2 加速
//     （一次比较 16 / 32 字节，查找类操作提速 5~10 倍）。
//  3. 所有比较 / 查找操作都以“字符值”为单位，不做字节序相关的 memcmp，
//     保证 UTF-16 上的词典序正确。
//  4. 与 .NET 一致：字符串是 UTF-16 语义之外的“字符序列”，
//     这里以模板参数支持 char / wchar_t / char16_t / char32_t。
//     别名按字符宽度命名：U8String（= String，默认）/ U16String / U32String /
//     WString。字符宽度之间的转换在 Text/UnicodeString.h，不写死在 String 里。
// ============================================================================

#include "Collections/List.h"
#include "Core/Hash.h"
#include "Core/Traits.h"
#include "Core/CoreTraits.h"
#include "Core/Types.h"
#include "Memory/Memory.h"
#include "Memory/Pointer.h"

#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <new>
#include <ostream>
#include <string>
#include <type_traits>

namespace ASL
{
    namespace Detail
    {

        // --------------------------------------------------------------------
        //  AVX2 内核（1/2/4 字节字符全覆盖）
        //  编译时 -mavx2 直接内联；默认构建下作为 target("avx2") 函数存在，
        //  仅在 Detail::RuntimeHasAvx2() 为真且数据量足够时调用。
        // --------------------------------------------------------------------
        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 单字符首次查找内核（32 字节步进，覆盖 1/2/4 字节字符）。</summary>
        /// <param name="text">字符缓冲区首地址。</param>
        /// <param name="count">字符数。</param>
        /// <param name="target">目标字符。</param>
        /// <returns>首个匹配位置；未找到返回 nullptr。</returns>
        [[nodiscard]] inline const CharT* FindCharacterAvx2(const CharT* text, SizeType count, CharT target) noexcept
        {
            SizeType index = 0;
            if constexpr (sizeof(CharT) == 1)
            {
                const __m256i needle = _mm256_set1_epi8(static_cast<char>(target));
                for (; index + 32 <= count; index += 32)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)));
                    if (mask != 0)
                    {
                        return text + index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                const __m256i needle = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(target)));
                for (; index + 16 <= count; index += 16)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi16(block, needle)));
                    if (mask != 0)
                    {
                        return text + index +
                               static_cast<SizeType>(BitOperations::CountTrailingZeros(mask) / 2);
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                const __m256i needle = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(target)));
                for (; index + 8 <= count; index += 8)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index));
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(block, needle))));
                    if (mask != 0)
                    {
                        return text + index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                    }
                }
            }
            for (; index < count; ++index)
            {
                if (text[index] == target)
                {
                    return text + index;
                }
            }
            return nullptr;
        }

        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 从尾部向前查找字符的内核。</summary>
        /// <param name="text">字符缓冲区首地址。</param>
        /// <param name="count">字符数。</param>
        /// <param name="target">目标字符。</param>
        /// <returns>最后一个匹配位置；未找到返回 nullptr。</returns>
        [[nodiscard]] inline const CharT* FindLastCharacterAvx2(const CharT* text, SizeType count, CharT target) noexcept
        {
            SizeType index = count;
            if constexpr (sizeof(CharT) == 1)
            {
                const __m256i needle = _mm256_set1_epi8(static_cast<char>(target));
                while (index >= 32)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index - 32));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)));
                    if (mask != 0)
                    {
                        const int bit = 31 - BitOperations::CountLeadingZeros(mask);
                        return text + index - 32 + static_cast<SizeType>(bit);
                    }
                    index -= 32;
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                const __m256i needle = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(target)));
                while (index >= 16)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index - 16));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi16(block, needle)));
                    if (mask != 0)
                    {
                        const int bit = (31 - BitOperations::CountLeadingZeros(mask)) / 2;
                        return text + index - 16 + static_cast<SizeType>(bit);
                    }
                    index -= 16;
                }
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                const __m256i needle = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(target)));
                while (index >= 8)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index - 8));
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(block, needle))));
                    if (mask != 0)
                    {
                        const int bit = 31 - BitOperations::CountLeadingZeros(mask);
                        return text + index - 8 + static_cast<SizeType>(bit);
                    }
                    index -= 8;
                }
            }
            while (index > 0)
            {
                --index;
                if (text[index] == target)
                {
                    return text + index;
                }
            }
            return nullptr;
        }

        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 多候选首次查找内核（最多 8 个候选，覆盖 1/2/4 字节字符）。</summary>
        /// <param name="text">字符缓冲区首地址。</param>
        /// <param name="count">字符数。</param>
        /// <param name="targets">候选字符数组。</param>
        /// <param name="targetCount">候选个数（1..8）。</param>
        /// <returns>首个命中任一候选的位置；未找到返回 nullptr。</returns>
        [[nodiscard]] inline const CharT* FindAnyCharacterAvx2(const CharT* text, SizeType count,
                                                               const CharT* targets,
                                                               SizeType targetCount) noexcept
        {
            SizeType index = 0;
            if constexpr (sizeof(CharT) == 1)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    needles[t] = _mm256_set1_epi8(static_cast<char>(targets[t]));
                }
                for (; index + 32 <= count; index += 32)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index));
                    __m256i equal = _mm256_cmpeq_epi8(block, needles[0]);
                    for (SizeType t = 1; t < targetCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi8(block, needles[t]));
                    }
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                    if (mask != 0)
                    {
                        return text + index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    needles[t] = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(targets[t])));
                }
                for (; index + 16 <= count; index += 16)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index));
                    __m256i equal = _mm256_cmpeq_epi16(block, needles[0]);
                    for (SizeType t = 1; t < targetCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi16(block, needles[t]));
                    }
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                    if (mask != 0)
                    {
                        return text + index +
                               static_cast<SizeType>(BitOperations::CountTrailingZeros(mask) / 2);
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    needles[t] = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(targets[t])));
                }
                for (; index + 8 <= count; index += 8)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index));
                    __m256i equal = _mm256_cmpeq_epi32(block, needles[0]);
                    for (SizeType t = 1; t < targetCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi32(block, needles[t]));
                    }
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_ps(_mm256_castsi256_ps(equal)));
                    if (mask != 0)
                    {
                        return text + index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                    }
                }
            }
            for (; index < count; ++index)
            {
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    if (text[index] == targets[t])
                    {
                        return text + index;
                    }
                }
            }
            return nullptr;
        }

        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 多候选反向查找内核（最多 8 个候选，覆盖 1/2/4 字节字符）。</summary>
        /// <param name="text">字符缓冲区首地址。</param>
        /// <param name="count">字符数。</param>
        /// <param name="targets">候选字符数组。</param>
        /// <param name="targetCount">候选个数（1..8）。</param>
        /// <returns>最后一个命中任一候选的位置；未找到返回 nullptr。</returns>
        [[nodiscard]] inline const CharT* FindLastAnyCharacterAvx2(const CharT* text, SizeType count,
                                                                   const CharT* targets,
                                                                   SizeType targetCount) noexcept
        {
            SizeType index = count;
            if constexpr (sizeof(CharT) == 1)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    needles[t] = _mm256_set1_epi8(static_cast<char>(targets[t]));
                }
                while (index >= 32)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index - 32));
                    __m256i equal = _mm256_cmpeq_epi8(block, needles[0]);
                    for (SizeType t = 1; t < targetCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi8(block, needles[t]));
                    }
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                    if (mask != 0)
                    {
                        const int bit = 31 - BitOperations::CountLeadingZeros(mask);
                        return text + index - 32 + static_cast<SizeType>(bit);
                    }
                    index -= 32;
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    needles[t] = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(targets[t])));
                }
                while (index >= 16)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index - 16));
                    __m256i equal = _mm256_cmpeq_epi16(block, needles[0]);
                    for (SizeType t = 1; t < targetCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi16(block, needles[t]));
                    }
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                    if (mask != 0)
                    {
                        const int bit = (31 - BitOperations::CountLeadingZeros(mask)) / 2;
                        return text + index - 16 + static_cast<SizeType>(bit);
                    }
                    index -= 16;
                }
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    needles[t] = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(targets[t])));
                }
                while (index >= 8)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(text + index - 8));
                    __m256i equal = _mm256_cmpeq_epi32(block, needles[0]);
                    for (SizeType t = 1; t < targetCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi32(block, needles[t]));
                    }
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_ps(_mm256_castsi256_ps(equal)));
                    if (mask != 0)
                    {
                        const int bit = 31 - BitOperations::CountLeadingZeros(mask);
                        return text + index - 8 + static_cast<SizeType>(bit);
                    }
                    index -= 8;
                }
            }
            while (index > 0)
            {
                --index;
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    if (text[index] == targets[t])
                    {
                        return text + index;
                    }
                }
            }
            return nullptr;
        }

        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 ASCII 大小写折叠内核（覆盖 1/2/4 字节字符，仅改 ASCII 字母）。</summary>
        /// <param name="destination">输出缓冲区（可与 source 相同）。</param>
        /// <param name="source">源字符缓冲区。</param>
        /// <param name="count">字符数。</param>
        /// <param name="toUpper">true 转大写、false 转小写。</param>
        inline void LowerUpperAsciiAvx2(CharT* destination, const CharT* source, SizeType count,
                                        bool toUpper) noexcept
        {
            SizeType index = 0;
            if constexpr (sizeof(CharT) == 1)
            {
                const __m256i lowerBound = _mm256_set1_epi8(static_cast<char>(toUpper ? 'a' - 1 : 'A' - 1));
                const __m256i upperBound = _mm256_set1_epi8(static_cast<char>(toUpper ? 'z' + 1 : 'Z' + 1));
                const __m256i delta = _mm256_set1_epi8(32);
                auto* out = reinterpret_cast<char*>(destination);
                const auto* in = reinterpret_cast<const char*>(source);
                for (; index + 32 <= count; index += 32)
                {
                    const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(in + index));
                    const __m256i above = _mm256_cmpgt_epi8(block, lowerBound);
                    const __m256i below = _mm256_cmpgt_epi8(upperBound, block);
                    const __m256i mask = _mm256_and_si256(above, below);
                    const __m256i shifted = toUpper
                        ? _mm256_sub_epi8(block, _mm256_and_si256(mask, delta))
                        : _mm256_add_epi8(block, _mm256_and_si256(mask, delta));
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(out + index), shifted);
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                const __m256i lowerBound = _mm256_set1_epi16(static_cast<short>(toUpper ? 'a' - 1 : 'A' - 1));
                const __m256i upperBound = _mm256_set1_epi16(static_cast<short>(toUpper ? 'z' + 1 : 'Z' + 1));
                const __m256i delta = _mm256_set1_epi16(32);
                for (; index + 16 <= count; index += 16)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(source + index));
                    const __m256i above = _mm256_cmpgt_epi16(block, lowerBound);
                    const __m256i below = _mm256_cmpgt_epi16(upperBound, block);
                    const __m256i mask = _mm256_and_si256(above, below);
                    const __m256i shifted = toUpper
                        ? _mm256_sub_epi16(block, _mm256_and_si256(mask, delta))
                        : _mm256_add_epi16(block, _mm256_and_si256(mask, delta));
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index), shifted);
                }
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                const __m256i lowerBound = _mm256_set1_epi32(toUpper ? 'a' - 1 : 'A' - 1);
                const __m256i upperBound = _mm256_set1_epi32(toUpper ? 'z' + 1 : 'Z' + 1);
                const __m256i delta = _mm256_set1_epi32(32);
                for (; index + 8 <= count; index += 8)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(source + index));
                    const __m256i above = _mm256_cmpgt_epi32(block, lowerBound);
                    const __m256i below = _mm256_cmpgt_epi32(upperBound, block);
                    const __m256i mask = _mm256_and_si256(above, below);
                    const __m256i shifted = toUpper
                        ? _mm256_sub_epi32(block, _mm256_and_si256(mask, delta))
                        : _mm256_add_epi32(block, _mm256_and_si256(mask, delta));
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(destination + index), shifted);
                }
            }
            for (; index < count; ++index)
            {
                const UInt32 code = static_cast<UInt32>(
                    static_cast<std::make_unsigned_t<CharT>>(source[index]));
                if (toUpper)
                {
                    destination[index] = static_cast<CharT>((code >= 'a' && code <= 'z') ? code - 32 : code);
                }
                else
                {
                    destination[index] = static_cast<CharT>((code >= 'A' && code <= 'Z') ? code + 32 : code);
                }
            }
        }
        template <typename CharT>
        /// <summary>
        /// 在 [text, text + count) 中查找一个字符。
        ///
        /// 单/双字节字符走 AVX2，其余（char32_t / 32 位 wchar_t）走标量。
        ///
        /// 为什么不用 memchr：实测过，并不划算。目标放在末尾的最坏情况下，
        /// 16 字节时 memchr 10.2ms、手写 AVX2 8.8ms；4KB 时 1.9ms 对 1.1ms。
        /// memchr 的调用开销和小长度的尾部处理吃掉了它的优势，而这里是
        /// IndexOf 的内层循环（每个候选位置都要调一次），敏感度很高。
        /// </summary>
        /// <param name="text">待搜索的字符缓冲区首地址，可为 nullptr（按空区间处理）。</param>
        /// <param name="count">要搜索的字符数；为 0 时直接返回 nullptr。</param>
        /// <param name="target">要定位的目标字符。</param>
        /// <returns>首个匹配字符的指针；未找到返回 nullptr。</returns>
        [[nodiscard]] inline const CharT* FindCharacter(const CharT* text, SizeType count, CharT target) noexcept
        {
            if (text == nullptr || count == 0)
            {
                return nullptr;
            }

#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2 || sizeof(CharT) == 4)
            {
#if ASL_HAS_AVX2
                return FindCharacterAvx2(text, count, target);
#else
                if (count * sizeof(CharT) >= 32 && RuntimeHasAvx2())
                {
                    return FindCharacterAvx2(text, count, target);
                }
#endif
            }
#endif
#if ASL_HAS_SSE2
            if constexpr (sizeof(CharT) == 1)
            {
                // 16 字节一组：16/17 字节的短串一次就命中，24 字节两次。
                const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
                SizeType index = 0;
                for (; index + 16 <= count; index += 16)
                {
                    const __m128i block =
                        _mm_loadu_si128(reinterpret_cast<const __m128i*>(text + index));
                    const int mask = _mm_movemask_epi8(_mm_cmpeq_epi8(block, needle));
                    if (mask != 0)
                    {
                        return text + index +
                               BitOperations::CountTrailingZeros(static_cast<UInt32>(mask));
                    }
                }
                for (; index < count; ++index)
                {
                    if (text[index] == target)
                    {
                        return text + index;
                    }
                }
                return nullptr;
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                // 8 个单元一组；每个单元占 movemask 的 2 位，所以位号要除以 2。
                const __m128i needle = _mm_set1_epi16(static_cast<short>(target));
                SizeType index = 0;
                for (; index + 8 <= count; index += 8)
                {
                    const __m128i block =
                        _mm_loadu_si128(reinterpret_cast<const __m128i*>(text + index));
                    const int mask = _mm_movemask_epi8(_mm_cmpeq_epi16(block, needle));
                    if (mask != 0)
                    {
                        return text + index +
                               (BitOperations::CountTrailingZeros(static_cast<UInt32>(mask)) / 2);
                    }
                }
                for (; index < count; ++index)
                {
                    if (text[index] == target)
                    {
                        return text + index;
                    }
                }
                return nullptr;
            }
#endif

#if !ASL_HAS_SSE2
            // 没有任何 SSE2 时不要退回朴素逐字节循环：那条路径在「未命中」时
            // 要扫完整个缓冲区，实测比 memchr 慢 10 倍以上（288 字节：68 ns 对 6 ns）。
            if constexpr (sizeof(CharT) == 1)
            {
                const void* found = std::memchr(text, static_cast<int>(static_cast<unsigned char>(target)), count);
                return static_cast<const CharT*>(found);
            }
#endif

            for (SizeType i = 0; i < count; ++i)
            {
                if (text[i] == target)
                {
                    return text + i;
                }
            }
            return nullptr;
        }

        /// <summary>从尾部向前查找字符（8 字节 SWAR 反向扫描 + 标量收尾）。</summary>
        /// <param name="text">字符缓冲区首地址。</param>
        /// <param name="count">字符数。</param>
        /// <param name="target">目标字符。</param>
        /// <returns>最后一个匹配位置；未找到返回 nullptr。</returns>
        template <typename CharT>
        [[nodiscard]] inline const CharT* FindLastCharacter(const CharT* text, SizeType count, CharT target) noexcept
        {
            if (text == nullptr || count == 0)
            {
                return nullptr;
            }
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2 || sizeof(CharT) == 4)
            {
#if ASL_HAS_AVX2
                return FindLastCharacterAvx2(text, count, target);
#else
                if (count * sizeof(CharT) >= 32 && RuntimeHasAvx2())
                {
                    return FindLastCharacterAvx2(text, count, target);
                }
#endif
            }
#endif
            if constexpr (sizeof(CharT) == 1)
            {
                const UInt8 needle = static_cast<UInt8>(target);
                SizeType index = count;
                if (count >= 8)
                {
                    const UInt64 pattern = 0x0101010101010101ull * static_cast<UInt64>(needle);
                    while (index >= 8)
                    {
                        UInt64 word = 0;
                        std::memcpy(&word, text + index - 8, 8);
                        const UInt64 x = word ^ pattern;
                        // 精确的逐字节零检测：((x & 0x7F..) + 0x7F..) | x 的最高位
                        // 仅在 x 字节非零时为 1（低 7 位加 0x7F 不会跨字节进位）。
                        // 不能用 (x - 0x0101..) & ~x & 0x8080..：目标字节的下一字节若为
                        // 0x01（例如目标 'B'=0x42 后紧跟 'C'=0x43 时异或结果 0x00,0x01），
                        // 借位会让下一字节误报，反向从高到低扫描就会先命中假位置。
                        const UInt64 sevens = 0x7F7F7F7F7F7F7F7Full;
                        const UInt64 zero = ~(((x & sevens) + sevens) | x) & 0x8080808080808080ull;
                        if (zero != 0)
                        {
                            for (int k = 7; k >= 0; --k)
                            {
                                if ((zero & (0x80ull << (k * 8))) != 0)
                                {
                                    return text + index - 8 + static_cast<SizeType>(k);
                                }
                            }
                        }
                        index -= 8;
                    }
                }
                while (index > 0)
                {
                    --index;
                    if (static_cast<UInt8>(text[index]) == needle)
                    {
                        return text + index;
                    }
                }
                return nullptr;
            }
            else
            {
                SizeType index = count;
                while (index > 0)
                {
                    --index;
                    if (text[index] == target)
                    {
                        return text + index;
                    }
                }
                return nullptr;
            }
        }

        /// <summary>
        /// 在 [text, text + count) 中查找任一目标字符（多候选小集合）。
        /// </summary>
        /// <param name="text">待搜索的字符缓冲区首地址，可为 nullptr。</param>
        /// <param name="count">要搜索的字符数；为 0 时返回 nullptr。</param>
        /// <param name="targets">目标字符数组，可为 nullptr。</param>
        /// <param name="targetCount">目标字符个数；为 0 时返回 nullptr。</param>
        /// <returns>首个命中任一目标的指针；未找到返回 nullptr。</returns>
        /// <remarks>
        /// 1 字节字符且候选数不大于 8 时走 SSE2/AVX2：每块把各候选的
        /// cmpeq 结果按位或后取 movemask，一次定位多个候选的命中位置；
        /// 候选更多时退回逐字符逐候选的标量双重循环。
        /// </remarks>
        template <typename CharT>
        [[nodiscard]] inline const CharT* FindAnyCharacter(const CharT* text, SizeType count,
                                                          const CharT* targets,
                                                          SizeType targetCount) noexcept
        {
            if (text == nullptr || count == 0 || targets == nullptr || targetCount == 0)
            {
                return nullptr;
            }
            if (targetCount == 1)
            {
                return FindCharacter(text, count, targets[0]);
            }
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2 || sizeof(CharT) == 4)
            {
                if (targetCount <= 8)
                {
#if ASL_HAS_AVX2
                    return FindAnyCharacterAvx2(text, count, targets, targetCount);
#else
                    if (count * sizeof(CharT) >= 32 && RuntimeHasAvx2())
                    {
                        return FindAnyCharacterAvx2(text, count, targets, targetCount);
                    }
#endif
                }
            }
#endif
            if constexpr (sizeof(CharT) == 1)
            {
                if (targetCount <= 8)
                {
                    SizeType index = 0;
#if ASL_HAS_AVX2
                    __m256i needles[8];
                    for (SizeType t = 0; t < targetCount; ++t)
                    {
                        needles[t] = _mm256_set1_epi8(static_cast<char>(targets[t]));
                    }
                    while (index + 32 <= count)
                    {
                        const __m256i block = _mm256_loadu_si256(
                            reinterpret_cast<const __m256i*>(text + index));
                        __m256i equal = _mm256_cmpeq_epi8(block, needles[0]);
                        for (SizeType t = 1; t < targetCount; ++t)
                        {
                            equal = _mm256_or_si256(equal,
                                                    _mm256_cmpeq_epi8(block, needles[t]));
                        }
                        const UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                        if (mask != 0)
                        {
                            return text + index +
                                   static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                        }
                        index += 32;
                    }
#elif ASL_HAS_SSE2
                    __m128i needles[8];
                    for (SizeType t = 0; t < targetCount; ++t)
                    {
                        needles[t] = _mm_set1_epi8(static_cast<char>(targets[t]));
                    }
                    while (index + 16 <= count)
                    {
                        const __m128i block = _mm_loadu_si128(
                            reinterpret_cast<const __m128i*>(text + index));
                        __m128i equal = _mm_cmpeq_epi8(block, needles[0]);
                        for (SizeType t = 1; t < targetCount; ++t)
                        {
                            equal = _mm_or_si128(equal, _mm_cmpeq_epi8(block, needles[t]));
                        }
                        const UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(equal));
                        if (mask != 0)
                        {
                            return text + index +
                                   static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                        }
                        index += 16;
                    }
#endif
                    for (; index < count; ++index)
                    {
                        for (SizeType t = 0; t < targetCount; ++t)
                        {
                            if (text[index] == targets[t])
                            {
                                return text + index;
                            }
                        }
                    }
                    return nullptr;
                }
            }
            for (SizeType index = 0; index < count; ++index)
            {
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    if (text[index] == targets[t])
                    {
                        return text + index;
                    }
                }
            }
            return nullptr;
        }

        /// <summary>从尾部向前查找任一目标字符（多候选小集合）。</summary>
        /// <param name="text">待搜索的字符缓冲区首地址，可为 nullptr。</param>
        /// <param name="count">要搜索的字符数；为 0 时返回 nullptr。</param>
        /// <param name="targets">目标字符数组，可为 nullptr。</param>
        /// <param name="targetCount">目标字符个数；为 0 时返回 nullptr。</param>
        /// <returns>最后一个命中任一目标的指针；未找到返回 nullptr。</returns>
        /// <remarks>
        /// 1 字节字符且候选数不大于 8 时从尾部按 16/32 字节块比较，
        /// 用最高位定位块内最后命中；其余情况走标量反向双重循环。
        /// </remarks>
        template <typename CharT>
        [[nodiscard]] inline const CharT* FindLastAnyCharacter(const CharT* text, SizeType count,
                                                               const CharT* targets,
                                                               SizeType targetCount) noexcept
        {
            if (text == nullptr || count == 0 || targets == nullptr || targetCount == 0)
            {
                return nullptr;
            }
            if (targetCount == 1)
            {
                return FindLastCharacter(text, count, targets[0]);
            }
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2 || sizeof(CharT) == 4)
            {
                if (targetCount <= 8)
                {
#if ASL_HAS_AVX2
                    return FindLastAnyCharacterAvx2(text, count, targets, targetCount);
#else
                    if (count * sizeof(CharT) >= 32 && RuntimeHasAvx2())
                    {
                        return FindLastAnyCharacterAvx2(text, count, targets, targetCount);
                    }
#endif
                }
            }
#endif
            if constexpr (sizeof(CharT) == 1)
            {
                if (targetCount <= 8)
                {
                    SizeType index = count;
#if ASL_HAS_AVX2
                    __m256i needles[8];
                    for (SizeType t = 0; t < targetCount; ++t)
                    {
                        needles[t] = _mm256_set1_epi8(static_cast<char>(targets[t]));
                    }
                    while (index >= 32)
                    {
                        const __m256i block = _mm256_loadu_si256(
                            reinterpret_cast<const __m256i*>(text + index - 32));
                        __m256i equal = _mm256_cmpeq_epi8(block, needles[0]);
                        for (SizeType t = 1; t < targetCount; ++t)
                        {
                            equal = _mm256_or_si256(equal,
                                                    _mm256_cmpeq_epi8(block, needles[t]));
                        }
                        const UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                        if (mask != 0)
                        {
                            const int bit = 31 - BitOperations::CountLeadingZeros(mask);
                            return text + index - 32 + bit;
                        }
                        index -= 32;
                    }
#elif ASL_HAS_SSE2
                    __m128i needles[8];
                    for (SizeType t = 0; t < targetCount; ++t)
                    {
                        needles[t] = _mm_set1_epi8(static_cast<char>(targets[t]));
                    }
                    while (index >= 16)
                    {
                        const __m128i block = _mm_loadu_si128(
                            reinterpret_cast<const __m128i*>(text + index - 16));
                        __m128i equal = _mm_cmpeq_epi8(block, needles[0]);
                        for (SizeType t = 1; t < targetCount; ++t)
                        {
                            equal = _mm_or_si128(equal, _mm_cmpeq_epi8(block, needles[t]));
                        }
                        const UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(equal));
                        if (mask != 0)
                        {
                            const int bit = 31 - BitOperations::CountLeadingZeros(mask);
                            return text + index - 16 + bit;
                        }
                        index -= 16;
                    }
#endif
                    while (index > 0)
                    {
                        --index;
                        for (SizeType t = 0; t < targetCount; ++t)
                        {
                            if (text[index] == targets[t])
                            {
                                return text + index;
                            }
                        }
                    }
                    return nullptr;
                }
            }
            SizeType index = count;
            while (index > 0)
            {
                --index;
                for (SizeType t = 0; t < targetCount; ++t)
                {
                    if (text[index] == targets[t])
                    {
                        return text + index;
                    }
                }
            }
            return nullptr;
        }

        /// <summary>
        /// 两位数字查表：一次除法产出两位，19 位整数的除法次数从 19 降到 10。
        /// 表本身 201 字节，编译期生成，不占运行时初始化。
        /// </summary>
        struct DigitPairTable
        {
            /// <summary>字段 <c>digits</c>：保存所属类型的状态。</summary>
            char digits[201] = {};

            /// <summary>编译期生成 00~99 的两位十进制数字查找表，供整数转字符串时一次产出两位。</summary>
            /// <remarks>表大小为 201 字节，在编译期完成初始化；构造函数无返回值，运行时零开销。</remarks>
            constexpr DigitPairTable()
            {
                for (int i = 0; i < 100; ++i)
                {
                    digits[i * 2] = static_cast<char>('0' + i / 10);
                    digits[i * 2 + 1] = static_cast<char>('0' + i % 10);
                }
            }
        };

        inline constexpr DigitPairTable DigitPairs{};

        template <typename CharT>
        /// <summary>
        /// ToLower / ToUpper 的 AVX2 内核：只处理 ASCII 字母区间，
        /// 0x80 以上的字节（UTF-8 续接字节 / 首字节）保持不变。
        /// </summary>
        /// <param name="destination">输出缓冲区，须能容纳 count 个字符；可与 source 相同以原地转换。</param>
        /// <param name="source">源字符缓冲区，支持任意字符类型。</param>
        /// <param name="count">要转换的字符数。</param>
        /// <param name="toUpper">true 转大写、false 转小写；只作用于 ASCII 字母，0x80 以上的字节保持不变。</param>
        /// <remarks>无返回值；1 字节字符走 AVX2/SSE2 批量路径，宽字符走标量循环。</remarks>
        inline void LowerUpperAscii(CharT* destination, const CharT* source, SizeType count, bool toUpper) noexcept
        {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2 || sizeof(CharT) == 4)
            {
                if (count != 0)
                {
#if ASL_HAS_AVX2
                    LowerUpperAsciiAvx2(destination, source, count, toUpper);
                    return;
#else
                    if (count * sizeof(CharT) >= 32 && RuntimeHasAvx2())
                    {
                        LowerUpperAsciiAvx2(destination, source, count, toUpper);
                        return;
                    }
#endif
                }
            }
#endif
            if constexpr (sizeof(CharT) != 1)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    const UInt32 code = static_cast<UInt32>(source[i]);
                    if (toUpper)
                    {
                        destination[i] = static_cast<CharT>(
                            (code >= 'a' && code <= 'z') ? code - 32 : code);
                    }
                    else
                    {
                        destination[i] = static_cast<CharT>(
                            (code >= 'A' && code <= 'Z') ? code + 32 : code);
                    }
                }
            }
            else
            {
                SizeType index = 0;
#if ASL_HAS_SSE2
                // 没有 -mavx2 时的 16 字节路径：SSE2 是 x86-64 基线，永远可用。
                // 8 MB 缓冲实测比逐字节快 1.9 倍（19.6 → 37 GB/s），
                // 而默认构建脚本恰好看不到 AVX2 分支。
                const __m128i lowerBound = _mm_set1_epi8(static_cast<char>(toUpper ? 'a' - 1 : 'A' - 1));
                const __m128i upperBound = _mm_set1_epi8(static_cast<char>(toUpper ? 'z' + 1 : 'Z' + 1));
                const __m128i delta = _mm_set1_epi8(32);
                auto* out = reinterpret_cast<char*>(destination);
                const auto* in = reinterpret_cast<const char*>(source);

                for (; index + 16 <= count; index += 16)
                {
                    const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(in + index));
                    const __m128i above = _mm_cmpgt_epi8(block, lowerBound);   // 有符号比较，>=0x80 天然排除
                    const __m128i below = _mm_cmpgt_epi8(upperBound, block);
                    const __m128i mask = _mm_and_si128(above, below);
                    const __m128i shifted = toUpper
                        ? _mm_sub_epi8(block, _mm_and_si128(mask, delta))
                        : _mm_add_epi8(block, _mm_and_si128(mask, delta));
                    _mm_storeu_si128(reinterpret_cast<__m128i*>(out + index), shifted);
                }
#endif
                for (; index < count; ++index)
                {
                    const unsigned char code = static_cast<unsigned char>(source[index]);
                    if (toUpper)
                    {
                        destination[index] = static_cast<CharT>(
                            code >= 'a' && code <= 'z' ? code - 32 : code);
                    }
                    else
                    {
                        destination[index] = static_cast<CharT>(
                            code >= 'A' && code <= 'Z' ? code + 32 : code);
                    }
                }
            }
        }

#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
        template <typename CharT, typename Emit>
        ASL_AVX2_TARGET
        /// <summary>AVX2 单分隔符整块扫描内核（覆盖 1/2/4 字节字符）。</summary>
        /// <param name="data">待切分字符缓冲区。</param>
        /// <param name="length">字符数。</param>
        /// <param name="separator">分隔字符。</param>
        /// <param name="emit">片段的回调（起止下标）。</param>
        inline void ScanSplitAvx2(const CharT* data, SizeType length, CharT separator,
                                  Emit&& emit) noexcept
        {
            SizeType index = 0;
            SizeType start = 0;
            if constexpr (sizeof(CharT) == 1)
            {
                const __m256i needle = _mm256_set1_epi8(static_cast<char>(separator));
                for (; index + 32 <= length; index += 32)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)));
                    while (mask != 0)
                    {
                        const SizeType position = index +
                            static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                        emit(start, position);
                        start = position + 1;
                        mask &= mask - 1;
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                const __m256i needle = _mm256_set1_epi16(
                    static_cast<short>(static_cast<UInt16>(separator)));
                for (; index + 16 <= length; index += 16)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi16(block, needle)));
                    while (mask != 0)
                    {
                        const SizeType bit = static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(mask) / 2);
                        const SizeType position = index + bit;
                        emit(start, position);
                        start = position + 1;
                        mask &= ~(3u << (bit * 2));
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                const __m256i needle = _mm256_set1_epi32(
                    static_cast<int>(static_cast<UInt32>(separator)));
                for (; index + 8 <= length; index += 8)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    UInt32 mask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(block, needle))));
                    while (mask != 0)
                    {
                        const SizeType position = index +
                            static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                        emit(start, position);
                        start = position + 1;
                        mask &= mask - 1;
                    }
                }
            }
            for (; index < length; ++index)
            {
                if (data[index] == separator)
                {
                    emit(start, index);
                    start = index + 1;
                }
            }
            emit(start, length);
        }

        template <typename CharT, typename Emit>
        ASL_AVX2_TARGET
        /// <summary>AVX2 多分隔符整块扫描内核（最多 8 个候选，覆盖 1/2/4 字节字符）。</summary>
        /// <param name="data">待切分字符缓冲区。</param>
        /// <param name="length">字符数。</param>
        /// <param name="separators">候选分隔字符数组。</param>
        /// <param name="separatorCount">候选个数（1..8）。</param>
        /// <param name="emit">片段的回调（起止下标）。</param>
        inline void ScanSplitAnyAvx2(const CharT* data, SizeType length,
                                     const CharT* separators, SizeType separatorCount,
                                     Emit&& emit) noexcept
        {
            SizeType index = 0;
            SizeType start = 0;
            if constexpr (sizeof(CharT) == 1)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < separatorCount; ++t)
                {
                    needles[t] = _mm256_set1_epi8(static_cast<char>(separators[t]));
                }
                for (; index + 32 <= length; index += 32)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    __m256i equal = _mm256_cmpeq_epi8(block, needles[0]);
                    for (SizeType t = 1; t < separatorCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi8(block, needles[t]));
                    }
                    UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                    while (mask != 0)
                    {
                        const SizeType position = index +
                            static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                        emit(start, position);
                        start = position + 1;
                        mask &= mask - 1;
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < separatorCount; ++t)
                {
                    needles[t] = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(separators[t])));
                }
                for (; index + 16 <= length; index += 16)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    __m256i equal = _mm256_cmpeq_epi16(block, needles[0]);
                    for (SizeType t = 1; t < separatorCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi16(block, needles[t]));
                    }
                    UInt32 mask = static_cast<UInt32>(_mm256_movemask_epi8(equal));
                    while (mask != 0)
                    {
                        const SizeType bit = static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(mask) / 2);
                        const SizeType position = index + bit;
                        emit(start, position);
                        start = position + 1;
                        mask &= ~(3u << (bit * 2));
                    }
                }
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                __m256i needles[8];
                for (SizeType t = 0; t < separatorCount; ++t)
                {
                    needles[t] = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(separators[t])));
                }
                for (; index + 8 <= length; index += 8)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    __m256i equal = _mm256_cmpeq_epi32(block, needles[0]);
                    for (SizeType t = 1; t < separatorCount; ++t)
                    {
                        equal = _mm256_or_si256(equal, _mm256_cmpeq_epi32(block, needles[t]));
                    }
                    UInt32 mask = static_cast<UInt32>(_mm256_movemask_ps(_mm256_castsi256_ps(equal)));
                    while (mask != 0)
                    {
                        const SizeType position = index +
                            static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                        emit(start, position);
                        start = position + 1;
                        mask &= mask - 1;
                    }
                }
            }
            for (; index < length; ++index)
            {
                bool hit = false;
                for (SizeType t = 0; t < separatorCount; ++t)
                {
                    if (data[index] == separators[t])
                    {
                        hit = true;
                        break;
                    }
                }
                if (hit)
                {
                    emit(start, index);
                    start = index + 1;
                }
            }
            emit(start, length);
        }
#endif
    }  // namespace Detail

    // ========================================================================
    //  CharTraits —— 字符特性（保留原有设计，补齐词典序语义）
    // ========================================================================
    template <typename CharT>
    /// <summary>类型 <c>CharTraits</c>：职责与用法见下列公开成员。</summary>
    class CharTraits
    {
    public:
        /// <summary>别名 <c>CharacterType</c>：等价于声明中的目标类型。</summary>
        using CharacterType = CharT;

        /// <summary>
        /// 求以 '\0' 结尾的字符串长度
        ///
        /// 注意不能按 sizeof 分派到 wcslen：char16_t 也是 2 字节，但 wchar_t
        /// 在 Unix 上是 4 字节，reinterpret_cast 过去会把两个 char16_t 当成一个
        /// wchar_t 读，长度算错还会越界。只有真正的 wchar_t 才走 wcslen。
        /// </summary>
        /// <param name="text">以 '\0' 结尾的字符序列，可为 nullptr。</param>
        /// <returns>字符个数（不含结尾空字符）；nullptr 返回 0。</returns>
        [[nodiscard]] static SizeType Length(const CharT* text) noexcept
        {
            if (text == nullptr)
            {
                return 0;
            }
            // 1/2/4 字节字符统一走向量化内核（32 字节步进 + 首块下对齐掩码）：
            // 本机实测 strlen 2.3~4.7x、wcslen 2.1~4.9x 快于 CRT 的 8 字节标量循环。
            return ::ASL::Memory::Detail::StringLength(text);
        }

        /// <summary>词典序比较：返回 &lt;0 / 0 / &gt;0</summary>
        /// <param name="first">左侧字符缓冲区。</param>
        /// <param name="second">右侧字符缓冲区。</param>
        /// <param name="count">要比较的字符数；为 0 或两指针相等时返回 0。</param>
        /// <returns>first 较小时返回 -1，相等返回 0，较大返回 1。</returns>
        [[nodiscard]] static int Compare(const CharT* first, const CharT* second, SizeType count) noexcept
        {
            if (count == 0 || first == second)
            {
                return 0;
            }

            // 1/2/4 字节字符共用同一套块内核（字节级定位 + 字符值比较）：
            // 1 字节下字节序即字符序；实测比 CRT memcmp / wmemcmp 快 1.2~2.5 倍
            return ::ASL::Memory::Detail::CompareCharacters(first, second, count);
        }

        /// <summary>在 [text, text + count) 中查找字符；返回指针或 nullptr</summary>
        /// <param name="text">待搜索的缓冲区首地址，可为 nullptr。</param>
        /// <param name="count">要搜索的字符数。</param>
        /// <param name="target">目标字符。</param>
        /// <returns>首个匹配位置的指针；未找到返回 nullptr。</returns>
        [[nodiscard]] static const CharT* Find(const CharT* text, SizeType count, CharT target) noexcept
        {
            return Detail::FindCharacter(text, count, target);
        }

        /// <summary>反向查找</summary>
        /// <param name="text">待搜索的缓冲区首地址，可为 nullptr。</param>
        /// <param name="count">要搜索的字符数。</param>
        /// <param name="target">目标字符。</param>
        /// <returns>最后一个匹配位置的指针；未找到返回 nullptr。</returns>
        [[nodiscard]] static const CharT* FindLast(const CharT* text, SizeType count, CharT target) noexcept
        {
            return Detail::FindLastCharacter(text, count, target);
        }

        /// <summary>是否为空白字符</summary>
        /// <param name="value">单个字符。</param>
        /// <returns>为空格、制表符、回车、换行、垂直制表或换页时返回 true。</returns>
        [[nodiscard]] static bool IsWhiteSpace(CharT value) noexcept
        {
            return value == CharT(' ') || value == CharT('\t') || value == CharT('\r') ||
                   value == CharT('\n') || value == CharT('\v') || value == CharT('\f');
        }

        /// <summary>是否为十进制数字</summary>
        /// <param name="value">单个字符。</param>
        /// <returns>字符落在 '0'..'9' 区间时返回 true。</returns>
        [[nodiscard]] static bool IsDigit(CharT value) noexcept
        {
            return value >= CharT('0') && value <= CharT('9');
        }

        /// <summary>是否为 ASCII 字母</summary>
        /// <param name="value">单个字符。</param>
        /// <returns>为 ASCII 大小写字母时返回 true，非 ASCII 字符返回 false。</returns>
        [[nodiscard]] static bool IsLetter(CharT value) noexcept
        {
            UInt32 code = static_cast<UInt32>(value);
            return (code >= 'A' && code <= 'Z') || (code >= 'a' && code <= 'z');
        }

        /// <summary>转小写（仅 ASCII）</summary>
        /// <param name="value">单个字符。</param>
        /// <returns>ASCII 大写字母转为对应小写，其余字符原样返回。</returns>
        [[nodiscard]] static CharT ToLower(CharT value) noexcept
        {
            UInt32 code = static_cast<UInt32>(value);
            if (code >= 'A' && code <= 'Z')
            {
                return static_cast<CharT>(code + 32);
            }
            return value;
        }

        /// <summary>转大写（仅 ASCII）</summary>
        /// <param name="value">单个字符。</param>
        /// <returns>ASCII 小写字母转为对应大写，其余字符原样返回。</returns>
        [[nodiscard]] static CharT ToUpper(CharT value) noexcept
        {
            UInt32 code = static_cast<UInt32>(value);
            if (code >= 'a' && code <= 'z')
            {
                return static_cast<CharT>(code - 32);
            }
            return value;
        }
    };

    // ========================================================================
    //  CharTraits<char> 全特化
    //
    //  ASCII / UTF-8 字节串是这个库绝对的主力（String 就是它），每个字符操作
    //  都在热路径上。通用模板里的 if constexpr 已经能选对算法，但具体实现仍是
    //  自己写的标量循环。这里在两点上继续压：长度/比较走 Memory::Detail 的
    //  AVX2 内核（UCRT 的 x64 strlen/strcmp 仍是 8 字节标量循环，实测快 2~4.7x）；
    //
    //  注意 Find 没有走 memchr：实测在小/中长度上反而慢（见下面注释），
    //  这里复用 Detail::FindCharacter 的 AVX2 内核。
    //
    //  IsWhiteSpace / IsDigit / IsLetter / ToLower / ToUpper 这几个人人都在调
    //  的小函数改用"减法 + 无符号比较"：把 6 次分支压成 2~3 条整数指令，
    //  编译器还能生成 cmov，分支预测器也不用忙。
    // ========================================================================
    template <>
    /// <summary>类型 <c>CharTraits</c>：职责与用法见下列公开成员。</summary>
    class CharTraits<char>
    {
    public:
        /// <summary>别名 <c>CharacterType</c>：等价于声明中的目标类型。</summary>
        using CharacterType = char;

        /// <summary>计算 C 字符串长度（nullptr 返回 0），走 AVX2/SSE2 向量内核。</summary>
        /// <param name="text">以 '\0' 结尾的 C 字符串，可为 nullptr。</param>
        /// <returns>字符数，不含结尾空字符。</returns>
        [[nodiscard]] static SizeType Length(const char* text) noexcept
        {
            return ::ASL::Memory::Detail::StringLength(text);
        }

        /// <summary>按字节序比较前 count 个字符（单字节下字节序即字符序）。</summary>
        /// <param name="first">左侧字节缓冲区。</param>
        /// <param name="second">右侧字节缓冲区。</param>
        /// <param name="count">要比较的字符数；为 0 或两指针相等时返回 0。</param>
        /// <returns>first 较小时返回负值，相等返回 0，较大返回正值。</returns>
        [[nodiscard]] static int Compare(const char* first, const char* second, SizeType count) noexcept
        {
            if (count == 0 || first == second)
            {
                return 0;
            }
            // 32 字节块 + 头尾重叠阶梯：实测比 CRT memcmp 快 1.2~3 倍（16B 2.2x、64B 1.7x、4KB 1.25x），
            // 只有 1KB 附近这一个小口子落后 5~7%（CRT 在那一档另有更深的展开）
            return ::ASL::Memory::Detail::CompareCharacters(first, second, count);
        }

        /// <summary>
        /// 单字节查找走共享的 AVX2 内核。
        ///
        /// 一开始这里写的是 std::memchr，实测反而是退步：最坏情况（目标在末尾）
        /// 16 字节 10.2ms vs 8.8ms、4KB 1.9ms vs 1.1ms。CRT 的调用开销和小长度
        /// 的尾部处理在这个"每个候选位置调一次"的内层循环里太贵。
        /// </summary>
        /// <param name="text">待搜索的字节缓冲区首地址，可为 nullptr。</param>
        /// <param name="count">要搜索的字符数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>首个匹配位置的指针；未找到返回 nullptr。</returns>
        [[nodiscard]] static const char* Find(const char* text, SizeType count, char target) noexcept
        {
            return Detail::FindCharacter(text, count, target);
        }

        /// <summary>从后向前查找字节，返回指针或 nullptr。</summary>
        /// <param name="text">待搜索的字节缓冲区首地址，可为 nullptr。</param>
        /// <param name="count">要搜索的字符数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>最后一个匹配位置的指针；未找到返回 nullptr。</returns>
        [[nodiscard]] static const char* FindLast(const char* text, SizeType count, char target) noexcept
        {
            return Detail::FindLastCharacter(text, count, target);
        }

        /// <summary>判断是否为 ASCII 空白（空格 0x20 或 0x09~0x0D），用无符号比较消除分支。</summary>
        /// <param name="value">单个字节。</param>
        /// <returns>为空白时返回 true，否则 false。</returns>
        [[nodiscard]] static bool IsWhiteSpace(char value) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(value);
            // 0x09-0x0D（\t \n \v \f \r）连续，加上 0x20（空格）
            return code == 0x20u || static_cast<unsigned char>(code - 0x09u) <= 0x04u;
        }

        /// <summary>判断是否为 ASCII 十进制数字。</summary>
        /// <param name="value">单个字节。</param>
        /// <returns>落在 '0'..'9' 时返回 true。</returns>
        [[nodiscard]] static bool IsDigit(char value) noexcept
        {
            return static_cast<unsigned char>(value - '0') <= 9u;
        }

        /// <summary>判断是否为 ASCII 字母（大小写折叠到同一区间后比较）。</summary>
        /// <param name="value">单个字节。</param>
        /// <returns>为 A~Z 或 a~z 时返回 true。</returns>
        [[nodiscard]] static bool IsLetter(char value) noexcept
        {
            // 大小写折叠成同一区间：'a'..'z' | 0x20
            const unsigned char code = static_cast<unsigned char>(value);
            return static_cast<unsigned char>((code | 0x20u) - 'a') <= 25u;
        }

        /// <summary>把 ASCII 大写字母转为小写，其余字节不变。</summary>
        /// <param name="value">单个字节。</param>
        /// <returns>转换后的字节；非 ASCII 大写字母原样返回。</returns>
        [[nodiscard]] static char ToLower(char value) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(value);
            return static_cast<char>(code +
                (static_cast<unsigned char>(code - 'A') <= 25u ? 32u : 0u));
        }

        /// <summary>把 ASCII 小写字母转为大写，其余字节不变。</summary>
        /// <param name="value">单个字节。</param>
        /// <returns>转换后的字节；非 ASCII 小写字母原样返回。</returns>
        [[nodiscard]] static char ToUpper(char value) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(value);
            return static_cast<char>(code -
                (static_cast<unsigned char>(code - 'a') <= 25u ? 32u : 0u));
        }
    };

    // ========================================================================
    //  BasicStringView —— 非拥有只读字符串视图
    //
    //  语义对齐 std::basic_string_view，但用本库的 CharTraits / SizeType，并补上
    //  IndexOf / StartsWith / Trim 这类常用操作。
    //
    //  用途：**函数参数**。只读入口一律收 view，而不是 `const BasicString&`。
    //  这样调用方写字面量时不必先构造一个 BasicString（那次构造要分配并
    //  memcpy 整串），也不会因为 BasicString 采用可变缓冲而被迫传引用。
    //
    //  禁忌：不要返回 view。它不拥有内存，源串销毁或重新分配后即为悬垂。
    // ========================================================================
    template <typename CharT, typename Traits>
    class BasicString;

    template <typename CharT, typename Traits = CharTraits<CharT>>
    /// <summary>类型 <c>BasicStringView</c>：职责与用法见下列公开成员。</summary>
    class BasicStringView
    {
    public:
        /// <summary>别名 <c>CharacterType</c>：等价于声明中的目标类型。</summary>
        using CharacterType = CharT;
        /// <summary>别名 <c>TraitsType</c>：等价于声明中的目标类型。</summary>
        using TraitsType = Traits;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = const CharT*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = const CharT*;
        /// <summary>别名 <c>StdView</c>：等价于声明中的目标类型。</summary>
        using StdView = std::basic_string_view<CharT>;

        /// <summary>「未找到」哨兵值（与 <see cref="SizeType"/> 的无符号语义一致）。</summary>
        static constexpr SizeType NPos = static_cast<SizeType>(-1);

    private:
        /// <summary>指向所引用字符序列首地址的指针；空视图为 nullptr。</summary>
        const CharT* viewData = nullptr;
        /// <summary>视图覆盖的字符数；不拥有内存，变化时不影响源串。</summary>
        SizeType viewLength = 0;

    public:
        /// <summary>构造空视图。</summary>
        /// <remarks>无返回值；构造后 Data() 为 nullptr、Length() 为 0。</remarks>
        constexpr BasicStringView() noexcept = default;

        /// <summary>从「指针 + 长度」构造（不做任何拷贝）。</summary>
        /// <param name="text">起始位置，可为 nullptr（此时按空视图处理）。</param>
        /// <param name="length">字符数；text 为 nullptr 时按 0 处理。</param>
        /// <remarks>无返回值；只保存指针与长度，不拷贝字符数据。</remarks>
        constexpr BasicStringView(const CharT* text, SizeType length) noexcept
            : viewData(text)
            , viewLength(text == nullptr ? 0 : length)
        {}

        /// <summary>
        /// 从 C 字符串构造；隐式，便于 `f("literal")` 直接匹配 view 参数。
        /// </summary>
        /// <param name="text">以 '\0' 结尾的文本，可为 nullptr（按空视图处理）。</param>
        /// <remarks>无返回值；隐式构造，便于字面量直接匹配 view 参数。</remarks>
        BasicStringView(const CharT* text) noexcept
            : viewData(text)
            , viewLength(text == nullptr ? 0 : Traits::Length(text))
        {}

        /// <summary>从 std::basic_string_view 构造（互操作）。</summary>
        /// <param name="value">源视图，可为空。</param>
        /// <remarks>无返回值；只复制指针与长度，不拷贝字符。</remarks>
        BasicStringView(StdView value) noexcept
            : viewData(value.data())
            , viewLength(value.size())
        {}

        /// <summary>从 std::basic_string 构造（互操作，不拷贝）。</summary>
        /// <param name="value">源字符串，可为空。</param>
        /// <remarks>无返回值；源字符串销毁或重新分配后本视图即悬垂。</remarks>
        BasicStringView(const std::basic_string<CharT>& value) noexcept
            : viewData(value.data())
            , viewLength(value.size())
        {}

        /// <summary>起始指针。</summary>
        /// <returns>指向首字符的指针；空视图为 nullptr。</returns>
        [[nodiscard]] constexpr const CharT* Data() const noexcept { return viewData; }

        /// <summary>字符数。</summary>
        /// <returns>视图覆盖的字符数。</returns>
        [[nodiscard]] constexpr SizeType Length() const noexcept { return viewLength; }

        /// <summary>是否为空视图。</summary>
        /// <returns>长度为 0 时返回 true。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return viewLength == 0; }

        /// <summary>迭代器起点。</summary>
        /// <returns>指向首字符的常量指针；空视图为 nullptr。</returns>
        [[nodiscard]] constexpr Iterator Begin() const noexcept { return viewData; }

        /// <summary>迭代器终点。</summary>
        /// <returns>指向尾后位置的常量指针；不可解引用。</returns>
        [[nodiscard]] constexpr Iterator End() const noexcept { return viewData + viewLength; }

        /// <summary>按下标取字符（越界为未定义行为，与 std::string_view 一致）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字符值。</returns>
        [[nodiscard]] constexpr CharT operator[](SizeType index) const noexcept
        {
            return viewData[index];
        }

        /// <summary>按下标取字符。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字符值。</returns>
        [[nodiscard]] constexpr CharT At(SizeType index) const noexcept { return viewData[index]; }

        /// <summary>首字符（空视图为未定义行为）。</summary>
        /// <returns>视图的第一个字符。</returns>
        [[nodiscard]] constexpr CharT Front() const noexcept { return viewData[0]; }

        /// <summary>末字符（空视图为未定义行为）。</summary>
        /// <returns>视图的最后一个字符。</returns>
        [[nodiscard]] constexpr CharT Back() const noexcept { return viewData[viewLength - 1]; }

        /// <summary>转成 std::basic_string_view（互操作）。</summary>
        /// <returns>覆盖同一字符区的 std 视图；空视图返回默认构造的 std 视图。</returns>
        [[nodiscard]] constexpr StdView ToStdView() const noexcept
        {
            // 不能写 u8""：C++20 起它是 const char8_t[]，与 CharT=char 不兼容。
            // 空视图统一返回默认构造的 std 视图（data() 非空且 size()==0）。
            return viewData == nullptr ? StdView() : StdView(viewData, viewLength);
        }

        /// <summary>
        /// 隐式转换成 <c>std::basic_string_view</c>。
        /// </summary>
        /// <remarks>
        /// 让本视图能直接传给任何收 <c>std::string_view</c> 的标准库接口
        /// （<c>std::unordered_map</c> 的异构查找、<c>std::ostream</c>、
        /// 第三方库等），不需要写 <c>.ToStdView()</c>。
        /// 转换是零拷贝的：只复制指针与长度。
        /// </remarks>
        /// <returns>等价的 std 视图。</returns>
        constexpr operator StdView() const noexcept { return ToStdView(); }

        /// <summary>是否包含某个字符。</summary>
        /// <param name="value">待查找字符。</param>
        /// <returns>包含时为 true。</returns>
        [[nodiscard]] bool Contains(CharT value) const noexcept
        {
            return IndexOf(value) != NPos;
        }

        /// <summary>子视图（不拷贝）。</summary>
        /// <param name="start">起始下标。</param>
        /// <param name="count">字符数；<see cref="NPos"/> 表示到末尾。</param>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView SubView(SizeType start, SizeType count = NPos) const noexcept
        {
            if (start > viewLength)
            {
                return BasicStringView();
            }
            const SizeType available = viewLength - start;
            const SizeType actual = (count == NPos || count > available) ? available : count;
            return BasicStringView(viewData + start, actual);
        }

        /// <summary>查找字符。</summary>
        /// <param name="value">待查找字符。</param>
        /// <returns>下标；未找到返回 <see cref="NPos"/>。</returns>
        [[nodiscard]] SizeType IndexOf(CharT value) const noexcept
        {
            const CharT* found = Traits::Find(viewData, viewLength, value);
            return (found == nullptr) ? NPos : static_cast<SizeType>(found - viewData);
        }

        /// <summary>查找子串。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <returns>下标；未找到返回 <see cref="NPos"/>。</returns>
        [[nodiscard]] SizeType IndexOf(BasicStringView pattern) const noexcept
        {
            if (pattern.viewLength == 0)
            {
                return 0;
            }
            if (pattern.viewLength > viewLength || pattern.viewData == nullptr)
            {
                return NPos;
            }
            if (pattern.viewLength == 1)
            {
                return IndexOf(pattern.viewData[0]);
            }
            // 末字符锚点：先用 SIMD 找 pattern 的最后一个字符，命中后再核对前缀。
            // 旧实现以首字符为锚点，对 "xxxxQ" 这类前缀重复的模式会在每个位置都
            // 触发一次 5 字节比较（4KB 文本实测 32µs，是 std::string::find 的 16 倍）；
            // 末字符通常信息量更大（或直接缺失，只扫一遍就返回）。
            const SizeType limit = viewLength - pattern.viewLength;
            const SizeType prefixLength = pattern.viewLength - 1;
            const CharT anchor = pattern.viewData[prefixLength];
            SizeType start = 0;
            while (start <= limit)
            {
                const CharT* candidate = Traits::Find(viewData + start + prefixLength,
                                                      viewLength - (start + prefixLength), anchor);
                if (candidate == nullptr)
                {
                    return NPos;
                }
                const SizeType anchorPosition = static_cast<SizeType>(candidate - viewData);
                const SizeType begin = anchorPosition - prefixLength;
                if (begin > limit)
                {
                    return NPos;
                }
                const bool prefixMatch = (prefixLength == 1)
                    ? (viewData[begin] == pattern.viewData[0])
                    : (Traits::Compare(viewData + begin, pattern.viewData, prefixLength) == 0);
                if (prefixMatch)
                {
                    return begin;
                }
                start = begin + 1;
            }
            return NPos;
        }

        /// <summary>从 start 开始查找字符。</summary>
        /// <param name="value">待查找字符。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>下标；未找到返回 <see cref="NPos"/>。</returns>
        [[nodiscard]] SizeType IndexOf(CharT value, SizeType start) const noexcept
        {
            if (start >= viewLength)
            {
                return NPos;
            }
            const CharT* found =
                Traits::Find(viewData + start, viewLength - start, value);
            return (found == nullptr) ? NPos
                                      : static_cast<SizeType>(found - viewData);
        }

        /// <summary>从 start 开始查找子串（空模式返回 min(start, 长度)）。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>下标；未找到返回 <see cref="NPos"/>。</returns>
        [[nodiscard]] SizeType IndexOf(BasicStringView pattern,
                                       SizeType start) const noexcept
        {
            if (pattern.viewLength == 0)
            {
                return start > viewLength ? viewLength : start;
            }
            if (start >= viewLength)
            {
                return NPos;
            }
            const SizeType found = SubView(start).IndexOf(pattern);
            return found == NPos ? NPos : start + found;
        }

        /// <summary>反向查找字符（从末尾开始）。</summary>
        /// <param name="value">待查找字符。</param>
        /// <returns>下标；未找到返回 <see cref="NPos"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(CharT value) const noexcept
        {
            return LastIndexOf(value, viewLength == 0 ? 0 : viewLength - 1);
        }

        /// <summary>从 start（含）向前查找字符。</summary>
        /// <param name="value">待查找字符。</param>
        /// <param name="start">起始下标；超出长度时按末尾处理。</param>
        /// <returns>下标；未找到返回 <see cref="NPos"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(CharT value, SizeType start) const noexcept
        {
            if (viewLength == 0)
            {
                return NPos;
            }
            const SizeType end = start < viewLength ? start + 1 : viewLength;
            const CharT* found = Detail::FindLastCharacter(viewData, end, value);
            return (found == nullptr) ? NPos : static_cast<SizeType>(found - viewData);
        }

        /// <summary>反向查找子串（取最右一次出现）。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <returns>下标；未找到返回 <see cref="NPos"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(BasicStringView pattern) const noexcept
        {
            if (pattern.viewLength == 0)
            {
                return viewLength;
            }
            if (pattern.viewLength > viewLength || pattern.viewData == nullptr)
            {
                return NPos;
            }
            SizeType window = viewLength - pattern.viewLength + 1;
            while (window > 0)
            {
                const CharT* hit = Detail::FindLastCharacter(viewData, window, pattern.viewData[0]);
                if (hit == nullptr)
                {
                    return NPos;
                }
                const SizeType index = static_cast<SizeType>(hit - viewData);
                if (Traits::Compare(hit, pattern.viewData, pattern.viewLength) == 0)
                {
                    return index;
                }
                window = index;
            }
            return NPos;
        }

        /// <summary>是否包含指定子串。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] bool Contains(BasicStringView pattern) const noexcept
        {
            return IndexOf(pattern) != NPos;
        }

        /// <summary>取子串视图（不拷贝）。</summary>
        /// <param name="start">起始下标。</param>
        /// <param name="count">字符数。</param>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView SubString(SizeType start, SizeType count = NPos) const noexcept
        {
            return SubView(start, count);
        }

        /// <summary>是否以指定前缀开头。</summary>
        /// <param name="prefix">前缀。</param>
        /// <returns>是则为 true。</returns>
        [[nodiscard]] bool StartsWith(BasicStringView prefix) const noexcept
        {
            if (prefix.viewLength == 0)
            {
                return true;
            }
            if (prefix.viewLength > viewLength)
            {
                return false;
            }
            return Traits::Compare(viewData, prefix.viewData, prefix.viewLength) == 0;
        }

        /// <summary>是否以指定后缀结尾。</summary>
        /// <param name="suffix">后缀。</param>
        /// <returns>是则为 true。</returns>
        [[nodiscard]] bool EndsWith(BasicStringView suffix) const noexcept
        {
            if (suffix.viewLength == 0)
            {
                return true;
            }
            if (suffix.viewLength > viewLength)
            {
                return false;
            }
            return Traits::Compare(viewData + (viewLength - suffix.viewLength),
                                   suffix.viewData, suffix.viewLength) == 0;
        }

        /// <summary>序数比较。</summary>
        /// <param name="other">另一视图。</param>
        /// <returns>负数 / 0 / 正数。</returns>
        [[nodiscard]] int Compare(BasicStringView other) const noexcept
        {
            const SizeType common = (viewLength < other.viewLength) ? viewLength : other.viewLength;
            if (common != 0)
            {
                const int result = Traits::Compare(viewData, other.viewData, common);
                if (result != 0) { return result; }
            }
            if (viewLength == other.viewLength) { return 0; }
            return (viewLength < other.viewLength) ? -1 : 1;
        }

        /// <summary>序数相等比较。</summary>
        /// <param name="other">另一视图。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] bool Equals(BasicStringView other) const noexcept
        {
            return viewLength == other.viewLength && Compare(other) == 0;
        }

        /// <summary>去掉首尾空白后的视图（不拷贝）。</summary>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView Trim() const noexcept
        {
            SizeType begin = 0;
            SizeType end = viewLength;
            while (begin < end && Traits::IsWhiteSpace(viewData[begin])) { ++begin; }
            while (end > begin && Traits::IsWhiteSpace(viewData[end - 1])) { --end; }
            return BasicStringView(viewData + begin, end - begin);
        }

        /// <summary>去掉首部空白后的视图。</summary>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView TrimStart() const noexcept
        {
            SizeType begin = 0;
            while (begin < viewLength && Traits::IsWhiteSpace(viewData[begin])) { ++begin; }
            return BasicStringView(viewData + begin, viewLength - begin);
        }

        /// <summary>去掉尾部空白后的视图。</summary>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView TrimEnd() const noexcept
        {
            SizeType end = viewLength;
            while (end > 0 && Traits::IsWhiteSpace(viewData[end - 1])) { --end; }
            return BasicStringView(viewData, end);
        }

        /// <summary>去掉首尾指定字符后的视图（对应 <c>String.Trim(char)</c>）。</summary>
        /// <param name="trimValue">要去掉的字符。</param>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView Trim(CharT trimValue) const noexcept
        {
            SizeType begin = 0;
            SizeType end = viewLength;
            while (begin < end && viewData[begin] == trimValue) { ++begin; }
            while (end > begin && viewData[end - 1] == trimValue) { --end; }
            return BasicStringView(viewData + begin, end - begin);
        }

        /// <summary>去掉首部指定字符后的视图。</summary>
        /// <param name="trimValue">要去掉的字符。</param>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView TrimStart(CharT trimValue) const noexcept
        {
            SizeType begin = 0;
            while (begin < viewLength && viewData[begin] == trimValue) { ++begin; }
            return BasicStringView(viewData + begin, viewLength - begin);
        }

        /// <summary>去掉尾部指定字符后的视图。</summary>
        /// <param name="trimValue">要去掉的字符。</param>
        /// <returns>子视图。</returns>
        [[nodiscard]] BasicStringView TrimEnd(CharT trimValue) const noexcept
        {
            SizeType end = viewLength;
            while (end > 0 && viewData[end - 1] == trimValue) { --end; }
            return BasicStringView(viewData, end);
        }

        /// <summary>按选项处理一个片段并按需加入结果。</summary>
        /// <param name="parts">结果列表。</param>
        /// <param name="piece">候选片段。</param>
        /// <param name="trimEntries">是否去掉首尾空白。</param>
        /// <param name="removeEmpty">是否丢弃空片段。</param>
        void AppendSplitPiece(Collections::List<BasicStringView>& parts, BasicStringView piece,
                              bool trimEntries, bool removeEmpty) const
        {
            if (trimEntries) { piece = piece.Trim(); }
            if (removeEmpty && piece.IsEmpty()) { return; }
            parts.PushBack(piece);
        }

        /// <summary>用 memchr 跳过一段非分隔符，供 SplitBulk 使用。</summary>
        static void FindSplitSeparatorBulk(const CharT* data, SizeType length, SizeType start,
                                           CharT separator, SizeType& end,
                                           bool& found) noexcept
        {
            found = false;
            end = length;
            const CharT* position = Traits::Find(data + start, length - start, separator);
            if (position != nullptr)
            {
                end = static_cast<SizeType>(position - data);
                found = true;
            }
        }

        /// <summary>
        /// 按单个字符切分，返回指向本视图的片段（零拷贝）。
        /// </summary>
        /// <param name="separator">分隔字符。</param>
        /// <param name="options">拆分选项；<c>TrimEntries</c> 只收缩视图边界，不复制。</param>
        /// <returns>片段视图列表；生命周期等同于本视图所指的缓冲。</returns>
        [[nodiscard]] Collections::List<BasicStringView> Split(
            CharT separator, StringSplitOptions options = StringSplitOptions::None) const
        {
            Collections::List<BasicStringView> parts;
            const bool trimEntries = HasFlag(options, StringSplitOptions::TrimEntries);
            const bool removeEmpty = HasFlag(options, StringSplitOptions::RemoveEmptyEntries);
            // 轻量容量预估：长文本按平均 64 字节一个字段预留，避免 8→16→32→64
            // 的多次 2 倍扩容；短文本不预留（List 默认容量 8 已容纳常见 8 字段）。
            if (viewLength > 256)
            {
                parts.Reserve(viewLength / 64);
            }

            // 单遍整块扫描：每 16/32 字节做一次 SIMD 比较，命中位图里按位
            // 取出所有分隔符位置。旧实现每段调一次 Traits::Find，短字段
            // 每段一次调用与循环启动开销反而比逐字节扫描还慢；整块单遍扫描
            // 把每段开销摊成一次位测试，短字段与长字段同时受益。
            //
            // 扫描核写成泛型 lambda，按选项分派到两个特化：默认无选项时
            // 每段直接 PushBack（不做任何选项分支），带选项时才走裁剪/去空。
            auto scan = [&](auto&& emit)
            {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
                if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2 || sizeof(CharT) == 4)
                {
#if ASL_HAS_AVX2
                    Detail::ScanSplitAvx2(viewData, viewLength, separator, emit);
                    return;
#else
                    if (viewLength * sizeof(CharT) >= 32 && Detail::RuntimeHasAvx2())
                    {
                        Detail::ScanSplitAvx2(viewData, viewLength, separator, emit);
                        return;
                    }
#endif
                }
#endif
                if constexpr (sizeof(CharT) == 1)
                {
                    const char* bytes = reinterpret_cast<const char*>(viewData);
                    SizeType index = 0;
                    SizeType start = 0;
#if ASL_HAS_SSE2
                    const __m128i needle = _mm_set1_epi8(static_cast<char>(separator));
                    while (index + 16 <= viewLength)
                    {
                        const __m128i block = _mm_loadu_si128(
                            reinterpret_cast<const __m128i*>(bytes + index));
                        UInt32 mask = static_cast<UInt32>(
                            _mm_movemask_epi8(_mm_cmpeq_epi8(block, needle)));
                        while (mask != 0)
                        {
                            const SizeType position = index +
                                static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                            emit(start, position);
                            start = position + 1;
                            mask &= mask - 1;
                        }
                        index += 16;
                    }
#endif
                    for (; index < viewLength; ++index)
                    {
                        if (viewData[index] == separator)
                        {
                            emit(start, index);
                            start = index + 1;
                        }
                    }
                    emit(start, viewLength);
                }
                else
                {
                    SizeType start = 0;
                    for (;;)
                    {
                        SizeType end = viewLength;
                        bool found = false;
                        FindSplitSeparatorBulk(viewData, viewLength, start, separator, end, found);
                        emit(start, end);
                        if (!found) { break; }
                        start = end + 1;
                    }
                }
            };

            if (!trimEntries && !removeEmpty)
            {
                scan([&](SizeType begin, SizeType end)
                {
                    parts.PushBack(BasicStringView(viewData + begin, end - begin));
                });
            }
            else
            {
                scan([&](SizeType begin, SizeType end)
                {
                    BasicStringView piece(viewData + begin, end - begin);
                    if (trimEntries) { piece = piece.Trim(); }
                    if (removeEmpty && piece.IsEmpty()) { return; }
                    parts.PushBack(piece);
                });
            }
            return parts;
        }

        /// <summary>按单个字符切分（memchr 版本，适合长字段/宽记录）。</summary>
        /// <param name="separator">分隔字符。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表。</returns>
        /// <remarks>
        /// 与 <see cref="Split(CharT, StringSplitOptions)"/> 语义完全一致。
        /// 实现统一为单遍 SIMD 块扫描，短字段与长字段由同一路径覆盖，
        /// 不再需要分别选用 Split / SplitBulk。基准见 infrabench 与 hotbench。
        /// </remarks>
        [[nodiscard]] Collections::List<BasicStringView> SplitBulk(
            CharT separator, StringSplitOptions options = StringSplitOptions::None) const
        {
            return Split(separator, options);
        }

        /// <summary>
        /// 按分隔串切分（空分隔串视为不切分，与 <c>String.Split</c> 一致）。
        /// </summary>
        /// <param name="separator">分隔串。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表。</returns>
        [[nodiscard]] Collections::List<BasicStringView> Split(
            BasicStringView separator, StringSplitOptions options = StringSplitOptions::None) const
        {
            return Split(separator.viewData, separator.viewLength, options);
        }

        /// <summary>按分隔串切分（C 字符串形式）。</summary>
        /// <param name="separator">分隔串。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表。</returns>
        [[nodiscard]] Collections::List<BasicStringView> Split(
            const CharT* separator, StringSplitOptions options = StringSplitOptions::None) const
        {
            return Split(separator, separator == nullptr ? 0 : Traits::Length(separator), options);
        }

        /// <summary>按分隔串切分（指针 + 长度核心）。</summary>
        /// <param name="separator">分隔串起始位置。</param>
        /// <param name="separatorLength">分隔串长度。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表。</returns>
        [[nodiscard]] Collections::List<BasicStringView> Split(
            const CharT* separator, SizeType separatorLength,
            StringSplitOptions options = StringSplitOptions::None) const
        {
            Collections::List<BasicStringView> parts;
            const bool trimEntries = HasFlag(options, StringSplitOptions::TrimEntries);
            const bool removeEmpty = HasFlag(options, StringSplitOptions::RemoveEmptyEntries);

            if (separatorLength == 0)
            {
                AppendSplitPiece(parts, *this, trimEntries, removeEmpty);
                return parts;
            }

            SizeType start = 0;
            while (true)
            {
                const SizeType found = SubView(start).IndexOf(BasicStringView(separator, separatorLength));
                const SizeType end = (found == NPos) ? viewLength : start + found;
                AppendSplitPiece(parts, BasicStringView(viewData + start, end - start), trimEntries, removeEmpty);
                if (found == NPos) { break; }
                start = end + separatorLength;
                if (start > viewLength) { break; }
            }
            return parts;
        }

        /// <summary>
        /// 按"任意一个分隔字符"切分（对应 <c>String.Split(char[])</c> 的视图版）。
        /// </summary>
        /// <param name="separators">分隔字符集合。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表。</returns>
        /// <remarks>
        /// 单分隔符时转投 memchr 版本 <see cref="SplitBulk"/>（长字段收益最大）；
        /// 多分隔符时把分隔字符预编译成 256 位查表（仅 1 字节字符），
        /// 每个输入字符只做一次位测试，而不是对分隔符集合线性查找。
        /// </remarks>
        [[nodiscard]] Collections::List<BasicStringView> SplitAny(
            BasicStringView separators, StringSplitOptions options = StringSplitOptions::None) const
        {
            if (separators.IsEmpty())
            {
                Collections::List<BasicStringView> parts;
                AppendSplitPiece(parts, *this,
                                 HasFlag(options, StringSplitOptions::TrimEntries),
                                 HasFlag(options, StringSplitOptions::RemoveEmptyEntries));
                return parts;
            }

            // 单分隔符：直接复用单分隔符单遍 SIMD 扫描
            if (separators.Length() == 1)
            {
                return Split(separators[0], options);
            }

            Collections::List<BasicStringView> parts;
            const bool trimEntries = HasFlag(options, StringSplitOptions::TrimEntries);
            const bool removeEmpty = HasFlag(options, StringSplitOptions::RemoveEmptyEntries);

            auto scan = [&](auto&& emit)
            {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
                if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2 || sizeof(CharT) == 4)
                {
                    const SizeType avxSeparatorCount = separators.Length();
                    if (avxSeparatorCount <= 8)
                    {
#if ASL_HAS_AVX2
                        Detail::ScanSplitAnyAvx2(viewData, viewLength, separators.Data(),
                                                 avxSeparatorCount, emit);
                        return;
#else
                        if (viewLength * sizeof(CharT) >= 32 && Detail::RuntimeHasAvx2())
                        {
                            Detail::ScanSplitAnyAvx2(viewData, viewLength, separators.Data(),
                                                     avxSeparatorCount, emit);
                            return;
                        }
#endif
                    }
                }
#endif
                if constexpr (sizeof(CharT) == 1)
                {
                    const SizeType separatorCount = separators.Length();
                    if (separatorCount <= 8)
                    {
                        const char* bytes = reinterpret_cast<const char*>(viewData);
                        SizeType index = 0;
                        SizeType start = 0;
#if ASL_HAS_SSE2
                        __m128i needles[8];
                        for (SizeType t = 0; t < separatorCount; ++t)
                        {
                            needles[t] = _mm_set1_epi8(static_cast<char>(separators[t]));
                        }
                        while (index + 16 <= viewLength)
                        {
                            const __m128i block = _mm_loadu_si128(
                                reinterpret_cast<const __m128i*>(bytes + index));
                            __m128i equal = _mm_cmpeq_epi8(block, needles[0]);
                            for (SizeType t = 1; t < separatorCount; ++t)
                            {
                                equal = _mm_or_si128(equal, _mm_cmpeq_epi8(block, needles[t]));
                            }
                            UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(equal));
                            while (mask != 0)
                            {
                                const SizeType position = index +
                                    static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                                emit(start, position);
                                start = position + 1;
                                mask &= mask - 1;
                            }
                            index += 16;
                        }
#endif
                        for (; index < viewLength; ++index)
                        {
                            bool hit = false;
                            for (SizeType t = 0; t < separatorCount; ++t)
                            {
                                if (viewData[index] == separators[t])
                                {
                                    hit = true;
                                    break;
                                }
                            }
                            if (hit)
                            {
                                emit(start, index);
                                start = index + 1;
                            }
                        }
                        emit(start, viewLength);
                    }
                    else
                    {
                        // 256 位位图：4 个 UInt64，建立成本固定，长串下 O(1) 判定。
                        UInt64 separatorBits[4] = {0, 0, 0, 0};
                        const SizeType separatorsLength = separators.Length();
                        for (SizeType i = 0; i < separatorsLength; ++i)
                        {
                            const UInt32 code = static_cast<UInt32>(
                                static_cast<UInt8>(separators[i]));
                            separatorBits[code >> 6] |= (UInt64(1) << (code & 63u));
                        }
                        SizeType start = 0;
                        for (SizeType i = 0; i <= viewLength; ++i)
                        {
                            if (i != viewLength)
                            {
                                const UInt32 code = static_cast<UInt32>(
                                    static_cast<UInt8>(viewData[i]));
                                if (((separatorBits[code >> 6] >> (code & 63u)) & 1u) == 0)
                                {
                                    continue;
                                }
                            }
                            emit(start, i);
                            start = i + 1;
                        }
                    }
                }
                else
                {
                    SizeType start = 0;
                    for (SizeType i = 0; i <= viewLength; ++i)
                    {
                        if (i != viewLength && !separators.Contains(viewData[i])) { continue; }
                        emit(start, i);
                        start = i + 1;
                    }
                }
            };

            if (!trimEntries && !removeEmpty)
            {
                scan([&](SizeType begin, SizeType end)
                {
                    parts.PushBack(BasicStringView(viewData + begin, end - begin));
                });
            }
            else
            {
                scan([&](SizeType begin, SizeType end)
                {
                    BasicStringView piece(viewData + begin, end - begin);
                    if (trimEntries) { piece = piece.Trim(); }
                    if (removeEmpty && piece.IsEmpty()) { return; }
                    parts.PushBack(piece);
                });
            }
            return parts;
        }

        /// <summary>按单个字符切分，最多返回 <paramref name="count"/> 段（最后一段吃掉剩余部分）。</summary>
        /// <param name="separator">分隔字符。</param>
        /// <param name="count">最大段数；0 返回空列表，1 返回整段。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表。</returns>
        [[nodiscard]] Collections::List<BasicStringView> Split(
            CharT separator, SizeType count,
            StringSplitOptions options = StringSplitOptions::None) const
        {
            Collections::List<BasicStringView> parts;
            if (count == 0) { return parts; }
            const bool trimEntries = HasFlag(options, StringSplitOptions::TrimEntries);
            const bool removeEmpty = HasFlag(options, StringSplitOptions::RemoveEmptyEntries);

            SizeType start = 0;
            while (true)
            {
                if (parts.Count() + 1 >= count)
                {
                    AppendSplitPiece(parts, BasicStringView(viewData + start, viewLength - start),
                                     trimEntries, removeEmpty);
                    break;
                }
                const CharT* foundPtr = Traits::Find(viewData + start, viewLength - start, separator);
                const SizeType position = (foundPtr == nullptr)
                    ? viewLength
                    : static_cast<SizeType>(foundPtr - viewData);
                const bool found = foundPtr != nullptr;
                AppendSplitPiece(parts, BasicStringView(viewData + start, position - start),
                                 trimEntries, removeEmpty);
                if (!found) { break; }
                start = position + 1;
            }
            return parts;
        }

        /// <summary>复制成拥有内存的字符串（唯一定义见 BasicString 之后）。</summary>
        /// <returns>新的 <see cref="BasicString"/>。</returns>
        [[nodiscard]] BasicString<CharT, Traits> ToString() const;

        /// <summary>与另一视图逐字符相等。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] friend bool operator==(BasicStringView left, BasicStringView right) noexcept
        {
            return left.Equals(right);
        }

        /// <summary>与另一视图逐字符不等。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>不等时为 true。</returns>
        [[nodiscard]] friend bool operator!=(BasicStringView left, BasicStringView right) noexcept
        {
            return !left.Equals(right);
        }

        /// <summary>序数小于。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>小于时为 true。</returns>
        [[nodiscard]] friend bool operator<(BasicStringView left, BasicStringView right) noexcept
        {
            return left.Compare(right) < 0;
        }

        /// <summary>序数小于等于。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>小于等于时为 true。</returns>
        [[nodiscard]] friend bool operator<=(BasicStringView left, BasicStringView right) noexcept
        {
            return left.Compare(right) <= 0;
        }

        /// <summary>序数大于。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>大于时为 true。</returns>
        [[nodiscard]] friend bool operator>(BasicStringView left, BasicStringView right) noexcept
        {
            return left.Compare(right) > 0;
        }

        /// <summary>序数大于等于。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>大于等于时为 true。</returns>
        [[nodiscard]] friend bool operator>=(BasicStringView left, BasicStringView right) noexcept
        {
            return left.Compare(right) >= 0;
        }

        // ----------------------------------------------------------------
        //  std::string_view 风格接口（小写别名）
        //
        //  本库的主接口是 .NET 风格（Length / SubView / IndexOf / Trim），
        //  但和 STL 代码混写时，下面这组同名方法能省掉一层适配。语义与对应
        //  的 PascalCase 版本完全一致；只有 remove_prefix / remove_suffix 是
        //  视图自身收窄（std::string_view 的语义），返回自身引用。
        // ----------------------------------------------------------------

        /// <summary>字符数（等价 <c>Length()</c>）。</summary>
        /// <returns>字符数。</returns>
        [[nodiscard]] constexpr size_t size() const noexcept
        {
            return static_cast<size_t>(viewLength);
        }

        /// <summary>是否为空（等价 <c>IsEmpty()</c>）。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] constexpr bool empty() const noexcept { return viewLength == 0; }

        /// <summary>起始指针（等价 <c>Data()</c>）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] constexpr const CharT* data() const noexcept { return viewData; }

        /// <summary>起始迭代器（等价 <c>Begin()</c>）。</summary>
        /// <returns>迭代器。</returns>
        [[nodiscard]] constexpr Iterator begin() const noexcept { return viewData; }

        /// <summary>末尾迭代器（等价 <c>End()</c>）。</summary>
        /// <returns>迭代器。</returns>
        [[nodiscard]] constexpr Iterator end() const noexcept { return viewData + viewLength; }

        /// <summary>首字符（等价 <c>Front()</c>）。</summary>
        /// <returns>字符。</returns>
        [[nodiscard]] constexpr CharT front() const noexcept { return viewData[0]; }

        /// <summary>末字符（等价 <c>Back()</c>）。</summary>
        /// <returns>字符。</returns>
        [[nodiscard]] constexpr CharT back() const noexcept { return viewData[viewLength - 1]; }

        /// <summary>子视图（等价 <c>SubView(start, count)</c>）。</summary>
        /// <param name="start">起始下标。</param>
        /// <param name="count">字符数。</param>
        /// <returns>子视图。</returns>
        [[nodiscard]] constexpr BasicStringView substr(SizeType start = 0,
                                                       SizeType count = NPos) const noexcept
        {
            return SubView(start, count);
        }

        /// <summary>查找字符（等价 <c>IndexOf(char)</c>；未找到返回 <c>npos</c>）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>下标或 npos。</returns>
        [[nodiscard]] SizeType find(CharT value) const noexcept { return IndexOf(value); }

        /// <summary>查找子串（等价 <c>IndexOf(view)</c>；未找到返回 <c>npos</c>）。</summary>
        /// <param name="pattern">模式。</param>
        /// <returns>下标或 npos。</returns>
        [[nodiscard]] SizeType find(BasicStringView pattern) const noexcept
        {
            return IndexOf(pattern);
        }

        /// <summary>查找子串（带起始位置）。</summary>
        /// <param name="pattern">模式。</param>
        /// <param name="from">起始下标。</param>
        /// <returns>下标或 npos。</returns>
        [[nodiscard]] SizeType find(BasicStringView pattern, SizeType from) const noexcept
        {
            if (from >= viewLength)
            {
                return NPos;
            }
            const SizeType found = SubView(from).IndexOf(pattern);
            return found == NPos ? NPos : (found + from);
        }

        /// <summary>反向查找字符。</summary>
        /// <param name="value">字符。</param>
        /// <returns>下标或 npos。</returns>
        [[nodiscard]] SizeType rfind(CharT value) const noexcept
        {
            for (SizeType i = viewLength; i > 0; --i)
            {
                if (viewData[i - 1] == value) { return i - 1; }
            }
            return NPos;
        }

        /// <summary>三路比较（等价 <c>Compare()</c>）。</summary>
        /// <param name="other">另一视图。</param>
        /// <returns>负 / 零 / 正。</returns>
        [[nodiscard]] int compare(BasicStringView other) const noexcept { return Compare(other); }

        /// <summary>是否以指定前缀开头（等价 <c>StartsWith()</c>）。</summary>
        /// <param name="prefix">前缀。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool starts_with(BasicStringView prefix) const noexcept
        {
            return StartsWith(prefix);
        }

        /// <summary>是否以指定字符开头。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool starts_with(CharT value) const noexcept
        {
            return viewLength != 0 && viewData[0] == value;
        }

        /// <summary>是否以指定后缀结尾（等价 <c>EndsWith()</c>）。</summary>
        /// <param name="suffix">后缀。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool ends_with(BasicStringView suffix) const noexcept
        {
            return EndsWith(suffix);
        }

        /// <summary>是否以指定字符结尾。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool ends_with(CharT value) const noexcept
        {
            return viewLength != 0 && viewData[viewLength - 1] == value;
        }

        /// <summary>是否包含字符（等价 <c>Contains()</c>）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>含有时 true。</returns>
        [[nodiscard]] bool contains(CharT value) const noexcept { return Contains(value); }

        /// <summary>是否包含子串。</summary>
        /// <param name="pattern">模式。</param>
        /// <returns>含有时 true。</returns>
        [[nodiscard]] bool contains(BasicStringView pattern) const noexcept
        {
            return IndexOf(pattern) != NPos;
        }

        /// <summary>「未找到」哨兵（等价 <c>std::string_view::npos</c>）。</summary>
        static constexpr SizeType npos = NPos;

        /// <summary>从头部收窄 <paramref name="count"/> 个字符（视图自身修改，不拷贝）。</summary>
        /// <param name="count">收窄的字符数；超出长度则清空。</param>
        constexpr void remove_prefix(SizeType count) noexcept
        {
            if (count >= viewLength)
            {
                viewData += viewLength;
                viewLength = 0;
                return;
            }
            viewData += count;
            viewLength -= count;
        }

        /// <summary>从尾部收窄 <paramref name="count"/> 个字符（视图自身修改，不拷贝）。</summary>
        /// <param name="count">收窄的字符数；超出长度则清空。</param>
        constexpr void remove_suffix(SizeType count) noexcept
        {
            viewLength = (count >= viewLength) ? 0 : (viewLength - count);
        }

        /// <summary>拷贝出拥有内存的字符串（等价 <c>ToString()</c>）。</summary>
        /// <returns>新的字符串。</returns>
        [[nodiscard]] BasicString<CharT, Traits> to_string() const { return ToString(); }
    };

    // ========================================================================
    //  BasicString —— 拥有内存的可变字符串
    // ========================================================================
    template <typename CharT, typename Traits = CharTraits<CharT>>
    /// <summary>类型 <c>BasicString</c>：职责与用法见下列公开成员。</summary>
    class BasicString
    {
    public:
        /// <summary>别名 <c>CharacterType</c>：等价于声明中的目标类型。</summary>
        using CharacterType = CharT;
        /// <summary>别名 <c>TraitsType</c>：等价于声明中的目标类型。</summary>
        using TraitsType = Traits;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator = CharT*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator = const CharT*;
        /// <summary>别名 <c>ViewType</c>：等价于声明中的目标类型。</summary>
        using ViewType = BasicStringView<CharT, Traits>;

        /// <summary>
        /// 内联缓冲容量：与容量字段共用同一块 24 字节存储（无额外对象体积）。
        /// </summary>
        /// <remarks>
        /// 容量字段与内联缓冲放在 union 里，对象仍是 3 个机器字 + 24 字节：
        /// 64 位下 <c>char</c> 是 23，<c>char16_t</c>/<c>wchar_t</c> 是 11，
        /// <c>char32_t</c> 是 5。17 字符键、18~22 字符的浮点文本等常见
        /// 字符串因此不再堆分配；堆模式才读写 <c>storage.textCapacity</c>。
        /// </remarks>
        static constexpr SizeType InlineCapacity =
            ((3 * sizeof(void*) - 1) / sizeof(CharT)) > 0
                ? ((3 * sizeof(void*) - 1) / sizeof(CharT)) : 1;

    private:
        // 存储模型：自持、可变、恒以 '\0' 结尾。
        //   characters 永远指向有效缓冲（storage.inlineBuffer 或堆），不再有 nullptr 状态；
        //   是否为堆缓冲由 `characters != storage.inlineBuffer` 判定。
        //   拷贝 = 深拷贝（值语义），移动 = 窃取或内联搬运。
        /// <summary>指向当前字符缓冲的指针，恒指向内联缓冲或堆缓冲，不会为 nullptr。</summary>
        CharT* characters;
        /// <summary>当前字符数，不含结尾的空字符。</summary>
        SizeType textLength;
        /// <summary>容量字段（仅堆模式有效）与内联缓冲共享 24 字节存储。</summary>
        union CompactStorage
        {
            /// <summary>堆模式下的字符容量（不含结尾空字符）；内联模式下此成员不可读。</summary>
            SizeType textCapacity;
            /// <summary>内联模式下的就地字符缓冲。</summary>
            CharT inlineBuffer[InlineCapacity + 1];
        };
        /// <summary>容量字段或内联缓冲（同一块存储，按当前是否内联区分）。</summary>
        CompactStorage storage;

        /// <summary>当前是否使用内联缓冲。</summary>
        /// <returns>使用内联缓冲时为 true。</returns>
        [[nodiscard]] bool IsInline() const noexcept { return characters == storage.inlineBuffer; }

        /// <summary>当前有效容量：内联模式返回 InlineCapacity，堆模式返回容量字段。</summary>
        /// <returns>可容纳的字符数（不含结尾空字符）。</returns>
        [[nodiscard]] SizeType CurrentCapacity() const noexcept
        {
            return characters == storage.inlineBuffer ? InlineCapacity : storage.textCapacity;
        }

        /// <summary>重置为空串（指回内联缓冲）。不释放堆内存，调用方负责先释放。</summary>
        /// <remarks>无返回值；重置后 characters 指回内联缓冲，Length 为 0。</remarks>
        void ResetToEmpty() noexcept
        {
            characters = storage.inlineBuffer;
            textLength = 0;
            storage.inlineBuffer[0] = CharT(0);
        }

        /// <summary>释放自持的堆缓冲（若有）。</summary>
        /// <remarks>无返回值；仅当 characters 指向堆缓冲时释放，内联缓冲不受影响。</remarks>
        void ReleaseHeap() noexcept
        {
            if (characters != nullptr && characters != storage.inlineBuffer)
            {
                std::free(characters);
            }
        }

        /// <summary>分配可容纳 capacity 个字符（外加结尾 '\0'）的堆缓冲。</summary>
        /// <param name="capacity">字符容量（不含结尾空字符）。</param>
        /// <returns>堆缓冲首地址；分配失败时抛出 <c>std::bad_alloc</c>（与原 <c>new CharT[]</c> 行为一致）。</returns>
        /// <remarks>
        /// 用 <c>malloc</c> 而不是 <c>new CharT[]</c>，是为了让 <see cref="EnsureCapacity"/>
        /// 能用 <c>realloc</c> 原地扩容：StringBuilder 连续追加时每次扩容都要把已有内容整段搬走，
        /// 实测这一项占了追加总耗时的三成以上。
        /// </remarks>
        [[nodiscard]] static CharT* AllocateHeap(SizeType capacity)
        {
            void* memory = std::malloc(sizeof(CharT) * (capacity + 1));
            if (memory == nullptr)
            {
                Runtime::ThrowHelper::Throw<std::bad_alloc>();
            }
            return static_cast<CharT*>(memory);
        }

        /// <summary>
        /// 确保能容纳 <paramref name="required"/> 个字符（不含结尾 '\0'）。
        /// </summary>
        /// <param name="required">需要的字符数。</param>
        /// <remarks>
        /// 容量按 2 倍增长（与 std::string / std::vector 一致）。
        /// 曾用 1.5 倍加 16：省一点峰值内存，但达到同一容量需要更多次重分配，
        /// 每次重分配都要把已有内容整体拷一遍。StringBuilder 追加 40 万次实测
        /// 1.5 倍比 2 倍慢约 25%（其余实现完全相同），所以统一到 2 倍。
        /// </remarks>
        /// <remarks>无返回值；容量已足够时直接返回，否则按 2 倍增长重新分配并复制原有内容。</remarks>
        void EnsureCapacity(SizeType required)
        {
            if (required <= CurrentCapacity())
            {
                return;
            }
            SizeType newCapacity = CurrentCapacity();
            while (newCapacity < required)
            {
                newCapacity = newCapacity * 2 + 8;
            }

            CharT* fresh = nullptr;
            if (characters != nullptr && characters != storage.inlineBuffer)
            {
                // 原地扩容：内容已经在堆上，直接让分配器扩展，省掉整段 memcpy
                fresh = static_cast<CharT*>(std::realloc(
                    static_cast<void*>(characters), sizeof(CharT) * (newCapacity + 1)));
                if (fresh == nullptr)
                {
                    Runtime::ThrowHelper::Throw<std::bad_alloc>();
                }
                characters = fresh;
            }
            else
            {
                fresh = AllocateHeap(newCapacity);
                if (textLength != 0)
                {
                    std::memcpy(static_cast<void*>(fresh),
                                static_cast<const void*>(characters),
                                textLength * sizeof(CharT));
                }
                characters = fresh;
            }
            // 内容与长度都不变，只有容量变化；重新落一次结尾空字符（realloc 可能搬了家）
            characters[textLength] = CharT(0);
            storage.textCapacity = newCapacity;
        }

        /// <summary>Append 的慢路径：容量不足或与自身缓冲重叠（保证热路径可内联）。</summary>
        /// <param name="text">源字符指针（非空且 length 大于 0）。</param>
        /// <param name="length">追加字符数。</param>
        /// <param name="required">追加后的目标长度。</param>
        /// <returns>自身引用。</returns>
        BasicString& AppendSlow(const CharT* text, SizeType length, SizeType required)
        {
            const bool overlaps = text >= characters && text < characters + textLength;
            if (overlaps)
            {
                // 自追加：先拷到临时缓冲，再扩容写入，否则扩容会释放源。
                CharT* temporary = new CharT[length];
                std::memcpy(static_cast<void*>(temporary), static_cast<const void*>(text),
                            length * sizeof(CharT));
                EnsureCapacity(required);
                std::memcpy(static_cast<void*>(characters + textLength),
                            static_cast<const void*>(temporary), length * sizeof(CharT));
                delete[] temporary;
            }
            else
            {
                EnsureCapacity(required);
                std::memcpy(static_cast<void*>(characters + textLength),
                            static_cast<const void*>(text), length * sizeof(CharT));
            }
            textLength = required;
            characters[textLength] = CharT(0);
            return *this;
        }

        /// <summary>
        /// 分配一段未初始化的缓冲并把长度设为 <paramref name="length"/>。
        /// </summary>
        /// <param name="length">字符数。</param>
        /// <returns>长度已就绪、结尾已补 '\0' 的串，内容未初始化。</returns>
        static BasicString AllocateUninitialized(SizeType length)
        {
            BasicString result;
            if (length == 0)
            {
                return result;
            }
            if (length <= InlineCapacity)
            {
                result.textLength = length;
                result.storage.inlineBuffer[length] = CharT(0);
                return result;
            }
            result.characters = AllocateHeap(length);
            result.textLength = length;
            result.storage.textCapacity = length;
            result.characters[length] = CharT(0);
            return result;
        }

        /// <summary>把一段外部区间赋值给本串（处理自赋值与重叠）。</summary>
        /// <param name="source">源字符区间首地址，可为 nullptr（按清空处理）。</param>
        /// <param name="length">要复制的字符数。</param>
        /// <remarks>无返回值；源与本串缓冲重叠时先拷到临时缓冲，避免扩容提前释放源。</remarks>
        void AssignRange(const CharT* source, SizeType length)
        {
            if (length == 0 || source == nullptr)
            {
                textLength = 0;
                characters[0] = CharT(0);
                return;
            }
            // 与自身缓冲重叠（SubString 全串、Assign 自身）时先拷到临时缓冲，
            // 否则扩容会先释放源。
            const bool overlaps = characters != nullptr
                               && source >= characters && source < characters + textLength;
            if (overlaps)
            {
                CharT* temporary = new CharT[length + 1];
                std::memcpy(static_cast<void*>(temporary),
                            static_cast<const void*>(source),
                            length * sizeof(CharT));
                temporary[length] = CharT(0);
                EnsureCapacity(length);
                std::memcpy(static_cast<void*>(characters),
                            static_cast<const void*>(temporary),
                            length * sizeof(CharT));
                delete[] temporary;
            }
            else
            {
                EnsureCapacity(length);
                std::memmove(static_cast<void*>(characters),
                             static_cast<const void*>(source),
                             length * sizeof(CharT));
            }
            textLength = length;
            characters[length] = CharT(0);
        }

        /// <summary>把当前对象填成 count 个 value（供两个"重复字符"构造函数共用）。</summary>
        /// <param name="value">要重复的字符。</param>
        /// <param name="count">重复次数。</param>
        void FillWith(CharT value, SizeType count) noexcept
        {
            characters = storage.inlineBuffer;
            textLength = 0;
            storage.inlineBuffer[0] = CharT(0);
            if (count == 0)
            {
                return;
            }
            if (count <= InlineCapacity)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    storage.inlineBuffer[i] = value;
                }
                textLength = count;
                storage.inlineBuffer[count] = CharT(0);
                return;
            }
            characters = AllocateHeap(count);
            storage.textCapacity = count;
            if constexpr (sizeof(CharT) == 1)
            {
                std::memset(static_cast<void*>(characters),
                            static_cast<int>(static_cast<unsigned char>(value)),
                            count);
            }
            else
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    characters[i] = value;
                }
            }
            textLength = count;
            characters[count] = CharT(0);
        }

        /// <summary>从裸数据复制出一个新的字符串。</summary>
        /// <param name="source">源字符区间首地址，可为 nullptr。</param>
        /// <param name="length">要复制的字符数。</param>
        /// <returns>含指定区间副本的新字符串；source 为空或 length 为 0 时返回空串。</returns>
        static BasicString CreateFrom(const CharT* source, SizeType length)
        {
            if (length == 0 || source == nullptr)
            {
                return BasicString();
            }
            BasicString result = AllocateUninitialized(length);
            std::memcpy(static_cast<void*>(result.characters),
                        static_cast<const void*>(source),
                        length * sizeof(CharT));
            result.characters[length] = CharT(0);
            return result;
        }

        /// <summary>拼接两个区间</summary>
        static BasicString Concatenate(const CharT* left, SizeType leftLength,
                                       const CharT* right, SizeType rightLength)
        {
            const SizeType total = leftLength + rightLength;
            if (total == 0)
            {
                return BasicString();
            }
            // 注意 left/right 可能指向左操作数自身的缓冲，先分配新缓冲再拷贝，
            // 避免扩容释放源。
            BasicString result = AllocateUninitialized(total);
            CharT* writable = result.characters;
            if (leftLength > 0)
            {
                std::memcpy(static_cast<void*>(writable),
                            static_cast<const void*>(left),
                            leftLength * sizeof(CharT));
            }
            if (rightLength > 0)
            {
                std::memcpy(static_cast<void*>(writable + leftLength),
                            static_cast<const void*>(right),
                            rightLength * sizeof(CharT));
            }
            writable[total] = CharT(0);
            return result;
        }

        [[nodiscard]] static bool EqualsInternal(const CharT* a, SizeType aLength,
                                                 const CharT* b, SizeType bLength) noexcept
        {
            if (aLength != bLength)
            {
                return false;
            }
            if (a == b || aLength == 0)
            {
                return true;
            }
            return Traits::Compare(a, b, aLength) == 0;
        }

        [[nodiscard]] static bool LessThanInternal(const CharT* a, SizeType aLength,
                                                   const CharT* b, SizeType bLength) noexcept
        {
            SizeType common = (aLength < bLength) ? aLength : bLength;
            int result = Traits::Compare(a, b, common);
            if (result != 0)
            {
                return result < 0;
            }
            return aLength < bLength;
        }

    public:
        // --------------------------------------------------------------------
        // 构造 / 赋值 / 析构
        // --------------------------------------------------------------------
        /// <summary>构造空串（只用内联缓冲，不分配堆内存）。</summary>
        /// <remarks>无返回值；构造后 Length 为 0、Data() 指向有效空字符串。</remarks>
        BasicString() noexcept
        {
            ResetToEmpty();
        }

        /// <summary>从 C 字符串构造（拷贝内容）。</summary>
        /// <param name="text">以 '\0' 结尾的文本，可为 nullptr。</param>
        /// <remarks>无返回值；text 为 nullptr 或空串时构造出空字符串。</remarks>
        BasicString(const CharT* text)
        {
            ResetToEmpty();
            if (text == nullptr) { return; }
            const SizeType length = Traits::Length(text);
            if (length <= InlineCapacity)
            {
                if (length != 0)
                {
                    std::memcpy(static_cast<void*>(storage.inlineBuffer),
                                static_cast<const void*>(text),
                                length * sizeof(CharT));
                }
                textLength = length;
                storage.inlineBuffer[length] = CharT(0);
                return;
            }
            AssignRange(text, length);
        }

        /// <summary>用同一个字符填充 count 次（对应 <c>new string(char, int)</c>）。</summary>
        /// <param name="value">要重复的字符。</param>
        /// <param name="count">重复次数；为 0 时构造空串。</param>
        /// <remarks>
        /// memset 对 1 字节字符是 16/32 字节并行的填充；宽字符走循环。
        /// 单次分配、不经过 StringBuilder，count 很大时也不会二次扩容；构造函数无返回值。
        /// </remarks>
        BasicString(CharT value, SizeType count)
        {
            FillWith(value, count);
        }

        /// <summary>同上，但参数顺序按「先个数后字符」——兼容 <c>String(64, 'z')</c> 的写法。</summary>
        /// <param name="count">重复次数；为 0 时构造空串。</param>
        /// <param name="value">要重复的字符。</param>
        /// <remarks>
        /// 无返回值；与上一种参数顺序完全等价，仅用于兼容 <c>String(64, 'z')</c> 写法。
        /// 两个参数都是整型时，只提供 (CharT, SizeType) 会让 <c>String(64, 'z')</c>
        /// 静默匹配成功：64 变成字符 '@'、'z' 变成计数 122。与其 delete 掉
        /// （那样 <c>String('z', 64)</c> 里的 int 字面量又会命中被删的重载），
        /// 不如两个顺序都给出，行为都是"count 个 value"。
        /// </remarks>
        BasicString(SizeType count, CharT value)
        {
            FillWith(value, count);
        }

        /// <summary>从「指针 + 长度」构造（拷贝内容）。</summary>
        /// <param name="text">起始位置，可为 nullptr（构造空串）。</param>
        /// <param name="length">字符数；为 0 时构造空串。</param>
        /// <remarks>
        /// 无返回值；text 可以指向内嵌 NUL 的缓冲区，长度按给定值精确拷贝。
        /// 这里是全库最热的构造函数，因此直接分两条路径写到底：短串走内联
        /// 缓冲（无分配、无容量检查），长串一次 new。走 <c>AssignRange</c>
        /// 虽然也能得到同样结果，但多了「与自身重叠」的判定和一次容量检查。
        /// </remarks>
        BasicString(const CharT* text, SizeType length)
        {
            characters = storage.inlineBuffer;
            if (text == nullptr || length == 0)
            {
                textLength = 0;
                storage.inlineBuffer[0] = CharT(0);
                return;
            }
            if (length <= InlineCapacity)
            {
                std::memcpy(static_cast<void*>(storage.inlineBuffer),
                            static_cast<const void*>(text),
                            length * sizeof(CharT));
                textLength = length;
                storage.inlineBuffer[length] = CharT(0);
                return;
            }
            characters = AllocateHeap(length);
            storage.textCapacity = length;
            std::memcpy(static_cast<void*>(characters),
                        static_cast<const void*>(text),
                        length * sizeof(CharT));
            textLength = length;
            characters[length] = CharT(0);
        }

        /// <summary>
        /// 从字符数组构造。
        /// 注意：char 缓冲区（如 char[32]）也会匹配到这个重载，
        /// 因此长度必须按"遇到 '\0' 为止"计算，而不是直接取 N-1，
        /// 否则把局部缓冲当作字符串字面量会得到多余的长度。
        /// </summary>
        /// <param name="literal">字符数组，长度按遇到第一个 '\0' 计算，而非 N-1。</param>
        /// <remarks>无返回值；也接受局部 char 缓冲区，不会把未使用的数组尾巴算进长度。</remarks>
        template <SizeType N>
        BasicString(const CharT (&literal)[N])
        {
            SizeType length = 0;
            while (length + 1 < N && literal[length] != CharT(0))
            {
                ++length;
            }
            ResetToEmpty();
            AssignRange(literal, length);
        }

        /// <summary>从只读视图构造（拷贝内容）。</summary>
        /// <param name="view">源视图，可为空。</param>
        /// <remarks>无返回值；显式构造，按视图内容深拷贝。</remarks>
        explicit BasicString(ViewType view)
            : BasicString(view.Data(), view.Length())
        {
        }

        /// <summary>
        /// 拷贝构造：**深拷贝**（值语义）。
        /// </summary>
        /// <param name="other">要复制的源字符串。</param>
        /// <remarks>无返回值；构造完成后两者各自持有独立缓冲，互不影响。</remarks>
        BasicString(const BasicString& other)
        {
            // 拷贝构造目标必为空串：按长度一次到位分配，省掉 AssignRange 里的
            // 自重叠判定与 EnsureCapacity 的倍增计算（ToString / 拷贝热路径）。
            const SizeType length = other.textLength;
            if (length <= InlineCapacity)
            {
                characters = storage.inlineBuffer;
                textLength = length;
                if (length != 0)
                {
                    std::memcpy(static_cast<void*>(storage.inlineBuffer),
                                static_cast<const void*>(other.characters),
                                length * sizeof(CharT));
                }
                storage.inlineBuffer[length] = CharT(0);
                return;
            }
            characters = AllocateHeap(length);
            textLength = length;
            storage.textCapacity = length;
            std::memcpy(static_cast<void*>(characters),
                        static_cast<const void*>(other.characters),
                        length * sizeof(CharT));
            characters[length] = CharT(0);
        }

        /// <summary>移动构造：窃取堆缓冲；内联串则搬运内容，源串变为空串</summary>
        /// <param name="other">源字符串，构造后内容为空。</param>
        /// <remarks>noexcept，无返回值；移动后 other 仍可正常使用。</remarks>
        BasicString(BasicString&& other) noexcept
        {
            if (other.characters != other.storage.inlineBuffer)
            {
                characters = other.characters;
                textLength = other.textLength;
                storage.textCapacity = other.storage.textCapacity;
                other.ResetToEmpty();
            }
            else
            {
                ResetToEmpty();
                if (other.textLength != 0)
                {
                    std::memcpy(static_cast<void*>(storage.inlineBuffer),
                                static_cast<const void*>(other.storage.inlineBuffer),
                                (other.textLength + 1) * sizeof(CharT));
                    textLength = other.textLength;
                }
                other.ResetToEmpty();
            }
        }

        /// <summary>拷贝赋值（深拷贝，异常安全：先构造副本再交换）。</summary>
        /// <param name="other">赋值源字符串。</param>
        /// <returns>*this 的引用，便于链式赋值；自赋值时不做任何事。</returns>
        BasicString& operator=(const BasicString& other)
        {
            if (this != &other)
            {
                AssignRange(other.characters, other.textLength);
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源字符串，赋值后内容为空。</param>
        /// <returns>*this 的引用；noexcept 且自赋值安全。</returns>
        BasicString& operator=(BasicString&& other) noexcept
        {
            if (this != &other)
            {
                ReleaseHeap();
                if (other.characters != other.storage.inlineBuffer)
                {
                    characters = other.characters;
                    textLength = other.textLength;
                    storage.textCapacity = other.storage.textCapacity;
                    other.ResetToEmpty();
                }
                else
                {
                    ResetToEmpty();
                    if (other.textLength != 0)
                    {
                        std::memcpy(static_cast<void*>(storage.inlineBuffer),
                                    static_cast<const void*>(other.storage.inlineBuffer),
                                    (other.textLength + 1) * sizeof(CharT));
                        textLength = other.textLength;
                    }
                    other.ResetToEmpty();
                }
            }
            return *this;
        }

        /// <summary>析构：释放自持的堆缓冲。</summary>
        /// <remarks>无返回值；内联缓冲无需释放。</remarks>
        ~BasicString()
        {
            ReleaseHeap();
        }

        /// <summary>从 std::basic_string 构造（互操作）</summary>
        /// <param name="value">源 std 字符串，可为空；按内容拷贝，不共享缓冲。</param>
        /// <returns>内容相同的新字符串；value 为空时返回空串。</returns>
        static BasicString FromStd(const std::basic_string<CharT>& value)
        {
            return CreateFrom(value.data(), value.size());
        }

        template <typename Writer>
        /// <summary>
        /// 预分配 length 个字符，交给 writer 原地填充，返回不可变串。
        ///
        /// 与"先建临时 List 再 CreateFrom"等价，但少一次整串拷贝。大文本的
        /// ToUpper / 跨宽度转换里，这次拷贝和转换内核本身一样贵（1MB 文本
        /// 实测省掉约三成时间）。
        /// </summary>
        /// <param name="length">预分配的字符数，不含结尾空字符；为 0 时返回空串。</param>
        /// <param name="writer">接受可写字符指针的一元可调用对象，须写满 length 个字符。</param>
        /// <returns>由 writer 填充内容的字符串，自动补齐结尾空字符。</returns>
        /// <remarks>writer 未写满的位置内容未初始化，调用方有责任写满整个区间。</remarks>
        [[nodiscard]] static BasicString Build(SizeType length, Writer&& writer)
        {
            if (length == 0)
            {
                return BasicString();
            }
            BasicString result = AllocateUninitialized(length);
            writer(result.characters);
            result.characters[length] = CharT(0);
            return result;
        }

        // --------------------------------------------------------------------
        // 基本信息
        // --------------------------------------------------------------------
        /// <summary>返回指向内部字符缓冲的只读指针，缓冲恒以 '\0' 结尾。</summary>
        /// <returns>字符指针；空串指向内联缓冲的有效空字符串，不为 nullptr。</returns>
        [[nodiscard]] const CharT* Data() const noexcept
        {
            return characters;
        }

        /// <summary>
        /// 以 NUL 结尾的只读 C 字符串。
        /// </summary>
        /// <remarks>
        /// 存储改造后缓冲恒以 '\0' 结尾，空串返回其内联缓冲（永远是有效指针），
        /// 因此这里不再需要空指针特判。
        /// </remarks>
        /// <returns>与 Data() 相同的 C 字符串指针，空串也保证有效。</returns>
        [[nodiscard]] const CharT* CStr() const noexcept
        {
            return characters;
        }

        /// <summary>可写的底层指针（长度之后仍是 '\0'）。</summary>
        /// <returns>可写字符指针；修改后调用方须保证仍以 '\0' 结尾。</returns>
        [[nodiscard]] CharT* MutableData() noexcept
        {
            return characters;
        }

        /// <summary>转为只读视图（零拷贝）。</summary>
        /// <returns>覆盖当前全部字符的视图；源串销毁或扩容后视图失效。</returns>
        [[nodiscard]] ViewType View() const noexcept
        {
            return ViewType(characters, textLength);
        }

        /// <summary>隐式转只读视图，便于把 String 直接传给收 view 的函数。</summary>
        /// <returns>零拷贝的只读视图；不延长本串的生命周期。</returns>
        operator ViewType() const noexcept
        {
            return ViewType(characters, textLength);
        }

        /// <summary>返回当前字符数，不含结尾空字符。</summary>
        /// <returns>字符数，恒不大于 Capacity()。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return textLength;
        }

        /// <summary>判断字符串是否不含任何字符。</summary>
        /// <returns>Length() 为 0 时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return textLength == 0;
        }

        /// <summary>按下标取只读字符，越界为未定义行为。</summary>
        /// <param name="index">字符下标，须小于 Length()。</param>
        /// <returns>指定位置的字符值。</returns>
        [[nodiscard]] CharT At(SizeType index) const noexcept
        {
            return characters[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] CharT operator[](SizeType index) const noexcept
        {
            return characters[index];
        }

        /// <summary>可写下标访问（越界为未定义行为）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字符引用。</returns>
        [[nodiscard]] CharT& operator[](SizeType index) noexcept
        {
            return characters[index];
        }

        /// <summary>返回指向首字符的可写迭代器。</summary>
        /// <returns>指向字符缓冲首地址的指针。</returns>
        [[nodiscard]] CharT* Begin() noexcept
        {
            return characters;
        }

        /// <summary>返回指向首字符的只读迭代器。</summary>
        /// <returns>指向字符缓冲首地址的常量指针。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return characters;
        }

        /// <summary>返回指向尾后位置（结尾空字符处）的可写迭代器。</summary>
        /// <returns>characters + Length()；不可解引用。</returns>
        [[nodiscard]] CharT* End() noexcept
        {
            return characters + textLength;
        }

        /// <summary>返回指向尾后位置的只读迭代器。</summary>
        /// <returns>characters + Length() 对应的常量指针；不可解引用。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return characters + textLength;
        }

        /// <summary>转为 std::basic_string（互操作）</summary>
        /// <returns>内容相同的 std::basic_string 副本，可包含内嵌 NUL。</returns>
        [[nodiscard]] std::basic_string<CharT> ToStdString() const
        {
            return std::basic_string<CharT>(characters, textLength);
        }

        /// <summary>
        /// 兼容接口：字符串不再共享缓冲，恒为 1。
        /// </summary>
        /// <returns>恒为 1。</returns>
        [[nodiscard]] SizeType SharedCount() const noexcept
        {
            return 1;
        }

        // --------------------------------------------------------------------
        // 切片 / 查找
        // --------------------------------------------------------------------

        /// <summary>
        /// 取子串（**复制**）。
        /// </summary>
        /// <param name="start">起始下标。</param>
        /// <param name="count">字符数；<see cref="InvalidIndex"/> 表示到末尾。</param>
        /// <returns>新的字符串。</returns>
        /// <remarks>
        /// 存储改为自持缓冲后，不再有「尾部切片共享缓冲」这种半共享状态：
        /// 需要零拷贝请看 <see cref="View"/> / <see cref="SubView"/>。
        /// </remarks>
        [[nodiscard]] BasicString SubString(SizeType start, SizeType count = InvalidIndex) const
        {
            if (start >= textLength)
            {
                return BasicString();
            }
            const SizeType available = textLength - start;
            const SizeType actual = (count == InvalidIndex || count > available) ? available : count;
            if (actual == 0)
            {
                return BasicString();
            }
            return CreateFrom(characters + start, actual);
        }

        /// <summary>取子视图（零拷贝）。</summary>
        /// <param name="start">起始下标。</param>
        /// <param name="count">字符数；<see cref="InvalidIndex"/> 表示到末尾。</param>
        /// <returns>子视图。</returns>
        [[nodiscard]] ViewType SubView(SizeType start, SizeType count = InvalidIndex) const noexcept
        {
            const SizeType available = (start >= textLength) ? 0 : textLength - start;
            const SizeType actual = (count == InvalidIndex || count > available) ? available : count;
            return ViewType(characters + (start >= textLength ? textLength : start), actual);
        }

        // --------------------------------------------------------------------
        // 可变操作
        //
        // String 现在是「自持可变缓冲」，追加/改写不需要重新构造一个串：
        // 这些接口平均只做一次容量检查 + 一次 memcpy，而不再有引用计数
        // 与「不可变所以每次都要新建」的代价。
        // --------------------------------------------------------------------

        /// <summary>当前已分配的字符容量（不含结尾 '\0'）。</summary>
        /// <returns>可容纳的字符数，恒不小于 Length()。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return CurrentCapacity(); }

        /// <summary>是否正在使用内联缓冲（诊断用：确认短串没有堆分配）。</summary>
        /// <returns>characters 指向内联缓冲时返回 true。</returns>
        [[nodiscard]] bool IsInlineStorage() const noexcept { return characters == storage.inlineBuffer; }

        /// <summary>预留容量，避免后续追加反复重分配。</summary>
        /// <param name="capacity">期望的字符容量；不大于当前容量时不动作。</param>
        /// <remarks>无返回值；不改变内容，但可能使已有指针与视图失效。</remarks>
        void Reserve(SizeType capacity)
        {
            EnsureCapacity(capacity);
        }

        /// <summary>清空内容但保留容量。</summary>
        /// <remarks>noexcept，无返回值；长度置 0 并写入结尾空字符，容量保持不变。</remarks>
        void Clear() noexcept
        {
            textLength = 0;
            characters[0] = CharT(0);
        }

        /// <summary>改长度：变短即截断，变长用 <paramref name="fill"/> 填充。</summary>
        /// <param name="newLength">新的字符数；变短时直接截断并补结尾空字符。</param>
        /// <param name="fill">扩展时用于填充新增位置的字符，默认 '\0'。</param>
        /// <remarks>无返回值；必要时扩容，1 字节字符的填充走 memset。</remarks>
        void Resize(SizeType newLength, CharT fill = CharT(0))
        {
            if (newLength <= textLength)
            {
                textLength = newLength;
                characters[textLength] = CharT(0);
                return;
            }
            EnsureCapacity(newLength);
            if constexpr (sizeof(CharT) == 1)
            {
                // 1 字节字符直接 memset：填充长度动辄上千（StringBuilder.Append(c, n)），
                // 逐元素赋值在这里是实打实的十倍差距
                std::memset(static_cast<void*>(characters + textLength),
                            static_cast<int>(static_cast<unsigned char>(fill)),
                            newLength - textLength);
            }
            else
            {
                for (SizeType i = textLength; i < newLength; ++i)
                {
                    characters[i] = fill;
                }
            }
            textLength = newLength;
            characters[textLength] = CharT(0);
        }

        /// <summary>把长度扩到 newLength，新增的字符不填充（内容不确定）</summary>
        /// <param name="newLength">新长度（字符数，不含结尾空字符）。</param>
        /// <remarks>
        /// <para><b>契约</b>：返回后 [旧长度, newLength) 区间的内容是未初始化的，调用方必须在
        /// 读取前写满；结尾空字符仍会落好，保证 CStr() 安全。缩小长度时按普通
        /// <see cref="Resize"/> 处理。</para>
        /// <para>用于「先按上界扩容、再整段覆盖写」的路径（十六进制编码、大小写映射、
        /// 编码转换等），避免先填充一遍再覆盖：实测 UTF-8 → UTF-16 转换去掉这次填充后
        /// 吞吐提升 1.45~1.87 倍。</para>
        /// </remarks>
        void ResizeUninitialized(SizeType newLength)
        {
            if (newLength <= textLength)
            {
                textLength = newLength;
                characters[textLength] = CharT(0);
                return;
            }
            EnsureCapacity(newLength);
            textLength = newLength;
            characters[textLength] = CharT(0);
        }

        /// <summary>追加一个字符。</summary>
        /// <param name="value">要追加的字符。</param>
        /// <remarks>无返回值；必要时扩容，追加后重新写入结尾空字符。</remarks>
        ASL_FORCEINLINE void PushBack(CharT value)
        {
            if (textLength < CurrentCapacity())
            {
                characters[textLength++] = value;
                characters[textLength] = CharT(0);
                return;
            }
            PushBackSlow(value);
        }

        /// <summary>PushBack 的慢路径：容量不足时扩容后再写入。</summary>
        /// <param name="value">要追加的字符。</param>
        void PushBackSlow(CharT value)
        {
            EnsureCapacity(textLength + 1);
            characters[textLength++] = value;
            characters[textLength] = CharT(0);
        }

        /// <summary>追加一段内容（处理自追加）。</summary>
        /// <param name="text">源起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>自身引用。</returns>
        ASL_FORCEINLINE BasicString& Append(const CharT* text, SizeType length)
        {
            if (text == nullptr || length == 0)
            {
                return *this;
            }
            const SizeType required = textLength + length;
            // 热路径强制内联：容量够且不与自身缓冲重叠时直接写。
            // 慢路径独立成函数，避免整个 Append 因体积过大被编译器放弃内联
            // （每次追加 25 条序言/尾声指令，1000 次追加约多 2.5 us）。
            if (required <= CurrentCapacity() && (text < characters || text >= characters + textLength))
            {
                std::memcpy(static_cast<void*>(characters + textLength),
                            static_cast<const void*>(text), length * sizeof(CharT));
                textLength = required;
                characters[textLength] = CharT(0);
                return *this;
            }
            return AppendSlow(text, length, required);
        }

        /// <summary>追加 C 字符串。</summary>
        /// <param name="text">源文本，可为 nullptr。</param>
        /// <returns>自身引用。</returns>
        ASL_FORCEINLINE BasicString& Append(const CharT* text)
        {
            return text == nullptr ? *this : Append(text, Traits::Length(text));
        }

        /// <summary>追加视图内容。</summary>
        /// <param name="view">源视图。</param>
        /// <returns>自身引用。</returns>
        ASL_FORCEINLINE BasicString& Append(ViewType view)
        {
            return Append(view.Data(), view.Length());
        }

        /// <summary>追加另一个字符串。</summary>
        /// <param name="other">源字符串。</param>
        /// <returns>自身引用。</returns>
        ASL_FORCEINLINE BasicString& Append(const BasicString& other)
        {
            return Append(other.characters, other.textLength);
        }

        /// <summary>追加一个字符（与 <see cref="PushBack"/> 等价，便于链式写法）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>自身引用。</returns>
        BasicString& Append(CharT value)
        {
            PushBack(value);
            return *this;
        }

        /// <summary>追加视图。</summary>
        /// <param name="view">源视图。</param>
        /// <returns>自身引用。</returns>
        BasicString& operator+=(ViewType view) { return Append(view); }
        /// <summary>追加字符串。</summary>
        /// <param name="other">源字符串。</param>
        /// <returns>自身引用。</returns>
        BasicString& operator+=(const BasicString& other) { return Append(other); }
        /// <summary>追加 C 字符串。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>自身引用。</returns>
        BasicString& operator+=(const CharT* text) { return Append(text); }
        /// <summary>追加字符。</summary>
        /// <param name="value">字符。</param>
        /// <returns>自身引用。</returns>
        BasicString& operator+=(CharT value) { return Append(value); }

        /// <summary>整体赋值为一段内容（处理自赋值）。</summary>
        /// <param name="text">源字符区间首地址，可为 nullptr（清空）。</param>
        /// <param name="length">要复制的字符数。</param>
        /// <remarks>无返回值；源与自身缓冲重叠时先拷到临时缓冲。</remarks>
        void Assign(const CharT* text, SizeType length)
        {
            AssignRange(text, length);
        }

        /// <summary>整体赋值为视图内容。</summary>
        /// <param name="view">源视图，可为空。</param>
        /// <remarks>无返回值；按视图长度精确复制，不依赖结尾空字符。</remarks>
        void Assign(ViewType view)
        {
            AssignRange(view.Data(), view.Length());
        }

        /// <summary>原地转小写（无分配；值语义下最省的写法）。</summary>
        /// <remarks>noexcept，无返回值；只折叠 ASCII 字母，非 ASCII 字节不变。</remarks>
        void ToLowerInPlace() noexcept
        {
            if (textLength != 0)
            {
                Detail::LowerUpperAscii(characters, characters, textLength, false);
            }
        }

        /// <summary>原地转大写（无分配）。</summary>
        /// <remarks>noexcept，无返回值；只折叠 ASCII 字母，非 ASCII 字节不变。</remarks>
        void ToUpperInPlace() noexcept
        {
            if (textLength != 0)
            {
                Detail::LowerUpperAscii(characters, characters, textLength, true);
            }
        }

        /// <summary>把容量收缩到刚好容纳当前内容（短串会退回内联缓冲）。</summary>
        /// <remarks>无返回值；容量已恰好或不足时直接返回，否则重新分配并复制。</remarks>
        void ShrinkToFit()
        {
            if (characters == storage.inlineBuffer)
            {
                return;
            }
            if (textLength <= InlineCapacity)
            {
                CharT* old = characters;
                std::memcpy(static_cast<void*>(storage.inlineBuffer),
                            static_cast<const void*>(old),
                            (textLength + 1) * sizeof(CharT));
                characters = storage.inlineBuffer;
                std::free(old);
                return;
            }
            if (CurrentCapacity() <= textLength)
            {
                return;
            }
            CharT* fresh = AllocateHeap(textLength);
            std::memcpy(static_cast<void*>(fresh),
                        static_cast<const void*>(characters),
                        (textLength + 1) * sizeof(CharT));
            std::free(characters);
            characters = fresh;
            storage.textCapacity = textLength;
        }

        /// <summary>交换两个字符串的内容。</summary>
        /// <param name="other">要交换的另一个字符串。</param>
        /// <remarks>noexcept，无返回值；通过三次移动实现，自交换时不动作。</remarks>
        void Swap(BasicString& other) noexcept
        {
            if (this == &other)
            {
                return;
            }
            // 内联缓冲是自引用指针，无法简单交换成员；用三次移动实现。
            BasicString temporary(std::move(*this));
            *this = std::move(other);
            other = std::move(temporary);
        }

        /// <summary>查找字符，返回下标；未找到返回 InvalidIndex</summary>
        /// <param name="value">要查找的字符。</param>
        /// <returns>首次出现的下标（0 基）；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOf(CharT value) const noexcept
        {
            const CharT* found = Traits::Find(characters, textLength, value);
            return (found == nullptr) ? InvalidIndex : static_cast<SizeType>(found - characters);
        }

        /// <summary>从 start 开始查找字符</summary>
        /// <param name="value">要查找的字符。</param>
        /// <param name="start">起始下标；大于等于 Length() 时直接返回 InvalidIndex。</param>
        /// <returns>从 start 起首次出现的下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOf(CharT value, SizeType start) const noexcept
        {
            if (start >= textLength)
            {
                return InvalidIndex;
            }
            const CharT* found = Traits::Find(characters + start, textLength - start, value);
            return (found == nullptr) ? InvalidIndex : static_cast<SizeType>(found - characters);
        }

        /// <summary>反向查找字符（对应 <c>String.LastIndexOf(char)</c>）</summary>
        /// <param name="value">要查找的字符。</param>
        /// <returns>最后一次出现的下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType LastIndexOf(CharT value) const noexcept
        {
            const CharT* found = Traits::FindLast(characters, textLength, value);
            return (found == nullptr) ? InvalidIndex : static_cast<SizeType>(found - characters);
        }

        /// <summary>
        /// 从 start 开始向前查找字符（对应 <c>String.LastIndexOf(char, int)</c>）。
        /// </summary>
        /// <param name="value">要查找的字符。</param>
        /// <param name="start">起始下标（含）。越界时按"从末尾开始"处理，不抛异常。</param>
        /// <returns>下标；未命中返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(CharT value, SizeType start) const noexcept
        {
            if (textLength == 0)
            {
                return InvalidIndex;
            }
            const SizeType begin = (start >= textLength) ? (textLength - 1) : start;
            const CharT* found = Traits::FindLast(characters, begin + 1, value);
            return (found == nullptr) ? InvalidIndex : static_cast<SizeType>(found - characters);
        }

        /// <summary>首个出现在候选集合中的字符下标（对应 <c>String.IndexOfAny</c>）</summary>
        /// <param name="values">候选字符数组。</param>
        /// <param name="valueCount">候选字符个数。</param>
        /// <returns>下标；没有命中返回 InvalidIndex。</returns>
        /// <remarks>
        /// 候选集只有 1 个时退回 IndexOf（那是 SIMD / memchr 路径）；
        /// 多候选且为 1 字节字符时走 SSE2/AVX2 多候选比较（候选数不大于 8），
        /// 其余宽度或大候选集退回逐字符双重循环。
        /// </remarks>
        [[nodiscard]] SizeType IndexOfAny(const CharT* values, SizeType valueCount) const noexcept
        {
            if (values == nullptr || valueCount == 0)
            {
                return InvalidIndex;
            }
            if (valueCount == 1)
            {
                return IndexOf(values[0]);
            }
            const CharT* found = Detail::FindAnyCharacter(characters, textLength, values, valueCount);
            return (found == nullptr) ? InvalidIndex : static_cast<SizeType>(found - characters);
        }

        /// <summary>同上，候选集用视图给出</summary>
        /// <param name="values">候选字符视图。</param>
        /// <returns>下标；没有命中返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOfAny(ViewType values) const noexcept
        {
            return IndexOfAny(values.Data(), values.Length());
        }

        /// <summary>最后一个出现在候选集合中的字符下标（对应 <c>String.LastIndexOfAny</c>）</summary>
        /// <param name="values">候选字符数组。</param>
        /// <param name="valueCount">候选字符个数。</param>
        /// <returns>下标；没有命中返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType LastIndexOfAny(const CharT* values, SizeType valueCount) const noexcept
        {
            if (values == nullptr || valueCount == 0)
            {
                return InvalidIndex;
            }
            if (valueCount == 1)
            {
                return LastIndexOf(values[0]);
            }
            const CharT* found = Detail::FindLastAnyCharacter(characters, textLength, values, valueCount);
            return (found == nullptr) ? InvalidIndex : static_cast<SizeType>(found - characters);
        }

        /// <summary>同上，候选集用视图给出</summary>
        /// <param name="values">候选字符视图。</param>
        /// <returns>下标；没有命中返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType LastIndexOfAny(ViewType values) const noexcept
        {
            return LastIndexOfAny(values.Data(), values.Length());
        }

        /// <summary>查找子串（朴素 + 首字符 SIMD 预筛）</summary>
        /// <param name="pattern">要查找的子串，可为空串。</param>
        /// <returns>首次出现的下标；空子串返回 0，未找到返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOf(const BasicString& pattern) const noexcept
        {
            return IndexOfSpan(pattern.characters, pattern.textLength);
        }

        /// <summary>
        /// 裸指针版本：`s.IndexOf("abc")` 不该为一次查找构造一个 String
        /// （构造要分配 + 拷贝 + 原子增引用计数，查找本身可能只有几次比较）
        /// </summary>
        /// <param name="pattern">要查找的 C 字符串，nullptr 视为空串。</param>
        /// <returns>首次出现的下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOf(const CharT* pattern) const noexcept
        {
            return IndexOfSpan(pattern, pattern == nullptr ? 0 : Traits::Length(pattern));
        }

        /// <summary>子串查找的指针 + 长度核心，避免为一次查找构造临时字符串。</summary>
        /// <param name="pattern">子串首地址，可与本串缓冲重叠。</param>
        /// <param name="patternLength">子串字符数；为 0 时返回 0。</param>
        /// <returns>首次出现的下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOfSpan(const CharT* pattern, SizeType patternLength) const noexcept
        {
            return IndexOfSpan(pattern, patternLength, 0);
        }

        /// <summary>
        /// 从 start 开始查找子串（对应 <c>String.IndexOf(string, int)</c>）。
        /// </summary>
        /// <param name="pattern">子串起始位置。</param>
        /// <param name="patternLength">子串长度。</param>
        /// <param name="start">起始下标。越界时按"已到末尾"处理（.NET 会抛异常）。</param>
        /// <returns>下标；未命中返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType IndexOfSpan(const CharT* pattern, SizeType patternLength, SizeType start) const noexcept
        {
            if (patternLength == 0)
            {
                // .NET 的约定：IndexOf("", start) == min(start, Length)
                return (start >= textLength) ? textLength : start;
            }
            if (start >= textLength || patternLength > textLength - start)
            {
                return InvalidIndex;
            }

            const SizeType limit = textLength - patternLength;
            // 末字符锚点：旧实现以首字符为锚点，前缀重复的模式（如 "xxxxQ" 匹配
            // 一长串 x）会在每个位置触发整段比较，4KB 文本实测比 std::find 慢 16 倍。
            // 改为先用 SIMD 查末字符，命中后只比对前 patternLength-1 个字符。
            const SizeType prefixLength = patternLength - 1;
            const CharT anchor = pattern[prefixLength];
            SizeType from = start;
            while (from <= limit)
            {
                const CharT* candidate = Traits::Find(characters + from + prefixLength,
                                                      textLength - (from + prefixLength), anchor);
                if (candidate == nullptr)
                {
                    return InvalidIndex;
                }
                const SizeType begin = static_cast<SizeType>(candidate - characters) - prefixLength;
                if (begin > limit)
                {
                    return InvalidIndex;
                }
                const bool prefixMatch = (prefixLength == 1)
                    ? (characters[begin] == pattern[0])
                    : (Traits::Compare(characters + begin, pattern, prefixLength) == 0);
                if (prefixMatch)
                {
                    return begin;
                }
                from = begin + 1;
            }
            return InvalidIndex;
        }

        /// <summary>
        /// 反向查找子串（对应 <c>String.LastIndexOf(string)</c>）。
        /// </summary>
        /// <param name="pattern">子串起始位置。</param>
        /// <param name="patternLength">子串长度。</param>
        /// <returns>下标；未命中返回 <see cref="InvalidIndex"/>；空串返回 Length。</returns>
        [[nodiscard]] SizeType LastIndexOfSpan(const CharT* pattern, SizeType patternLength) const noexcept
        {
            return LastIndexOfSpan(pattern, patternLength, textLength);
        }

        /// <summary>
        /// 从 start 开始反向查找子串（对应 <c>String.LastIndexOf(string, int)</c>）。
        /// </summary>
        /// <param name="pattern">子串起始位置。</param>
        /// <param name="patternLength">子串长度。</param>
        /// <param name="start">搜索起点：匹配必须整体落在 <c>[0, start]</c> 之内。</param>
        /// <returns>下标；未命中返回 <see cref="InvalidIndex"/>。</returns>
        /// <remarks>
        /// 注意 .NET 的口径不是"起点在 start 之前"，而是"匹配的最后一位不超过 start"：
        /// <c>"abc".LastIndexOf("bc", 1) == -1</c>（虽然 "bc" 起于 1，但末位是 2）。
        /// 空串的返回值是 <c>min(start + 1, Length)</c>。
        /// </remarks>
        [[nodiscard]] SizeType LastIndexOfSpan(const CharT* pattern, SizeType patternLength, SizeType start) const noexcept
        {
            if (patternLength == 0)
            {
                return (start >= textLength) ? textLength : (start + 1);
            }
            if (patternLength > textLength)
            {
                return InvalidIndex;
            }
            // 调用方传 Length（默认重载"从末尾找"）时收敛到最后一个合法下标
            const SizeType lastAllowed = (start >= textLength) ? (textLength - 1) : start;
            if (lastAllowed + 1 < patternLength)
            {
                return InvalidIndex;
            }

            const SizeType limit = lastAllowed - patternLength + 1;   // 匹配允许的最大起点
            // 与 IndexOfSpan 对称：以末字符为锚点反向 SIMD 查找，命中后只比前缀，
            // 避免前缀重复模式在反向扫描时每个位置都做整段比较。
            const SizeType lastIndex = patternLength - 1;
            const SizeType prefixLength = lastIndex;
            const CharT anchor = pattern[lastIndex];
            SizeType searchEnd = limit + patternLength;   // 锚点的搜索区间 [0, searchEnd)
            while (searchEnd > lastIndex)
            {
                const CharT* found = Traits::FindLast(characters, searchEnd, anchor);
                if (found == nullptr)
                {
                    return InvalidIndex;
                }
                const SizeType anchorPosition = static_cast<SizeType>(found - characters);
                if (anchorPosition < lastIndex)
                {
                    return InvalidIndex;
                }
                const SizeType candidate = anchorPosition - lastIndex;
                const bool prefixMatch = (prefixLength == 1)
                    ? (characters[candidate] == pattern[0])
                    : (Traits::Compare(characters + candidate, pattern, prefixLength) == 0);
                if (prefixMatch)
                {
                    return candidate;
                }
                if (anchorPosition == 0)
                {
                    return InvalidIndex;
                }
                searchEnd = anchorPosition;
            }
            return InvalidIndex;
        }

        /// <summary>查找子串视图的下标（零拷贝）。</summary>
        /// <param name="pattern">待查找视图。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType IndexOf(ViewType pattern) const noexcept
        {
            return IndexOfSpan(pattern.Data(), pattern.Length());
        }

        /// <summary>从 start 开始查找子串（对应 <c>String.IndexOf(string, int)</c>）。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType IndexOf(const BasicString& pattern, SizeType start) const noexcept
        {
            return IndexOfSpan(pattern.characters, pattern.textLength, start);
        }

        /// <summary>同上，裸指针版本（不构造临时 String）。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType IndexOf(const CharT* pattern, SizeType start) const noexcept
        {
            return IndexOfSpan(pattern, pattern == nullptr ? 0 : Traits::Length(pattern), start);
        }

        /// <summary>同上，零拷贝视图版本。</summary>
        /// <param name="pattern">待查找视图。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType IndexOf(ViewType pattern, SizeType start) const noexcept
        {
            return IndexOfSpan(pattern.Data(), pattern.Length(), start);
        }

        /// <summary>反向查找子串（对应 <c>String.LastIndexOf(string)</c>）。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>；空串返回 Length。</returns>
        [[nodiscard]] SizeType LastIndexOf(const BasicString& pattern) const noexcept
        {
            return LastIndexOfSpan(pattern.characters, pattern.textLength);
        }

        /// <summary>同上，裸指针版本。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(const CharT* pattern) const noexcept
        {
            return LastIndexOfSpan(pattern, pattern == nullptr ? 0 : Traits::Length(pattern));
        }

        /// <summary>同上，零拷贝视图版本。</summary>
        /// <param name="pattern">待查找视图。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(ViewType pattern) const noexcept
        {
            return LastIndexOfSpan(pattern.Data(), pattern.Length());
        }

        /// <summary>从 start 开始反向查找子串（对应 <c>String.LastIndexOf(string, int)</c>）。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <param name="start">搜索起点（含）。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(const BasicString& pattern, SizeType start) const noexcept
        {
            return LastIndexOfSpan(pattern.characters, pattern.textLength, start);
        }

        /// <summary>同上，裸指针版本。</summary>
        /// <param name="pattern">待查找子串。</param>
        /// <param name="start">搜索起点（含）。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(const CharT* pattern, SizeType start) const noexcept
        {
            return LastIndexOfSpan(pattern, pattern == nullptr ? 0 : Traits::Length(pattern), start);
        }

        /// <summary>同上，零拷贝视图版本。</summary>
        /// <param name="pattern">待查找视图。</param>
        /// <param name="start">搜索起点（含）。</param>
        /// <returns>下标；未找到返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType LastIndexOf(ViewType pattern, SizeType start) const noexcept
        {
            return LastIndexOfSpan(pattern.Data(), pattern.Length(), start);
        }

        /// <summary>判断是否包含指定子串（序数比较）。</summary>
        /// <param name="value">要查找的子串，可为空串（恒为包含）。</param>
        /// <returns>找到时返回 true，否则 false。</returns>
        [[nodiscard]] bool Contains(const BasicString& value) const noexcept
        {
            return IndexOf(value) != InvalidIndex;
        }

        /// <summary>判断是否包含 C 字符串表示的子串（序数比较）。</summary>
        /// <param name="value">要查找的 C 字符串，nullptr 视为空串。</param>
        /// <returns>找到时返回 true，否则 false。</returns>
        [[nodiscard]] bool Contains(const CharT* value) const noexcept
        {
            return IndexOf(value) != InvalidIndex;
        }

        /// <summary>是否包含指定视图内容（零拷贝）。</summary>
        /// <param name="value">待查找视图。</param>
        /// <returns>包含时为 true。</returns>
        [[nodiscard]] bool Contains(ViewType value) const noexcept
        {
            return IndexOfSpan(value.Data(), value.Length()) != InvalidIndex;
        }

        /// <summary>判断是否存在指定字符。</summary>
        /// <param name="value">要查找的字符。</param>
        /// <returns>存在返回 true，否则 false。</returns>
        [[nodiscard]] bool Contains(CharT value) const noexcept
        {
            return IndexOf(value) != InvalidIndex;
        }

        /// <summary>判断是否以指定子串开头（序数比较）。</summary>
        /// <param name="prefix">前缀子串；空前缀恒为 true。</param>
        /// <returns>开头完全匹配时返回 true，否则 false。</returns>
        [[nodiscard]] bool StartsWith(const BasicString& prefix) const noexcept
        {
            return StartsWithSpan(prefix.characters, prefix.textLength);
        }

        /// <summary>判断是否以 C 字符串表示的子串开头。</summary>
        /// <param name="prefix">前缀 C 字符串，nullptr 视为空串。</param>
        /// <returns>开头完全匹配时返回 true，否则 false。</returns>
        [[nodiscard]] bool StartsWith(const CharT* prefix) const noexcept
        {
            return StartsWithSpan(prefix, prefix == nullptr ? 0 : Traits::Length(prefix));
        }

        /// <summary>是否以指定视图开头（零拷贝）。</summary>
        /// <param name="prefix">前缀视图。</param>
        /// <returns>是则为 true。</returns>
        [[nodiscard]] bool StartsWith(ViewType prefix) const noexcept
        {
            return StartsWithSpan(prefix.Data(), prefix.Length());
        }

        /// <summary>判断是否以指定字符开头。</summary>
        /// <param name="prefix">要比较的首字符。</param>
        /// <returns>非空串且首字符相同时返回 true。</returns>
        [[nodiscard]] bool StartsWith(CharT prefix) const noexcept
        {
            return textLength != 0 && characters[0] == prefix;
        }

        /// <summary>前缀判断的指针 + 长度核心，不构造临时字符串。</summary>
        /// <param name="prefix">前缀首地址。</param>
        /// <param name="prefixLength">前缀字符数；为 0 时返回 true，大于本串长度时返回 false。</param>
        /// <returns>开头完全匹配时返回 true，否则 false。</returns>
        [[nodiscard]] bool StartsWithSpan(const CharT* prefix, SizeType prefixLength) const noexcept
        {
            if (prefixLength > textLength)
            {
                return false;
            }
            return Traits::Compare(characters, prefix, prefixLength) == 0;
        }

        /// <summary>判断是否以指定子串结尾（序数比较）。</summary>
        /// <param name="suffix">后缀子串；空后缀恒为 true。</param>
        /// <returns>末尾完全匹配时返回 true，否则 false。</returns>
        [[nodiscard]] bool EndsWith(const BasicString& suffix) const noexcept
        {
            return EndsWithSpan(suffix.characters, suffix.textLength);
        }

        /// <summary>判断是否以 C 字符串表示的子串结尾。</summary>
        /// <param name="suffix">后缀 C 字符串，nullptr 视为空串。</param>
        /// <returns>末尾完全匹配时返回 true，否则 false。</returns>
        [[nodiscard]] bool EndsWith(const CharT* suffix) const noexcept
        {
            return EndsWithSpan(suffix, suffix == nullptr ? 0 : Traits::Length(suffix));
        }

        /// <summary>是否以指定视图结尾（零拷贝）。</summary>
        /// <param name="suffix">后缀视图。</param>
        /// <returns>是则为 true。</returns>
        [[nodiscard]] bool EndsWith(ViewType suffix) const noexcept
        {
            return EndsWithSpan(suffix.Data(), suffix.Length());
        }

        /// <summary>判断是否以指定字符结尾。</summary>
        /// <param name="suffix">要比较的末字符。</param>
        /// <returns>非空串且末字符相同时返回 true。</returns>
        [[nodiscard]] bool EndsWith(CharT suffix) const noexcept
        {
            return textLength != 0 && characters[textLength - 1] == suffix;
        }

        /// <summary>后缀判断的指针 + 长度核心，不构造临时字符串。</summary>
        /// <param name="suffix">后缀首地址。</param>
        /// <param name="suffixLength">后缀字符数；为 0 时返回 true，大于本串长度时返回 false。</param>
        /// <returns>末尾完全匹配时返回 true，否则 false。</returns>
        [[nodiscard]] bool EndsWithSpan(const CharT* suffix, SizeType suffixLength) const noexcept
        {
            if (suffixLength > textLength)
            {
                return false;
            }
            return Traits::Compare(characters + (textLength - suffixLength),
                                   suffix, suffixLength) == 0;
        }

        // --------------------------------------------------------------------
        // 变换（产生新串）
        // --------------------------------------------------------------------
        /// <summary>去掉首尾的 ASCII 空白字符，返回新串（原串不变）。</summary>
        /// <returns>去掉首尾空白后的新字符串；全为空白时返回空串。</returns>
        [[nodiscard]] BasicString Trim() const
        {
            if (textLength == 0)
            {
                return BasicString();
            }
            // 快路径：首尾都不是空白（最常见）直接拷贝自身，省两轮扫描
            if (!Traits::IsWhiteSpace(characters[0]) &&
                !Traits::IsWhiteSpace(characters[textLength - 1]))
            {
                return *this;
            }
            SizeType start = 0;
            while (start < textLength && Traits::IsWhiteSpace(characters[start]))
            {
                ++start;
            }
            SizeType end = textLength;
            while (end > start && Traits::IsWhiteSpace(characters[end - 1]))
            {
                --end;
            }
            return SubString(start, end - start);
        }

        /// <summary>去掉开头的 ASCII 空白字符，返回新串。</summary>
        /// <returns>去掉首部空白后的新字符串。</returns>
        [[nodiscard]] BasicString TrimStart() const
        {
            if (textLength == 0 || !Traits::IsWhiteSpace(characters[0]))
            {
                return *this;
            }
            SizeType start = 0;
            while (start < textLength && Traits::IsWhiteSpace(characters[start]))
            {
                ++start;
            }
            return SubString(start, textLength - start);
        }

        /// <summary>去掉结尾的 ASCII 空白字符，返回新串。</summary>
        /// <returns>去掉尾部空白后的新字符串。</returns>
        [[nodiscard]] BasicString TrimEnd() const
        {
            if (textLength == 0 || !Traits::IsWhiteSpace(characters[textLength - 1]))
            {
                return *this;
            }
            SizeType end = textLength;
            while (end > 0 && Traits::IsWhiteSpace(characters[end - 1]))
            {
                --end;
            }
            return SubString(0, end);
        }

        /// <summary>在左侧填充字符直到达到指定总宽度。</summary>
        /// <param name="totalWidth">目标总宽度（字符数）；不大于当前长度时返回内容相同的副本。</param>
        /// <param name="padding">用于左侧填充的字符，默认为空格。</param>
        /// <returns>左侧补齐后的新字符串，长度恰为 totalWidth。</returns>
        [[nodiscard]] BasicString PadLeft(SizeType totalWidth, CharT padding = CharT(' ')) const
        {
            if (totalWidth <= textLength)
            {
                return *this;
            }
            const SizeType paddingCount = totalWidth - textLength;
            // 单次分配 + 原地写入：旧实现先建 List<CharT> 再 Concatenate，
            // 等于两次分配加两次整段拷贝。成员先取局部再按值捕获（理由同 Replace）。
            const CharT* source = characters;
            const SizeType count = textLength;
            return Build(totalWidth, [source, count, paddingCount, padding](CharT* destination)
            {
                for (SizeType i = 0; i < paddingCount; ++i)
                {
                    destination[i] = padding;
                }
                if (count != 0)
                {
                    std::memcpy(static_cast<void*>(destination + paddingCount),
                                static_cast<const void*>(source),
                                count * sizeof(CharT));
                }
            });
        }

        /// <summary>在右侧填充字符直到达到指定总宽度。</summary>
        /// <param name="totalWidth">目标总宽度（字符数）；不大于当前长度时返回内容相同的副本。</param>
        /// <param name="padding">用于右侧填充的字符，默认为空格。</param>
        /// <returns>右侧补齐后的新字符串，长度恰为 totalWidth。</returns>
        [[nodiscard]] BasicString PadRight(SizeType totalWidth, CharT padding = CharT(' ')) const
        {
            if (totalWidth <= textLength)
            {
                return *this;
            }
            const SizeType paddingCount = totalWidth - textLength;
            // 同 PadLeft：单次分配，避免 List<CharT> 中转。
            const CharT* source = characters;
            const SizeType count = textLength;
            return Build(totalWidth, [source, count, paddingCount, padding](CharT* destination)
            {
                if (count != 0)
                {
                    std::memcpy(static_cast<void*>(destination),
                                static_cast<const void*>(source),
                                count * sizeof(CharT));
                }
                for (SizeType i = 0; i < paddingCount; ++i)
                {
                    destination[count + i] = padding;
                }
            });
        }

        /// <summary>字符替换</summary>
        /// <param name="oldValue">要被替换的字符。</param>
        /// <param name="newValue">替换后的字符；与 oldValue 相等时不产生变化。</param>
        /// <returns>所有匹配字符被替换后的新串；未出现时返回内容相同的副本。</returns>
        [[nodiscard]] BasicString Replace(CharT oldValue, CharT newValue) const
        {
            if (oldValue == newValue || textLength == 0 || IndexOf(oldValue) == InvalidIndex)
            {
                return *this;
            }

            // 单次分配后原地转换：旧实现先建 List<CharT> 再 CreateFrom，
            // 等于两次分配加两次整段拷贝。
            //
            // 注意把 characters / textLength 先取到局部变量再按值捕获：
            // 若在 lambda 里直接访问成员，编译器无法排除 destination 与 *this
            // 别名，每轮都要重读成员，循环也就无法向量化（实测慢 2.3 倍）。
            const CharT* source = characters;
            const SizeType count = textLength;
            return Build(count, [source, count, oldValue, newValue](CharT* destination)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    destination[i] = (source[i] == oldValue) ? newValue : source[i];
                }
            });
        }

        /// <summary>子串替换（全部出现位置）</summary>
        /// <param name="oldValue">要被替换的子串；为空或长度超过本串时不改动。</param>
        /// <param name="newValue">用于替换的子串，可为空（表示删除所有匹配）。</param>
        /// <returns>替换全部出现位置后的新字符串。</returns>
        [[nodiscard]] BasicString Replace(const BasicString& oldValue, const BasicString& newValue) const
        {
            return Replace(oldValue.Data(), oldValue.Length(), newValue.Data(), newValue.Length());
        }

        /// <summary>字符串替换（C 字符串版，不构造临时 <see cref="BasicString"/>）</summary>
        /// <param name="oldValue">要替换的子串。</param>
        /// <param name="newValue">替换成的子串。</param>
        /// <returns>替换后的新串。</returns>
        [[nodiscard]] BasicString Replace(const CharT* oldValue, const CharT* newValue) const
        {
            return Replace(oldValue, oldValue == nullptr ? 0 : Traits::Length(oldValue),
                           newValue, newValue == nullptr ? 0 : Traits::Length(newValue));
        }

        /// <summary>字符串替换（视图版，零拷贝输入）。</summary>
        /// <param name="oldValue">要替换的子串。</param>
        /// <param name="newValue">替换成的子串。</param>
        /// <returns>替换后的新串。</returns>
        [[nodiscard]] BasicString Replace(ViewType oldValue, ViewType newValue) const
        {
            return Replace(oldValue.Data(), oldValue.Length(), newValue.Data(), newValue.Length());
        }

        /// <summary>字符串替换（指针 + 长度核心）</summary>
        /// <param name="oldData">原子串起始位置。</param>
        /// <param name="oldLength">原子串长度。</param>
        /// <param name="newData">新子串起始位置。</param>
        /// <param name="newLength">新子串长度。</param>
        /// <returns>替换后的新串。</returns>
        [[nodiscard]] BasicString Replace(const CharT* oldData, SizeType oldLength,
                                          const CharT* newData, SizeType newLength) const
        {
            if (oldLength == 0 || oldLength > textLength)
            {
                return *this;
            }

            // 两遍扫描：第一遍只数出现次数（决定结果长度），第二遍直接写目标缓冲。
            // 旧实现用 List<CharT> 边扫边 PushBack（反复扩容）+ CreateFrom 再拷一次。
            // 关键加速：先用「首字符相等」筛掉绝大多数位置，命中首字符才做剩下的整段比较，
            // 逐位置的 Traits::Compare 调用因此从 O(n) 次降到 O(命中数) 次。
            const CharT lead = oldData[0];
            auto matchesAt = [&](const CharT* source, SizeType index) noexcept
            {
                return source[index] == lead &&
                    (oldLength == 1
                         ? true
                         : Traits::Compare(source + index + 1, oldData + 1, oldLength - 1) == 0);
            };
            SizeType matches = 0;
            {
                SizeType index = 0;
                while (index + oldLength <= textLength)
                {
                    if (matchesAt(characters, index))
                    {
                        ++matches;
                        index += oldLength;
                    }
                    else
                    {
                        ++index;
                    }
                }
            }
            if (matches == 0)
            {
                return *this;
            }

            const SizeType targetLength = (newLength >= oldLength)
                ? textLength + matches * (newLength - oldLength)
                : textLength - matches * (oldLength - newLength);

            return Build(targetLength, [this, oldData, oldLength, newData, newLength, &matchesAt](CharT* destination)
            {
                const CharT* source = characters;      // 先取到局部，避免每轮重读成员
                const SizeType count = textLength;
                SizeType index = 0;
                SizeType written = 0;
                SizeType copied = 0;                   // 已搬进目标缓冲的原文右端
                while (index + oldLength <= count)
                {
                    if (!matchesAt(source, index))
                    {
                        ++index;
                        continue;
                    }
                    // 两处匹配之间的原文整段搬过去（一次 memcpy 取代逐字符拷贝）
                    if (index > copied)
                    {
                        const SizeType run = index - copied;
                        std::memcpy(static_cast<void*>(destination + written),
                                    static_cast<const void*>(source + copied),
                                    run * sizeof(CharT));
                        written += run;
                    }
                    if (newLength != 0)
                    {
                        std::memcpy(static_cast<void*>(destination + written),
                                    static_cast<const void*>(newData),
                                    newLength * sizeof(CharT));
                        written += newLength;
                    }
                    index += oldLength;
                    copied = index;
                }
                if (count > copied)
                {
                    std::memcpy(static_cast<void*>(destination + written),
                                static_cast<const void*>(source + copied),
                                (count - copied) * sizeof(CharT));
                }
            });
        }

        /// <summary>把 ASCII 大写字母转为小写，返回新串（原串不变）。</summary>
        /// <returns>转换后的新字符串；空串返回内容相同的副本。</returns>
        /// <remarks>非 ASCII 字节原样保留；无 ICU，不做 Unicode 大小写折叠。</remarks>
        [[nodiscard]] BasicString ToLower() const
        {
            if (textLength == 0)
            {
                return *this;
            }
            // 存储改为值语义后「无变化就返回 *this」不再省分配（返回也是深拷贝），
            // 预扫描只会多一遍遍历，直接转换即可。
            const CharT* source = characters;
            const SizeType count = textLength;
            return Build(count, [source, count](CharT* destination)
            {
                Detail::LowerUpperAscii(destination, source, count, false);
            });
        }

        /// <summary>把 ASCII 小写字母转为大写，返回新串（原串不变）。</summary>
        /// <returns>转换后的新字符串；空串返回内容相同的副本。</returns>
        /// <remarks>非 ASCII 字节原样保留；无 ICU，不做 Unicode 大小写折叠。</remarks>
        [[nodiscard]] BasicString ToUpper() const
        {
            if (textLength == 0)
            {
                return *this;
            }
            // 理由同 ToLower：值语义下不再做「无变化就共享」的预扫描。
            const CharT* source = characters;
            const SizeType count = textLength;
            return Build(count, [source, count](CharT* destination)
            {
                Detail::LowerUpperAscii(destination, source, count, true);
            });
        }

        /// <summary>返回字符顺序颠倒的新串（原串不变）。</summary>
        /// <returns>首尾颠倒后的新字符串；按字符而非字节反转。</returns>
        [[nodiscard]] BasicString Reverse() const
        {
            if (textLength == 0)
            {
                return *this;
            }
            return Build(textLength, [this](CharT* destination)
            {
                for (SizeType i = 0; i < textLength; ++i)
                {
                    destination[i] = characters[textLength - 1 - i];
                }
            });
        }

        /// <summary>按分隔符切分，每段各自拥有内存。</summary>
        /// <param name="separator">用作分隔符的单个字符。</param>
        /// <returns>切分出的字符串列表；连续分隔符会产生空串片段。</returns>
        [[nodiscard]] Collections::List<BasicString> Split(CharT separator) const
        {
            Collections::List<BasicString> parts;
            // 先标量计数再精确预留：旧实现靠 PushBack 按几何级数扩容，
            // 64 段时扩容搬移占了可观比例；标量计数一遍只读一遍内存。
            SizeType count = 1;
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (characters[i] == separator) { ++count; }
            }
            parts.Reserve(count);
            SizeType start = 0;
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (characters[i] == separator)
                {
                    // EmplaceBack 直接在列表槽位构造：SSO 串的 move 构造仍要
                    // 拷内联缓冲，省掉临时对象 + 一次搬移。
                    parts.EmplaceBack(characters + start, i - start);
                    start = i + 1;
                }
            }
            parts.EmplaceBack(characters + start, textLength - start);
            return parts;
        }

        /// <summary>用分隔符连接多个字符串</summary>
        /// <param name="separator">各片段之间的分隔字符。</param>
        /// <param name="parts">要连接的字符串列表；为空时返回空串。</param>
        /// <returns>用分隔符连接后的新字符串。</returns>
        static BasicString Join(CharT separator, const Collections::List<BasicString>& parts)
        {
            if (parts.IsEmpty())
            {
                return BasicString();
            }

            SizeType totalLength = parts.Count() - 1;   // 分隔符总数
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                totalLength += parts[i].Length();
            }
            if (totalLength == 0)
            {
                return BasicString();
            }

            // 长度已知 → 单次分配、整段 memcpy；不再走 List 逐字符 PushBack。
            return Build(totalLength, [&parts, separator](CharT* destination)
            {
                SizeType offset = 0;
                for (SizeType i = 0; i < parts.Count(); ++i)
                {
                    if (i > 0)
                    {
                        destination[offset++] = separator;
                    }
                    const SizeType length = parts[i].Length();
                    if (length != 0)
                    {
                        std::memcpy(static_cast<void*>(destination + offset),
                                    static_cast<const void*>(parts[i].Data()),
                                    length * sizeof(CharT));
                        offset += length;
                    }
                }
            });
        }

        // --------------------------------------------------------------------
        //  .NET String 对齐层
        //
        //  .NET 的 String 是密封类 + 静态方法；本类型同时提供实例方法与静态
        //  同名方法，因此 `s.StartsWith("a", StringComparison::OrdinalIgnoreCase)`
        //  和 `String::IsNullOrEmpty(s)` 都能照搬 .NET 写法。
        //  比较口径：Ordinal = 逐字节（UTF-8 码点），*IgnoreCase = ASCII 折叠
        //  （与 .NET 的 OrdinalIgnoreCase 在 ASCII 区间一致；本库无 ICU，
        //  非 ASCII 的大小写折叠请先自行 Normalize）。
        // --------------------------------------------------------------------

        /// <summary>对应 String.IsNullOrEmpty</summary>
        /// <param name="value">待判断的字符串；本重载接收引用，不存在真正的 null。</param>
        /// <returns>Length() 为 0 时返回 true。</returns>
        [[nodiscard]] static bool IsNullOrEmpty(const BasicString& value) noexcept
        {
            return value.textLength == 0;
        }

        /// <summary>对应 String.IsNullOrWhiteSpace</summary>
        /// <param name="value">待判断的字符串。</param>
        /// <returns>为空或全部由 ASCII 空白字符组成时返回 true。</returns>
        [[nodiscard]] static bool IsNullOrWhiteSpace(const BasicString& value) noexcept
        {
            for (SizeType i = 0; i < value.textLength; ++i)
            {
                if (!Traits::IsWhiteSpace(value.characters[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>对应 String.Equals(a, b, StringComparison)</summary>
        [[nodiscard]] static bool Equals(const BasicString& left, const BasicString& right,
                                        StringComparison comparison) noexcept
        {
            if (left.textLength != right.textLength)
            {
                return false;
            }
            if (!ASL::IsIgnoreCase(comparison))
            {
                return EqualsInternal(left.characters, left.textLength,
                                      right.characters, right.textLength);
            }
            for (SizeType i = 0; i < left.textLength; ++i)
            {
                if (FoldAsciiCase(left.characters[i]) != FoldAsciiCase(right.characters[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>对应 String.Compare(a, b)</summary>
        /// <param name="left">左侧字符串。</param>
        /// <param name="right">右侧字符串。</param>
        /// <returns>left 较小时返回负数，相等返回 0，较大返回正数。</returns>
        [[nodiscard]] static int Compare(const BasicString& left, const BasicString& right) noexcept
        {
            return left.CompareTo(right);
        }

        /// <summary>对应 String.Compare(a, b, StringComparison)</summary>
        [[nodiscard]] static int Compare(const BasicString& left, const BasicString& right,
                                         StringComparison comparison) noexcept
        {
            SizeType common = (left.textLength < right.textLength) ? left.textLength : right.textLength;
            bool ignoreCase = ASL::IsIgnoreCase(comparison);
            // 注意这里不能写死 unsigned char：U16String / U32String 的字符宽度
            // 大于 1，截断成 8 位会让 "U+0100" 和 "U+0000" 比较相等。
            using Ordinal = std::make_unsigned_t<CharT>;
            for (SizeType i = 0; i < common; ++i)
            {
                CharT a = left.characters[i];
                CharT b = right.characters[i];
                if (ignoreCase)
                {
                    a = FoldAsciiCase(a);
                    b = FoldAsciiCase(b);
                }
                if (a != b)
                {
                    return static_cast<Ordinal>(a) < static_cast<Ordinal>(b) ? -1 : 1;
                }
            }
            if (left.textLength == right.textLength)
            {
                return 0;
            }
            return left.textLength < right.textLength ? -1 : 1;
        }

        /// <summary>对应 String.CompareOrdinal</summary>
        /// <param name="left">左侧字符串。</param>
        /// <param name="right">右侧字符串。</param>
        /// <returns>按字符无符号值逐位比较的三路结果：负数 / 0 / 正数。</returns>
        [[nodiscard]] static int CompareOrdinal(const BasicString& left, const BasicString& right) noexcept
        {
            return Compare(left, right, StringComparison::Ordinal);
        }

        /// <summary>序数比较核心（指针 + 长度，不构造 BasicString）。</summary>
        /// <param name="left">左串起始位置。</param>
        /// <param name="leftLength">左串长度。</param>
        /// <param name="right">右串起始位置。</param>
        /// <param name="rightLength">右串长度。</param>
        /// <returns>负数 / 0 / 正数。</returns>
        [[nodiscard]] static int CompareOrdinalRaw(const CharT* left, SizeType leftLength,
                                                   const CharT* right, SizeType rightLength) noexcept
        {
            const SizeType common = leftLength < rightLength ? leftLength : rightLength;
            if (common != 0)
            {
                const int result = Traits::Compare(left, right, common);
                if (result != 0) { return result; }
            }
            if (leftLength == rightLength) { return 0; }
            return leftLength < rightLength ? -1 : 1;
        }

        /// <summary>对应 String.CompareOrdinal（C 字符串版，不构造临时串）。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <returns>负数 / 0 / 正数。</returns>
        [[nodiscard]] static int CompareOrdinal(const CharT* left, const CharT* right) noexcept
        {
            return CompareOrdinalRaw(left, left == nullptr ? 0 : Traits::Length(left),
                                     right, right == nullptr ? 0 : Traits::Length(right));
        }

        /// <summary>对应 String.Compare（C 字符串版，序数比较）。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <returns>负数 / 0 / 正数。</returns>
        [[nodiscard]] static int Compare(const CharT* left, const CharT* right) noexcept
        {
            return CompareOrdinal(left, right);
        }

        /// <summary>对应 String.Equals（C 字符串版，序数比较）。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] static bool Equals(const CharT* left, const CharT* right) noexcept
        {
            const SizeType leftLength = left == nullptr ? 0 : Traits::Length(left);
            const SizeType rightLength = right == nullptr ? 0 : Traits::Length(right);
            if (leftLength != rightLength) { return false; }
            return leftLength == 0 || Traits::Compare(left, right, leftLength) == 0;
        }

        /// <summary>对应 String.IsNullOrEmpty（不构造临时串）。</summary>
        /// <param name="value">待判断的 C 字符串，可为 nullptr。</param>
        /// <returns>为 nullptr 或空串时返回 true。</returns>
        [[nodiscard]] static bool IsNullOrEmpty(const CharT* value) noexcept
        {
            return value == nullptr || value[0] == CharT(0);
        }

        /// <summary>对应 String.IsNullOrWhiteSpace（不构造临时串）。</summary>
        /// <param name="value">待判断的 C 字符串，可为 nullptr。</param>
        /// <returns>为 nullptr、空串或全空白时返回 true。</returns>
        [[nodiscard]] static bool IsNullOrWhiteSpace(const CharT* value) noexcept
        {
            if (value == nullptr) { return true; }
            for (const CharT* cursor = value; *cursor != CharT(0); ++cursor)
            {
                if (!Traits::IsWhiteSpace(*cursor)) { return false; }
            }
            return true;
        }

        /// <summary>对应 String.Concat(a, b)（operator+ 的函数据版本，便于泛型调用）</summary>
        /// <param name="left">第一段字符串。</param>
        /// <param name="right">第二段字符串，追加在 left 之后。</param>
        /// <returns>两串依次拼接后的新字符串。</returns>
        [[nodiscard]] static BasicString Concat(const BasicString& left, const BasicString& right)
        {
            return Concatenate(left.characters, left.textLength, right.characters, right.textLength);
        }

        /// <summary>对应 String.Join(string, IEnumerable&lt;string&gt;)</summary>
        [[nodiscard]] static BasicString Join(const BasicString& separator,
                                             const Collections::List<BasicString>& parts)
        {
            return Join(ViewType(separator), parts);
        }

        /// <summary>用 C 字符串分隔符连接（不构造临时 <see cref="BasicString"/>）。</summary>
        /// <param name="separator">分隔符文本。</param>
        /// <param name="parts">要连接的片段。</param>
        /// <returns>连接结果。</returns>
        [[nodiscard]] static BasicString Join(const CharT* separator,
                                             const Collections::List<BasicString>& parts)
        {
            return Join(ViewType(separator), parts);
        }

        /// <summary>
        /// 用视图分隔符连接（零拷贝输入）。
        /// </summary>
        /// <param name="separator">分隔符视图。</param>
        /// <param name="parts">要连接的片段。</param>
        /// <returns>连接结果。</returns>
        /// <remarks>
        /// 旧实现是循环 `result = result + part`，每轮都重新分配并整段拷贝，
        /// 复杂度 O(n²)。这里先累加总长度，再一次分配写完。
        /// </remarks>
        [[nodiscard]] static BasicString Join(ViewType separator,
                                             const Collections::List<BasicString>& parts)
        {
            if (parts.IsEmpty())
            {
                return BasicString();
            }
            const SizeType separatorLength = separator.Length();
            SizeType totalLength = separatorLength * (parts.Count() - 1);
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                totalLength += parts[i].Length();
            }
            if (totalLength == 0)
            {
                return BasicString();
            }

            return Build(totalLength, [&parts, separator, separatorLength](CharT* destination)
            {
                SizeType offset = 0;
                for (SizeType i = 0; i < parts.Count(); ++i)
                {
                    if (i > 0 && separatorLength != 0)
                    {
                        std::memcpy(static_cast<void*>(destination + offset),
                                    static_cast<const void*>(separator.Data()),
                                    separatorLength * sizeof(CharT));
                        offset += separatorLength;
                    }
                    const SizeType length = parts[i].Length();
                    if (length != 0)
                    {
                        std::memcpy(static_cast<void*>(destination + offset),
                                    static_cast<const void*>(parts[i].Data()),
                                    length * sizeof(CharT));
                        offset += length;
                    }
                }
            });
        }

        /// <summary>
        /// 用视图分隔符连接一组**视图**片段（零拷贝输入、一次分配输出）。
        /// </summary>
        /// <param name="separator">分隔符视图。</param>
        /// <param name="parts">要连接的片段视图。</param>
        /// <returns>连接结果。</returns>
        /// <remarks>
        /// 与 <c>SplitView</c> 配对使用可以做到"切分与重新拼接全程不复制片段"：
        /// 只有最终结果分配一次内存。
        /// </remarks>
        [[nodiscard]] static BasicString Join(ViewType separator, const Collections::List<ViewType>& parts)
        {
            if (parts.IsEmpty())
            {
                return BasicString();
            }
            const SizeType separatorLength = separator.Length();
            SizeType totalLength = separatorLength * (parts.Count() - 1);
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                totalLength += parts[i].Length();
            }
            if (totalLength == 0)
            {
                return BasicString();
            }

            return Build(totalLength, [&parts, separator, separatorLength](CharT* destination)
            {
                SizeType offset = 0;
                for (SizeType i = 0; i < parts.Count(); ++i)
                {
                    if (i > 0 && separatorLength != 0)
                    {
                        std::memcpy(static_cast<void*>(destination + offset),
                                    static_cast<const void*>(separator.Data()),
                                    separatorLength * sizeof(CharT));
                        offset += separatorLength;
                    }
                    const SizeType length = parts[i].Length();
                    if (length != 0)
                    {
                        std::memcpy(static_cast<void*>(destination + offset),
                                    static_cast<const void*>(parts[i].Data()),
                                    length * sizeof(CharT));
                        offset += length;
                    }
                }
            });
        }

        /// <summary>用单字符分隔符连接一组视图片段。</summary>
        /// <param name="separator">分隔字符。</param>
        /// <param name="parts">要连接的片段视图。</param>
        /// <returns>连接结果。</returns>
        [[nodiscard]] static BasicString Join(CharT separator, const Collections::List<ViewType>& parts)
        {
            return Join(ViewType(&separator, 1), parts);
        }

        /// <summary>对应 String.Equals(string, StringComparison)（实例版本）</summary>
        /// <param name="other">要比较的另一个字符串。</param>
        /// <param name="comparison">比较方式：Ordinal 逐字符，IgnoreCase 折叠 ASCII 大小写。</param>
        /// <returns>两串长度相同且按指定方式逐字符相等时返回 true。</returns>
        [[nodiscard]] bool Equals(const BasicString& other, StringComparison comparison) const noexcept
        {
            return Equals(*this, other, comparison);
        }

        /// <summary>对应 String.StartsWith(string, StringComparison)</summary>
        /// <param name="prefix">前缀字符串，空前缀恒为 true。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>开头按指定方式匹配时返回 true。</returns>
        [[nodiscard]] bool StartsWith(const BasicString& prefix, StringComparison comparison) const noexcept
        {
            return StartsWithSpan(prefix.characters, prefix.textLength, comparison);
        }

        /// <summary>判断 C 字符串前缀（按指定比较方式）。</summary>
        /// <param name="prefix">前缀 C 字符串，nullptr 视为空串。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>开头按指定方式匹配时返回 true。</returns>
        [[nodiscard]] bool StartsWith(const CharT* prefix, StringComparison comparison) const noexcept
        {
            return StartsWithSpan(prefix, prefix == nullptr ? 0 : Traits::Length(prefix), comparison);
        }

        /// <summary>函数 <c>StartsWithSpan</c>：按参数完成对应操作。</summary>
        /// <param name="prefix">输入参数 <c>prefix</c>。</param>
        /// <param name="prefixLength">输入参数 <c>prefixLength</c>。</param>
        /// <param name="comparison">输入参数 <c>comparison</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool StartsWithSpan(const CharT* prefix, SizeType prefixLength,
                                          StringComparison comparison) const noexcept
        {
            if (prefixLength > textLength)
            {
                return false;
            }
            if (!ASL::IsIgnoreCase(comparison))
            {
                return Traits::Compare(characters, prefix, prefixLength) == 0;
            }
            for (SizeType i = 0; i < prefixLength; ++i)
            {
                if (FoldAsciiCase(characters[i]) != FoldAsciiCase(prefix[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>对应 String.EndsWith(string, StringComparison)</summary>
        /// <param name="suffix">后缀字符串，空后缀恒为 true。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>末尾按指定方式匹配时返回 true。</returns>
        [[nodiscard]] bool EndsWith(const BasicString& suffix, StringComparison comparison) const noexcept
        {
            return EndsWithSpan(suffix.characters, suffix.textLength, comparison);
        }

        /// <summary>判断 C 字符串后缀（按指定比较方式）。</summary>
        /// <param name="suffix">后缀 C 字符串，nullptr 视为空串。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>末尾按指定方式匹配时返回 true。</returns>
        [[nodiscard]] bool EndsWith(const CharT* suffix, StringComparison comparison) const noexcept
        {
            return EndsWithSpan(suffix, suffix == nullptr ? 0 : Traits::Length(suffix), comparison);
        }

        /// <summary>函数 <c>EndsWithSpan</c>：按参数完成对应操作。</summary>
        /// <param name="suffix">输入参数 <c>suffix</c>。</param>
        /// <param name="suffixLength">输入参数 <c>suffixLength</c>。</param>
        /// <param name="comparison">输入参数 <c>comparison</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool EndsWithSpan(const CharT* suffix, SizeType suffixLength,
                                        StringComparison comparison) const noexcept
        {
            if (suffixLength > textLength)
            {
                return false;
            }
            const CharT* tail = characters + (textLength - suffixLength);
            if (!ASL::IsIgnoreCase(comparison))
            {
                return Traits::Compare(tail, suffix, suffixLength) == 0;
            }
            for (SizeType i = 0; i < suffixLength; ++i)
            {
                if (FoldAsciiCase(tail[i]) != FoldAsciiCase(suffix[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>对应 String.Contains(string, StringComparison)</summary>
        /// <param name="value">要查找的子串。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>存在按指定方式匹配的子串时返回 true。</returns>
        [[nodiscard]] bool Contains(const BasicString& value, StringComparison comparison) const noexcept
        {
            return IndexOf(value, comparison) != InvalidIndex;
        }

        /// <summary>按指定比较方式查找 C 字符串子串。</summary>
        /// <param name="value">要查找的 C 字符串，nullptr 视为空串。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>存在匹配子串时返回 true。</returns>
        [[nodiscard]] bool Contains(const CharT* value, StringComparison comparison) const noexcept
        {
            return IndexOf(value, comparison) != InvalidIndex;
        }

        /// <summary>对应 String.Contains(char, StringComparison)（忽略大小写时的字符版）</summary>
        /// <param name="value">要查找的字符。</param>
        /// <param name="comparison">比较方式；忽略大小写时按 ASCII 折叠后比较。</param>
        /// <returns>存在匹配字符时返回 true，否则 false。</returns>
        [[nodiscard]] bool Contains(CharT value, StringComparison comparison) const noexcept
        {
            if (!ASL::IsIgnoreCase(comparison))
            {
                return IndexOf(value) != InvalidIndex;
            }
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (FoldAsciiCase(characters[i]) == FoldAsciiCase(value))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>对应 String.IndexOf(string, StringComparison)</summary>
        /// <param name="pattern">要查找的子串，可为空串。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>首个匹配下标；未找到返回 InvalidIndex，空子串返回 0。</returns>
        [[nodiscard]] SizeType IndexOf(const BasicString& pattern, StringComparison comparison) const noexcept
        {
            return IndexOfSpan(pattern.characters, pattern.textLength, comparison);
        }

        /// <summary>按指定比较方式查找 C 字符串子串。</summary>
        /// <param name="pattern">要查找的 C 字符串，nullptr 视为空串。</param>
        /// <param name="comparison">比较方式：Ordinal 或忽略 ASCII 大小写。</param>
        /// <returns>首个匹配下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType IndexOf(const CharT* pattern, StringComparison comparison) const noexcept
        {
            return IndexOfSpan(pattern, pattern == nullptr ? 0 : Traits::Length(pattern), comparison);
        }

        /// <summary>函数 <c>IndexOfSpan</c>：按参数完成对应操作。</summary>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="patternLength">输入参数 <c>patternLength</c>。</param>
        /// <param name="comparison">输入参数 <c>comparison</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType IndexOfSpan(const CharT* pattern, SizeType patternLength,
                                       StringComparison comparison) const noexcept
        {
            if (patternLength == 0)
            {
                return 0;
            }
            if (patternLength > textLength)
            {
                return InvalidIndex;
            }
            SizeType limit = textLength - patternLength;
            bool ignoreCase = ASL::IsIgnoreCase(comparison);
            for (SizeType start = 0; start <= limit; ++start)
            {
                SizeType matched = 0;
                while (matched < patternLength)
                {
                    CharT a = characters[start + matched];
                    CharT b = pattern[matched];
                    if (ignoreCase)
                    {
                        a = FoldAsciiCase(a);
                        b = FoldAsciiCase(b);
                    }
                    if (a != b)
                    {
                        break;
                    }
                    ++matched;
                }
                if (matched == patternLength)
                {
                    return start;
                }
            }
            return InvalidIndex;
        }

        /// <summary>对应 String.IndexOf(string, int, StringComparison)</summary>
        [[nodiscard]] SizeType IndexOf(const BasicString& pattern, SizeType startIndex,
                                   StringComparison comparison) const noexcept
        {
            if (startIndex > textLength)
            {
                return InvalidIndex;
            }
            SizeType found = SubString(startIndex).IndexOf(pattern, comparison);
            return found == InvalidIndex ? InvalidIndex : found + startIndex;
        }

        /// <summary>
        /// 对应 String.ToUpperInvariant / ToLowerInvariant
        /// （本库无区域设置，Invariant 就是 ASCII 折叠）
        /// </summary>
        /// <returns>ASCII 大写化后的新字符串，等价于 ToUpper()。</returns>
        [[nodiscard]] BasicString ToUpperInvariant() const
        {
            return ToUpper();
        }

        /// <summary>转为小写，不依赖区域设置。</summary>
        /// <returns>ASCII 小写化后的新字符串，等价于 ToLower()。</returns>
        [[nodiscard]] BasicString ToLowerInvariant() const
        {
            return ToLower();
        }

        /// <summary>对应 String.TrimStart(char) / TrimEnd(char)</summary>
        /// <param name="trimValue">要从开头连续去除的字符。</param>
        /// <returns>去掉首部 trimValue 后的新字符串。</returns>
        [[nodiscard]] BasicString TrimStart(CharT trimValue) const
        {
            SizeType start = 0;
            while (start < textLength && characters[start] == trimValue)
            {
                ++start;
            }
            return SubString(start, textLength - start);
        }

        /// <summary>去掉结尾连续的指定字符，返回新串。</summary>
        /// <param name="trimValue">要从尾部连续去除的字符。</param>
        /// <returns>去掉尾部 trimValue 后的新字符串。</returns>
        [[nodiscard]] BasicString TrimEnd(CharT trimValue) const
        {
            SizeType end = textLength;
            while (end > 0 && characters[end - 1] == trimValue)
            {
                --end;
            }
            return SubString(0, end);
        }

        /// <summary>对应 String.Trim(char) / Trim(char[])</summary>
        /// <param name="trimValue">要从首尾连续去除的字符。</param>
        /// <returns>首尾 trimValue 均去除后的新字符串。</returns>
        [[nodiscard]] BasicString Trim(CharT trimValue) const
        {
            return TrimStart(trimValue).TrimEnd(trimValue);
        }

        /// <summary>对应 String.Insert(int, string)</summary>
        /// <param name="startIndex">插入位置下标；大于 Length() 时原样返回。</param>
        /// <param name="value">要插入的字符串，可为空串。</param>
        /// <returns>在指定位置插入 value 后的新字符串。</returns>
        [[nodiscard]] BasicString Insert(SizeType startIndex, const BasicString& value) const
        {
            return Insert(startIndex, value.Data(), value.Length());
        }

        /// <summary>在指定位置插入子串（C 字符串版）</summary>
        /// <param name="startIndex">插入位置。</param>
        /// <param name="value">要插入的文本。</param>
        /// <returns>插入后的新串。</returns>
        [[nodiscard]] BasicString Insert(SizeType startIndex, const CharT* value) const
        {
            return Insert(startIndex, value, value == nullptr ? 0 : Traits::Length(value));
        }

        /// <summary>在指定位置插入视图内容。</summary>
        /// <param name="startIndex">插入位置。</param>
        /// <param name="value">要插入的视图。</param>
        /// <returns>插入后的新串。</returns>
        [[nodiscard]] BasicString Insert(SizeType startIndex, ViewType value) const
        {
            return Insert(startIndex, value.Data(), value.Length());
        }

        /// <summary>在指定位置插入子串（指针 + 长度核心）</summary>
        /// <param name="startIndex">插入位置。</param>
        /// <param name="valueData">要插入的文本起始位置。</param>
        /// <param name="valueLength">要插入的字符数。</param>
        /// <returns>插入后的新串。</returns>
        [[nodiscard]] BasicString Insert(SizeType startIndex, const CharT* valueData, SizeType valueLength) const
        {
            if (startIndex > textLength)
            {
                return *this;
            }
            return Concatenate(characters, startIndex,
                               valueData, valueLength) +
                   SubString(startIndex);
        }

        /// <summary>对应 String.Remove(int)</summary>
        /// <param name="startIndex">删除起点；大于等于 Length() 时原样返回。</param>
        /// <returns>保留 [0, startIndex) 前缀的新字符串。</returns>
        [[nodiscard]] BasicString Remove(SizeType startIndex) const
        {
            if (startIndex >= textLength)
            {
                return *this;
            }
            return SubString(0, startIndex);
        }

        /// <summary>对应 String.Remove(int, int)</summary>
        /// <param name="startIndex">删除起点；大于等于 Length() 时原样返回。</param>
        /// <param name="count">要删除的字符数；为 0 时原样返回，超出剩余长度则删到末尾。</param>
        /// <returns>删去指定区间后的新字符串。</returns>
        [[nodiscard]] BasicString Remove(SizeType startIndex, SizeType count) const
        {
            if (startIndex >= textLength || count == 0)
            {
                return *this;
            }
            SizeType tailStart = startIndex + count;
            if (tailStart >= textLength)
            {
                return SubString(0, startIndex);
            }
            return SubString(0, startIndex) + SubString(tailStart);
        }

        /// <summary>对应 String.Split(char, StringSplitOptions)</summary>
        [[nodiscard]] Collections::List<BasicString> Split(CharT separator,
                                                           StringSplitOptions options) const
        {
            Collections::List<BasicString> parts;
            bool trimEntries = HasFlag(options, StringSplitOptions::TrimEntries);
            bool removeEmpty = HasFlag(options, StringSplitOptions::RemoveEmptyEntries);

            SizeType start = 0;
            for (SizeType i = 0; i <= textLength; ++i)
            {
                if (i != textLength && characters[i] != separator)
                {
                    continue;
                }
                BasicString part = SubString(start, i - start);
                if (trimEntries)
                {
                    part = part.Trim();
                }
                if (!removeEmpty || part.Length() > 0)
                {
                    parts.PushBack(std::move(part));
                }
                start = i + 1;
            }
            return parts;
        }

        /// <summary>对应 String.Split(string, StringSplitOptions)</summary>
        [[nodiscard]] Collections::List<BasicString> Split(const BasicString& separator,
                                                           StringSplitOptions options) const
        {
            return Split(separator.Data(), separator.Length(), options);
        }

        /// <summary>按分隔串拆分（C 字符串版，不构造临时 <see cref="BasicString"/>）</summary>
        /// <param name="separator">分隔文本。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>拆分结果。</returns>
        [[nodiscard]] Collections::List<BasicString> Split(const CharT* separator,
                                                           StringSplitOptions options) const
        {
            return Split(separator, separator == nullptr ? 0 : Traits::Length(separator), options);
        }

        /// <summary>按视图分隔串拆分。</summary>
        /// <param name="separator">分隔视图。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>拆分结果。</returns>
        [[nodiscard]] Collections::List<BasicString> Split(const ViewType& separator,
                                                           StringSplitOptions options) const
        {
            return Split(separator.Data(), separator.Length(), options);
        }

        /// <summary>按分隔串拆分（指针 + 长度核心）</summary>
        /// <param name="separator">分隔文本起始位置。</param>
        /// <param name="separatorLength">分隔文本长度。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>拆分结果。</returns>
        [[nodiscard]] Collections::List<BasicString> Split(const CharT* separator, SizeType separatorLength,
                                                           StringSplitOptions options) const
        {
            Collections::List<BasicString> parts;
            bool trimEntries = HasFlag(options, StringSplitOptions::TrimEntries);
            bool removeEmpty = HasFlag(options, StringSplitOptions::RemoveEmptyEntries);

            if (separatorLength == 0)
            {
                BasicString part = textLength == 0 ? BasicString() : *this;
                if (trimEntries)
                {
                    part = part.Trim();
                }
                if (!removeEmpty || part.Length() > 0)
                {
                    parts.PushBack(std::move(part));
                }
                return parts;
            }

            SizeType start = 0;
            while (true)
            {
                SizeType found = SubString(start).IndexOfSpan(separator, separatorLength);
                SizeType end = (found == InvalidIndex) ? textLength : start + found;
                BasicString part = SubString(start, end - start);
                if (trimEntries)
                {
                    part = part.Trim();
                }
                if (!removeEmpty || part.Length() > 0)
                {
                    parts.PushBack(std::move(part));
                }
                if (found == InvalidIndex)
                {
                    break;
                }
                start = end + separatorLength;
                if (start > textLength)
                {
                    break;
                }
            }
            return parts;
        }

        /// <summary>
        /// 按分隔符切分，但**不复制**每个片段，只返回指向本串的视图。
        /// </summary>
        /// <param name="separator">单个分隔字符。</param>
        /// <param name="options">拆分选项；<c>TrimEntries</c> 会收缩视图的边界而非复制。</param>
        /// <returns>片段视图列表；生命周期等同于本串。</returns>
        /// <remarks>
        /// <c>Split</c> 对每个片段都要分配一次缓冲区：切 8 段就是 9 次分配。
        /// 只读消费（解析、匹配、求和）时用 <c>SplitView</c> 可以把它降到 1 次
        /// （仅视图列表本身）。视图不拥有内存，原串被释放后再使用即为悬垂。
        /// </remarks>
        [[nodiscard]] Collections::List<ViewType> SplitView(
            CharT separator, StringSplitOptions options = StringSplitOptions::None) const
        {
            return View().Split(separator, options);
        }

        /// <summary>按分隔串切分并返回视图（不复制片段）。</summary>
        /// <param name="separator">分隔文本。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表；生命周期等同于本串。</returns>
        [[nodiscard]] Collections::List<ViewType> SplitView(
            const BasicString& separator,
            StringSplitOptions options = StringSplitOptions::None) const
        {
            return View().Split(separator.View(), options);
        }

        /// <summary>按分隔串切分并返回视图（C 字符串版）。</summary>
        /// <param name="separator">分隔文本。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表；生命周期等同于本串。</returns>
        [[nodiscard]] Collections::List<ViewType> SplitView(
            const CharT* separator, StringSplitOptions options = StringSplitOptions::None) const
        {
            return View().Split(separator, options);
        }

        /// <summary>按分隔串切分并返回视图（指针 + 长度核心）。</summary>
        /// <param name="separator">分隔文本起始位置。</param>
        /// <param name="separatorLength">分隔文本长度。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表；生命周期等同于本串。</returns>
        [[nodiscard]] Collections::List<ViewType> SplitView(
            const CharT* separator, SizeType separatorLength,
            StringSplitOptions options = StringSplitOptions::None) const
        {
            return View().Split(separator, separatorLength, options);
        }

        /// <summary>按单个字符切分，最多 <paramref name="count"/> 段（最后一段吃掉剩余部分）。</summary>
        /// <param name="separator">分隔字符。</param>
        /// <param name="count">最大段数；0 返回空列表，1 返回整串。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表；生命周期等同于本串。</returns>
        [[nodiscard]] Collections::List<ViewType> SplitView(
            CharT separator, SizeType count,
            StringSplitOptions options = StringSplitOptions::None) const
        {
            return View().Split(separator, count, options);
        }

        /// <summary>
        /// 按"任意一个分隔字符"切分并返回视图（对应 <c>String.Split(char[])</c>）。
        /// </summary>
        /// <param name="separators">分隔字符集合。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>片段视图列表；生命周期等同于本串。</returns>
        [[nodiscard]] Collections::List<ViewType> SplitAnyView(
            ViewType separators, StringSplitOptions options = StringSplitOptions::None) const
        {
            return View().SplitAny(separators, options);
        }

        /// <summary>
        /// 按"任意一个分隔字符"切分并复制片段（对应 <c>String.Split(char[])</c>）。
        /// </summary>
        /// <param name="separators">分隔字符集合。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>拆分结果。</returns>
        [[nodiscard]] Collections::List<BasicString> SplitAny(
            ViewType separators, StringSplitOptions options = StringSplitOptions::None) const
        {
            const Collections::List<ViewType> views = SplitAnyView(separators, options);
            Collections::List<BasicString> parts;
            parts.Reserve(views.Count());
            for (SizeType i = 0; i < views.Count(); ++i)
            {
                parts.PushBack(views[i].ToString());
            }
            return parts;
        }

        /// <summary>
        /// 按单个字符切分，最多 <paramref name="count"/> 段，片段各自拥有内存。
        /// </summary>
        /// <param name="separator">分隔字符。</param>
        /// <param name="count">最大段数；0 返回空列表，1 返回整串。</param>
        /// <param name="options">拆分选项。</param>
        /// <returns>拆分结果。</returns>
        [[nodiscard]] Collections::List<BasicString> Split(
            CharT separator, SizeType count,
            StringSplitOptions options = StringSplitOptions::None) const
        {
            const Collections::List<ViewType> views = SplitView(separator, count, options);
            Collections::List<BasicString> parts;
            parts.Reserve(views.Count());
            for (SizeType i = 0; i < views.Count(); ++i)
            {
                parts.PushBack(views[i].ToString());
            }
            return parts;
        }

        /// <summary>对应 String.GetHashCode()（FNV-1a，32 位）</summary>
        /// <returns>基于各字符无符号值的 32 位 FNV-1a 哈希；相同内容得到相同值。</returns>
        /// <remarks>不同于 .NET：.NET 的哈希随进程随机化，本实现是确定性的。</remarks>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            UInt32 hash = 2166136261u;
            using Ordinal = std::make_unsigned_t<CharT>;
            for (SizeType i = 0; i < textLength; ++i)
            {
                hash ^= static_cast<UInt32>(static_cast<Ordinal>(characters[i]));
                hash *= 16777619u;
            }
            return static_cast<SizeType>(hash);
        }

        /// <summary>
        /// 复合格式化（对应 <c>String.Format</c>）。
        /// </summary>
        /// <param name="format">格式串，含 <c>{index[,alignment][:spec]}</c> 占位符。</param>
        /// <param name="args">按序号引用的参数，支持整型 / 浮点 / bool / 字符 / 字符串。</param>
        /// <returns>格式化结果。</returns>
        /// <remarks>
        /// 实现在 <c>ASL/Text/StringFormat.h</c>：那里可以包含异常头
        /// （Runtime/Exceptions.h 反过来依赖 String.h，不能在这里包含），
        /// 因此占位符非法时能抛 <c>Runtime::FormatException</c>。
        /// </remarks>
        template <typename... Args>
        [[nodiscard]] static BasicString Format(ViewType format, const Args&... args);

        /// <summary>对应 String.CopyTo(int, char[], int, int)</summary>
        /// <param name="sourceIndex">源字符串起始下标。</param>
        /// <param name="destination">目标字符数组指针，不得为 nullptr。</param>
        /// <param name="destinationIndex">目标数组中的起始写入下标。</param>
        /// <param name="count">要复制的字符数。</param>
        /// <remarks>无返回值；本重载不校验范围，调用方须保证源与目标区间有效。</remarks>
        void CopyTo(SizeType sourceIndex, CharT* destination, SizeType destinationIndex, SizeType count) const
        {
            for (SizeType i = 0; i < count; ++i)
            {
                destination[destinationIndex + i] = characters[sourceIndex + i];
            }
        }

        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>按序数规则与另一字符串比较。</summary>
        /// <param name="other">要比较的字符串。</param>
        /// <returns>本串较小时返回负数，相等返回 0，较大返回正数。</returns>
        [[nodiscard]] int CompareTo(const BasicString& other) const noexcept
        {
            return CompareTo(ViewType(other.characters, other.textLength));
        }

        /// <summary>序数比较（视图版，零拷贝）。</summary>
        /// <param name="other">另一视图。</param>
        /// <returns>负数 / 0 / 正数。</returns>
        [[nodiscard]] int CompareTo(ViewType other) const noexcept
        {
            const SizeType common = (textLength < other.Length()) ? textLength : other.Length();
            const int result = Traits::Compare(characters, other.Data(), common);
            if (result != 0)
            {
                return result < 0 ? -1 : 1;
            }
            if (textLength == other.Length())
            {
                return 0;
            }
            return textLength < other.Length() ? -1 : 1;
        }

        /// <summary>序数比较（C 字符串版）。</summary>
        /// <param name="other">另一文本。</param>
        /// <returns>负数 / 0 / 正数。</returns>
        [[nodiscard]] int CompareTo(const CharT* other) const noexcept
        {
            return CompareTo(ViewType(other));
        }

        /// <summary>按序数规则判断与另一字符串是否相等。</summary>
        /// <param name="other">要比较的字符串。</param>
        /// <returns>长度相同且逐字符相等时返回 true。</returns>
        [[nodiscard]] bool Equals(const BasicString& other) const noexcept
        {
            return EqualsInternal(characters, textLength, other.characters, other.textLength);
        }

        /// <summary>序数相等比较（视图版，零拷贝）。</summary>
        /// <param name="other">另一视图。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] bool Equals(ViewType other) const noexcept
        {
            return EqualsInternal(characters, textLength, other.Data(), other.Length());
        }

        /// <summary>序数相等比较（C 字符串版）。</summary>
        /// <param name="other">另一文本。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] bool Equals(const CharT* other) const noexcept
        {
            return Equals(ViewType(other));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const BasicString& other) const noexcept
        {
            return Equals(other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const BasicString& other) const noexcept
        {
            return !Equals(other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const BasicString& other) const noexcept
        {
            return LessThanInternal(characters, textLength, other.characters, other.textLength);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>(const BasicString& other) const noexcept
        {
            return other < *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<=(const BasicString& other) const noexcept
        {
            return !(other < *this);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator>=(const BasicString& other) const noexcept
        {
            return !(*this < other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const CharT* other) const noexcept
        {
            return EqualsInternal(characters, textLength, other, Traits::Length(other));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const CharT* other) const noexcept
        {
            return !(*this == other);
        }

        // --------------------------------------------------------------------
        // 拼接
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="lhs">输入参数 <c>lhs</c>。</param>
        /// <param name="rhs">输入参数 <c>rhs</c>。</param>
        /// <returns>操作结果。</returns>
        friend BasicString operator+(const BasicString& lhs, const BasicString& rhs)
        {
            return Concatenate(lhs.characters, lhs.textLength, rhs.characters, rhs.textLength);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="lhs">输入参数 <c>lhs</c>。</param>
        /// <param name="rhs">输入参数 <c>rhs</c>。</param>
        /// <returns>操作结果。</returns>
        friend BasicString operator+(const BasicString& lhs, const CharT* rhs)
        {
            return Concatenate(lhs.characters, lhs.textLength, rhs, Traits::Length(rhs));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="lhs">输入参数 <c>lhs</c>。</param>
        /// <param name="rhs">输入参数 <c>rhs</c>。</param>
        /// <returns>操作结果。</returns>
        friend BasicString operator+(const CharT* lhs, const BasicString& rhs)
        {
            return Concatenate(lhs, Traits::Length(lhs), rhs.characters, rhs.textLength);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="stream">输入参数 <c>stream</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        friend std::basic_ostream<CharT>& operator<<(std::basic_ostream<CharT>& stream, const BasicString& value)
        {
            if (value.characters != nullptr)
            {
                stream.write(value.characters, static_cast<std::streamsize>(value.textLength));
            }
            return stream;
        }
    };

    /// <summary>
    /// 视图 → 拥有内存的字符串（唯一定义点：此时 <see cref="BasicString"/> 已完整）。
    /// </summary>
    /// <returns>新的字符串。</returns>
    template <typename CharT, typename Traits>
    [[nodiscard]] inline BasicString<CharT, Traits> BasicStringView<CharT, Traits>::ToString() const
    {
        return BasicString<CharT, Traits>(viewData, viewLength);
    }

    // ------------------------------------------------------------------------
    // 常用别名
    //
    //  不要写死 `String = BasicString<char>` 这一种：本库的默认编码是 UTF-8，
    //  但同一份算法在 UTF-16（Windows 的 wchar_t、Java/.NET 的 native 布局）
    //  和 UTF-32（Unix 的 wchar_t）上同样要能用。
    //
    //      U8String  = BasicString<char>       —— 默认，UTF-8 字节串
    //      U16String = BasicString<wchar_t>    —— Windows 上（wchar_t 16 位）
    //      U16String = BasicString<char16_t>   —— 其它平台（wchar_t 32 位）
    //      U32String = BasicString<char32_t>   —— 始终 32 位，跨平台不漂移
    //      WString   = BasicString<wchar_t>    —— 平台宽字符
    //
    //  为什么 U16String 跟着 wchar_t 走：Windows 上的目标场景"字符串要能直接
    //  交给 Win32 API"用的是 wchar_t；如果 U16String 写成 char16_t，每次调用
    //  都得再转一道。所以只要 wchar_t 是 16 位（ASL_WCHAR_IS_UTF16 为真），
    //  U16String 就是 BasicString<wchar_t>，`U16String(L"中文")` 直接成立，
    //  此时 WString 与 U16String 是同一个类型。
    //
    //  需要"结果不随平台漂移"的代码（网络协议、文件格式、序列化）用
    //  Char16String / Char32String —— 它们永远是 char16_t / char32_t。
    //
    //  `String` 保留为 U8String 的别名，既有代码不用改一个字。
    // ------------------------------------------------------------------------
    /// <summary>别名 <c>U8String</c>：等价于声明中的目标类型。</summary>
    using U8String = BasicString<char>;
    /// <summary>别名 <c>String</c>：等价于声明中的目标类型。</summary>
    using String = U8String;

    /// <summary>宽度确定的类型：跨平台代码用这两个，不受 wchar_t 宽度影响</summary>
    using Char16String = BasicString<char16_t>;
    /// <summary>别名 <c>Char32String</c>：等价于声明中的目标类型。</summary>
    using Char32String = BasicString<char32_t>;

#if ASL_WCHAR_IS_UTF16
    /// <summary>别名 <c>U16String</c>：等价于声明中的目标类型。</summary>
    using U16String = BasicString<wchar_t>;
    /// <summary>别名 <c>WString</c>：等价于声明中的目标类型。</summary>
    using WString = U16String;
#else
    /// <summary>别名 <c>U16String</c>：等价于声明中的目标类型。</summary>
    using U16String = Char16String;
    /// <summary>别名 <c>WString</c>：等价于声明中的目标类型。</summary>
    using WString = BasicString<wchar_t>;
#endif

    /// <summary>别名 <c>U32String</c>：等价于声明中的目标类型。</summary>
    using U32String = Char32String;

    /// <summary>只读视图别名：与字符串别名一一对应</summary>
    using U8StringView = BasicStringView<char>;
    /// <summary>别名 <c>StringView</c>：等价于声明中的目标类型。</summary>
    using StringView = U8StringView;
    /// <summary>别名 <c>Char16StringView</c>：等价于声明中的目标类型。</summary>
    using Char16StringView = BasicStringView<char16_t>;
    /// <summary>别名 <c>Char32StringView</c>：等价于声明中的目标类型。</summary>
    using Char32StringView = BasicStringView<char32_t>;
#if ASL_WCHAR_IS_UTF16
    /// <summary>别名 <c>U16StringView</c>：等价于声明中的目标类型。</summary>
    using U16StringView = BasicStringView<wchar_t>;
    /// <summary>别名 <c>WStringView</c>：等价于声明中的目标类型。</summary>
    using WStringView = U16StringView;
#else
    /// <summary>别名 <c>U16StringView</c>：等价于声明中的目标类型。</summary>
    using U16StringView = BasicStringView<char16_t>;
    /// <summary>别名 <c>WStringView</c>：等价于声明中的目标类型。</summary>
    using WStringView = BasicStringView<wchar_t>;
#endif
    /// <summary>别名 <c>U32StringView</c>：等价于声明中的目标类型。</summary>
    using U32StringView = Char32StringView;

    // ========================================================================
    //  BasicStringBuilder —— 可变字符串构建器
    //
    //  用途：循环内大量拼接。构建完成后用 ToString() 一次性转成不可变字符串。
    //
    //  和 BasicString 一样按字符类型模板化：U8StringBuilder / U16StringBuilder /
    //  U32StringBuilder / WStringBuilder。`StringBuilder` 是 char 版本的别名，
    //  既有的 StringBuilder 代码一行都不用改。
    // ========================================================================
    template <typename CharT, typename Traits = CharTraits<CharT>>
    /// <summary>类型 <c>BasicStringBuilder</c>：职责与用法见下列公开成员。</summary>
    class BasicStringBuilder
    {
    public:
        /// <summary>别名 <c>CharacterType</c>：等价于声明中的目标类型。</summary>
        using CharacterType = CharT;
        /// <summary>别名 <c>StringType</c>：等价于声明中的目标类型。</summary>
        using StringType = BasicString<CharT, Traits>;
        /// <summary>别名 <c>ViewType</c>：等价于声明中的目标类型。</summary>
        using ViewType = BasicStringView<CharT, Traits>;

    private:
        // 直接持有一个可变字符串：追加就是写它自己的缓冲。
        // 旧实现用 List<CharT> 攒内容、ToString() 再整体拷一份，峰值占用
        // 是现在的两倍；值语义改造后这一步没必要了。
        /// <summary>构建器持有的可变字符串；所有追加与编辑操作直接作用于它。</summary>
        StringType storage;

        /// <summary>追加 ASCII 数字缓冲（内部用）。</summary>
        /// <param name="text">ASCII 文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& AppendAscii(const char* text, SizeType length)
        {
            constexpr SizeType ChunkSize = 32;
            CharT converted[ChunkSize];
            SizeType offset = 0;
            while (offset < length)
            {
                const SizeType take = (length - offset < ChunkSize) ? (length - offset) : ChunkSize;
                for (SizeType i = 0; i < take; ++i)
                {
                    converted[i] = static_cast<CharT>(text[offset + i]);
                }
                storage.Append(converted, take);
                offset += take;
            }
            return *this;
        }

    public:
        /// <summary>构造空构建器。</summary>
        /// <remarks>无返回值；内部字符串为空，首次追加按默认容量分配。</remarks>
        BasicStringBuilder() = default;

        /// <summary>构造并预留容量。</summary>
        /// <param name="initialCapacity">要预留的字符容量；内容仍为空。</param>
        /// <remarks>无返回值；避免循环追加时反复重分配。</remarks>
        explicit BasicStringBuilder(SizeType initialCapacity)
        {
            storage.Reserve(initialCapacity);
        }

        /// <summary>以已有字符串作为初始内容。</summary>
        /// <param name="initial">初始内容，按值复制。</param>
        /// <remarks>无返回值；构建器后续操作不影响源字符串。</remarks>
        explicit BasicStringBuilder(const StringType& initial)
            : storage(initial)
        {}

        /// <summary>以只读视图作为初始内容。</summary>
        /// <param name="initial">初始内容视图，按内容复制。</param>
        /// <remarks>无返回值；视图为空时构造出空构建器。</remarks>
        explicit BasicStringBuilder(ViewType initial)
        {
            storage.Assign(initial);
        }

        // --------------------------------------------------------------------
        // 追加
        // --------------------------------------------------------------------

        /// <summary>追加一段文本。</summary>
        /// <param name="text">源起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>自身引用。</returns>
        ASL_FORCEINLINE BasicStringBuilder& Append(const CharT* text, SizeType length)
        {
            storage.Append(text, length);
            return *this;
        }

        /// <summary>追加字符串字面量（编译期长度，免 strlen）。</summary>
        /// <typeparam name="N">字符数组长度（含结尾空字符）。</typeparam>
        /// <param name="literal">字符数组；长度按遇到第一个空字符为止计算。</param>
        /// <returns>自身引用。</returns>
        template <SizeType N>
        BasicStringBuilder& Append(const CharT (&literal)[N])
        {
            SizeType length = 0;
            while (length + 1 < N && literal[length] != CharT(0))
            {
                ++length;
            }
            storage.Append(literal, length);
            return *this;
        }

        /// <summary>追加 C 字符串。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(const CharT* text)
        {
            storage.Append(text);
            return *this;
        }

        /// <summary>追加单个字符。</summary>
        /// <param name="value">字符。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(CharT value)
        {
            storage.PushBack(value);
            return *this;
        }

        /// <summary>重复追加同一个字符（对应 <c>StringBuilder.Append(char, int)</c>）。</summary>
        /// <param name="value">要重复的字符。</param>
        /// <param name="repeatCount">重复次数。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>扩容只做一次，填充用 memcpy 的宽幅写法，不做 repeatCount 次容量检查。</remarks>
        BasicStringBuilder& Append(CharT value, SizeType repeatCount)
        {
            if (repeatCount == 0)
            {
                return *this;
            }
            const SizeType oldLength = storage.Length();
            storage.Resize(oldLength + repeatCount, value);
            return *this;
        }

        /// <summary>追加视图的一段（对应 <c>StringBuilder.Append(string, int, int)</c>）。</summary>
        /// <param name="value">源视图。</param>
        /// <param name="startIndex">起始下标。</param>
        /// <param name="count">字符数。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(ViewType value, SizeType startIndex, SizeType count)
        {
            if (startIndex >= value.Length() || count == 0)
            {
                return *this;
            }
            const SizeType available = value.Length() - startIndex;
            storage.Append(value.Data() + startIndex, (count > available) ? available : count);
            return *this;
        }

        /// <summary>追加另一个字符串。</summary>
        /// <param name="value">源字符串。</param>
        /// <returns>自身引用。</returns>
        ASL_FORCEINLINE BasicStringBuilder& Append(const StringType& value)
        {
            storage.Append(value.Data(), value.Length());
            return *this;
        }

        /// <summary>追加只读视图（零拷贝输入）。</summary>
        /// <param name="value">源视图。</param>
        /// <returns>自身引用。</returns>
        ASL_FORCEINLINE BasicStringBuilder& Append(ViewType value)
        {
            storage.Append(value.Data(), value.Length());
            return *this;
        }

        /// <summary>从 std::basic_string 追加（互操作）。</summary>
        /// <param name="value">源字符串。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(const std::basic_string<CharT>& value)
        {
            storage.Append(value.data(), value.size());
            return *this;
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="value">数值。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(Int32 value)
        {
            return Append(static_cast<Int64>(value));
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="value">数值。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(UInt32 value)
        {
            return Append(static_cast<UInt64>(value));
        }

        /// <summary>把无符号十进制整数写进 24 字符缓冲尾部。</summary>
        /// <param name="buffer">24 字符目标缓冲。</param>
        /// <param name="value">非负数值。</param>
        /// <returns>数字起始下标（高位方向）。</returns>
        static SizeType FormatDecimal(CharT (&buffer)[24], UInt64 value) noexcept
        {
            SizeType position = 24;
            while (value >= 100)
            {
                const unsigned pair = static_cast<unsigned>(value % 100);
                value /= 100;
                position -= 2;
                buffer[position] = static_cast<CharT>(Detail::DigitPairs.digits[pair * 2]);
                buffer[position + 1] = static_cast<CharT>(Detail::DigitPairs.digits[pair * 2 + 1]);
            }
            if (value >= 10)
            {
                const unsigned pair = static_cast<unsigned>(value);
                position -= 2;
                buffer[position] = static_cast<CharT>(Detail::DigitPairs.digits[pair * 2]);
                buffer[position + 1] = static_cast<CharT>(Detail::DigitPairs.digits[pair * 2 + 1]);
            }
            else
            {
                buffer[--position] = static_cast<CharT>(static_cast<char>('0' + value));
            }
            return position;
        }

        /// <summary>追加十进制整数（带符号；符号与数字一次追加）。</summary>
        /// <param name="value">数值。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(Int64 value)
        {
            const bool negative = value < 0;
            const UInt64 magnitude = negative
                ? (0ULL - static_cast<UInt64>(value))
                : static_cast<UInt64>(value);
            CharT temporary[24];
            SizeType position = FormatDecimal(temporary, magnitude);
            if (negative)
            {
                temporary[--position] = static_cast<CharT>('-');
            }
            storage.Append(temporary + position, 24 - position);
            return *this;
        }

        /// <summary>追加无符号十进制整数（两位查表，一次 memcpy 写入）。</summary>
        /// <param name="value">数值。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(UInt64 value)
        {
            CharT temporary[24];
            const SizeType position = FormatDecimal(temporary, value);
            storage.Append(temporary + position, 24 - position);
            return *this;
        }

        /// <summary>追加浮点数（17 位有效数字一般格式，对 double 往返安全）。</summary>
        /// <param name="value">数值。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>用 std::to_chars 取代 snprintf：实测 append double 快约 3 倍。</remarks>
        BasicStringBuilder& Append(double value)
        {
            char temporary[40];
            const std::to_chars_result converted = std::to_chars(
                temporary, temporary + sizeof(temporary), value,
                std::chars_format::general, 17);
            if (converted.ec != std::errc())
            {
                return *this;
            }
            return AppendAscii(temporary, static_cast<SizeType>(converted.ptr - temporary));
        }

        /// <summary>追加单精度浮点数。</summary>
        /// <param name="value">数值。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& Append(float value)
        {
            return Append(static_cast<double>(value));
        }

        /// <summary>追加换行。</summary>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& AppendLine()
        {
            return Append(static_cast<CharT>('\n'));
        }

        /// <summary>追加文本并换行。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>自身引用。</returns>
        BasicStringBuilder& AppendLine(const CharT* text)
        {
            Append(text);
            return Append(static_cast<CharT>('\n'));
        }

        /// <summary>
        /// 追加复合格式串（对应 <c>StringBuilder.AppendFormat</c>）。
        /// </summary>
        /// <param name="format">格式串。</param>
        /// <param name="args">按序号引用的参数。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>实现在 <c>ASL/Text/StringFormat.h</c>，与 <c>String::Format</c> 共用同一个引擎。</remarks>
        template <typename... Args>
        BasicStringBuilder& AppendFormat(ViewType format, const Args&... args);

        // --------------------------------------------------------------------
        // 编辑
        // --------------------------------------------------------------------

        /// <summary>在指定位置插入一段文本。</summary>
        /// <param name="index">插入位置（越界则追加到末尾）。</param>
        /// <param name="text">源起始位置。</param>
        /// <param name="length">要插入的字符数；为 0 时不动作。</param>
        /// <remarks>无返回值；源指向自身缓冲时先拷贝到临时缓冲，避免扩容后悬垂；index 越界时按末尾处理。</remarks>
        void Insert(SizeType index, const CharT* text, SizeType length)
        {
            if (text == nullptr || length == 0)
            {
                return;
            }
            const SizeType oldLength = storage.Length();
            if (index > oldLength)
            {
                index = oldLength;
            }

            const CharT* source = text;
            CharT* temporary = nullptr;
            const CharT* data = storage.Data();
            if (text >= data && text < data + oldLength)
            {
                temporary = new CharT[length];
                std::memcpy(static_cast<void*>(temporary), static_cast<const void*>(text),
                            length * sizeof(CharT));
                source = temporary;
            }

            // 新增区间紧接着会被 memmove（尾段右移）与 memcpy（插入段）完整覆盖，
            // 因此不需要先填零：Insert 在 StringBuilder 里是热路径（模板拼接/日志装配）
            storage.ResizeUninitialized(oldLength + length);
            CharT* writable = storage.MutableData();
            std::memmove(static_cast<void*>(writable + index + length),
                         static_cast<const void*>(writable + index),
                         (oldLength - index) * sizeof(CharT));
            std::memcpy(static_cast<void*>(writable + index),
                        static_cast<const void*>(source), length * sizeof(CharT));
            if (temporary != nullptr)
            {
                delete[] temporary;
            }
        }

        /// <summary>在指定位置插入视图内容。</summary>
        /// <param name="index">插入位置；越界时按末尾处理。</param>
        /// <param name="text">源视图，可为空。</param>
        /// <remarks>无返回值；委托指针 + 长度版本执行。</remarks>
        void Insert(SizeType index, ViewType text)
        {
            Insert(index, text.Data(), text.Length());
        }

        /// <summary>在指定位置插入单个字符（对应 <c>StringBuilder.Insert(int, char)</c>）。</summary>
        /// <param name="index">插入位置（越界则追加到末尾）。</param>
        /// <param name="value">要插入的字符。</param>
        void Insert(SizeType index, CharT value)
        {
            Insert(index, &value, 1);
        }

        /// <summary>删除一段字符。</summary>
        /// <param name="index">删除起点；越界时不动作。</param>
        /// <param name="count">要删除的字符数；超出剩余长度时删到末尾。</param>
        /// <remarks>无返回值；原地左移后续字符。</remarks>
        void Remove(SizeType index, SizeType count)
        {
            const SizeType length = storage.Length();
            if (index >= length || count == 0)
            {
                return;
            }
            const SizeType actual = (index + count > length) ? (length - index) : count;
            CharT* data = storage.MutableData();
            std::memmove(static_cast<void*>(data + index),
                         static_cast<const void*>(data + index + actual),
                         (length - index - actual) * sizeof(CharT));
            storage.Resize(length - actual);
        }

        /// <summary>原地替换所有指定字符（现在的可变缓冲让这件事不需要重新构造）。</summary>
        /// <param name="from">被替换的字符。</param>
        /// <param name="to">替换成的字符；与 from 相等时不动作。</param>
        /// <remarks>noexcept，无返回值；直接修改内部缓冲，不分配内存。</remarks>
        void Replace(CharT from, CharT to) noexcept
        {
            if (from == to)
            {
                return;
            }
            CharT* data = storage.MutableData();
            const SizeType length = storage.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == from) { data[i] = to; }
            }
        }

        /// <summary>清空内容但保留容量。</summary>
        /// <remarks>noexcept，无返回值；委托内部字符串 Clear，容量不变。</remarks>
        void Clear() noexcept
        {
            storage.Clear();
        }

        // --------------------------------------------------------------------
        // 观察 / 导出
        // --------------------------------------------------------------------

        /// <summary>当前长度。</summary>
        /// <returns>字符数。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return storage.Length();
        }

        /// <summary>当前容量。</summary>
        /// <returns>字符容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return storage.Capacity();
        }

        /// <summary>是否为空。</summary>
        /// <returns>为空时为 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return storage.IsEmpty();
        }

        /// <summary>预留容量。</summary>
        /// <param name="capacity">期望的字符容量；不大于当前容量时不动作。</param>
        /// <remarks>无返回值；不改变已有内容。</remarks>
        void Reserve(SizeType capacity)
        {
            storage.Reserve(capacity);
        }

        /// <summary>确保容量至少为 capacity（对应 <c>StringBuilder.EnsureCapacity</c>）。</summary>
        /// <param name="capacity">需要的容量。</param>
        /// <returns>本调用之前的容量。</returns>
        SizeType EnsureCapacity(SizeType capacity)
        {
            const SizeType previous = storage.Capacity();
            if (capacity > previous)
            {
                storage.Reserve(capacity);
            }
            return previous;
        }

        /// <summary>把一段内容拷到调用方缓冲（对应 <c>StringBuilder.CopyTo</c>）。</summary>
        /// <param name="sourceIndex">源起始下标。</param>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="destinationIndex">目标起始下标。</param>
        /// <param name="count">字符数。</param>
        void CopyTo(SizeType sourceIndex, CharT* destination, SizeType destinationIndex, SizeType count) const
        {
            if (destination == nullptr || count == 0 || sourceIndex >= storage.Length())
            {
                return;
            }
            const SizeType available = storage.Length() - sourceIndex;
            const SizeType actual = (count > available) ? available : count;
            std::memcpy(static_cast<void*>(destination + destinationIndex),
                        static_cast<const void*>(storage.Data() + sourceIndex),
                        actual * sizeof(CharT));
        }

        /// <summary>导出一段（对应 <c>StringBuilder.ToString(int, int)</c>）。</summary>
        /// <param name="startIndex">起始下标。</param>
        /// <param name="length">字符数。</param>
        /// <returns>新的字符串。</returns>
        [[nodiscard]] StringType ToString(SizeType startIndex, SizeType length) const
        {
            return storage.SubString(startIndex, length);
        }

        /// <summary>按下标取字符。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字符值。</returns>
        [[nodiscard]] CharT operator[](SizeType index) const noexcept
        {
            return storage[index];
        }

        /// <summary>底层指针（不保证以 '\0' 结尾之后可写）。</summary>
        /// <returns>只读指针。</returns>
        [[nodiscard]] const CharT* Data() const noexcept
        {
            return storage.Data();
        }

        /// <summary>
        /// 只读视图（零拷贝）。
        /// </summary>
        /// <returns>指向构建器内部缓冲的视图。</returns>
        /// <remarks>
        /// 供「拼完就想读一下」的场景：`builder.View().StartsWith("x")`。
        /// 视图在构建器下一次扩容后失效。
        /// </remarks>
        [[nodiscard]] ViewType View() const noexcept
        {
            return storage.View();
        }

        /// <summary>复制成字符串（构建器内容保留，可继续追加）。</summary>
        /// <returns>新的字符串。</returns>
        [[nodiscard]] StringType ToString() const
        {
            return storage;
        }

        /// <summary>
        /// 移出字符串（零拷贝）。
        /// </summary>
        /// <returns>构建器当前内容，构建器随后变为空。</returns>
        /// <remarks>
        /// 与 <see cref="ToString"/> 相差一次整串拷贝：内容不再复用时优先用它。
        /// </remarks>
        [[nodiscard]] StringType ToStringMove() noexcept
        {
            StringType result = std::move(storage);
            storage = StringType();
            return result;
        }

        /// <summary>转为 std::basic_string（互操作）。</summary>
        /// <returns>构建器当前内容的 std::basic_string 副本；构建器保持不变。</returns>
        [[nodiscard]] std::basic_string<CharT> ToStdString() const
        {
            return std::basic_string<CharT>(storage.Data(), storage.Length());
        }
    };

    // ------------------------------------------------------------------------
    //  构建器别名：与字符串别名一一对应（同样的平台规则）
    // ------------------------------------------------------------------------
    /// <summary>别名 <c>U8StringBuilder</c>：等价于声明中的目标类型。</summary>
    using U8StringBuilder = BasicStringBuilder<char>;
    /// <summary>别名 <c>StringBuilder</c>：等价于声明中的目标类型。</summary>
    using StringBuilder = U8StringBuilder;

    /// <summary>宽度确定的构建器</summary>
    using Char16StringBuilder = BasicStringBuilder<char16_t>;
    /// <summary>别名 <c>Char32StringBuilder</c>：等价于声明中的目标类型。</summary>
    using Char32StringBuilder = BasicStringBuilder<char32_t>;

#if ASL_WCHAR_IS_UTF16
    /// <summary>别名 <c>U16StringBuilder</c>：等价于声明中的目标类型。</summary>
    using U16StringBuilder = BasicStringBuilder<wchar_t>;
    /// <summary>别名 <c>WStringBuilder</c>：等价于声明中的目标类型。</summary>
    using WStringBuilder = U16StringBuilder;
#else
    /// <summary>别名 <c>U16StringBuilder</c>：等价于声明中的目标类型。</summary>
    using U16StringBuilder = Char16StringBuilder;
    /// <summary>别名 <c>WStringBuilder</c>：等价于声明中的目标类型。</summary>
    using WStringBuilder = BasicStringBuilder<wchar_t>;
#endif

    /// <summary>别名 <c>U32StringBuilder</c>：等价于声明中的目标类型。</summary>
    using U32StringBuilder = Char32StringBuilder;

}  // namespace ASL

// ============================================================================
//  ASL::Hash 特化：让 String 可直接作为 Dictionary / HashSet 的键
// ============================================================================
namespace ASL
{
    /// <summary>字符串相等比较器：同时接受拥有串与视图，避免查表时构造临时串。</summary>
    template <typename CharT, typename Traits>
    struct EqualTo<BasicString<CharT, Traits>>
    {
        /// <summary>两个拥有串比较。</summary>
        [[nodiscard]] bool operator()(const BasicString<CharT, Traits>& left,
                                       const BasicString<CharT, Traits>& right) const noexcept
        {
            return left.View() == right.View();
        }

        /// <summary>视图与拥有串比较（异构查找，零分配）。</summary>
        [[nodiscard]] bool operator()(BasicStringView<CharT, Traits> left,
                                       const BasicString<CharT, Traits>& right) const noexcept
        {
            return left == right.View();
        }

        /// <summary>拥有串与视图比较（异构查找，零分配）。</summary>
        [[nodiscard]] bool operator()(const BasicString<CharT, Traits>& left,
                                       BasicStringView<CharT, Traits> right) const noexcept
        {
            return left.View() == right;
        }

        /// <summary>字面量与拥有串比较（C 字符串键，零分配）。</summary>
        [[nodiscard]] bool operator()(const CharT* left,
                                       const BasicString<CharT, Traits>& right) const noexcept
        {
            return BasicStringView<CharT, Traits>(left) == right.View();
        }

        /// <summary>拥有串与字面量比较。</summary>
        [[nodiscard]] bool operator()(const BasicString<CharT, Traits>& left,
                                       const CharT* right) const noexcept
        {
            return left.View() == BasicStringView<CharT, Traits>(right);
        }
    };

    template <typename CharT, typename Traits>
    /// <summary>类型 <c>Hash</c>：职责与用法见下列公开成员。</summary>
    struct Hash<BasicString<CharT, Traits>>
    {
        /// <summary>计算字符串的哈希值，使 BasicString 可直接作为 Dictionary / HashSet 的键。</summary>
        /// <returns>基于字符字节内容的哈希值；内容相同的字符串哈希相同。</returns>
        [[nodiscard]] SizeType operator()(const BasicString<CharT, Traits>& value) const noexcept
        {
            return static_cast<SizeType>(Hashing::HashBytes(value.Data(), value.Length() * sizeof(CharT)));
        }

        /// <summary>哈希同字符类型视图，与拥有字符串保持相同的内容哈希。</summary>
        /// <param name="value">待哈希的非拥有字符串视图。</param>
        /// <returns>与内容相同的 BasicString 一致的哈希值。</returns>
        [[nodiscard]] SizeType operator()(BasicStringView<CharT, Traits> value) const noexcept
        {
            return static_cast<SizeType>(Hashing::HashBytes(value.Data(), value.Length() * sizeof(CharT)));
        }
    };
}

// ============================================================================
//  String::Format / StringBuilder::AppendFormat 的定义在 Text/StringFormat.h。
//
//  为什么在这里反向包含：这两个成员在类里只有声明，只包含 String.h 就调用它们
//  会在**链接期**报 undefined symbol（很不好排查）。默认把定义一并带进来，
//  `#include "ASL/String.h"` 就能直接用。
//
//  唯一的例外：如果本文件是被 Runtime/Exceptions.h 顺带包含的（那时异常类型
//  还不完整，StringFormat.h 里的 ASL_THROW 用不了），就跳过——那种 TU 后续
//  一般还会包含 ASL.h / Text/Text.h，届时自然补齐。
// ============================================================================
#if !defined(ASL_EXCEPTIONS_IN_PROGRESS)
    #include "Text/StringFormat.h"
#endif

