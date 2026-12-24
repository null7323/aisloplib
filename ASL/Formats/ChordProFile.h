// ASL/Formats/ChordProFile.h
// ChordPro 和弦歌词文件
#ifndef ASL_FORMATS_CHORDPROFILE_H
#define ASL_FORMATS_CHORDPROFILE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ChordPro 文件摘要。</summary>
    struct ChordProFileDocument
    {
        /// <summary>{title:} 指令的值。</summary>
        String Title;
        /// <summary>{artist:} 指令的值。</summary>
        String Artist;
        /// <summary>{key:} 指令的值。</summary>
        String Key;
        /// <summary>识别到的指令个数（含未提取值的指令）。</summary>
        SizeType DirectiveCount = 0;
        /// <summary>和弦标注个数（方括号对）。</summary>
        SizeType ChordCount = 0;
    };

    /// <summary>ChordPro 文件解析器。</summary>
    /// <remarks>
    /// ChordPro 用花括号指令描述元数据（如 {title: 标题}、{artist: 演唱者}），
    /// 歌词行里用方括号内联和弦（如 [C]歌词）。指令名以冒号与值分隔，
    /// 冒号缺失的花括号块只计数不取值。本类只做单遍字符扫描，不处理转义。
    /// </remarks>
    class ChordProFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChordProFile() = delete;
        /// <summary>解析 ChordPro 文本。</summary>
        /// <param name="text">文件全文。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>识别到的指令个数。</returns>
        static SizeType Parse(StringView text, ChordProFileDocument& document)
        {
            ChordProFileDocument result;
            SizeType position = 0;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                const char current = text.Data()[position];
                if (current == '{')
                {
                    const SizeType close = text.IndexOf('}', position);
                    if (close == StringView::NPos) { break; }
                    const StringView body = text.SubView(position + 1, close - position - 1);
                    const SizeType colon = body.IndexOf(':');
                    ++result.DirectiveCount;
                    if (colon != StringView::NPos)
                    {
                        const StringView name = body.SubView(0, colon).Trim();
                        const String value(body.SubView(colon + 1).Trim());
                        if (name == StringView("title")) { result.Title = value; }
                        else if (name == StringView("artist")) { result.Artist = value; }
                        else if (name == StringView("key")) { result.Key = value; }
                    }
                    position = close + 1;
                    continue;
                }
                if (current == '[')
                {
                    const SizeType close = text.IndexOf(']', position);
                    if (close == StringView::NPos) { break; }
                    if (close > position + 1) { ++result.ChordCount; }
                    position = close + 1;
                    continue;
                }
                ++position;
            }
            document = std::move(result);
            return document.DirectiveCount;
        }
        /// <summary>判断是否含和弦标注。</summary>
        /// <param name="document">摘要。</param>
        /// <returns>和弦个数大于 0 返回 true。</returns>
        [[nodiscard]] static bool HasChords(const ChordProFileDocument& document) noexcept
        {
            return document.ChordCount > 0;
        }
        /// <summary>粗略判断是否为 ChordPro 文本。</summary>
        /// <param name="text">文件全文。</param>
        /// <returns>含花括号块或方括号和弦返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("{")) || text.Contains(StringView("["));
        }
    };
}
#endif  // ASL_FORMATS_CHORDPROFILE_H
