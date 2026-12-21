// ASL/Runtime/FormatMillis.h
// 毫秒时长文本格式化
#ifndef ASL_RUNTIME_FORMATMILLIS_H
#define ASL_RUNTIME_FORMATMILLIS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>毫秒时长文本格式化工具。</summary>
    class FormatMillis final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FormatMillis() = delete;
        /// <summary>把毫秒数格式化为 XhYmZs 风格的紧凑文本。</summary>
        /// <param name="millis">毫秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt64 millis, String& output)
        {
            output.Clear();
            const UInt64 hours = millis / 3600000u;
            const UInt64 minutes = (millis % 3600000u) / 60000u;
            const UInt64 seconds = (millis % 60000u) / 1000u;
            if (hours > 0)
            {
                AppendUInt(hours, output);
                output.PushBack('h');
            }
            if (hours > 0 || minutes > 0)
            {
                AppendUInt(minutes, output);
                output.PushBack('m');
            }
            AppendUInt(seconds, output);
            output.PushBack('s');
            return output.Length();
        }
    private:
        /// <summary>向字符串追加无符号十进制整数。</summary>
        /// <param name="value">待输出数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUInt(UInt64 value, String& output)
        {
            char digits[24] = {};
            SizeType len = 0;
            do { digits[len++] = static_cast<char>('0' + (value % 10u)); value /= 10u; } while (value > 0);
            while (len > 0) { output.PushBack(digits[--len]); }
        }
    };
}
#endif  // ASL_RUNTIME_FORMATMILLIS_H
