// ASL/Formats/EsriPrjText.h
// Esri .prj 投影文本的坐标系名称提取
#ifndef ASL_FORMATS_ESRIPRJTEXT_H
#define ASL_FORMATS_ESRIPRJTEXT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>.prj 文本的坐标系字段。</summary>
    struct EsriPrjFields
    {
        /// <summary>最外层坐标系名称（投影名或地理坐标系名）。</summary>
        String ProjectionName;
        /// <summary>内层地理坐标系名称。</summary>
        String GeographicName;
        /// <summary>最外层是否为 PROJCS（投影坐标系）。</summary>
        bool IsProjected = false;
    };

    /// <summary>Esri .prj 文本解析器。</summary>
    /// <remarks>
    /// .prj 用 WKT 描述坐标系，投影坐标系形如
    /// PROJCS["WGS 84 / UTM zone 33N",GEOGCS["WGS 84",...],...]，
    /// 地理坐标系则直接以 GEOGCS 开头。名称是方括号后的第一个字符串参数，
    /// 本解析器只取名称与坐标系层级，不解析投影参数。
    /// </remarks>
    class EsriPrjText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EsriPrjText() = delete;
        /// <summary>解析 .prj 文本。</summary>
        /// <param name="text">WKT 文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>以 PROJCS 或 GEOGCS 开头且能取到名称时返回 true。</returns>
        static bool Parse(StringView text, EsriPrjFields& fields)
        {
            const StringView trimmed = text.TrimStart();
            const bool projected = trimmed.StartsWith(StringView("PROJCS"));
            if (!projected && !trimmed.StartsWith(StringView("GEOGCS"))) { return false; }
            EsriPrjFields result;
            result.IsProjected = projected;
            result.ProjectionName = FirstQuoted(trimmed, 0);
            const SizeType geogcs = trimmed.IndexOf(StringView("GEOGCS"));
            if (geogcs != StringView::NPos) { result.GeographicName = FirstQuoted(trimmed, geogcs); }
            if (result.ProjectionName.IsEmpty()) { return false; }
            fields = std::move(result);
            return true;
        }
        /// <summary>取出指定位置之后的第一个带引号字符串。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="start">搜索起点。</param>
        /// <returns>引号内的内容；未找到成对引号时返回空串。</returns>
        [[nodiscard]] static String FirstQuoted(StringView text, SizeType start)
        {
            if (start >= text.Length()) { return String(); }
            const SizeType begin = text.IndexOf('"', start);
            if (begin == StringView::NPos) { return String(); }
            const SizeType end = text.IndexOf('"', begin + 1);
            if (end == StringView::NPos) { return String(); }
            return String(text.SubString(begin + 1, end - begin - 1));
        }
        /// <summary>快速判断文本是否为坐标系定义。</summary>
        /// <param name="text">WKT 文本。</param>
        /// <returns>含 PROJCS 或 GEOGCS 方括号结构时返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView text) noexcept
        {
            return text.Contains(StringView("PROJCS[")) || text.Contains(StringView("GEOGCS["));
        }
    };
}
#endif  // ASL_FORMATS_ESRIPRJTEXT_H
