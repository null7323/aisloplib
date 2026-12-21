// ASL/Diagnostics/SeverityThreshold.h
// 日志级别阈值判定
#ifndef ASL_DIAGNOSTICS_SEVERITYTHRESHOLD_H
#define ASL_DIAGNOSTICS_SEVERITYTHRESHOLD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志级别阈值判定工具。</summary>
    class SeverityThreshold final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SeverityThreshold() = delete;
        /// <summary>判断给定严重级别是否达到输出阈值（数值越小越严重）。</summary>
        /// <param name="severity">日志严重级别。</param>
        /// <param name="threshold">允许输出的最低严重数值。</param>
        /// <returns>severity 小于等于 threshold 返回 true。</returns>
        [[nodiscard]] static bool Allows(UInt8 severity, UInt8 threshold)
        {
            return severity <= threshold;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_SEVERITYTHRESHOLD_H
