// ASL/Formats/CslJson.h
// CSL-JSON 参考文献 JSON 格式
#ifndef ASL_FORMATS_CSLJSON_H
#define ASL_FORMATS_CSLJSON_H
#include "../Core/Types.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CSL-JSON 摘要字段（取自数组首元素）。</summary>
    struct CslJsonInfo
    {
        /// <summary>标题（title）。</summary>
        String Title;
        /// <summary>DOI。</summary>
        String Doi;
        /// <summary>容器标题（container-title，通常是期刊名）。</summary>
        String ContainerTitle;
        /// <summary>第一作者姓氏（author[0].family）。</summary>
        String FirstAuthor;
        /// <summary>issued.date-parts 的首个年份；缺失为 0。</summary>
        Int32 Year = 0;
    };

    /// <summary>CSL-JSON 解析器。</summary>
    /// <remarks>
    /// CSL-JSON 的根必须是文献数组，本解析器只处理第一个元素。
    /// 年份藏在 issued → date-parts → [[2024,5,1]] 三层嵌套里。
    /// </remarks>
    class CslJson final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CslJson() = delete;

        /// <summary>解析 CSL-JSON 文本。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>根为对象数组且有首元素时返回 true。</returns>
        static bool Parse(StringView text, CslJsonInfo& info)
        {
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(String(text), document, {})) { return false; }
            const Serialization::JsonElement root = document.RootElement();
            if (!root.IsArray() || root.GetArrayLength() == 0) { return false; }
            const Serialization::JsonElement first = root[0];
            if (!first.IsObject()) { return false; }
            CslJsonInfo result;
            Serialization::JsonElement element;
            Serialization::JsonElement inner;
            if (first.TryGetProperty("title", element)) { result.Title = element.GetString(); }
            if (first.TryGetProperty("DOI", element)) { result.Doi = element.GetString(); }
            if (first.TryGetProperty("container-title", element))
            {
                result.ContainerTitle = element.GetString();
            }
            if (first.TryGetProperty("author", element) && element.IsArray()
                && element.GetArrayLength() > 0)
            {
                if (element[0].TryGetProperty("family", inner)) { result.FirstAuthor = inner.GetString(); }
            }
            if (first.TryGetProperty("issued", element)
                && element.TryGetProperty("date-parts", inner)
                && inner.IsArray() && inner.GetArrayLength() > 0)
            {
                const Serialization::JsonElement parts = inner[0];
                if (parts.IsArray() && parts.GetArrayLength() > 0)
                {
                    result.Year = parts[0].GetInt32();
                }
            }
            info = std::move(result);
            return true;
        }

        /// <summary>判断解析结果是否至少含标题或 DOI。</summary>
        /// <param name="info">摘要。</param>
        /// <returns>两者之一非空返回 true。</returns>
        [[nodiscard]] static bool IsUsable(const CslJsonInfo& info) noexcept
        {
            return !info.Title.IsEmpty() || !info.Doi.IsEmpty();
        }
    };
}
#endif  // ASL_FORMATS_CSLJSON_H
