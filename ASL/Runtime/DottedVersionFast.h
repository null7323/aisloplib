// ============================================================================
//  ASL/Runtime/DottedVersionFast.h
//  点分数字版本解析与比较（缺失段视为 0，支持任意段数）
// ============================================================================
#ifndef ASL_RUNTIME_DOTTEDVERSIONFAST_H
#define ASL_RUNTIME_DOTTEDVERSIONFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Runtime
{
    /// <summary>点分数字版本（如 1.2.10）的解析与比较。</summary>
    class DottedVersionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DottedVersionFast() = delete;

        /// <summary>解析为无符号整数段列表。</summary>
        /// <param name="text">版本文本，每段为非空十进制数字。</param>
        /// <param name="parts">输出段列表（先清空）。</param>
        /// <returns>格式合法且每段不超过 UInt32 最大值返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text,
                                         Collections::List<UInt32>& parts)
        {
            parts.Clear();
            if (text.IsEmpty()) { return false; }
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '.') { ++end; }
                if (end == start) { return false; }
                UInt64 value = 0;
                for (SizeType index = start; index < end; ++index)
                {
                    const char ch = text[index];
                    if (ch < '0' || ch > '9') { return false; }
                    value = value * 10u + static_cast<UInt64>(ch - '0');
                    if (value > 0xFFFFFFFFull) { return false; }
                }
                parts.PushBack(static_cast<UInt32>(value));
                if (end >= text.Length()) { break; }
                start = end + 1;
            }
            return !parts.IsEmpty();
        }

        /// <summary>解析并比较两个版本号。</summary>
        /// <param name="left">左版本文本。</param>
        /// <param name="right">右版本文本。</param>
        /// <param name="result">输出：-1/0/1 表示小于/等于/大于。</param>
        /// <returns>两侧均合法返回 true；否则 result 置 0 并返回 false。</returns>
        [[nodiscard]] static bool TryCompare(StringView left, StringView right,
                                              int& result)
        {
            result = 0;
            Collections::List<UInt32> a;
            Collections::List<UInt32> b;
            if (!Parse(left, a) || !Parse(right, b)) { return false; }
            const SizeType count = a.Count() > b.Count() ? a.Count() : b.Count();
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 x = index < a.Count() ? a[index] : 0u;
                const UInt32 y = index < b.Count() ? b[index] : 0u;
                if (x < y)
                {
                    result = -1;
                    return true;
                }
                if (x > y)
                {
                    result = 1;
                    return true;
                }
            }
            return true;
        }

        /// <summary>比较两个版本号（任一非法时返回 0）。</summary>
        /// <param name="left">左版本文本。</param>
        /// <param name="right">右版本文本。</param>
        /// <returns>-1/0/1；非法输入返回 0。</returns>
        [[nodiscard]] static int Compare(StringView left, StringView right)
        {
            int result = 0;
            if (!TryCompare(left, right, result)) { return 0; }
            return result;
        }
    };
}  // namespace ASL::Runtime

#endif  // ASL_RUNTIME_DOTTEDVERSIONFAST_H
