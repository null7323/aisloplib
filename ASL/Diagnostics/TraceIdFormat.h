// ASL/Diagnostics/TraceIdFormat.h
// 链路追踪 ID 格式化
#ifndef ASL_DIAGNOSTICS_TRACEIDFORMAT_H
#define ASL_DIAGNOSTICS_TRACEIDFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>链路追踪 ID 格式化工具。</summary>
    class TraceIdFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TraceIdFormat() = delete;
        /// <summary>将高低 64 位字组合为 32 位定宽小写十六进制追踪 ID。</summary>
        /// <param name="high">高 64 位。</param>
        /// <param name="low">低 64 位。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，固定为 32。</returns>
        static SizeType Format(UInt64 high, UInt64 low, String& output)
        {
            output.Clear();
            static const char digits[16] = {'0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'};
            for (SizeType shift = 60; ; shift -= 4)
            {
                output.PushBack(digits[(high >> shift) & 0x0Fu]);
                if (shift == 0) { break; }
            }
            for (SizeType shift = 60; ; shift -= 4)
            {
                output.PushBack(digits[(low >> shift) & 0x0Fu]);
                if (shift == 0) { break; }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_DIAGNOSTICS_TRACEIDFORMAT_H
