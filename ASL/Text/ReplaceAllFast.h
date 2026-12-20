// ============================================================================
//  ASL/Text/ReplaceAllFast.h
//  ASCII 子串批量替换快速路径：先定位再整段追加，单次预留输出缓冲
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板展开、路径改写与日志脱敏常需要在字符串中替换全部子串。逐字符
//  PushBack 并在每次命中时插入替换串会反复扩容；本文件一次扫描记录命中
//  区间，按"原样区段 + 替换串"顺序写出，并支持计数与删除两种轻量用法。
// ============================================================================
#ifndef ASL_TEXT_REPLACEALLFAST_H
#define ASL_TEXT_REPLACEALLFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>子串非重叠替换、删除与计数工具。</summary>
    class ReplaceAllFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReplaceAllFast() = delete;

        /// <summary>统计模式在文本中不重叠出现的次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="from">待查找子串；空串返回 0。</param>
        /// <returns>非重叠出现次数。</returns>
        [[nodiscard]] static SizeType Count(StringView text, StringView from) noexcept
        {
            const SizeType m = from.Length();
            if (m == 0 || m > text.Length()) { return 0; }
            SizeType count = 0;
            SizeType pos = 0;
            while (pos + m <= text.Length())
            {
                if (MatchesAt(text, pos, from))
                {
                    ++count;
                    pos += m;
                }
                else
                {
                    ++pos;
                }
            }
            return count;
        }

        /// <summary>把文本中所有非重叠的 from 替换为 to 并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="from">待替换子串；空串时原样输出并返回 0。</param>
        /// <param name="to">替换目标串。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>实际替换次数。</returns>
        [[nodiscard]] static SizeType Replace(StringView text, StringView from,
                                               StringView to, String& output)
        {
            output.Clear();
            const SizeType m = from.Length();
            if (m == 0)
            {
                AppendView(output, text);
                return 0;
            }
            const SizeType hits = Count(text, from);
            const SizeType resultLength = text.Length() + hits * (to.Length() - m);
            output.Reserve(resultLength);
            SizeType replacements = 0;
            SizeType copied = 0;
            SizeType pos = 0;
            while (pos + m <= text.Length())
            {
                if (MatchesAt(text, pos, from))
                {
                    AppendRange(output, text, copied, pos - copied);
                    AppendView(output, to);
                    copied = pos + m;
                    pos = copied;
                    ++replacements;
                }
                else
                {
                    ++pos;
                }
            }
            AppendRange(output, text, copied, text.Length() - copied);
            return replacements;
        }

        /// <summary>删除文本中所有非重叠的 pattern 并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="pattern">待删除子串；空串时原样输出并返回 0。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>删除次数。</returns>
        [[nodiscard]] static SizeType Erase(StringView text, StringView pattern,
                                             String& output)
        {
            return Replace(text, pattern, StringView(), output);
        }

    private:
        [[nodiscard]] static bool MatchesAt(StringView text, SizeType pos,
                                             StringView needle) noexcept
        {
            for (SizeType i = 0; i < needle.Length(); ++i)
            {
                if (text[pos + i] != needle[i]) { return false; }
            }
            return true;
        }

        static void AppendRange(String& output, StringView text, SizeType start,
                                SizeType count)
        {
            if (count == 0) { return; }
            output.Reserve(output.Length() + count);
            for (SizeType i = 0; i < count; ++i)
            {
                output.PushBack(text[start + i]);
            }
        }

        static void AppendView(String& output, StringView text)
        {
            AppendRange(output, text, 0, text.Length());
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_REPLACEALLFAST_H
