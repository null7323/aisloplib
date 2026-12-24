// ASL/Runtime/DurationParseLite.h
// 时长文本解析为毫秒
#ifndef ASL_RUNTIME_DURATIONPARSELITE_H
#define ASL_RUNTIME_DURATIONPARSELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>时长文本解析为毫秒工具。</summary>
    class DurationParseLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DurationParseLite() = delete;
        /// <summary>解析由数字与 h/m/s/ms 单位组成的紧凑时长文本。</summary>
        /// <param name="text">时长文本，例如 1h2m3s 或 1500ms。</param>
        /// <param name="millis">输出毫秒数。</param>
        /// <returns>格式合法且无溢出返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt64& millis)
        {
            millis = 0;
            if (text.IsEmpty()) { return false; }
            SizeType index = 0;
            UInt64 total = 0;
            bool any = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                if (text[index] < '0' || text[index] > '9') { return false; }
                UInt64 value = 0;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
                {
                    const UInt64 digit = static_cast<UInt64>(text[index] - '0');
                    if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { return false; }
                    value = value * 10ull + digit;
                    ++index;
                }
                if (index >= text.Length()) { return false; }
                UInt64 factor = 0;
                const char unit = text[index];
                if (unit == 'h' || unit == 'H') { factor = 3600000ull; ++index; }
                else if (unit == 'm' || unit == 'M')
                {
                    if (index + 1 < text.Length() &&
                        (text[index + 1] == 's' || text[index + 1] == 'S'))
                    {
                        factor = 1;
                        index += 2;
                    }
                    else
                    {
                        factor = 60000ull;
                        ++index;
                    }
                }
                else if (unit == 's' || unit == 'S') { factor = 1000ull; ++index; }
                else { return false; }
                if (value > (0xFFFFFFFFFFFFFFFFull - total) / factor) { return false; }
                total += value * factor;
                any = true;
            }
            millis = total;
            return any;
        }
    };
}
#endif  // ASL_RUNTIME_DURATIONPARSELITE_H
