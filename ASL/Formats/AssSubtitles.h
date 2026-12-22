// ASL/Formats/AssSubtitles.h
// ASS/SSA 字幕脚本
#ifndef ASL_FORMATS_ASSSUBTITLES_H
#define ASL_FORMATS_ASSSUBTITLES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 ASS 字幕事件。</summary>
    struct AssCue
    {
        /// <summary>起始时间（原始文本，如 0:00:01.00）。</summary>
        String Start;
        /// <summary>结束时间。</summary>
        String End;
        /// <summary>样式名。</summary>
        String Style;
        /// <summary>字幕正文（可能含 \N 换行标记）。</summary>
        String Text;
    };

    /// <summary>ASS 字幕脚本摘要。</summary>
    struct AssScript
    {
        /// <summary>脚本宽度（PlayResX）。</summary>
        UInt32 PlayResX = 0;
        /// <summary>脚本高度（PlayResY）。</summary>
        UInt32 PlayResY = 0;
        /// <summary>事件列表。</summary>
        Collections::List<AssCue> Cues;
    };

    /// <summary>ASS/SSA 字幕解析器。</summary>
    /// <remarks>
    /// 只处理 [Script Info] 的分辨率与 [Events] 的 Dialogue 行。
    /// Dialogue 固定十段，正文本身可能含逗号，因此按"前九段依次切分、
    /// 剩余全部作为正文"的方式切，避免把台词里的逗号也当分隔符。
    /// </remarks>
    class AssSubtitles final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AssSubtitles() = delete;
        /// <summary>解析 ASS 脚本。</summary>
        /// <param name="text">脚本文本。</param>
        /// <param name="script">输出摘要。</param>
        /// <returns>解析出的事件条数。</returns>
        static SizeType Parse(StringView text, AssScript& script)
        {
            AssScript result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.StartsWith(StringView("PlayResX:")))
                {
                    result.PlayResX = static_cast<UInt32>(ParseUInt(line.SubString(9)));
                }
                else if (line.StartsWith(StringView("PlayResY:")))
                {
                    result.PlayResY = static_cast<UInt32>(ParseUInt(line.SubString(9)));
                }
                else if (line.StartsWith(StringView("Dialogue:")))
                {
                    AssCue cue;
                    if (SplitDialogue(line.SubString(9), cue))
                    {
                        result.Cues.PushBack(std::move(cue));
                    }
                }
            }
            script = std::move(result);
            return script.Cues.Count();
        }
        /// <summary>按样式名统计事件条数。</summary>
        /// <param name="script">脚本摘要。</param>
        /// <param name="style">样式名。</param>
        /// <returns>条数。</returns>
        [[nodiscard]] static SizeType CountByStyle(const AssScript& script, StringView style)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < script.Cues.Count(); ++index)
            {
                total += script.Cues[index].Style == String(style) ? 1u : 0u;
            }
            return total;
        }
    private:
        /// <summary>把 Dialogue 行切成事件。</summary>
        /// <param name="body">冒号之后的文本。</param>
        /// <param name="cue">输出事件。</param>
        /// <returns>字段数足够返回 true。</returns>
        static bool SplitDialogue(StringView body, AssCue& cue)
        {
            StringView fields[10];
            SizeType count = 0;
            SizeType start = 0;
            for (SizeType index = 0; index <= body.Length() && count < 9; ++index)
            {
                if (index == body.Length() || body.Data()[index] == ',')
                {
                    fields[count] = body.SubString(start, index - start).Trim();
                    ++count;
                    start = index + 1;
                }
            }
            if (count < 9) { return false; }
            cue.Start = String(fields[1]);
            cue.End = String(fields[2]);
            cue.Style = String(fields[3]);
            cue.Text = String(body.SubString(start).Trim());
            return true;
        }
        /// <summary>解析无符号整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值。</returns>
        static UInt64 ParseUInt(StringView text) noexcept
        {
            UInt64 value = 0;
            const StringView trimmed = text.Trim();
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char ch = trimmed.Data()[index];
                if (ch < '0' || ch > '9') { continue; }
                value = value * 10 + static_cast<UInt64>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_ASSSUBTITLES_H
