// ASL/Diagnostics/LogSeverity.h
// 日志级别枚举、名称解析/格式化与阈值判断
#ifndef ASL_DIAGNOSTICS_LOGSEVERITY_H
#define ASL_DIAGNOSTICS_LOGSEVERITY_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Diagnostics
{
    /// <summary>日志严重级别。</summary>
    enum class LogSeverityLevel : UInt8
    {
        /// <summary>追踪级。</summary>
        Trace = 0,
        /// <summary>调试级。</summary>
        Debug = 1,
        /// <summary>信息级。</summary>
        Info = 2,
        /// <summary>警告级。</summary>
        Warning = 3,
        /// <summary>错误级。</summary>
        Error = 4,
        /// <summary>致命级。</summary>
        Fatal = 5
    };

    /// <summary>日志级别解析与阈值判断。</summary>
    class LogSeverity final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogSeverity() = delete;

        /// <summary>解析级别名称（大小写不敏感，支持别名）。</summary>
        /// <param name="text">名称文本。</param>
        /// <param name="level">输出级别。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, LogSeverityLevel& level) noexcept
        {
            if (Equal(text, "trace")) { level = LogSeverityLevel::Trace; return true; }
            if (Equal(text, "debug")) { level = LogSeverityLevel::Debug; return true; }
            if (Equal(text, "info")) { level = LogSeverityLevel::Info; return true; }
            if (Equal(text, "warn") || Equal(text, "warning"))
            {
                level = LogSeverityLevel::Warning;
                return true;
            }
            if (Equal(text, "error") || Equal(text, "err"))
            {
                level = LogSeverityLevel::Error;
                return true;
            }
            if (Equal(text, "fatal") || Equal(text, "critical") || Equal(text, "crit"))
            {
                level = LogSeverityLevel::Fatal;
                return true;
            }
            return false;
        }

        /// <summary>级别转小写标准名。</summary>
        /// <param name="level">级别。</param>
        /// <returns>静态名称。</returns>
        [[nodiscard]] static const char* ToString(LogSeverityLevel level) noexcept
        {
            switch (level)
            {
            case LogSeverityLevel::Trace: return "trace";
            case LogSeverityLevel::Debug: return "debug";
            case LogSeverityLevel::Info: return "info";
            case LogSeverityLevel::Warning: return "warning";
            case LogSeverityLevel::Error: return "error";
            default: return "fatal";
            }
        }

        /// <summary>判断消息是否达到输出阈值。</summary>
        /// <param name="message">消息级别。</param>
        /// <param name="threshold">最低输出级别。</param>
        /// <returns>消息级别不低于阈值返回 true。</returns>
        [[nodiscard]] static bool ShouldLog(LogSeverityLevel message,
                                              LogSeverityLevel threshold) noexcept
        {
            return static_cast<UInt8>(message) >= static_cast<UInt8>(threshold);
        }

        /// <summary>由整数构造级别。</summary>
        /// <param name="value">整数 0..5。</param>
        /// <param name="level">输出级别。</param>
        /// <returns>范围合法返回 true。</returns>
        [[nodiscard]] static bool FromInt(Int32 value, LogSeverityLevel& level) noexcept
        {
            if (value < 0 || value > 5) { return false; }
            level = static_cast<LogSeverityLevel>(value);
            return true;
        }

    private:
        /// <summary>大小写不敏感比较。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="word">小写单词。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool Equal(StringView text, const char* word) noexcept
        {
            const StringView target(word);
            if (text.Length() != target.Length()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                if (ch != target[i]) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Diagnostics

#endif  // ASL_DIAGNOSTICS_LOGSEVERITY_H
