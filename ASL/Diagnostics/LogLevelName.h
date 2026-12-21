// ASL/Diagnostics/LogLevelName.h
// 日志级别名称
#ifndef ASL_DIAGNOSTICS_LOGLEVELNAME_H
#define ASL_DIAGNOSTICS_LOGLEVELNAME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志级别名称工具。</summary>
    class LogLevelName final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogLevelName() = delete;
        /// <summary>把数值日志级别映射为名称文本。</summary>
        /// <param name="level">级别数值（0 Trace 到 5 Fatal）。</param>
        /// <returns>级别名称，未知级别返回 Unknown。</returns>
        [[nodiscard]] static StringView Name(UInt8 level)
        {
            switch (level)
            {
            case 0: return StringView("Trace");
            case 1: return StringView("Debug");
            case 2: return StringView("Info");
            case 3: return StringView("Warn");
            case 4: return StringView("Error");
            case 5: return StringView("Fatal");
            default: return StringView("Unknown");
            }
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGLEVELNAME_H
