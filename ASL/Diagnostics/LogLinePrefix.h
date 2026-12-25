// ASL/Diagnostics/LogLinePrefix.h
// 日志行前缀
#ifndef ASL_DIAGNOSTICS_LOGLINEPREFIX_H
#define ASL_DIAGNOSTICS_LOGLINEPREFIX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志行前缀。</summary>
    class LogLinePrefix final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogLinePrefix() = delete;
        /// <summary>组合日志前缀 [level] [tag] </summary>
        /// <param name="level">级别文本。</param>
        /// <param name="tag">模块标签。</param>
        /// <returns>前缀文本。</returns>
        [[nodiscard]] static String Make(StringView level, StringView tag) noexcept
        {
                String result("[");
                result.Append(level);
                result.Append(StringView("] ["));
                result.Append(tag);
                result.Append(StringView("] "));
                return result;
        }
        /// <summary>计算日志前缀长度。</summary>
        /// <param name="level">级别文本。</param>
        /// <param name="tag">模块标签。</param>
        /// <returns>前缀字符数。</returns>
        [[nodiscard]] static SizeType PrefixLength(StringView level, StringView tag) noexcept
        {
            return level.Length() + tag.Length() + 6;
        }
        /// <summary>给消息附加日志前缀。</summary>
        /// <param name="level">级别文本。</param>
        /// <param name="tag">模块标签。</param>
        /// <param name="message">消息文本。</param>
        /// <returns>完整日志行。</returns>
        [[nodiscard]] static String Prepend(StringView level, StringView tag, StringView message) noexcept
        {
                String result = Make(level, tag);
                result.Append(message);
                return result;
        }
        /// <summary>判定日志行是否以指定级别开头。</summary>
        /// <param name="line">日志行。</param>
        /// <param name="level">级别文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool HasLevel(StringView line, StringView level) noexcept
        {
                if (line.Length() < level.Length() + 2 || line[0] != '[') { return false; }
                return line.SubView(1, level.Length()) == level;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGLINEPREFIX_H
