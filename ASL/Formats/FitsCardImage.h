// ASL/Formats/FitsCardImage.h
// FITS 80 字节卡片（KEYWORD = value / comment）
#ifndef ASL_FORMATS_FITSCARDIMAGE_H
#define ASL_FORMATS_FITSCARDIMAGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>FITS 卡片字段。</summary>
    struct FitsCardImageInfo
    {
        /// <summary>最后一行的关键字（前 8 列）。</summary>
        String Keyword;
        /// <summary>等号后的值。</summary>
        String Value;
        /// <summary>斜杠后的注释。</summary>
        String Comment;
        /// <summary>扫描到的卡片总数。</summary>
        SizeType CardCount = 0;
    };

    /// <summary>FITS 卡片解析器。</summary>
    /// <remarks>
    /// 头部由若干固定 80 字节卡片组成：0 到 7 列是关键字，第 8 列是等号，
    /// 之后到斜杠是值，斜杠之后是注释。不带等号的卡片只计数不取值。
    /// </remarks>
    class FitsCardImage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FitsCardImage() = delete;
        /// <summary>逐卡片解析。</summary>
        /// <param name="data">头部字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段，保存最后一行。</param>
        /// <returns>卡片总数。</returns>
        static SizeType Parse(const char* data, SizeType length, FitsCardImageInfo& info)
        {
            FitsCardImageInfo result;
            if (data == nullptr)
            {
                info = result;
                return 0;
            }
            const SizeType cards = length / 80;
            for (SizeType index = 0; index < cards; ++index)
            {
                const StringView card(data + index * 80, 80);
                ++result.CardCount;
                if (card[8] != '=') { continue; }
                result.Keyword = String(card.SubView(0, 8).Trim());
                const StringView rest = card.SubView(9).Trim();
                const SizeType slash = rest.IndexOf('/');
                result.Value = CleanValue(slash == StringView::NPos ? rest : rest.SubView(0, slash));
                result.Comment = slash == StringView::NPos
                    ? String()
                    : String(rest.SubView(slash + 1).Trim());
            }
            info = std::move(result);
            return info.CardCount;
        }
        /// <summary>去掉值两侧空白与单引号。</summary>
        /// <param name="text">值文本。</param>
        /// <returns>干净的值。</returns>
        static String CleanValue(StringView text)
        {
            StringView trimmed = text.Trim();
            if (trimmed.Length() >= 2 && trimmed[0] == '\'' && trimmed[trimmed.Length() - 1] == '\'')
            {
                trimmed = trimmed.SubView(1, trimmed.Length() - 2);
            }
            return String(trimmed);
        }
    };
}
#endif  // ASL_FORMATS_FITSCARDIMAGE_H
