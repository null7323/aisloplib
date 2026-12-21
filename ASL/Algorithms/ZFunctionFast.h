// ============================================================================
//  ASL/Algorithms/ZFunctionFast.h
//  Z 函数（每个后缀与全串的最长公共前缀）及线性模式搜索
// ============================================================================
#ifndef ASL_ALGORITHMS_ZFUNCTIONFAST_H
#define ASL_ALGORITHMS_ZFUNCTIONFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>Z 函数计算与基于 Z 盒的线性模式搜索。</summary>
    class ZFunctionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZFunctionFast() = delete;

        /// <summary>计算字节串的 Z 数组。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="z">输出数组，长度至少 length；z[0] 为 length。</param>
        static void ZArray(const char* data, SizeType length, SizeType* z) noexcept
        {
            if (data == nullptr || z == nullptr || length == 0) { return; }
            z[0] = length;
            SizeType left = 0;
            SizeType right = 0;
            for (SizeType index = 1; index < length; ++index)
            {
                SizeType value = 0;
                if (index < right)
                {
                    const SizeType cached = z[index - left];
                    const SizeType remaining = right - index;
                    value = cached < remaining ? cached : remaining;
                }
                while (index + value < length && data[value] == data[index + value])
                {
                    ++value;
                }
                z[index] = value;
                if (index + value > right)
                {
                    left = index;
                    right = index + value;
                }
            }
        }

        /// <summary>线性时间查找模式在文本中的全部起始位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式；空模式不产生匹配。</param>
        /// <param name="positions">输出位置列表（先清空）。</param>
        /// <returns>匹配次数。</returns>
        static SizeType Search(StringView text, StringView pattern,
                               Collections::List<SizeType>& positions)
        {
            positions.Clear();
            const SizeType patternLength = pattern.Length();
            const SizeType textLength = text.Length();
            if (patternLength == 0 || patternLength > textLength) { return 0; }
            bool used[256] = {};
            for (SizeType index = 0; index < patternLength; ++index)
            {
                used[static_cast<unsigned char>(pattern[index])] = true;
            }
            for (SizeType index = 0; index < textLength; ++index)
            {
                used[static_cast<unsigned char>(text[index])] = true;
            }
            char separator = 0;
            bool foundSeparator = false;
            for (int value = 0; value < 256; ++value)
            {
                if (!used[value])
                {
                    separator = static_cast<char>(value);
                    foundSeparator = true;
                    break;
                }
            }
            if (!foundSeparator)
            {
                // 256 字节全出现：退化到直接比较，保证正确性
                for (SizeType start = 0; start + patternLength <= textLength; ++start)
                {
                    bool equal = true;
                    for (SizeType offset = 0; offset < patternLength; ++offset)
                    {
                        if (text[start + offset] != pattern[offset])
                        {
                            equal = false;
                            break;
                        }
                    }
                    if (equal) { positions.PushBack(start); }
                }
                return positions.Count();
            }
            const SizeType combinedLength = patternLength + 1 + textLength;
            std::vector<char> combined(combinedLength);
            for (SizeType index = 0; index < patternLength; ++index)
            {
                combined[index] = pattern[index];
            }
            combined[patternLength] = separator;
            for (SizeType index = 0; index < textLength; ++index)
            {
                combined[patternLength + 1 + index] = text[index];
            }
            std::vector<SizeType> z(combinedLength, 0);
            ZArray(combined.data(), combinedLength, z.data());
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (z[patternLength + 1 + index] >= patternLength)
                {
                    positions.PushBack(index);
                }
            }
            return positions.Count();
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_ZFUNCTIONFAST_H
