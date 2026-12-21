// ============================================================================
//  ASL/CodeDom/ExpressionDepthFast.h
//  表达式括号平衡与深度扫描：跳过字符串/字符字面量，返回失配位置
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  表达式编译器与代码生成器在解析前需要确认 ()、[]、{} 配对，并估算
//  最大嵌套深度以决定栈容量。逐字符递归容易受深嵌套影响；本文件单遍
//  扫描并维护栈上限与最近失配位置，字符串与字符字面量内的括号不计入，
//  零分配。
// ============================================================================
#ifndef ASL_CODEDOM_EXPRESSIONDEPTHFAST_H
#define ASL_CODEDOM_EXPRESSIONDEPTHFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>表达式括号平衡、深度与配对定位工具。</summary>
    class ExpressionDepthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExpressionDepthFast() = delete;

        /// <summary>扫描括号最大深度并检查配对。</summary>
        /// <param name="text">表达式文本。</param>
        /// <param name="maxDepth">成功或失败时写入已观察到的最大深度。</param>
        /// <param name="mismatchPos">失败时写入失配下标；成功写入 text.Length()。</param>
        /// <returns>全部配对返回 true；多余右括号或结束时仍有未闭合返回 false。</returns>
        [[nodiscard]] static bool MaxDepth(StringView text,
                                             SizeType& maxDepth,
                                             SizeType& mismatchPos) noexcept
        {
            SizeType open[256];
            SizeType top = 0;
            SizeType peak = 0;
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char ch = text[i];
                if (ch == '"' || ch == '\'')
                {
                    const char quote = ch;
                    ++i;
                    while (i < length)
                    {
                        const char c = text[i++];
                        if (c == '\\' && i < length) { ++i; }
                        else if (c == quote) { break; }
                    }
                    continue;
                }
                if (ch == '(' || ch == '[' || ch == '{')
                {
                    if (top < 256)
                    {
                        open[top++] = i;
                        if (top > peak) { peak = top; }
                    }
                }
                else if (ch == ')' || ch == ']' || ch == '}')
                {
                    if (top == 0 || !Matches(text[open[top - 1]], ch))
                    {
                        maxDepth = peak;
                        mismatchPos = i;
                        return false;
                    }
                    --top;
                }
                ++i;
            }
            maxDepth = peak;
            mismatchPos = top > 0 ? open[top - 1] : length;
            return top == 0;
        }

        /// <summary>判断表达式括号是否平衡。</summary>
        /// <param name="text">表达式文本。</param>
        /// <returns>配对返回 true。</returns>
        [[nodiscard]] static bool IsBalanced(StringView text) noexcept
        {
            SizeType maxDepth = 0;
            SizeType mismatch = 0;
            return MaxDepth(text, maxDepth, mismatch);
        }

        /// <summary>统计某种括号的有效配对数量。</summary>
        /// <param name="text">表达式文本。</param>
        /// <param name="open">左括号字符。</param>
        /// <param name="close">右括号字符。</param>
        /// <returns>配对数；字符串字面量内不计入。</returns>
        [[nodiscard]] static SizeType CountPairs(StringView text, char open,
                                                   char close) noexcept
        {
            SizeType depth = 0;
            SizeType pairs = 0;
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char ch = text[i];
                if (ch == '"' || ch == '\'')
                {
                    const char quote = ch;
                    ++i;
                    while (i < length)
                    {
                        const char c = text[i++];
                        if (c == '\\' && i < length) { ++i; }
                        else if (c == quote) { break; }
                    }
                    continue;
                }
                if (ch == open) { ++depth; }
                else if (ch == close && depth > 0) { --depth; ++pairs; }
                ++i;
            }
            return pairs;
        }

        /// <summary>查找与 openPos 处左括号配对的右括号下标。</summary>
        /// <param name="text">表达式文本。</param>
        /// <param name="openPos">左括号下标。</param>
        /// <param name="closePos">成功时写入右括号下标。</param>
        /// <returns>找到匹配右括号返回 true；越界或不是左括号返回 false。</returns>
        [[nodiscard]] static bool FindMatching(StringView text,
                                                 SizeType openPos,
                                                 SizeType& closePos) noexcept
        {
            if (openPos >= text.Length()) { return false; }
            const char start = text[openPos];
            const char target = CloseOf(start);
            if (target == '\0') { return false; }
            SizeType depth = 0;
            for (SizeType i = openPos; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '"' || ch == '\'')
                {
                    const char quote = ch;
                    ++i;
                    while (i < text.Length())
                    {
                        const char c = text[i++];
                        if (c == '\\' && i < text.Length()) { ++i; }
                        else if (c == quote) { break; }
                    }
                    --i;
                    continue;
                }
                if (ch == start) { ++depth; }
                else if (ch == target)
                {
                    --depth;
                    if (depth == 0)
                    {
                        closePos = i;
                        return true;
                    }
                }
            }
            return false;
        }

    private:
        [[nodiscard]] static char CloseOf(char open) noexcept
        {
            if (open == '(') { return ')'; }
            if (open == '[') { return ']'; }
            if (open == '{') { return '}'; }
            return '\0';
        }

        [[nodiscard]] static bool Matches(char open, char close) noexcept
        {
            return CloseOf(open) == close;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_EXPRESSIONDEPTHFAST_H
