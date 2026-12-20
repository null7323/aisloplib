// ============================================================================
//  ASL/CodeDom/CommentStripFast.h
//  C/C++ 注释剥离与计数：识别字符串/字符字面量，保留换行以维持行号
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  源码摘要、预处理检查与教学工具常需要去掉 // 与 /* */ 注释，同时不能
//  误删字符串字面量里的 "http://" 或 "/*"。本文件用四状态扫描器区分
//  普通代码、行注释、块注释、字符串与字符字面量，剥离注释时保留其中
//  的换行符，使输出行号与原始源码一一对应，并可单独检测或计数注释。
// ============================================================================
#ifndef ASL_CODEDOM_COMMENTSTRIPFAST_H
#define ASL_CODEDOM_COMMENTSTRIPFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>C/C++ 风格注释剥离、检测与计数工具。</summary>
    class CommentStripFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CommentStripFast() = delete;

        /// <summary>剥离源码中的 // 与 /* */ 注释，保留字符串字面量与换行。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Strip(StringView source, String& output)
        {
            output.Clear();
            output.Reserve(source.Length());
            int state = 0;  // 0 普通，1 行注释，2 块注释，3 字符串，4 字符
            const SizeType length = source.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = source[i];
                if (state == 0)
                {
                    if (ch == '/' && i + 1 < length)
                    {
                        const char next = source[i + 1];
                        if (next == '/')
                        {
                            state = 1;
                            ++i;
                            continue;
                        }
                        if (next == '*')
                        {
                            state = 2;
                            ++i;
                            continue;
                        }
                    }
                    output.PushBack(ch);
                    if (ch == '"') { state = 3; }
                    else if (ch == '\'') { state = 4; }
                }
                else if (state == 1)
                {
                    if (ch == '\n' || ch == '\r')
                    {
                        output.PushBack(ch);
                        state = 0;
                    }
                }
                else if (state == 2)
                {
                    if (ch == '*' && i + 1 < length && source[i + 1] == '/')
                    {
                        ++i;
                        state = 0;
                    }
                    else if (ch == '\n' || ch == '\r')
                    {
                        output.PushBack(ch);
                    }
                }
                else if (state == 3)
                {
                    output.PushBack(ch);
                    if (ch == '\\' && i + 1 < length)
                    {
                        output.PushBack(source[i + 1]);
                        ++i;
                    }
                    else if (ch == '"')
                    {
                        state = 0;
                    }
                }
                else
                {
                    output.PushBack(ch);
                    if (ch == '\\' && i + 1 < length)
                    {
                        output.PushBack(source[i + 1]);
                        ++i;
                    }
                    else if (ch == '\'')
                    {
                        state = 0;
                    }
                }
            }
            return output.Length();
        }

        /// <summary>判断源码中是否存在位于字面量之外的注释。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>存在至少一个注释返回 true。</returns>
        [[nodiscard]] static bool HasComments(StringView source) noexcept
        {
            return CountComments(source) != 0;
        }

        /// <summary>统计源码中注释块的个数（连续 // 行算一个块）。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>注释起始个数；字面量内的标记不计入。</returns>
        [[nodiscard]] static SizeType CountComments(StringView source) noexcept
        {
            SizeType count = 0;
            int state = 0;
            const SizeType length = source.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = source[i];
                if (state == 0)
                {
                    if (ch == '/' && i + 1 < length)
                    {
                        const char next = source[i + 1];
                        if (next == '/' || next == '*')
                        {
                            ++count;
                            state = (next == '/') ? 1 : 2;
                            ++i;
                            continue;
                        }
                    }
                    if (ch == '"') { state = 3; }
                    else if (ch == '\'') { state = 4; }
                }
                else if (state == 1)
                {
                    if (ch == '\n' || ch == '\r') { state = 0; }
                }
                else if (state == 2)
                {
                    if (ch == '*' && i + 1 < length && source[i + 1] == '/')
                    {
                        ++i;
                        state = 0;
                    }
                }
                else if (state == 3 || state == 4)
                {
                    const char quote = (state == 3) ? '"' : '\'';
                    if (ch == '\\' && i + 1 < length) { ++i; }
                    else if (ch == quote) { state = 0; }
                }
            }
            return count;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_COMMENTSTRIPFAST_H
