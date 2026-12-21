// ============================================================================
//  ASL/Text/ShellQuoteFast.h
//  POSIX shell 参数引用：安全字符直通，其余单引号包裹并转义内部单引号
// ============================================================================
#ifndef ASL_TEXT_SHELLQUOTEFAST_H
#define ASL_TEXT_SHELLQUOTEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>POSIX shell 参数引用工具。</summary>
    class ShellQuoteFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ShellQuoteFast() = delete;

        /// <summary>判断文本是否需要引用。</summary>
        /// <param name="text">待判定文本。</param>
        /// <returns>空串或含不安全字符返回 true。</returns>
        [[nodiscard]] static bool NeedsQuote(StringView text) noexcept
        {
            if (text.IsEmpty()) { return true; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(text[index]);
                const bool safe = (ch >= 'a' && ch <= 'z') ||
                                  (ch >= 'A' && ch <= 'Z') ||
                                  (ch >= '0' && ch <= '9') ||
                                  ch == '_' || ch == '@' || ch == '%' ||
                                  ch == '+' || ch == '=' || ch == ':' ||
                                  ch == ',' || ch == '.' || ch == '/' ||
                                  ch == '-';
                if (!safe) { return true; }
            }
            return false;
        }

        /// <summary>把文本引用为单个 shell 参数。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Quote(StringView text, String& output)
        {
            output.Clear();
            if (!NeedsQuote(text))
            {
                for (SizeType index = 0; index < text.Length(); ++index)
                {
                    output.PushBack(text[index]);
                }
                return output.Length();
            }
            output.PushBack('\'');
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (ch == '\'')
                {
                    output.Append(StringView("'\\''"));
                }
                else
                {
                    output.PushBack(ch);
                }
            }
            output.PushBack('\'');
            return output.Length();
        }

        /// <summary>把参数数组引用为以空格分隔的命令行片段。</summary>
        /// <param name="arguments">参数视图数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType QuoteAll(const StringView* arguments,
                                                SizeType count, String& output)
        {
            output.Clear();
            if (arguments == nullptr) { return 0; }
            String part;
            for (SizeType index = 0; index < count; ++index)
            {
                if (index != 0) { output.PushBack(' '); }
                (void)Quote(arguments[index], part);
                for (SizeType i = 0; i < part.Length(); ++i)
                {
                    output.PushBack(part[i]);
                }
            }
            return output.Length();
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_SHELLQUOTEFAST_H
