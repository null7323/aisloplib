#pragma once

// ============================================================================
//  ASL/Text/GlobMatcher.h
//  Shell 风格通配符匹配：* / ? / ** / 字符类 / 花括号分支 / 转义
//
//  与 IO::FileSystemWatcher::WildcardMatch 的关系
//  --------------------------------------------------------------------------
//  FileSystemWatcher 里有一个只处理 '*' 与 '?' 的私有小函数，够它自己的过滤器用，
//  但没有转义、字符类、路径段语义，也没有失败反馈。这里是独立的通用实现，不去改
//  那个调用点（行为变更风险大于收益），需要完整 glob 语义的调用方显式使用本类。
//
//  支持的语法
//  --------------------------------------------------------------------------
//  *          匹配任意个字符（路径模式下不跨 '/'）
//  **         匹配任意个字符（路径模式下可跨 '/'）；紧随其后的 '/' 可出现 0 次
//  ?          匹配恰好一个字符（路径模式下不能是 '/'）
//  [abc]      字符集合；[a-z] 范围；[!a-z] 取反；']' 作为首字符按字面处理
//  {a,b,c}    分支，可选多个，允许嵌套（深度上限 8，防止恶意输入指数展开）
//  \x         把下一个字符当字面量（包括 '*' '?' '[' '\' 本身）
//
//  实现取舍
//  --------------------------------------------------------------------------
//  按**字节**匹配而不是按码点：glob 主要面向路径与 ASCII 标识符，按字节可以保持
//  O(模式长度 × 文本长度) 且无额外解码开销；UTF-8 多字节字符里的每个字节都不等于
//  '/' 或通配符元字符，因此字面量分支仍然正确，只是 '?' 数的是字节而不是字符。
//  匹配用两行 DP 数组（不是递归回溯），所以不存在灾难性回溯，最坏复杂度有上界。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>编译一次、可重复匹配的 glob 模式。</summary>
    /// <remarks>
    /// 构造时完成展开与语法检查；<c>IsMatch</c> 不分配内存（两个固定长度的状态数组
    /// 除外），适合在文件遍历热路径上反复调用。非法模式（未闭合的 '[' 或 '{'、
    /// 末尾孤立转义符、过深嵌套）会使 <c>IsValid</c> 为 false，此时 <c>IsMatch</c>
    /// 恒为 false——不抛异常，便于在配置驱动的调用点直接判错。
    /// </remarks>
    class GlobMatcher final
    {
    public:
        /// <summary>花括号嵌套的硬上限。</summary>
        /// <remarks>
        /// 不设上限时 "{a,{b,{c,...}}}" 这类输入会让展开数量指数增长；
        /// 超过 8 层直接判非法，实际路径模式几乎不会用到更深。
        /// </remarks>
        static constexpr Int32 MaxBraceDepth = 8;

        /// <summary>编译模式。</summary>
        /// <param name="pattern">glob 表达式。</param>
        /// <param name="pathMode">true 时 '*' 不能跨 '/'，'**' 可以；false 时两者等价。</param>
        /// <param name="ignoreCase">是否忽略 ASCII 大小写。</param>
        explicit GlobMatcher(const String& pattern, bool pathMode = true,
                             bool ignoreCase = false) noexcept
            : pathMode_(pathMode)
            , ignoreCase_(ignoreCase)
            , valid_(false)
        {
            Collections::List<String> expanded;
            if (!Expand(pattern, 0, expanded) || expanded.Count() == 0)
            {
                return;
            }

            alternatives_.Clear();
            for (SizeType index = 0; index < expanded.Count(); ++index)
            {
                Collections::List<Token> tokens;
                if (!Compile(expanded[index], tokens))
                {
                    return;
                }
                alternatives_.Add(std::move(tokens));
            }
            valid_ = true;
        }

        /// <summary>匹配一段文本。</summary>
        /// <param name="text">待匹配的字节序列。</param>
        /// <returns>模式合法且整段文本匹配时返回 true；要求整串匹配，不是子串搜索。</returns>
        [[nodiscard]] bool IsMatch(const String& text) const noexcept
        {
            if (!valid_)
            {
                return false;
            }
            const SizeType length = text.Length();
            const SizeType alternatives_Count = alternatives_.Count();
            for (SizeType alternative = 0; alternative < alternatives_Count; ++alternative)
            {
                if (MatchTokens(alternatives_[alternative], text, length))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>模式是否合法且已编译。</summary>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return valid_;
        }

        /// <summary>花括号展开后的分支数量。</summary>
        /// <returns>至少一个；模式非法时为 0。</returns>
        [[nodiscard]] SizeType AlternativeCount() const noexcept
        {
            return alternatives_.Count();
        }

        /// <summary>一次性匹配（不复用模式时更方便）。</summary>
        /// <param name="pattern">glob 表达式。</param>
        /// <param name="text">待匹配文本。</param>
        /// <param name="pathMode">是否启用路径段语义。</param>
        /// <param name="ignoreCase">是否忽略 ASCII 大小写。</param>
        /// <returns>模式合法且整串匹配时返回 true。</returns>
        [[nodiscard]] static bool Match(const String& pattern, const String& text,
                                        bool pathMode = true, bool ignoreCase = false) noexcept
        {
            GlobMatcher matcher(pattern, pathMode, ignoreCase);
            return matcher.IsMatch(text);
        }

    private:
        /// <summary>词法单元种类。</summary>
        enum class TokenKind : UInt8
        {
            /// <summary>字面字节。</summary>
            Literal = 0,
            /// <summary>'?'：一个字符，路径模式下不能是 '/'。</summary>
            Single = 1,
            /// <summary>'*'：任意字符，路径模式下不跨 '/'。</summary>
            Star = 2,
            /// <summary>'**'：任意字符，路径模式下可跨 '/'。</summary>
            DoubleStar = 3,
            /// <summary>'[...]'：字符集合或取反集合。</summary>
            Class = 4,
            /// <summary>'**/'：零个或多个路径段（含结尾的 '/'）。</summary>
            SegmentStar = 5
        };

        /// <summary>一个词法单元。</summary>
        struct Token final
        {
            /// <summary>单元种类。</summary>
            TokenKind Kind = TokenKind::Literal;
            /// <summary>字面量（Literal 时有效）。</summary>
            UInt8 Value = 0;
            /// <summary>字符类的 256 位集合（32 字节）。</summary>
            UInt8 Bits[32] = {};
            /// <summary>字符类是否取反。</summary>
            bool Negated = false;
        };

        /// <summary>把字面字符按大小写策略归一化。</summary>
        /// <param name="value">字节值。</param>
        /// <returns>忽略大小写时返回大写形式，否则原样。</returns>
        [[nodiscard]] UInt8 Normalize(UInt8 value) const noexcept
        {
            if (!ignoreCase_ || value < static_cast<UInt8>('a') || value > static_cast<UInt8>('z'))
            {
                return value;
            }
            return static_cast<UInt8>(value - ('a' - 'A'));
        }

        /// <summary>递归展开花括号分支。</summary>
        /// <param name="pattern">输入模式。</param>
        /// <param name="depth">当前嵌套深度。</param>
        /// <param name="results">输出展开后的模式串。</param>
        /// <returns>语法合法且未超过深度上限时返回 true。</returns>
        /// <remarks>
        /// 展开时把转义对（如 "\{"）整体复制，不把它当分支起点；因此 "a{b,c}" 展开成
        /// "ab"/"ac"，而 "a\{b,c\}" 是字面量 "a{b,c}"。
        /// </remarks>
        [[nodiscard]] static bool Expand(const String& pattern, Int32 depth,
                                         Collections::List<String>& results)
        {
            if (depth > MaxBraceDepth)
            {
                return false;
            }
            SizeType start = 0;
            const SizeType patternLength = pattern.Length();
            while (start < patternLength)
            {
                if (pattern[start] == '\\')
                {
                    start += (start + 1 < pattern.Length()) ? 2 : 1;
                    continue;
                }
                if (pattern[start] == '{')
                {
                    break;
                }
                if (pattern[start] == '[')
                {
                    // 字符类里的 '{' 只是普通字符，跳到匹配的 ']'
                    ++start;
                    if (start < pattern.Length() && pattern[start] == '!')
                    {
                        ++start;
                    }
                    if (start < pattern.Length() && pattern[start] == ']')
                    {
                        ++start;
                    }
                    bool closed = false;
                    while (start < pattern.Length())
                    {
                        if (pattern[start] == '\\')
                        {
                            start += (start + 1 < pattern.Length()) ? 2 : 1;
                            continue;
                        }
                        if (pattern[start] == ']')
                        {
                            ++start;
                            closed = true;
                            break;
                        }
                        ++start;
                    }
                    if (!closed)
                    {
                        return false;
                    }
                    continue;
                }
                ++start;
            }

            if (start >= pattern.Length())
            {
                results.Add(pattern);
                return true;
            }

            // 找与 start 匹配的 '}'，同时按顶层逗号切分
            Collections::List<SizeType> commas;
            SizeType cursor = start + 1;
            Int32 braceDepth = 1;
            bool closed = false;
            while (cursor < pattern.Length())
            {
                const char current = pattern[cursor];
                if (current == '\\')
                {
                    cursor += (cursor + 1 < pattern.Length()) ? 2 : 1;
                    continue;
                }
                if (current == '{')
                {
                    ++braceDepth;
                }
                else if (current == '}')
                {
                    --braceDepth;
                    if (braceDepth == 0)
                    {
                        closed = true;
                        break;
                    }
                }
                else if (current == ',' && braceDepth == 1)
                {
                    commas.Add(cursor);
                }
                ++cursor;
            }
            if (!closed || commas.Count() == 0)
            {
                return false;
            }

            Collections::List<SizeType> boundaries = commas;
            boundaries.Add(cursor);
            SizeType previous = start + 1;
            for (SizeType index = 0; index < boundaries.Count(); ++index)
            {
                const SizeType end = boundaries[index];
                String piece;
                for (SizeType offset = 0; offset < start; ++offset)
                {
                    piece += pattern[offset];
                }
                for (SizeType offset = previous; offset < end; ++offset)
                {
                    piece += pattern[offset];
                }
                for (SizeType offset = cursor + 1; offset < pattern.Length(); ++offset)
                {
                    piece += pattern[offset];
                }
                if (!Expand(piece, depth + 1, results))
                {
                    return false;
                }
                previous = end + 1;
            }
            return true;
        }

        /// <summary>把展开后的模式编译成词法单元。</summary>
        /// <param name="pattern">已展开的模式。</param>
        /// <param name="tokens">输出单元序列。</param>
        /// <returns>语法合法时返回 true。</returns>
        [[nodiscard]] bool Compile(const String& pattern, Collections::List<Token>& tokens) const
        {
            tokens.Clear();
            SizeType index = 0;
            while (index < pattern.Length())
            {
                const char current = pattern[index];
                if (current == '\\')
                {
                    if (index + 1 >= pattern.Length())
                    {
                        return false;
                    }
                    Token token;
                    token.Kind = TokenKind::Literal;
                    token.Value = Normalize(static_cast<UInt8>(pattern[index + 1]));
                    tokens.Add(token);
                    index += 2;
                    continue;
                }

                if (current == '*')
                {
                    const bool doubled = (index + 1 < pattern.Length() && pattern[index + 1] == '*');
                    Token token;
                    if (doubled)
                    {
                        token.Kind = (pathMode_ && index + 2 < pattern.Length() &&
                                      pattern[index + 2] == '/')
                            ? TokenKind::SegmentStar
                            : TokenKind::DoubleStar;
                    }
                    else
                    {
                        token.Kind = TokenKind::Star;
                    }
                    tokens.Add(token);
                    index += doubled ? 2 : 1;
                    if (doubled && token.Kind == TokenKind::SegmentStar)
                    {
                        index += 1;   // 吃掉 SegmentStar 自带的 '/'
                    }
                    continue;
                }

                if (current == '?')
                {
                    Token token;
                    token.Kind = TokenKind::Single;
                    tokens.Add(token);
                    ++index;
                    continue;
                }

                if (current == '[')
                {
                    Token token;
                    token.Kind = TokenKind::Class;
                    ++index;
                    if (index < pattern.Length() && pattern[index] == '!')
                    {
                        token.Negated = true;
                        ++index;
                    }
                    if (index < pattern.Length() && pattern[index] == ']')
                    {
                        SetBit(token, static_cast<UInt8>(']'));
                        ++index;
                    }
                    bool closed = false;
                    while (index < pattern.Length())
                    {
                        if (pattern[index] == ']')
                        {
                            ++index;
                            closed = true;
                            break;
                        }
                        UInt32 low = static_cast<UInt8>(pattern[index]);
                        if (pattern[index] == '\\')
                        {
                            if (index + 1 >= pattern.Length())
                            {
                                return false;
                            }
                            low = static_cast<UInt8>(pattern[index + 1]);
                            index += 2;
                        }
                        else
                        {
                            ++index;
                        }
                        if (index < pattern.Length() && pattern[index] == '-' &&
                            index + 1 < pattern.Length() && pattern[index + 1] != ']')
                        {
                            ++index;
                            UInt32 high = static_cast<UInt8>(pattern[index]);
                            if (pattern[index] == '\\')
                            {
                                if (index + 1 >= pattern.Length())
                                {
                                    return false;
                                }
                                high = static_cast<UInt8>(pattern[index + 1]);
                                ++index;
                            }
                            ++index;
                            low = Normalize(static_cast<UInt8>(low));
                            high = Normalize(static_cast<UInt8>(high));
                            if (low > high)
                            {
                                return false;
                            }
                            for (UInt32 value = low; value <= high; ++value)
                            {
                                SetBit(token, static_cast<UInt8>(value));
                            }
                        }
                        else
                        {
                            SetBit(token, Normalize(static_cast<UInt8>(low)));
                        }
                    }
                    if (!closed)
                    {
                        return false;
                    }
                    tokens.Add(token);
                    continue;
                }

                Token token;
                token.Kind = TokenKind::Literal;
                token.Value = Normalize(static_cast<UInt8>(current));
                tokens.Add(token);
                ++index;
            }
            return true;
        }

        /// <summary>在字符类里置一位。</summary>
        /// <param name="token">目标单元。</param>
        /// <param name="value">字节值。</param>
        static void SetBit(Token& token, UInt8 value) noexcept
        {
            token.Bits[value >> 3] = static_cast<UInt8>(token.Bits[value >> 3] |
                                                        (1u << (value & 7u)));
        }

        /// <summary>判断字符类是否包含某字节。</summary>
        /// <param name="token">字符类单元。</param>
        /// <param name="value">字节值。</param>
        /// <returns>存在且未取反（或不存在且取反）时返回 true。</returns>
        [[nodiscard]] static bool ClassContains(const Token& token, UInt8 value) noexcept
        {
            const bool present = (token.Bits[value >> 3] & (1u << (value & 7u))) != 0;
            return token.Negated ? !present : present;
        }

        /// <summary>两行 DP 匹配一组词法单元。</summary>
        /// <param name="tokens">单元序列。</param>
        /// <param name="text">文本。</param>
        /// <param name="length">文本字节数。</param>
        /// <returns>整串匹配时返回 true。</returns>
        [[nodiscard]] bool MatchTokens(const Collections::List<Token>& tokens,
                                       const String& text, SizeType length) const noexcept
        {
            const SizeType columns = length + 1;
            Collections::List<UInt8> current(columns, 0u);
            Collections::List<UInt8> next(columns, 0u);
            current[0] = 1u;

            for (SizeType tokenIndex = 0; tokenIndex < tokens.Count(); ++tokenIndex)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    next[column] = 0u;
                }
                const Token& token = tokens[tokenIndex];

                switch (token.Kind)
                {
                case TokenKind::Literal:
                    for (SizeType column = 0; column < length; ++column)
                    {
                        if (current[column] != 0 &&
                            Normalize(static_cast<UInt8>(text[column])) == token.Value)
                        {
                            next[column + 1] = 1u;
                        }
                    }
                    break;

                case TokenKind::Single:
                    for (SizeType column = 0; column < length; ++column)
                    {
                        if (current[column] != 0 &&
                            (!pathMode_ || text[column] != '/'))
                        {
                            next[column + 1] = 1u;
                        }
                    }
                    break;

                case TokenKind::Class:
                    for (SizeType column = 0; column < length; ++column)
                    {
                        if (current[column] != 0 && ClassContains(token,
                                Normalize(static_cast<UInt8>(text[column]))))
                        {
                            next[column + 1] = 1u;
                        }
                    }
                    break;

                case TokenKind::Star:
                    next[0] = current[0];
                    for (SizeType column = 1; column < columns; ++column)
                    {
                        const bool canConsume = !pathMode_ || text[column - 1] != '/';
                        next[column] = static_cast<UInt8>(current[column] != 0 ||
                            (next[column - 1] != 0 && canConsume));
                    }
                    break;

                case TokenKind::DoubleStar:
                    next[0] = current[0];
                    for (SizeType column = 1; column < columns; ++column)
                    {
                        next[column] = static_cast<UInt8>(current[column] != 0 ||
                                                          next[column - 1] != 0);
                    }
                    break;

                case TokenKind::SegmentStar:
                    // "**/" 匹配 0 段（原地不动）或若干完整目录段，因此落点必须是
                    // 当前位置或某个 '/' 之后。用扫描累计可达性，不能回头找 slash：
                    // current[] 是**本单元之前**的状态，只有起点可达，后面的斜杠
                    // 必须由这个单元自己跨过去。
                    {
                        bool reachable = false;
                        for (SizeType column = 0; column < columns; ++column)
                        {
                            if (current[column] != 0)
                            {
                                reachable = true;
                                next[column] = 1u;   // 零段
                            }
                            if (reachable && column > 0 && text[column - 1] == '/')
                            {
                                next[column] = 1u;   // 吞掉若干段，停在 '/' 之后
                            }
                        }
                    }
                    break;

                default:
                    return false;
                }

                const Collections::List<UInt8> swap = current;
                current = next;
                next = swap;
            }
            return current[length] != 0;
        }

        /// <summary>是否启用路径段语义。</summary>
        bool pathMode_;
        /// <summary>是否忽略 ASCII 大小写。</summary>
        bool ignoreCase_;
        /// <summary>模式是否合法。</summary>
        bool valid_;
        /// <summary>花括号展开后的若干套词法单元。</summary>
        Collections::List<Collections::List<Token>> alternatives_;
    };
}  // namespace ASL::Text
