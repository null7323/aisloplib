// ASL/Runtime/DurationFormatLite.h
// 紧凑时长解析与格式化工具
#ifndef ASL_RUNTIME_DURATIONFORMATLITE_H
#define ASL_RUNTIME_DURATIONFORMATLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>紧凑时长解析与格式化工具。</summary>
    class DurationFormatLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DurationFormatLite() = delete;
        /// <summary>解析 1h2m3s 形式时长。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="seconds">输出秒数。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(StringView text, UInt64& seconds)
        {
            seconds = 0;
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            while (i < text.Length())
            {
                const SizeType start = i;
                UInt64 value = 0;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    value = value * 10ull + static_cast<UInt64>(text[i] - '0');
                    if (value > 1000000000ull) { return false; }
                    ++i;
                }
                if (i == start || i >= text.Length()) { return false; }
                UInt64 scale = 0;
                switch (text[i++])
                {
                case 'h': scale = 3600; break;
                case 'm': scale = 60; break;
                case 's': scale = 1; break;
                case 'd': scale = 86400; break;
                default: return false;
                }
                seconds += value * scale;
            }
            return true;
        }
        /// <summary>格式化为 h/m/s 紧凑文本。</summary>
        /// <param name="seconds">秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt64 seconds, String& output)
        {
            output.Clear();
            const UInt64 h = seconds / 3600; seconds %= 3600;
            const UInt64 m = seconds / 60; const UInt64 s = seconds % 60;
            auto appendNumber = [&output](UInt64 v)
            {
                char digits[20]; SizeType n = 0;
                do { digits[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0);
                while (n > 0) { output.PushBack(digits[--n]); }
            };
            if (h > 0) { appendNumber(h); output.PushBack('h'); }
            if (m > 0 || h > 0) { appendNumber(m); output.PushBack('m'); }
            appendNumber(s); output.PushBack('s');
            return output.Length();
        }
        /// <summary>四舍五入到分钟。</summary>
        /// <param name="seconds">秒数。</param>
        /// <returns>分钟数。</returns>
        [[nodiscard]] static UInt64 RoundToMinutes(UInt64 seconds) noexcept
        {
            return (seconds + 30) / 60;
        }
    };
}
#endif  // ASL_RUNTIME_DURATIONFORMATLITE_H
