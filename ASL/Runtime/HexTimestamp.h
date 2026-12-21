// ASL/Runtime/HexTimestamp.h
// 十六进制时间戳格式化
#ifndef ASL_RUNTIME_HEXTIMESTAMP_H
#define ASL_RUNTIME_HEXTIMESTAMP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>十六进制时间戳格式化工具。</summary>
    class HexTimestamp final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexTimestamp() = delete;
        /// <summary>将 64 位纪元秒数格式化为 16 位定宽小写十六进制。</summary>
        /// <param name="epochSeconds">纪元秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，固定为 16。</returns>
        static SizeType Format(UInt64 epochSeconds, String& output)
        {
            output.Clear();
            static const char digits[16] = {'0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'};
            for (SizeType shift = 60; ; shift -= 4)
            {
                output.PushBack(digits[(epochSeconds >> shift) & 0x0Fu]);
                if (shift == 0) { break; }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_RUNTIME_HEXTIMESTAMP_H
