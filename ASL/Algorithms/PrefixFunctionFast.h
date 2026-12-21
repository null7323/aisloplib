// ============================================================================
//  ASL/Algorithms/PrefixFunctionFast.h
//  KMP 前缀函数与全部模式匹配位置（线性时间，无回溯重扫）
// ============================================================================
#ifndef ASL_ALGORITHMS_PREFIXFUNCTIONFAST_H
#define ASL_ALGORITHMS_PREFIXFUNCTIONFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Algorithms
{
    /// <summary>KMP 前缀函数计算与线性模式匹配。</summary>
    class PrefixFunctionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixFunctionFast() = delete;

        /// <summary>计算字节串的前缀函数（最长相等真前后缀长度）。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="pi">输出数组，长度至少 length。</param>
        static void Compute(const char* data, SizeType length, SizeType* pi) noexcept
        {
            if (data == nullptr || pi == nullptr) { return; }
            if (length == 0) { return; }
            pi[0] = 0;
            for (SizeType index = 1; index < length; ++index)
            {
                SizeType matched = pi[index - 1];
                while (matched > 0 && data[index] != data[matched])
                {
                    matched = pi[matched - 1];
                }
                if (data[index] == data[matched]) { ++matched; }
                pi[index] = matched;
            }
        }

        /// <summary>查找模式在文本中的全部起始位置（允许重叠）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式；空模式不产生匹配。</param>
        /// <param name="positions">输出位置列表（先清空）。</param>
        /// <returns>匹配次数。</returns>
        static SizeType FindAll(StringView text, StringView pattern,
                                Collections::List<SizeType>& positions)
        {
            positions.Clear();
            if (pattern.IsEmpty() || pattern.Length() > text.Length()) { return 0; }
            const SizeType patternLength = pattern.Length();
            const SizeType textLength = text.Length();
            Collections::List<SizeType> prefix;
            prefix.Resize(patternLength);
            Compute(pattern.Data(), patternLength, prefix.Data());
            SizeType matched = 0;
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                while (matched > 0 && ch != pattern[matched])
                {
                    matched = prefix[matched - 1];
                }
                if (ch == pattern[matched]) { ++matched; }
                if (matched == patternLength)
                {
                    positions.PushBack(index + 1 - patternLength);
                    matched = prefix[matched - 1];
                }
            }
            return positions.Count();
        }

        /// <summary>返回串的最长相等真前后缀长度。</summary>
        /// <param name="text">文本。</param>
        /// <returns>最长 border 长度；空串返回 0。</returns>
        [[nodiscard]] static SizeType LongestBorder(StringView text)
        {
            if (text.Length() < 2) { return 0; }
            Collections::List<SizeType> prefix;
            prefix.Resize(text.Length());
            Compute(text.Data(), text.Length(), prefix.Data());
            return prefix[text.Length() - 1];
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_PREFIXFUNCTIONFAST_H
