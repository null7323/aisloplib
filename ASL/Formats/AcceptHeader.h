// ASL/Formats/AcceptHeader.h
// HTTP Accept 请求头
#ifndef ASL_FORMATS_ACCEPTHEADER_H
#define ASL_FORMATS_ACCEPTHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Accept 头字段。</summary>
    struct AcceptHeaderInfo
    {
        /// <summary>媒体类型列表（按出现顺序，已去参数）。</summary>
        Collections::List<String> MediaTypes;
        /// <summary>与 MediaTypes 一一对应的 q 值。</summary>
        Collections::List<Float64> Qualities;
        /// <summary>q 值最高的媒体类型。</summary>
        String Best;
        /// <summary>最高 q 值；没有候选时为 0。</summary>
        Float64 BestQuality = 0.0;
    };

    /// <summary>Accept 头解析器。</summary>
    /// <remarks>
    /// 头值形如 text/html;q=0.9, application/json。q 缺省视为 1.0，
    /// 解析时只累加整数部分与小数点后的十分位、百分位，够用且不引入浮点库。
    /// </remarks>
    class AcceptHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AcceptHeader() = delete;

        /// <summary>解析 Accept 头。</summary>
        /// <param name="header">头值。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解析出的媒体类型条数。</returns>
        static SizeType Parse(StringView header, AcceptHeaderInfo& info)
        {
            AcceptHeaderInfo result;
            SizeType count = 0;
            const Collections::List<StringView> items = header.Split(',');
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                const StringView item = items[index].Trim();
                if (item.IsEmpty()) { continue; }
                const SizeType semicolon = item.IndexOf(';');
                const StringView type = (semicolon == StringView::NPos
                    ? item : item.SubString(0, semicolon)).Trim();
                if (type.IsEmpty()) { continue; }
                const Float64 quality = QualityOf(item);
                result.MediaTypes.PushBack(String(type));
                result.Qualities.PushBack(quality);
                if (count == 0 || quality > result.BestQuality)
                {
                    result.BestQuality = quality;
                    result.Best = String(type);
                }
                ++count;
            }
            info = std::move(result);
            return count;
        }

        /// <summary>取单个候选的 q 值。</summary>
        /// <param name="item">形如 text/html;q=0.9 的候选。</param>
        /// <returns>q 值；缺省返回 1.0。</returns>
        static Float64 QualityOf(StringView item) noexcept
        {
            const SizeType semicolon = item.IndexOf(';');
            if (semicolon == StringView::NPos) { return 1.0; }
            const StringView parameters = item.SubString(semicolon + 1);
            const SizeType position = parameters.IndexOf(StringView("q="));
            if (position == StringView::NPos) { return 1.0; }
            const StringView text = parameters.SubString(position + 2).Trim();
            Float64 value = 0.0;
            Float64 scale = 0.1;
            bool afterPoint = false;
            bool any = false;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char ch = text.Data()[index];
                if (ch == '.') { afterPoint = true; continue; }
                if (ch < '0' || ch > '9') { break; }
                any = true;
                if (afterPoint)
                {
                    value += static_cast<Float64>(ch - '0') * scale;
                    scale *= 0.1;
                }
                else
                {
                    value = value * 10.0 + static_cast<Float64>(ch - '0');
                }
            }
            return any ? value : 1.0;
        }
    };
}
#endif  // ASL_FORMATS_ACCEPTHEADER_H
