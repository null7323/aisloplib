// ASL/Formats/WebvttSubtitles.h
// WebVTT 字幕
#ifndef ASL_FORMATS_WEBVTTSUBTITLES_H
#define ASL_FORMATS_WEBVTTSUBTITLES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 WebVTT 字幕。</summary>
    struct WebvttCue
    {
        /// <summary>可选的 cue 标识。</summary>
        String Identifier;
        /// <summary>起始时间戳。</summary>
        String Start;
        /// <summary>结束时间戳。</summary>
        String End;
        /// <summary>正文（多行以换行拼接）。</summary>
        String Text;
    };

    /// <summary>WebVTT 文件摘要。</summary>
    struct WebvttDocument
    {
        /// <summary>是否以 WEBVTT 头开始。</summary>
        bool HasHeader = false;
        /// <summary>字幕列表。</summary>
        Collections::List<WebvttCue> Cues;
    };

    /// <summary>WebVTT 字幕解析器。</summary>
    /// <remarks>
    /// cue 以含 "-->" 的行为界，时间戳分列两侧；其后直到空行为正文。
    /// 含 "-->" 的上一行若不是空行也不是时间轴，就是 cue 标识。
    /// NOTE/STYLE/REGION 块整块跳过，不计入字幕。
    /// </remarks>
    class WebvttSubtitles final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WebvttSubtitles() = delete;
        /// <summary>解析 WebVTT 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>字幕条数。</returns>
        static SizeType Parse(StringView text, WebvttDocument& document)
        {
            WebvttDocument result;
            const Collections::List<StringView> lines = text.Split('\n');
            if (lines.Count() > 0 &&
                lines[0].Trim().StartsWith(StringView("WEBVTT")))
            {
                result.HasHeader = true;
            }
            bool collecting = false;
            bool skipping = false;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.StartsWith(StringView("NOTE")) || line.StartsWith(StringView("STYLE")) ||
                    line.StartsWith(StringView("REGION")))
                {
                    skipping = true;
                    collecting = false;
                    continue;
                }
                if (line.IsEmpty())
                {
                    collecting = false;
                    skipping = false;
                    continue;
                }
                if (skipping) { continue; }
                const SizeType arrow = line.IndexOf(StringView("-->"));
                if (arrow != StringView::NPos)
                {
                    WebvttCue cue;
                    cue.Start = String(line.SubString(0, arrow).Trim());
                    StringView rest = line.SubString(arrow + 3).Trim();
                    const SizeType space = rest.IndexOf(' ');
                    cue.End = String(space == StringView::NPos ? rest : rest.SubString(0, space));
                    if (index > 0 && !result.Cues.IsEmpty() && collecting == false)
                    {
                        const StringView previous = lines[index - 1].Trim();
                        if (!previous.IsEmpty() && previous.IndexOf(StringView("-->")) ==
                                                     StringView::NPos)
                        {
                            cue.Identifier = String(previous);
                        }
                    }
                    result.Cues.PushBack(std::move(cue));
                    collecting = true;
                    continue;
                }
                if (collecting && !result.Cues.IsEmpty())
                {
                    String& target = result.Cues[result.Cues.Count() - 1].Text;
                    if (!target.IsEmpty()) { target.PushBack('\n'); }
                    target.Append(line);
                }
            }
            document = std::move(result);
            return document.Cues.Count();
        }
    };
}
#endif  // ASL_FORMATS_WEBVTTSUBTITLES_H
