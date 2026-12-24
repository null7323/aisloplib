// ASL/Serialization/HexDumpLine.h
// 单行十六进制转储
#ifndef ASL_SERIALIZATION_HEXDUMPLINE_H
#define ASL_SERIALIZATION_HEXDUMPLINE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>单行十六进制转储工具。</summary>
    class HexDumpLine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexDumpLine() = delete;
        /// <summary>将字节序列格式化为大写十六进制并以空格分隔。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const UInt8* data, SizeType length, String& output)
        {
            output.Clear();
            output.Reserve(length);
            static const char digits[16] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
            for (SizeType i = 0; i < length; ++i)
            {
                if (i > 0) { output.PushBack(' '); }
                output.PushBack(digits[data[i] >> 4]);
                output.PushBack(digits[data[i] & 0x0Fu]);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_SERIALIZATION_HEXDUMPLINE_H
