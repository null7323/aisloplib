// ASL/Formats/MusicXmlScore.h
// MusicXML 乐谱摘要
#ifndef ASL_FORMATS_MUSICXMLSCORE_H
#define ASL_FORMATS_MUSICXMLSCORE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MusicXML 乐谱摘要。</summary>
    struct MusicXmlScoreInfo
    {
        /// <summary>作品标题（work-title 元素文本）。</summary>
        String Title;
        /// <summary>小节数（measure 元素个数）。</summary>
        SizeType MeasureCount = 0;
        /// <summary>是否含 part-list 元素。</summary>
        bool HasPartList = false;
    };

    /// <summary>MusicXML 乐谱解析器。</summary>
    /// <remarks>
    /// MusicXML 的根元素是 score-partwise（分谱）或 score-timewise（按时值）。
    /// 本类只统计 measure 元素个数、取 work-title 的文本作为标题，
    /// 并检查是否出现 part-list。单个声部内部的音符、时值与连线都不解析。
    /// </remarks>
    class MusicXmlScore final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MusicXmlScore() = delete;
        /// <summary>解析乐谱摘要。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>根元素匹配返回 true。</returns>
        static bool Parse(StringView text, MusicXmlScoreInfo& info)
        {
            if (!IsValid(text)) { return false; }
            MusicXmlScoreInfo result;
            result.Title = ElementText(text, StringView("<work-title>"), StringView("</work-title>"));
            result.MeasureCount = CountTag(text, StringView("<measure"));
            result.HasPartList = text.Contains(StringView("<part-list"));
            info = std::move(result);
            return true;
        }
        /// <summary>粗略判断是否为 MusicXML。</summary>
        /// <param name="text">文档全文。</param>
        /// <returns>含 score-partwise 或 score-timewise 返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("<score-partwise")) || text.Contains(StringView("<score-timewise"));
        }
        /// <summary>统计小节个数。</summary>
        /// <param name="text">文档全文。</param>
        /// <returns>measure 元素个数。</returns>
        [[nodiscard]] static SizeType CountMeasures(StringView text) noexcept
        {
            return CountTag(text, StringView("<measure"));
        }
    private:
        /// <summary>取元素文本。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="open">开始标签。</param>
        /// <param name="close">结束标签。</param>
        /// <returns>文本；缺失返回空串。</returns>
        static String ElementText(StringView text, StringView open, StringView close)
        {
            const SizeType start = text.IndexOf(open);
            if (start == StringView::NPos) { return String(); }
            const SizeType contentStart = start + open.Length();
            const SizeType end = text.IndexOf(close, contentStart);
            if (end == StringView::NPos) { return String(); }
            return String(text.SubView(contentStart, end - contentStart).Trim());
        }
        /// <summary>统计标签出现次数。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="tag">标签前缀。</param>
        /// <returns>出现次数。</returns>
        static SizeType CountTag(StringView text, StringView tag) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType found = text.IndexOf(tag, start);
                if (found == StringView::NPos) { break; }
                ++count;
                start = found + tag.Length();
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_MUSICXMLSCORE_H
