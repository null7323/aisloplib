// ASL/Diagnostics/LogLevelParse.h
// 日志级别名称解析
#ifndef ASL_DIAGNOSTICS_LOGLEVELPARSE_H
#define ASL_DIAGNOSTICS_LOGLEVELPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志级别名称解析工具。</summary>
    class LogLevelParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogLevelParse() = delete;
        /// <summary>解析日志级别名称（大小写不敏感，忽略首尾空白）。</summary>
        /// <param name="name">级别名称，如 Trace/Debug/Info/Warn/Warning/Error/Fatal。</param>
        /// <param name="level">输出级别数值（0-5）。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView name, UInt8& level)
        {
            level = 0;
            SizeType begin = 0, end = name.Length();
            while (begin < end && (name[begin] == ' ' || name[begin] == '\t')) { ++begin; }
            while (end > begin && (name[end - 1] == ' ' || name[end - 1] == '\t')) { --end; }
            const SizeType length = end - begin;
            if (length == 0 || length > 8) { return false; }
            char lower[8] = {};
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = name[begin + i];
                lower[i] = (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
            }
            if (Equals(lower, length, "trace")) { level = 0; return true; }
            if (Equals(lower, length, "debug")) { level = 1; return true; }
            if (Equals(lower, length, "info")) { level = 2; return true; }
            if (Equals(lower, length, "warn") || Equals(lower, length, "warning")) { level = 3; return true; }
            if (Equals(lower, length, "error")) { level = 4; return true; }
            if (Equals(lower, length, "fatal")) { level = 5; return true; }
            return false;
        }
    private:
        /// <summary>比较等长小写文本与字面量。</summary>
        /// <param name="text">输入缓冲区。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="literal">目标字面量。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool Equals(const char* text, SizeType length, const char* literal)
        {
            SizeType i = 0;
            while (i < length && literal[i] != '\0' && text[i] == literal[i]) { ++i; }
            return i == length && literal[i] == '\0';
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGLEVELPARSE_H
