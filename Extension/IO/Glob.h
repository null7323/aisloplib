#pragma once

// ============================================================================
//  Extension/Glob.h
//  路径通配符匹配（*.cpp、src/**/*.h、file[0-9].txt …）
//
//  语法
//  --------------------------------------------------------------------------
//      ?        匹配一个字符（不含路径分隔符）
//      *        匹配任意个字符，但**不跨** / 与 \（适合单层文件名）
//      **       匹配任意个字符，可以跨路径分隔符（适合递归目录）
//      [abc]    字符集合
//      [a-z]    字符范围
//      [!abc] / [^abc]  取反集合
//      其它字符 字面匹配（可开启 ASCII 大小写不敏感）
//
//  实现用带记忆化的递归搜索，最坏 O(m*n^2)，不会出现回溯指数爆炸；
//  也没有 regex 依赖，纯 header-only。没有闭合的 '[' 按字面字符处理。
//
//  用法
//  --------------------------------------------------------------------------
//      using ASL::IO::GlobPattern;
//      CHECK(GlobPattern::Match("src/**/*.h", "src/a/b/vector.h"));
//      CHECK(!GlobPattern::Match("*.h", "src/a.h"));
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <utility>
#include <vector>

namespace ASL::IO
{
    namespace GlobDetail
    {
        /// <summary>把 ASCII 大写字母转成小写。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>归一化后的字符。</returns>
        [[nodiscard]] inline char LowerAscii(char value) noexcept
        {
            return (value >= 'A' && value <= 'Z') ? static_cast<char>(value - 'A' + 'a') : value;
        }

        /// <summary>按大小写设置归一化字符。</summary>
        /// <param name="value">输入字符。</param>
        /// <param name="ignoreCase">是否忽略大小写。</param>
        /// <returns>归一化后的字符。</returns>
        [[nodiscard]] inline char Normalize(char value, bool ignoreCase) noexcept
        {
            return ignoreCase ? LowerAscii(value) : value;
        }

        /// <summary>判断是否为路径分隔符。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>是 / 或 \ 时返回 true。</returns>
        [[nodiscard]] inline bool IsSeparator(char value) noexcept
        {
            return value == '/' || value == '\\';
        }

        /// <summary>解析并匹配一个 [...] 字符类；成功时把 index 推进到 ']' 之后。</summary>
        /// <param name="pattern">模式串指针。</param>
        /// <param name="length">模式串长度。</param>
        /// <param name="index">进入时指向 '['；成功返回时指向 ']' 之后。</param>
        /// <param name="value">待匹配字符。</param>
        /// <param name="ignoreCase">是否忽略大小写。</param>
        /// <returns>字符类匹配时返回 true；未闭合时返回 false 且不推进 index。</returns>
        [[nodiscard]] inline bool MatchCharacterClass(const char* pattern, SizeType length,
                                                      SizeType& index, char value,
                                                      bool ignoreCase) noexcept
        {
            SizeType i = index + 1;
            bool negate = false;
            if (i < length && (pattern[i] == '!' || pattern[i] == '^'))
            {
                negate = true;
                ++i;
            }
            bool matched = false;
            bool closed = false;
            const char target = Normalize(value, ignoreCase);
            while (i < length)
            {
                if (pattern[i] == ']')
                {
                    closed = true;
                    ++i;
                    break;
                }
                const char low = Normalize(pattern[i], ignoreCase);
                if (i + 2 < length && pattern[i + 1] == '-' && pattern[i + 2] != ']')
                {
                    const char high = Normalize(pattern[i + 2], ignoreCase);
                    if (target >= low && target <= high)
                    {
                        matched = true;
                    }
                    i += 3;
                }
                else
                {
                    if (low == target)
                    {
                        matched = true;
                    }
                    ++i;
                }
            }
            if (!closed)
            {
                return false;
            }
            index = i;
            return negate ? !matched : matched;
        }

        /// <summary>带记忆化的通配符匹配求解器。</summary>
        class GlobSolver final
        {
        private:
            /// <summary>保存 <c>pattern_</c> 的状态；类型与取值范围见声明。</summary>
            const char* pattern_;
            /// <summary>保存 <c>patternLength_</c> 的状态；类型与取值范围见声明。</summary>
            SizeType patternLength_;
            /// <summary>保存 <c>text_</c> 的状态；类型与取值范围见声明。</summary>
            const char* text_;
            /// <summary>保存 <c>textLength_</c> 的状态；类型与取值范围见声明。</summary>
            SizeType textLength_;
            /// <summary>保存 <c>ignoreCase_</c> 的状态；类型与取值范围见声明。</summary>
            bool ignoreCase_;
            /// <summary>保存 <c>memo_</c> 的状态；类型与取值范围见声明。</summary>
            std::vector<Int8> memo_;

            /// <summary>把二维状态映射到记忆化数组下标。</summary>
            /// <param name="pi">模式位置。</param>
            /// <param name="si">文本位置。</param>
            /// <returns>记忆化数组下标。</returns>
            [[nodiscard]] SizeType Slot(SizeType pi, SizeType si) const noexcept
            {
                return pi * (textLength_ + 1) + si;
            }

            /// <summary>求解从 (pi, si) 开始是否匹配。</summary>
            /// <param name="pi">模式位置。</param>
            /// <param name="si">文本位置。</param>
            /// <returns>能否匹配到结尾。</returns>
            bool Solve(SizeType pi, SizeType si)
            {
                const SizeType slot = Slot(pi, si);
                if (memo_[slot] != 0)
                {
                    return memo_[slot] > 0;
                }
                bool result = false;
                if (pi == patternLength_)
                {
                    result = (si == textLength_);
                }
                else if (pattern_[pi] == '*')
                {
                    const bool doubleStar = (pi + 1 < patternLength_ && pattern_[pi + 1] == '*');
                    const SizeType next = pi + (doubleStar ? 2 : 1);
                    result = Solve(next, si);
                    // "**/" 允许匹配零层目录：src/**/*.h 也应该命中 src/a.h。
                    // 分支里把紧跟的那个 '/' 一并跳过。
                    if (!result && doubleStar && next < patternLength_ &&
                        IsSeparator(pattern_[next]))
                    {
                        result = Solve(next + 1, si);
                    }
                    for (SizeType k = si; !result && k < textLength_; ++k)
                    {
                        if (!doubleStar && IsSeparator(text_[k]))
                        {
                            break;
                        }
                        result = Solve(next, k + 1);
                    }
                }
                else if (si == textLength_)
                {
                    result = false;
                }
                else if (pattern_[pi] == '?')
                {
                    result = !IsSeparator(text_[si]) && Solve(pi + 1, si + 1);
                }
                else if (pattern_[pi] == '[')
                {
                    SizeType after = pi;
                    const bool matched = MatchCharacterClass(pattern_, patternLength_, after,
                                                             text_[si], ignoreCase_);
                    if (after > pi)
                    {
                        result = matched && Solve(after, si + 1);
                    }
                    else
                    {
                        // 没有闭合的 '['：退化成字面字符
                        result = (Normalize('[', ignoreCase_) == Normalize(text_[si], ignoreCase_)) &&
                                 Solve(pi + 1, si + 1);
                    }
                }
                else
                {
                    result = Normalize(pattern_[pi], ignoreCase_) == Normalize(text_[si], ignoreCase_) &&
                             Solve(pi + 1, si + 1);
                }
                memo_[slot] = result ? 1 : -1;
                return result;
            }

        public:
            /// <summary>构造求解器。</summary>
            /// <param name="pattern">模式串指针。</param>
            /// <param name="patternLength">模式串长度。</param>
            /// <param name="text">文本指针。</param>
            /// <param name="textLength">文本长度。</param>
            /// <param name="ignoreCase">是否忽略大小写。</param>
            GlobSolver(const char* pattern, SizeType patternLength,
                       const char* text, SizeType textLength, bool ignoreCase)
                : pattern_(pattern)
                , patternLength_(patternLength)
                , text_(text)
                , textLength_(textLength)
                , ignoreCase_(ignoreCase)
                , memo_(static_cast<size_t>((patternLength + 1) * (textLength + 1)), 0)
            {}

            /// <summary>执行匹配。</summary>
            /// <returns>整串匹配时返回 true。</returns>
            [[nodiscard]] bool Run()
            {
                return Solve(0, 0);
            }
        };

        /// <summary>用指定模式匹配整段文本。</summary>
        /// <param name="pattern">模式串指针。</param>
        /// <param name="patternLength">模式串长度。</param>
        /// <param name="text">文本指针。</param>
        /// <param name="textLength">文本长度。</param>
        /// <param name="ignoreCase">是否忽略大小写。</param>
        /// <returns>整串匹配时返回 true。</returns>
        [[nodiscard]] inline bool MatchPattern(const char* pattern, SizeType patternLength,
                                               const char* text, SizeType textLength,
                                               bool ignoreCase)
        {
            GlobSolver solver(pattern, patternLength, text, textLength, ignoreCase);
            return solver.Run();
        }
    }  // namespace GlobDetail

    /// <summary>可复用的路径通配符模式。</summary>
    class GlobPattern final
    {
    private:
        /// <summary>保存 <c>pattern_</c> 的状态；类型与取值范围见声明。</summary>
        String pattern_;
        /// <summary>保存 <c>ignoreCase_</c> 的状态；类型与取值范围见声明。</summary>
        bool ignoreCase_;

    public:
        /// <summary>用模式串构造。</summary>
        /// <param name="pattern">通配符模式。</param>
        /// <param name="ignoreCase">是否忽略 ASCII 大小写。</param>
        explicit GlobPattern(String pattern, bool ignoreCase = false)
            : pattern_(std::move(pattern))
            , ignoreCase_(ignoreCase)
        {}

        /// <summary>判断文本是否整体匹配该模式。</summary>
        /// <param name="text">待匹配文本。</param>
        /// <returns>匹配时返回 true。</returns>
        [[nodiscard]] bool IsMatch(const String& text) const
        {
            return GlobDetail::MatchPattern(pattern_.CStr(), pattern_.Length(),
                                            text.CStr(), text.Length(), ignoreCase_);
        }

        /// <summary>读取原始模式串。</summary>
        /// <returns>模式串常量引用。</returns>
        [[nodiscard]] const String& Pattern() const noexcept
        {
            return pattern_;
        }

        /// <summary>一次性匹配（无需构造对象）。</summary>
        /// <param name="pattern">通配符模式。</param>
        /// <param name="text">待匹配文本。</param>
        /// <param name="ignoreCase">是否忽略 ASCII 大小写。</param>
        /// <returns>匹配时返回 true。</returns>
        [[nodiscard]] static bool Match(const String& pattern, const String& text,
                                        bool ignoreCase = false)
        {
            return GlobDetail::MatchPattern(pattern.CStr(), pattern.Length(),
                                            text.CStr(), text.Length(), ignoreCase);
        }
    };
}  // namespace ASL::IO
