// ASL/Diagnostics/LogLevelCode.h
// 日志级别编码
#ifndef ASL_DIAGNOSTICS_LOGLEVELCODE_H
#define ASL_DIAGNOSTICS_LOGLEVELCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志级别编码。</summary>
    class LogLevelCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogLevelCode() = delete;
        /// <summary>把常见日志级别映射为数值（Trace=0 到 Fatal=5，未知返回 -1）。</summary>
        /// <param name="level">级别名称。</param>
        /// <returns>级别编码。</returns>
        [[nodiscard]] static Int32 Code(StringView level) noexcept
        {
                static const char* kNames[] = { "TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL" };
                for (int i = 0; i < 6; ++i)
                {
                    if (level == StringView(kNames[i])) { return i; }
                }
                return -1;
        }
        /// <summary>判定级别编码不低于阈值。</summary>
        /// <param name="level">级别名称。</param>
        /// <param name="minimum">最低编码。</param>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] static bool AtLeast(StringView level, Int32 minimum) noexcept
        {
            const int code = Code(level); return code >= 0 && code >= minimum;
        }
        /// <summary>数值编码转级别名称；越界返回空视图。</summary>
        /// <param name="code">级别编码。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView Name(Int32 code) noexcept
        {
                static const char* kNames[] = { "TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL" };
                return (code >= 0 && code < 6) ? StringView(kNames[code]) : StringView();
        }
        /// <summary>判定级别是否为 ERROR 或 FATAL。</summary>
        /// <param name="level">级别名称。</param>
        /// <returns>错误级别返回 true。</returns>
        [[nodiscard]] static bool IsError(StringView level) noexcept
        {
            return Code(level) >= 4;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGLEVELCODE_H
