// ASL/Formats/SbvSubtitles.h
// SBV 字幕
#ifndef ASL_FORMATS_SBVSUBTITLES_H
#define ASL_FORMATS_SBVSUBTITLES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SBV 字幕块。</summary>
    struct SbvCue
    {
        /// <summary>起始时间文本（0:00:01.000）。</summary>
        String Start;
        /// <summary>结束时间文本。</summary>
        String End;
        /// <summary>字幕文本（多行以 \n 连接）。</summary>
        String Text;
    };

    /// <summary>SBV 解析器。</summary>
    class SbvSubtitles final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SbvSubtitles() = delete;
        /// <summary>解析 SBV 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="cues">输出字幕（先清空）。</param>
        /// <returns>字幕条数。</returns>
        static SizeType Parse(StringView text, Collections::List<SbvCue>& cues)
        {
            cues.Clear();
            cues.Reserve(text.Length());
            SbvCue current;
            bool hasCurrent = false;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                // 只消耗一个行终止符，空行必须作为字幕分隔符保留。
                if (index < text.Length())
                {
                    if (text.Data()[index] == '\r')
                    {
                        ++index;
                        if (index < text.Length() && text.Data()[index] == '\n') { ++index; }
                    }
                    else if (text.Data()[index] == '\n')
                    {
                        ++index;
                    }
                }
                const StringView trimmed = line.Trim();
                if (trimmed.Length() == 0)
                {
                    if (hasCurrent)
                    {
                        cues.PushBack(std::move(current));
                        current = SbvCue();
                        hasCurrent = false;
                    }
                    continue;
                }
                const SizeType comma = trimmed.IndexOf(StringView(","));
                if (comma != InvalidIndex && trimmed.IndexOf(StringView(":")) != InvalidIndex
                    && !hasCurrent)
                {
                    current.Start = trimmed.SubString(0, comma).Trim().ToString();
                    current.End = trimmed.SubString(comma + 1).Trim().ToString();
                    hasCurrent = true;
                    continue;
                }
                if (!hasCurrent) { continue; }
                if (!current.Text.IsEmpty()) { current.Text.Append(StringView("\n")); }
                current.Text.Append(trimmed);
            }
            if (hasCurrent) { cues.PushBack(std::move(current)); }
            return cues.Count();
        }
    };
}
#endif  // ASL_FORMATS_SBVSUBTITLES_H
