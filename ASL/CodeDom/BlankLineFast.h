// ============================================================================
//  ASL/CodeDom/BlankLineFast.h
//  生成代码空白行整理：行尾空白裁剪与连续空行折叠
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板代码生成常留下行尾空格与多余空行，直接输出会污染差异比较与
//  代码审查。本文件在视图上单遍处理行尾空格/tab，随后按保留上限折叠
//  连续空行（统一输出 LF），并统计原始空行数，全部写入调用方 String。
// ============================================================================
#ifndef ASL_CODEDOM_BLANKLINEFAST_H
#define ASL_CODEDOM_BLANKLINEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>代码文本行尾空白与空行折叠工具。</summary>
    class BlankLineFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BlankLineFast() = delete;

        /// <summary>移除每行行尾的空格与制表并统一换行为 LF。</summary>
        /// <param name="source">源码视图。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType TrimTrailingWhitespace(StringView source,
                                                               String& output)
        {
            output.Clear();
            output.Reserve(source.Length());
            SizeType lineStart = 0;
            const SizeType length = source.Length();
            for (SizeType i = 0; i <= length; ++i)
            {
                if (i < length && source[i] != '\n' && source[i] != '\r')
                {
                    continue;
                }
                SizeType lineEnd = i;
                while (lineEnd > lineStart &&
                       (source[lineEnd - 1] == ' ' || source[lineEnd - 1] == '\t'))
                {
                    --lineEnd;
                }
                for (SizeType j = lineStart; j < lineEnd; ++j)
                {
                    output.PushBack(source[j]);
                }
                if (i < length)
                {
                    output.PushBack('\n');
                    if (source[i] == '\r' && i + 1 < length &&
                        source[i + 1] == '\n')
                    {
                        ++i;
                    }
                    lineStart = i + 1;
                }
                else
                {
                    lineStart = i + 1;
                }
            }
            return output.Length();
        }

        /// <summary>折叠连续空行到最多 maxBlank 行（统一输出 LF）。</summary>
        /// <param name="source">输入文本。</param>
        /// <param name="maxBlank">允许连续空行数，0 表示不留空行。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType CollapseBlankLines(StringView source,
                                                           SizeType maxBlank,
                                                           String& output)
        {
            output.Clear();
            output.Reserve(source.Length());
            SizeType blankRun = 0;
            SizeType pos = 0;
            const SizeType length = source.Length();
            while (pos < length)
            {
                SizeType lineEnd = pos;
                while (lineEnd < length && source[lineEnd] != '\n' &&
                       source[lineEnd] != '\r')
                {
                    ++lineEnd;
                }
                const SizeType lineLength = lineEnd - pos;
                SizeType nonBlank = lineLength;
                while (nonBlank > 0 &&
                       (source[pos + nonBlank - 1] == ' ' ||
                        source[pos + nonBlank - 1] == '\t'))
                {
                    --nonBlank;
                }
                const bool blank = nonBlank == 0;
                if (!blank || blankRun < maxBlank)
                {
                    if (!blank)
                    {
                        for (SizeType j = 0; j < lineLength; ++j)
                        {
                            output.PushBack(source[pos + j]);
                        }
                    }
                    output.PushBack('\n');
                }
                blankRun = blank ? blankRun + 1 : 0;
                pos = lineEnd;
                if (pos < length && source[pos] == '\r' && pos + 1 < length &&
                    source[pos + 1] == '\n')
                {
                    ++pos;
                }
                if (pos < length &&
                    (source[pos] == '\n' || source[pos] == '\r'))
                {
                    ++pos;
                }
            }
            return output.Length();
        }

        /// <summary>先裁剪行尾空白再折叠连续空行。</summary>
        /// <param name="source">输入文本。</param>
        /// <param name="maxBlank">允许连续空行数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Clean(StringView source, SizeType maxBlank,
                                              String& output)
        {
            String trimmed;
            (void)TrimTrailingWhitespace(source, trimmed);
            return CollapseBlankLines(StringView(trimmed), maxBlank, output);
        }

        /// <summary>统计仅含空格或制表的行数。</summary>
        /// <param name="source">输入文本。</param>
        /// <returns>空行数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountBlankLines(StringView source) noexcept
        {
            SizeType blanks = 0;
            SizeType pos = 0;
            const SizeType length = source.Length();
            while (pos < length)
            {
                SizeType lineEnd = pos;
                while (lineEnd < length && source[lineEnd] != '\n' &&
                       source[lineEnd] != '\r')
                {
                    ++lineEnd;
                }
                bool blank = true;
                for (SizeType i = pos; i < lineEnd; ++i)
                {
                    if (source[i] != ' ' && source[i] != '\t')
                    {
                        blank = false;
                        break;
                    }
                }
                if (blank) { ++blanks; }
                pos = lineEnd;
                if (pos < length && source[pos] == '\r') { ++pos; }
                if (pos < length && source[pos] == '\n') { ++pos; }
            }
            return blanks;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_BLANKLINEFAST_H
