#pragma once

// ============================================================================
//  ASL/Buffers/MemoryExtensions.h
//  MemoryExtensions —— 对应 System.MemoryExtensions
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. .NET 里这些是"扩展方法"，作用于 Span<T> / ReadOnlySpan<T>；C++ 没有扩展
//     方法，因此统一收进静态类 MemoryExtensions：调用形式
//         MemoryExtensions::IndexOf(span, value)
//     与 .NET 的 `span.IndexOf(value)` 一一对应。
//  2. 全部是零分配的原地操作：只读入 Span、返回下标或写入调用方给的
//     destination，不会隐式拷贝。
//  3. Seq 系列按元素逐位比较，不做区域性折叠——与 .NET 的
//     MemoryExtensions.SequenceEqual 口径一致。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/Span.h"
#include "../String.h"
#include "../Algorithms/Sort.h"

#include <cstring>

namespace ASL
{

    namespace Detail
    {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
        template <typename T>
        ASL_AVX2_TARGET
        /// <summary>AVX2 统计元素值出现次数（1/2/4 字节整数，32 字节块）。</summary>
        /// <param name="data">输入数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>相等元素个数。</returns>
        inline SizeType CountValueAvx2(const T* data, SizeType count, T value) noexcept
        {
            SizeType total = 0;
            SizeType index = 0;
            if constexpr (sizeof(T) == 1)
            {
                const __m256i needle = _mm256_set1_epi8(static_cast<char>(value));
                while (index + 32 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    total += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)))));
                    index += 32;
                }
            }
            else if constexpr (sizeof(T) == 2)
            {
                const __m256i needle = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(value)));
                while (index + 16 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    total += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi16(block, needle)))) / 2);
                    index += 16;
                }
            }
            else if constexpr (sizeof(T) == 4)
            {
                const __m256i needle = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(value)));
                while (index + 8 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    total += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm256_movemask_ps(
                            _mm256_castsi256_ps(_mm256_cmpeq_epi32(block, needle))))));
                    index += 8;
                }
            }
            for (; index < count; ++index)
            {
                if (data[index] == value) { ++total; }
            }
            return total;
        }

        template <typename T>
        ASL_AVX2_TARGET
        /// <summary>AVX2 查找首个不等于给定值的元素下标。</summary>
        /// <param name="data">输入数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">被排除的值。</param>
        /// <returns>首个不同元素下标；全部相等返回 InvalidIndex。</returns>
        inline SizeType FirstNotEqualAvx2(const T* data, SizeType count, T value) noexcept
        {
            SizeType index = 0;
            if constexpr (sizeof(T) == 1)
            {
                const __m256i needle = _mm256_set1_epi8(static_cast<char>(value));
                while (index + 32 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)));
                    if (mask != 0xFFFFFFFFu)
                    {
                        return index + static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(~mask));
                    }
                    index += 32;
                }
            }
            else if constexpr (sizeof(T) == 2)
            {
                const __m256i needle = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(value)));
                while (index + 16 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi16(block, needle)));
                    if (mask != 0xFFFFFFFFu)
                    {
                        return index + static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(~mask) / 2);
                    }
                    index += 16;
                }
            }
            else if constexpr (sizeof(T) == 4)
            {
                const __m256i needle = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(value)));
                while (index + 8 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(block, needle))));
                    if (mask != 0xFFu)
                    {
                        return index + static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(~mask & 0xFFu));
                    }
                    index += 8;
                }
            }
            for (; index < count; ++index)
            {
                if (!(data[index] == value))
                {
                    return index;
                }
            }
            return InvalidIndex;
        }

        template <typename T>
        ASL_AVX2_TARGET
        /// <summary>AVX2 查找两段序列首个不同元素的下标（1/2/4 字节整数）。</summary>
        /// <param name="left">左侧数组首地址。</param>
        /// <param name="right">右侧数组首地址。</param>
        /// <param name="count">比较的元素个数。</param>
        /// <returns>首个不同下标；全部相等返回 count。</returns>
        inline SizeType FirstDifferenceAvx2(const T* left, const T* right, SizeType count) noexcept
        {
            SizeType index = 0;
            if constexpr (sizeof(T) == 1)
            {
                while (index + 32 <= count)
                {
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(left + index));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(right + index));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi8(a, b)));
                    if (mask != 0xFFFFFFFFu)
                    {
                        return index + static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(~mask));
                    }
                    index += 32;
                }
            }
            else if constexpr (sizeof(T) == 2)
            {
                while (index + 16 <= count)
                {
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(left + index));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(right + index));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi16(a, b)));
                    if (mask != 0xFFFFFFFFu)
                    {
                        return index + static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(~mask) / 2);
                    }
                    index += 16;
                }
            }
            else if constexpr (sizeof(T) == 4)
            {
                while (index + 8 <= count)
                {
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(left + index));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(right + index));
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(a, b))));
                    if (mask != 0xFFu)
                    {
                        return index + static_cast<SizeType>(
                            BitOperations::CountTrailingZeros(~mask & 0xFFu));
                    }
                    index += 8;
                }
            }
            for (; index < count; ++index)
            {
                if (!(left[index] == right[index]))
                {
                    return index;
                }
            }
            return count;
        }

        template <typename T>
        ASL_AVX2_TARGET
        /// <summary>AVX2 统计两个序列从尾端对齐的相同元素个数（1/2/4 字节整数）。</summary>
        /// <param name="left">左侧数组首地址。</param>
        /// <param name="right">右侧数组首地址。</param>
        /// <param name="count">比较的元素个数。</param>
        /// <returns>尾部相同元素个数。</returns>
        inline SizeType CommonSuffixAvx2(const T* left, const T* right, SizeType count) noexcept
        {
            SizeType matched = 0;
            if constexpr (sizeof(T) == 1)
            {
                while (count - matched >= 32)
                {
                    const SizeType offset = count - matched - 32;
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(left + offset));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(right + offset));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi8(a, b)));
                    if (mask != 0xFFFFFFFFu)
                    {
                        return matched + static_cast<SizeType>(
                            BitOperations::CountLeadingZeros(~mask));
                    }
                    matched += 32;
                }
            }
            else if constexpr (sizeof(T) == 2)
            {
                while (count - matched >= 16)
                {
                    const SizeType offset = count - matched - 16;
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(left + offset));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(right + offset));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm256_movemask_epi8(_mm256_cmpeq_epi16(a, b)));
                    if (mask != 0xFFFFFFFFu)
                    {
                        const int leading = BitOperations::CountLeadingZeros(~mask);
                        return matched + static_cast<SizeType>(15 - (31 - leading) / 2);
                    }
                    matched += 16;
                }
            }
            else if constexpr (sizeof(T) == 4)
            {
                while (count - matched >= 8)
                {
                    const SizeType offset = count - matched - 8;
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(left + offset));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(right + offset));
                    const UInt32 mask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(a, b))));
                    if (mask != 0xFFu)
                    {
                        return matched + static_cast<SizeType>(
                            BitOperations::CountLeadingZeros(~mask & 0xFFu) - 24);
                    }
                    matched += 8;
                }
            }
            while (matched < count &&
                   left[count - 1 - matched] == right[count - 1 - matched])
            {
                ++matched;
            }
            return matched;
        }

        template <typename T>
        ASL_AVX2_TARGET
        /// <summary>AVX2 原地反转数组（1/2/4/8 字节平凡元素，双端 32 字节块对换）。</summary>
        /// <param name="data">数组首地址。</param>
        /// <param name="count">元素个数。</param>
        inline void ReverseAvx2(T* data, SizeType count) noexcept
        {
            SizeType left = 0;
            SizeType right = count;
            if constexpr (sizeof(T) == 1)
            {
                const __m256i mask = _mm256_setr_epi8(
                    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
                    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
                while (right - left >= 64)
                {
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(reinterpret_cast<const UInt8*>(data) + left));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(reinterpret_cast<const UInt8*>(data) + right - 32));
                    const __m256i ra = _mm256_permute2x128_si256(
                        _mm256_shuffle_epi8(a, mask), _mm256_shuffle_epi8(a, mask), 0x01);
                    const __m256i rb = _mm256_permute2x128_si256(
                        _mm256_shuffle_epi8(b, mask), _mm256_shuffle_epi8(b, mask), 0x01);
                    _mm256_storeu_si256(
                        reinterpret_cast<__m256i*>(reinterpret_cast<UInt8*>(data) + left), rb);
                    _mm256_storeu_si256(
                        reinterpret_cast<__m256i*>(reinterpret_cast<UInt8*>(data) + right - 32), ra);
                    left += 32;
                    right -= 32;
                }
            }
            else if constexpr (sizeof(T) == 2)
            {
                const __m256i mask = _mm256_setr_epi8(
                    14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1,
                    14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1);
                while (right - left >= 32)
                {
                    const __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + left));
                    const __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + right - 16));
                    const __m256i ra = _mm256_permute2x128_si256(
                        _mm256_shuffle_epi8(a, mask), _mm256_shuffle_epi8(a, mask), 0x01);
                    const __m256i rb = _mm256_permute2x128_si256(
                        _mm256_shuffle_epi8(b, mask), _mm256_shuffle_epi8(b, mask), 0x01);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + left), rb);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + right - 16), ra);
                    left += 16;
                    right -= 16;
                }
            }
            else if constexpr (sizeof(T) == 4)
            {
                const __m256i index = _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0);
                while (right - left >= 16)
                {
                    __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + left));
                    __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + right - 8));
                    a = _mm256_permutevar8x32_epi32(a, index);
                    b = _mm256_permutevar8x32_epi32(b, index);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + left), b);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + right - 8), a);
                    left += 8;
                    right -= 8;
                }
            }
            else if constexpr (sizeof(T) == 8)
            {
                while (right - left >= 8)
                {
                    __m256i a = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + left));
                    __m256i b = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + right - 4));
                    a = _mm256_permute4x64_epi64(a, 0x1B);
                    b = _mm256_permute4x64_epi64(b, 0x1B);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + left), b);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(data + right - 4), a);
                    left += 4;
                    right -= 4;
                }
            }
            for (; left < right; ++left, --right)
            {
                T temporary = data[left];
                data[left] = data[right - 1];
                data[right - 1] = temporary;
            }
        }

        template <typename T>
        ASL_AVX2_TARGET
        /// <summary>AVX2 原地把等于旧值的元素替换为新值（1/2/4 字节整数）。</summary>
        /// <param name="data">可写数组首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="oldValue">被替换的值。</param>
        /// <param name="newValue">替换后的值。</param>
        inline void ReplaceValueAvx2(T* data, SizeType count, T oldValue, T newValue) noexcept
        {
            SizeType index = 0;
            if constexpr (sizeof(T) == 1)
            {
                const __m256i oldVec = _mm256_set1_epi8(static_cast<char>(oldValue));
                const __m256i newVec = _mm256_set1_epi8(static_cast<char>(newValue));
                while (index + 32 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    const __m256i equal = _mm256_cmpeq_epi8(block, oldVec);
                    _mm256_storeu_si256(
                        reinterpret_cast<__m256i*>(data + index),
                        _mm256_blendv_epi8(block, newVec, equal));
                    index += 32;
                }
            }
            else if constexpr (sizeof(T) == 2)
            {
                const __m256i oldVec = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(oldValue)));
                const __m256i newVec = _mm256_set1_epi16(static_cast<short>(static_cast<UInt16>(newValue)));
                while (index + 16 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    const __m256i equal = _mm256_cmpeq_epi16(block, oldVec);
                    _mm256_storeu_si256(
                        reinterpret_cast<__m256i*>(data + index),
                        _mm256_blendv_epi8(block, newVec, equal));
                    index += 16;
                }
            }
            else if constexpr (sizeof(T) == 4)
            {
                const __m256i oldVec = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(oldValue)));
                const __m256i newVec = _mm256_set1_epi32(static_cast<int>(static_cast<UInt32>(newValue)));
                while (index + 8 <= count)
                {
                    const __m256i block = _mm256_loadu_si256(
                        reinterpret_cast<const __m256i*>(data + index));
                    const __m256i equal = _mm256_cmpeq_epi32(block, oldVec);
                    _mm256_storeu_si256(
                        reinterpret_cast<__m256i*>(data + index),
                        _mm256_blendv_epi8(block, newVec, equal));
                    index += 8;
                }
            }
            for (; index < count; ++index)
            {
                if (data[index] == oldValue)
                {
                    data[index] = newValue;
                }
            }
        }
#endif
    }  // namespace Detail

    /// <summary>类型 <c>MemoryExtensions</c>：职责与用法见下列公开成员。</summary>
    class MemoryExtensions
    {
    public:
        // --------------------------------------------------------------------
        //  AsSpan：从指针 / 字符串 / 容器取视图
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>提供 <c>AsSpan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<T> AsSpan(T* pointer, SizeType length) noexcept
        {
            return Collections::Span<T>(pointer, length);
        }

        /// <summary>从 String 取只读视图（字符级，不复制）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<const char> AsSpan(const String& text) noexcept
        {
            return Collections::Span<const char>(text.CStr(), text.Length());
        }

        /// <summary>从 C 字符串取视图</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<const char> AsSpan(const char* text) noexcept
        {
            if (text == nullptr)
            {
                return Collections::Span<const char>();
            }
            return Collections::Span<const char>(text, CharTraits<char>::Length(text));
        }

        // --------------------------------------------------------------------
        //  查找
        // --------------------------------------------------------------------

        template <typename T>
        /// <summary>
        /// 查找单个元素
        ///
        /// 单字节类型（Byte / char）走 memchr：那是 16/32 字节并行的手写扫描，
        /// 比"逐字节比较 + 提前返回"的循环快好几倍——8 MB 缓冲、命中在末尾时
        /// 0.96 ms → 0.17 ms。编译器没法把带 break 的循环向量化成这个样子。
        /// 其它宽度（wchar_t / char32_t / 自定义类型）仍走循环。
        /// </summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType IndexOf(Collections::Span<T> span, RemoveCv<T> value) noexcept
        {
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
                if (span.IsEmpty())
                {
                    return InvalidIndex;
                }
                const RemoveCv<T>* found = Detail::FindCharacter<RemoveCv<T>>(
                    span.Data(), span.Count(), value);
                return (found == nullptr)
                    ? InvalidIndex
                    : static_cast<SizeType>(found - span.Data());
            }
            else
            {
                for (SizeType i = 0; i < span.Count(); ++i)
                {
                    if (span[i] == value)
                    {
                        return i;
                    }
                }
                return InvalidIndex;
            }
        }

        template <typename T>
        /// <summary>提供 <c>LastIndexOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType LastIndexOf(Collections::Span<T> span, RemoveCv<T> value) noexcept
        {
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
                const RemoveCv<T>* found = ASL::Detail::FindLastCharacter<RemoveCv<T>>(
                    span.Data(), span.Count(), value);
                return (found == nullptr)
                    ? InvalidIndex
                    : static_cast<SizeType>(found - span.Data());
            }
            else
            {
                for (SizeType i = span.Count(); i > 0; --i)
                {
                    if (span[i - 1] == value)
                    {
                        return i - 1;
                    }
                }
                return InvalidIndex;
            }
        }

        /// <summary>
        /// 任一匹配即可（对应 IndexOfAny）
        ///
        /// 试过两种"优化"，实测都不划算，所以这里保留最朴素的双重循环：
        ///   * 256 字节查找表（present[s[i]]）：8 MB / 4 候选下 1.50 ms，
        ///     比双重循环的 0.87 ms 还慢一倍多——建表要写 4 个缓存行，
        ///     之后每字节一次依赖内存读取，既不能向量化也多了一次访存；
        ///   * 候选集为 2 时手工展开成 `a || b`：与不展开持平（1.59 vs 1.58 ms），
        ///     编译器并没有因此生成 SIMD 比较。
        /// 唯一保留的快路径是 m == 1——那时转给走 memchr 的 IndexOf，
        /// 这一条是实打实的数量级差别。
        /// </summary>
        template <typename T>
        [[nodiscard]] static SizeType IndexOfAny(Collections::Span<T> span,
                                            Collections::Span<T> values) noexcept
        {
            if (values.IsEmpty())
            {
                return InvalidIndex;
            }
            if (values.Count() == 1)
            {
                return IndexOf(span, values[0]);
            }
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
                const RemoveCv<T>* found = ASL::Detail::FindAnyCharacter<RemoveCv<T>>(
                    span.Data(), span.Count(), values.Data(), values.Count());
                return (found == nullptr)
                    ? InvalidIndex
                    : static_cast<SizeType>(found - span.Data());
            }
            else
            {
                for (SizeType i = 0; i < span.Count(); ++i)
                {
                    for (SizeType j = 0; j < values.Count(); ++j)
                    {
                        if (span[i] == values[j])
                        {
                            return i;
                        }
                    }
                }
                return InvalidIndex;
            }
        }

        template <typename T>
        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool Contains(Collections::Span<T> span, RemoveCv<T> value) noexcept
        {
            return IndexOf(span, value) != InvalidIndex;
        }

        template <typename T>
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static SizeType Count(Collections::Span<T> span, RemoveCv<T> value) noexcept
        {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_AVX2
                return Detail::CountValueAvx2<RemoveCv<T>>(span.Data(), span.Count(), value);
#else
                if (span.Count() * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                {
                    return Detail::CountValueAvx2<RemoveCv<T>>(span.Data(), span.Count(), value);
                }
#endif
            }
#endif
            SizeType total = 0;
            SizeType index = 0;
            if constexpr (sizeof(T) == 1 && std::is_integral<RemoveCv<T>>::value)
            {
                // 逐字节累加的循环 clang 不会向量化（累加依赖 + 提前判断），
                // 实测只有 3.4 GB/s，远低于 memcmp 类操作能到的 28 GB/s。
                //
                // 两步走：
                //   1. SSE2（x86-64 基线）16 字节并行：pcmpeqb 出 0xFF 掩码，
                //      psadbw 把每 8 个 0xFF 累加成 8*255，最后除以 255。
                //      不依赖 popcnt 指令（那是 SSE4.2，默认构建里没有）。
                //   2. 尾部走 8 字节字的精确字节计数（同样不依赖 popcnt，
                //      借用位技巧把"相等"压成最高位再 popcount）。
#if ASL_HAS_SSE2
                const __m128i needle = _mm_set1_epi8(static_cast<char>(static_cast<unsigned char>(value)));
                const __m128i zero = _mm_setzero_si128();
                __m128i accumulator = zero;
                while (index + 16 <= span.Count())
                {
                    const __m128i block =
                        _mm_loadu_si128(reinterpret_cast<const __m128i*>(span.Data() + index));
                    const __m128i equalMask = _mm_cmpeq_epi8(block, needle);
                    // 掩码字节是 0xFF，psadbw 之后每 64 位通道得到 8*255=2040
                    accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(equalMask, zero));
                    index += 16;
                }
                UInt64 lanes[2] = { 0, 0 };
                _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
                total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
#endif
                const UInt64 broadcast =
                    0x0101010101010101ull * static_cast<UInt64>(static_cast<unsigned char>(value));
                constexpr UInt64 sevens = 0x7F7F7F7F7F7F7F7Full;
                constexpr UInt64 highBits = 0x8080808080808080ull;
                while (index + 8 <= span.Count())
                {
                    UInt64 chunk = 0;
                    std::memcpy(&chunk, span.Data() + index, 8);
                    chunk ^= broadcast;   // 相等的字节变成 0x00

                    // 每字节"是否非零"缩成最高位：低 7 位加 0x7F 必然进位到最高位
                    // （低位和 <= 0xFE，不会跨字节进位），再 OR 上原始值的最高位。
                    // 取反即得到"本字节相等"的掩码，一次 popcount 统计个数。
                    // 注意不能用 (chunk - ones) & ~chunk & highBits：它在
                    // 0x01 紧跟 0x00 时会因借位误报。
                    const UInt64 notZero = ((chunk & sevens) + sevens) | chunk;
                    total += static_cast<SizeType>(BitOperations::PopCount(~notZero & highBits));
                    index += 8;
                }
            }
            for (; index < span.Count(); ++index)
            {
                if (span[index] == value)
                {
                    ++total;
                }
            }
            return total;
        }

        template <typename T>
        /// <summary>首个不等于 value 的元素下标（对应 IndexOfAnyExcept）</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static SizeType IndexOfAnyExcept(Collections::Span<T> span, RemoveCv<T> value) noexcept
        {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_AVX2
                return Detail::FirstNotEqualAvx2<RemoveCv<T>>(span.Data(), span.Count(), value);
#else
                if (span.Count() * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                {
                    return Detail::FirstNotEqualAvx2<RemoveCv<T>>(span.Data(), span.Count(), value);
                }
#endif
            }
#endif
            // 1 字节类型block 化：SSE2 下 16 字节一块 pcmpeqb，掩码全 1 说明
            // 整块都等于 value、直接跳过；否则 ctz 取反掩码定位第一个"不等"。
            // 无 SSE2 时退回 8 字节字 XOR（整字为 0 则整块相等）。
            SizeType index = 0;
            if constexpr (sizeof(T) == 1 && std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_SSE2
                const __m128i needle = _mm_set1_epi8(static_cast<char>(static_cast<unsigned char>(value)));
                while (index + 16 <= span.Count())
                {
                    const __m128i block =
                        _mm_loadu_si128(reinterpret_cast<const __m128i*>(span.Data() + index));
                    const UInt32 mask =
                        static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(block, needle)));
                    if (mask != 0xFFFFu)
                    {
                        return index + BitOperations::CountTrailingZeros(~mask & 0xFFFFu);
                    }
                    index += 16;
                }
#endif
                const UInt64 broadcast =
                    0x0101010101010101ull * static_cast<UInt64>(static_cast<unsigned char>(value));
                while (index + 8 <= span.Count())
                {
                    UInt64 chunk = 0;
                    std::memcpy(&chunk, span.Data() + index, 8);
                    if ((chunk ^ broadcast) != 0)
                    {
                        for (SizeType inner = 0; inner < 8; ++inner)
                        {
                            if (span[index + inner] != value)
                            {
                                return index + inner;
                            }
                        }
                    }
                    index += 8;
                }
            }
            for (; index < span.Count(); ++index)
            {
                if (span[index] != value)
                {
                    return index;
                }
            }
            return InvalidIndex;
        }

        template <typename T>
        /// <summary>是否含有不等于 value 的元素（对应 ContainsAnyExcept）</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static bool ContainsAnyExcept(Collections::Span<T> span, RemoveCv<T> value) noexcept
        {
            return IndexOfAnyExcept(span, value) != InvalidIndex;
        }

        template <typename T>
        /// <summary>.NET 8 <c>IndexOfAnyInRange</c>：首个落在闭区间 [lowInclusive, highInclusive] 内的元素下标。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="span">只读视图。</param>
        /// <param name="lowInclusive">区间下界（含）。</param>
        /// <param name="highInclusive">区间上界（含）。</param>
        /// <returns>首个命中下标；未命中返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] static SizeType IndexOfAnyInRange(Collections::Span<T> span,
                                                   RemoveCv<T> lowInclusive,
                                                   RemoveCv<T> highInclusive) noexcept
        {
            for (SizeType i = 0; i < span.Count(); ++i)
            {
                if (!(span[i] < lowInclusive) && !(highInclusive < span[i]))
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        template <typename T>
        /// <summary>.NET 8 <c>IndexOfAnyExceptInRange</c>：首个落在闭区间之外的元素下标。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="span">只读视图。</param>
        /// <param name="lowInclusive">区间下界（含）。</param>
        /// <param name="highInclusive">区间上界（含）。</param>
        /// <returns>首个越界元素下标；全部在区间内返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] static SizeType IndexOfAnyExceptInRange(Collections::Span<T> span,
                                                         RemoveCv<T> lowInclusive,
                                                         RemoveCv<T> highInclusive) noexcept
        {
            for (SizeType i = 0; i < span.Count(); ++i)
            {
                if (span[i] < lowInclusive || highInclusive < span[i])
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        template <typename T>
        /// <summary>.NET 8 <c>LastIndexOfAnyInRange</c>：最后一个落在闭区间内的元素下标。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="span">只读视图。</param>
        /// <param name="lowInclusive">区间下界（含）。</param>
        /// <param name="highInclusive">区间上界（含）。</param>
        /// <returns>最后一个命中下标；未命中返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] static SizeType LastIndexOfAnyInRange(Collections::Span<T> span,
                                                       RemoveCv<T> lowInclusive,
                                                       RemoveCv<T> highInclusive) noexcept
        {
            for (SizeType i = span.Count(); i > 0; --i)
            {
                const SizeType index = i - 1;
                if (!(span[index] < lowInclusive) && !(highInclusive < span[index]))
                {
                    return index;
                }
            }
            return InvalidIndex;
        }

        template <typename T>
        /// <summary>.NET 8 <c>ContainsAnyInRange</c>：是否含有闭区间内的元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="span">只读视图。</param>
        /// <param name="lowInclusive">区间下界（含）。</param>
        /// <param name="highInclusive">区间上界（含）。</param>
        /// <returns>存在时为 true。</returns>
        [[nodiscard]] static bool ContainsAnyInRange(Collections::Span<T> span,
                                                    RemoveCv<T> lowInclusive,
                                                    RemoveCv<T> highInclusive) noexcept
        {
            return IndexOfAnyInRange(span, lowInclusive, highInclusive) != InvalidIndex;
        }

        template <typename T>
        /// <summary>.NET 8 <c>ContainsAnyExceptInRange</c>：是否含有闭区间之外的元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="span">只读视图。</param>
        /// <param name="lowInclusive">区间下界（含）。</param>
        /// <param name="highInclusive">区间上界（含）。</param>
        /// <returns>存在时为 true。</returns>
        [[nodiscard]] static bool ContainsAnyExceptInRange(Collections::Span<T> span,
                                                          RemoveCv<T> lowInclusive,
                                                          RemoveCv<T> highInclusive) noexcept
        {
            return IndexOfAnyExceptInRange(span, lowInclusive, highInclusive) != InvalidIndex;
        }

        template <typename T>
        /// <summary>原地替换：把所有等于 oldValue 的元素改成 newValue（对应 MemoryExtensions.Replace）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="span">可写视图。</param>
        /// <param name="oldValue">被替换的值。</param>
        /// <param name="newValue">替换后的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        static void Replace(Collections::Span<T> span,
                            RemoveCv<T> oldValue,
                            RemoveCv<T> newValue) noexcept
        {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_AVX2
                if (span.Count() != 0)
                {
                    Detail::ReplaceValueAvx2<RemoveCv<T>>(
                        span.Data(), span.Count(), oldValue, newValue);
                    return;
                }
#else
                if (span.Count() * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                {
                    Detail::ReplaceValueAvx2<RemoveCv<T>>(
                        span.Data(), span.Count(), oldValue, newValue);
                    return;
                }
#endif
            }
#endif
            for (SizeType i = 0; i < span.Count(); ++i)
            {
                if (span[i] == oldValue)
                {
                    span[i] = newValue;
                }
            }
        }

        template <typename TSource, typename TDestination>
        /// <summary>把 source 中的 oldValue 替换成 newValue 后写入 destination，返回实际写入元素数。</summary>
        /// <typeparam name="TSource">源元素类型（可带 const）。</typeparam>
        /// <typeparam name="TDestination">目标元素类型。</typeparam>
        /// <param name="source">只读源视图。</param>
        /// <param name="destination">目标可写视图。</param>
        /// <param name="oldValue">被替换的值。</param>
        /// <param name="newValue">替换后的值。</param>
        /// <returns>写入 destination 的元素个数。</returns>
        [[nodiscard]] static SizeType Replace(Collections::Span<TSource> source,
                                         Collections::Span<TDestination> destination,
                                         RemoveCv<TSource> oldValue,
                                         RemoveCv<TSource> newValue) noexcept
        {
            const SizeType count = source.Count() < destination.Count()
                                   ? source.Count()
                                   : destination.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                destination[i] = source[i] == oldValue ? newValue : source[i];
            }
            return count;
        }

        template <typename T>
        /// <summary>提供 <c>LastIndexOfAny</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType LastIndexOfAny(Collections::Span<T> span,
                                                Collections::Span<T> values) noexcept
        {
            if (values.IsEmpty())
            {
                return InvalidIndex;
            }
            if (values.Count() == 1)
            {
                return LastIndexOf(span, values[0]);
            }
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
                const RemoveCv<T>* found = ASL::Detail::FindLastAnyCharacter<RemoveCv<T>>(
                    span.Data(), span.Count(), values.Data(), values.Count());
                return (found == nullptr)
                    ? InvalidIndex
                    : static_cast<SizeType>(found - span.Data());
            }
            else
            {
                for (SizeType i = span.Count(); i > 0; --i)
                {
                    for (SizeType j = 0; j < values.Count(); ++j)
                    {
                        if (span[i - 1] == values[j])
                        {
                            return i - 1;
                        }
                    }
                }
                return InvalidIndex;
            }
        }

        /// <summary>是否含有 values 中任一元素（对应 ContainsAny）</summary>
        template <typename T>
        [[nodiscard]] static bool ContainsAny(Collections::Span<T> span,
                                             Collections::Span<T> values) noexcept
        {
            return IndexOfAny(span, values) != InvalidIndex;
        }

        // --------------------------------------------------------------------
        //  序列比较
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>函数 <c>SequenceEqual</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool SequenceEqual(Collections::Span<T> left,
                                               Collections::Span<T> right) noexcept
        {
            if (left.Count() != right.Count())
            {
                return false;
            }
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_AVX2
                if (left.Count() != 0)
                {
                    return Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                               left.Data(), right.Data(), left.Count()) == left.Count();
                }
#else
                if (left.Count() * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                {
                    return Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                               left.Data(), right.Data(), left.Count()) == left.Count();
                }
#endif
            }
#endif
            // 单字节整数交给 memcmp：那是 16/32 字节并行的比较，8 MB 上
            // 比可向量化的逐元素循环还快 2~3 倍（7.0 → 20 GB/s）
            if constexpr (sizeof(T) == 1 && std::is_integral<RemoveCv<T>>::value)
            {
                if (left.Count() == 0)
                {
                    return true;
                }
                return std::memcmp(static_cast<const void*>(left.Data()),
                                   static_cast<const void*>(right.Data()),
                                   left.Count()) == 0;
            }
            else
            {
                for (SizeType i = 0; i < left.Count(); ++i)
                {
                    if (!(left[i] == right[i]))
                    {
                        return false;
                    }
                }
                return true;
            }
        }

        template <typename T>
        /// <summary>
        /// 公共前缀长度（对应 CommonPrefixLength）
        ///
        /// 1 字节类型按 16 字节（SSE2）或 8 字节（无 SSE2 时）一块比较，
        /// 差异掩码里用 ctz 定位到第一个不同字节；比逐字节比较少 15/16 的分支。
        /// 长公共前缀（配置文件、URL 路径、文件枚举排序）是这类比较最常见的形态。
        /// </summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType CommonPrefixLength(Collections::Span<T> left,
                                                    Collections::Span<T> right) noexcept
        {
            const SizeType common = (left.Count() < right.Count()) ? left.Count() : right.Count();
            SizeType index = 0;
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_AVX2
                return Detail::FirstDifferenceAvx2<RemoveCv<T>>(left.Data(), right.Data(), common);
#else
                if (common * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                {
                    return Detail::FirstDifferenceAvx2<RemoveCv<T>>(left.Data(), right.Data(), common);
                }
#endif
            }
#endif
            if constexpr (sizeof(T) == 1 && std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_SSE2
                while (index + 16 <= common)
                {
                    const __m128i a = _mm_loadu_si128(
                        reinterpret_cast<const __m128i*>(left.Data() + index));
                    const __m128i b = _mm_loadu_si128(
                        reinterpret_cast<const __m128i*>(right.Data() + index));
                    const UInt32 mask = static_cast<UInt32>(
                        _mm_movemask_epi8(_mm_cmpeq_epi8(a, b)));
                    if (mask != 0xFFFFu)
                    {
                        const UInt32 difference = ~mask & 0xFFFFu;
                        return index + BitOperations::CountTrailingZeros(difference);
                    }
                    index += 16;
                }
#endif
                while (index + 8 <= common)
                {
                    UInt64 a = 0;
                    UInt64 b = 0;
                    std::memcpy(&a, left.Data() + index, 8);
                    std::memcpy(&b, right.Data() + index, 8);
                    const UInt64 difference = a ^ b;
                    if (difference != 0)
                    {
                        return index + (BitOperations::CountTrailingZeros(difference) / 8);
                    }
                    index += 8;
                }
            }
            for (; index < common; ++index)
            {
                if (!(left[index] == right[index]))
                {
                    return index;
                }
            }
            return common;
        }

        /// <summary>公共后缀长度（对应 CommonSuffixLength），从尾部向前对齐比较</summary>
        template <typename T>
        [[nodiscard]] static SizeType CommonSuffixLength(Collections::Span<T> left,
                                                    Collections::Span<T> right) noexcept
        {
            const SizeType common = (left.Count() < right.Count()) ? left.Count() : right.Count();
            SizeType matched = 0;
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
#if ASL_HAS_AVX2
                return Detail::CommonSuffixAvx2<RemoveCv<T>>(left.Data(), right.Data(), common);
#else
                if (common * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                {
                    return Detail::CommonSuffixAvx2<RemoveCv<T>>(left.Data(), right.Data(), common);
                }
#endif
            }
#endif
            while (matched < common &&
                   left[left.Count() - 1 - matched] == right[right.Count() - 1 - matched])
            {
                ++matched;
            }
            return matched;
        }

        template <typename T>
        /// <summary>两段内存是否重叠（对应 Span.Overlaps）</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Overlaps(Collections::Span<T> left, Collections::Span<T> right) noexcept
        {
            if (left.IsEmpty() || right.IsEmpty())
            {
                return false;
            }
            const T* leftBegin = left.Data();
            const T* leftEnd = left.Data() + left.Count();
            const T* rightBegin = right.Data();
            const T* rightEnd = right.Data() + right.Count();
            return leftBegin < rightEnd && rightBegin < leftEnd;
        }

        /// <summary>负 / 零 / 正，语义同 SequenceCompareTo</summary>
        template <typename T>
        [[nodiscard]] static Int32 SequenceCompareTo(Collections::Span<T> left,
                                                    Collections::Span<T> right) noexcept
        {
            SizeType common = (left.Count() < right.Count()) ? left.Count() : right.Count();
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
                bool checked = false;
                SizeType diffIndex = common;
#if ASL_HAS_AVX2
                checked = true;
                diffIndex = Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                    left.Data(), right.Data(), common);
#else
                if (common * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                {
                    checked = true;
                    diffIndex = Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                        left.Data(), right.Data(), common);
                }
#endif
                if (checked)
                {
                    if (diffIndex < common)
                    {
                        return left[diffIndex] < right[diffIndex] ? -1 : 1;
                    }
                    if (left.Count() == right.Count()) { return 0; }
                    return left.Count() < right.Count() ? -1 : 1;
                }
            }
#endif
            for (SizeType i = 0; i < common; ++i)
            {
                if (left[i] < right[i])
                {
                    return -1;
                }
                if (right[i] < left[i])
                {
                    return 1;
                }
            }
            if (left.Count() == right.Count())
            {
                return 0;
            }
            return left.Count() < right.Count() ? -1 : 1;
        }

        template <typename T>
        /// <summary>函数 <c>StartsWith</c>：按参数完成对应操作。</summary>
        /// <param name="span">输入参数 <c>span</c>。</param>
        /// <param name="prefix">输入参数 <c>prefix</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool StartsWith(Collections::Span<T> span,
                                            Collections::Span<T> prefix) noexcept
        {
            if (prefix.Count() > span.Count())
            {
                return false;
            }
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
                const SizeType prefixCount = prefix.Count();
                if (prefixCount != 0)
                {
#if ASL_HAS_AVX2
                    return Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                               span.Data(), prefix.Data(), prefixCount) == prefixCount;
#else
                    if (prefixCount * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                    {
                        return Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                                   span.Data(), prefix.Data(), prefixCount) == prefixCount;
                    }
#endif
                }
                else
                {
                    return true;
                }
            }
#endif
            for (SizeType i = 0; i < prefix.Count(); ++i)
            {
                if (!(span[i] == prefix[i]))
                {
                    return false;
                }
            }
            return true;
        }

        template <typename T>
        /// <summary>函数 <c>EndsWith</c>：按参数完成对应操作。</summary>
        /// <param name="span">输入参数 <c>span</c>。</param>
        /// <param name="suffix">输入参数 <c>suffix</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool EndsWith(Collections::Span<T> span,
                                          Collections::Span<T> suffix) noexcept
        {
            if (suffix.Count() > span.Count())
            {
                return false;
            }
            SizeType offset = span.Count() - suffix.Count();
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4) &&
                          std::is_integral<RemoveCv<T>>::value)
            {
                const SizeType suffixCount = suffix.Count();
                if (suffixCount != 0)
                {
#if ASL_HAS_AVX2
                    return Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                               span.Data() + offset, suffix.Data(), suffixCount) == suffixCount;
#else
                    if (suffixCount * sizeof(T) >= 32 && Detail::RuntimeHasAvx2())
                    {
                        return Detail::FirstDifferenceAvx2<RemoveCv<T>>(
                                   span.Data() + offset, suffix.Data(), suffixCount) == suffixCount;
                    }
#endif
                }
                else
                {
                    return true;
                }
            }
#endif
            for (SizeType i = 0; i < suffix.Count(); ++i)
            {
                if (!(span[offset + i] == suffix[i]))
                {
                    return false;
                }
            }
            return true;
        }

        // --------------------------------------------------------------------
        //  变换
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>提供 <c>Fill</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Fill(Collections::Span<T> span, const T& value) noexcept
        {
            span.Fill(value);
        }

        template <typename T>
        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Clear(Collections::Span<T> span) noexcept
        {
            span.Fill(T());
        }

        template <typename T>
        /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Reverse(Collections::Span<T> span) noexcept
        {
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if constexpr ((sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4 || sizeof(T) == 8) &&
                          std::is_trivially_copyable_v<T>)
            {
#if ASL_HAS_AVX2
                Detail::ReverseAvx2(span.Data(), span.Count());
                return;
#else
                if (span.Count() * sizeof(T) >= 64 && Detail::RuntimeHasAvx2())
                {
                    Detail::ReverseAvx2(span.Data(), span.Count());
                    return;
                }
#endif
            }
#endif
            for (SizeType i = 0; i < span.Count() / 2; ++i)
            {
                T temporary = span[i];
                span[i] = span[span.Count() - 1 - i];
                span[span.Count() - 1 - i] = temporary;
            }
        }

        template <typename T, typename U>
        /// <summary>
        /// 拷贝到 destination（对应 Span.CopyTo）
        ///
        /// 两个模板参数分开推导，才能接受 <c>ReadOnlySpan</c> → <c>Span</c>
        /// （即 const char → char）这种最常见的调用；元素类型必须只有 cv 限定差异。
        /// 可平凡复制且无借用类型析构的元素走 memmove：既快又能正确处理重叠。
        /// </summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool CopyTo(Collections::Span<T> source, Collections::Span<U> destination) noexcept
        {
            static_assert(std::is_same_v<RemoveCv<T>, RemoveCv<U>>,
                          "MemoryExtensions::CopyTo: source and destination must hold the same element type");
            if (destination.Count() < source.Count())
            {
                return false;
            }
            using ValueType = RemoveCv<T>;
            if constexpr (std::is_trivially_copyable_v<ValueType>)
            {
                if (source.Count() != 0)
                {
                    std::memmove(static_cast<void*>(destination.Data()),
                                 static_cast<const void*>(source.Data()),
                                 source.Count() * sizeof(ValueType));
                }
                return true;
            }
            else
            {
                for (SizeType i = 0; i < source.Count(); ++i)
                {
                    destination[i] = source[i];
                }
                return true;
            }
        }

        /// <summary>大小写折叠写入调用方给的 destination；长度不足时返回 false</summary>
        static bool ToUpperInvariant(Collections::Span<const char> source,
                                     Collections::Span<char> destination) noexcept
        {
            if (destination.Count() < source.Count())
            {
                return false;
            }
            // 复用 String.h 的 ASCII 折叠内核（AVX2 / SSE2 / 标量三级），
            // 免得这里再维护一份逐字节实现（8 MB 实测 19.6 → 37 GB/s）
            Detail::LowerUpperAscii(destination.Data(), source.Data(), source.Count(), true);
            return true;
        }

        /// <summary>函数 <c>ToLowerInvariant</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <returns>操作结果。</returns>
        static bool ToLowerInvariant(Collections::Span<const char> source,
                                     Collections::Span<char> destination) noexcept
        {
            if (destination.Count() < source.Count())
            {
                return false;
            }
            Detail::LowerUpperAscii(destination.Data(), source.Data(), source.Count(), false);
            return true;
        }

        /// <summary>去掉首尾指定的字符（对应 MemoryExtensions.Trim(span, char)）</summary>
        [[nodiscard]] static Collections::Span<const char> Trim(Collections::Span<const char> span,
                                                               char trimValue) noexcept
        {
            SizeType start = 0;
            while (start < span.Count() && span[start] == trimValue)
            {
                ++start;
            }
            SizeType end = span.Count();
            while (end > start && span[end - 1] == trimValue)
            {
                --end;
            }
            return Collections::Span<const char>(span.Data() + start, end - start);
        }

        /// <summary>去掉首尾空白</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<const char> Trim(Collections::Span<const char> span) noexcept
        {
            SizeType start = 0;
            while (start < span.Count() && CharTraits<char>::IsWhiteSpace(span[start]))
            {
                ++start;
            }
            SizeType end = span.Count();
            while (end > start && CharTraits<char>::IsWhiteSpace(span[end - 1]))
            {
                --end;
            }
            return Collections::Span<const char>(span.Data() + start, end - start);
        }

        /// <summary>提供 <c>TrimStart</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<const char> TrimStart(Collections::Span<const char> span) noexcept
        {
            SizeType start = 0;
            while (start < span.Count() && CharTraits<char>::IsWhiteSpace(span[start]))
            {
                ++start;
            }
            return Collections::Span<const char>(span.Data() + start, span.Count() - start);
        }

        /// <summary>提供 <c>TrimEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::Span<const char> TrimEnd(Collections::Span<const char> span) noexcept
        {
            SizeType end = span.Count();
            while (end > 0 && CharTraits<char>::IsWhiteSpace(span[end - 1]))
            {
                --end;
            }
            return Collections::Span<const char>(span.Data(), end);
        }

        // --------------------------------------------------------------------
        //  排序 / 查找（Span 上的零分配算法）
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>原地排序 Span（PDQsort，默认用 &lt;）</summary>
        /// <param name="span">待排序的可写视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Sort(Collections::Span<T> span)
        {
            Sort(span, ASL::Less<T>{});
        }

        template <typename T, typename TLess>
        /// <summary>原地排序 Span（自定义严格弱序比较器）</summary>
        /// <param name="span">待排序的可写视图。</param>
        /// <param name="less">比较器（返回 a &lt; b）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Sort(Collections::Span<T> span, TLess less)
        {
            if (span.Count() < 2 || span.Data() == nullptr)
            {
                return;
            }
            ASL::Algorithms::Sorting::Sort(span.Data(), span.Data() + span.Count(), less);
        }

        template <typename T, typename TLess = ASL::Less<T>>
        /// <summary>是否已按非降序排列</summary>
        /// <param name="span">只读视图。</param>
        /// <param name="less">比较器（返回 a &lt; b）。</param>
        /// <returns>有序时为 true。</returns>
        [[nodiscard]] static bool IsSorted(Collections::Span<const T> span, TLess less = TLess{})
        {
            for (SizeType i = 1; i < span.Count(); ++i)
            {
                if (less(span[i], span[i - 1]))
                {
                    return false;
                }
            }
            return true;
        }

        template <typename T>
        /// <summary>Span 上的二分查找（.NET 口径：未找到返回插入点按位取反）</summary>
        /// <param name="span">已升序排列的只读视图。</param>
        /// <param name="value">待查找的值。</param>
        /// <returns>下标或插入点取反。</returns>
        [[nodiscard]] static Int32 BinarySearch(Collections::Span<const T> span, const T& value)
        {
            return BinarySearch(span, value, ASL::Less<T>{});
        }

        template <typename T, typename TLess>
        /// <summary>Span 上的二分查找（自定义比较器）</summary>
        /// <param name="span">已按 less 升序排列的只读视图。</param>
        /// <param name="value">待查找的值。</param>
        /// <param name="less">比较器（返回 a &lt; b）。</param>
        /// <returns>下标或插入点取反。</returns>
        [[nodiscard]] static Int32 BinarySearch(Collections::Span<const T> span,
                                               const T& value, TLess less)
        {
            SizeType low = 0;
            SizeType high = span.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (less(span[middle], value))
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low < span.Count() &&
                !less(value, span[low]) && !less(span[low], value))
            {
                return static_cast<Int32>(low);
            }
            return static_cast<Int32>(~low);
        }

        template <typename T>
        /// <summary>最小元素的下标（空视图返回 SizeType(-1)）</summary>
        /// <param name="span">只读视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType IndexOfMin(Collections::Span<const T> span)
        {
            if (span.IsEmpty())
            {
                return static_cast<SizeType>(-1);
            }
            SizeType best = 0;
            for (SizeType i = 1; i < span.Count(); ++i)
            {
                if (span[i] < span[best]) { best = i; }
            }
            return best;
        }

        template <typename T>
        /// <summary>最大元素的下标（空视图返回 SizeType(-1)）</summary>
        /// <param name="span">只读视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType IndexOfMax(Collections::Span<const T> span)
        {
            if (span.IsEmpty())
            {
                return static_cast<SizeType>(-1);
            }
            SizeType best = 0;
            for (SizeType i = 1; i < span.Count(); ++i)
            {
                if (span[best] < span[i]) { best = i; }
            }
            return best;
        }
    };
}  // namespace ASL
