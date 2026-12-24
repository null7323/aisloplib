// ASL/Text/ReadableDuration.h
// 可读时长格式化工具
#ifndef ASL_TEXT_READABLEDURATION_H
#define ASL_TEXT_READABLEDURATION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>可读时长格式化工具内核。</summary>
    class ReadableDuration final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReadableDuration() = delete;
        /// <summary>把毫秒格式化为由天/时/分/秒组成的紧凑文本。</summary>
        /// <param name="millis">时长毫秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt64 millis, String& output)
        {
            output.Clear();
            UInt64 rest = millis;
            const UInt64 days = rest / 86400000ull; rest %= 86400000ull;
            const UInt64 hours = rest / 3600000ull; rest %= 3600000ull;
            const UInt64 minutes = rest / 60000ull; rest %= 60000ull;
            const UInt64 seconds = rest / 1000ull;
            bool wrote = false;
            auto part = [&output, &wrote](UInt64 value, char unit) {
                if (!wrote && value == 0) { return; }
                if (wrote) { output.PushBack(' '); }
                char digits[20]; SizeType n = 0;
                do { digits[n++] = static_cast<char>('0' + value % 10u); value /= 10u; } while (value != 0);
                while (n > 0) { output.PushBack(digits[--n]); }
                output.PushBack(unit);
                wrote = true;
            };
            part(days, 'd'); part(hours, 'h'); part(minutes, 'm'); part(seconds, 's');
            if (!wrote)
            {
                char digits[20]; SizeType n = 0;
                UInt64 v = millis;
                do { digits[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0);
                while (n > 0) { output.PushBack(digits[--n]); }
                output.PushBack('m'); output.PushBack('s');
            }
            return output.Length();
        }
        /// <summary>解析类似 2d3h4m5s 的紧凑时长文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="millis">输出毫秒数。</param>
        /// <returns>格式合法返回 true。</returns>
        static bool ParseUnit(StringView text, UInt64& millis)
        {
            millis = 0;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const SizeType start = i;
                UInt64 value = 0;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    value = value * 10ull + static_cast<UInt64>(text[i] - '0');
                    ++i;
                    if (value > 1000000000000ull) { return false; }
                }
                if (i == start || i >= text.Length()) { return false; }
                UInt64 factor = 0;
                switch (text[i++])
                {
                case 'd': factor = 86400000ull; break;
                case 'h': factor = 3600000ull; break;
                case 'm': factor = 60000ull; break;
                case 's': factor = 1000ull; break;
                default: return false;
                }
                millis += value * factor;
            }
            return true;
        }
    };
}
#endif  // ASL_TEXT_READABLEDURATION_H
