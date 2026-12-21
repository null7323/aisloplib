// ============================================================================
//  ASL/CodeDom/KeywordFast.h
//  C / C++ 保留字识别：C11 关键字、C++20 关键字与已移除候选词
// ============================================================================
#ifndef ASL_CODEDOM_KEYWORDFAST_H
#define ASL_CODEDOM_KEYWORDFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>C 与 C++ 关键字识别工具。</summary>
    class KeywordFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KeywordFast() = delete;

        /// <summary>判断是否为 C11 关键字。</summary>
        /// <param name="word">候选标识符。</param>
        /// <returns>是 C 关键字返回 true。</returns>
        [[nodiscard]] static bool IsCKeyword(StringView word) noexcept
        {
            static const char* const words[] = {
                "auto", "break", "case", "char", "const", "continue", "default", "do",
                "double", "else", "enum", "extern", "float", "for", "goto", "if",
                "inline", "int", "long", "register", "restrict", "return", "short",
                "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
                "unsigned", "void", "volatile", "while", "_Alignas", "_Alignof",
                "_Atomic", "_Bool", "_Complex", "_Generic", "_Imaginary", "_Noreturn",
                "_Static_assert", "_Thread_local"
            };
            return Contains(words, sizeof(words) / sizeof(words[0]), word);
        }

        /// <summary>判断是否为 C++20 关键字（含替代记号）。</summary>
        /// <param name="word">候选标识符。</param>
        /// <returns>是 C++ 关键字返回 true。</returns>
        [[nodiscard]] static bool IsCPlusPlusKeyword(StringView word) noexcept
        {
            static const char* const words[] = {
                "alignas", "alignof", "and", "and_eq", "asm", "atomic_cancel",
                "atomic_commit", "atomic_noexcept", "auto", "bitand", "bitor", "bool",
                "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t",
                "class", "compl", "concept", "const", "consteval", "constexpr",
                "constinit", "const_cast", "continue", "co_await", "co_return",
                "co_yield", "decltype", "default", "delete", "do", "double",
                "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false",
                "float", "for", "friend", "goto", "if", "inline", "int", "long",
                "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr",
                "operator", "or", "or_eq", "private", "protected", "public", "reflexpr",
                "register", "reinterpret_cast", "requires", "return", "short", "signed",
                "sizeof", "static", "static_assert", "static_cast", "struct", "switch",
                "synchronized", "template", "this", "thread_local", "throw", "true",
                "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
                "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"
            };
            return Contains(words, sizeof(words) / sizeof(words[0]), word);
        }

        /// <summary>按语言判断是否为保留字。</summary>
        /// <param name="word">候选标识符。</param>
        /// <param name="cplusplus">true 按 C++20，false 按 C11。</param>
        /// <returns>是保留字返回 true。</returns>
        [[nodiscard]] static bool IsReserved(StringView word, bool cplusplus) noexcept
        {
            return cplusplus ? IsCPlusPlusKeyword(word) : IsCKeyword(word);
        }

        /// <summary>判断是否为合法 C/C++ 标识符（关键字不另行排除）。</summary>
        /// <param name="word">候选文本。</param>
        /// <returns>首字符非数字且全部为字母数字下划线返回 true。</returns>
        [[nodiscard]] static bool IsIdentifier(StringView word) noexcept
        {
            if (word.IsEmpty()) { return false; }
            const char first = word[0];
            if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z') ||
                  first == '_'))
            {
                return false;
            }
            for (SizeType index = 1; index < word.Length(); ++index)
            {
                const char ch = word[index];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                      (ch >= '0' && ch <= '9') || ch == '_'))
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>在关键字表中线性查找。</summary>
        /// <param name="words">关键字表。</param>
        /// <param name="count">表长度。</param>
        /// <param name="word">候选词。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Contains(const char* const* words, SizeType count,
                                             StringView word) noexcept
        {
            for (SizeType index = 0; index < count; ++index)
            {
                if (word == StringView(words[index])) { return true; }
            }
            return false;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_KEYWORDFAST_H
