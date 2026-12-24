// ASL/Formats/TtmlSubtitles.h
// TTML 字幕
#ifndef ASL_FORMATS_TTMLSUBTITLES_H
#define ASL_FORMATS_TTMLSUBTITLES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 TTML 字幕。</summary>
    struct TtmlCue
    {
        /// <summary>开始时间（begin 属性原文，如 00:00:01.000）。</summary>
        String Begin;
        /// <summary>结束时间（end 属性原文）。</summary>
        String End;
        /// <summary>字幕正文（已去掉首尾空白）。</summary>
        String Text;
    };

    /// <summary>TTML 字幕摘要。</summary>
    struct TtmlSubtitlesDocument
    {
        /// <summary>字幕列表。</summary>
        Collections::List<TtmlCue> Cues;
    };

    /// <summary>TTML 字幕解析器。</summary>
    /// <remarks>
    /// TTML 是 XML 方言，字幕段落写作 <c>&lt;p begin="..." end="..."&gt;正文&lt;/p&gt;</c>。
    /// 这里只做字符串扫描：找到 &lt;p 后取到最近的 &gt; 之间的属性区，用双引号
    /// 取 begin 与 end 的属性值，正文取到最近的 &lt;/p&gt;。不处理嵌套 span
    /// 与命名空间，也不解析时间表达式。
    /// </remarks>
    class TtmlSubtitles final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TtmlSubtitles() = delete;
        /// <summary>解析 TTML 文本中的字幕段落。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>字幕条数。</returns>
        static SizeType Parse(StringView text, TtmlSubtitlesDocument& document)
        {
            TtmlSubtitlesDocument result;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType open = text.IndexOf(StringView("<p"), start);
                if (open == StringView::NPos) { break; }
                const SizeType gt = text.IndexOf('>', open);
                if (gt == StringView::NPos) { break; }
                const SizeType close = text.IndexOf(StringView("</p>"), gt);
                if (close == StringView::NPos) { break; }
                const StringView tag = text.SubView(open, gt - open);
                TtmlCue cue;
                cue.Begin = Attribute(tag, StringView("begin"));
                cue.End = Attribute(tag, StringView("end"));
                cue.Text = String(text.SubView(gt + 1, close - gt - 1).Trim());
                result.Cues.PushBack(std::move(cue));
                start = close + 4;
            }
            document = std::move(result);
            return document.Cues.Count();
        }
        /// <summary>粗略判断文本是否为 TTML。</summary>
        /// <param name="text">文档全文。</param>
        /// <returns>含有 &lt;tt 根元素返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("<tt"));
        }
    private:
        /// <summary>在属性区里取双引号包裹的属性值。</summary>
        /// <param name="tag">属性区文本。</param>
        /// <param name="name">属性名。</param>
        /// <returns>属性值；缺失返回空串。</returns>
        static String Attribute(StringView tag, StringView name)
        {
            const SizeType pos = tag.IndexOf(name);
            if (pos == StringView::NPos) { return String(); }
            const SizeType quote = tag.IndexOf('"', pos + name.Length());
            if (quote == StringView::NPos) { return String(); }
            const SizeType close = tag.IndexOf('"', quote + 1);
            if (close == StringView::NPos) { return String(); }
            return String(tag.SubView(quote + 1, close - quote - 1));
        }
    };
}
#endif  // ASL_FORMATS_TTMLSUBTITLES_H
