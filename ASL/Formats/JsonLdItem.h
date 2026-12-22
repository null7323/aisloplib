// ASL/Formats/JsonLdItem.h
// JSON-LD 条目抽取
#ifndef ASL_FORMATS_JSONLDITEM_H
#define ASL_FORMATS_JSONLDITEM_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JSON-LD 条目摘要。</summary>
    struct JsonLdItem
    {
        /// <summary>@type（数组取第一项）。</summary>
        String Type;
        /// <summary>@id。</summary>
        String Id;
        /// <summary>name。</summary>
        String Name;
    };

    /// <summary>JSON-LD 条目抽取器。</summary>
    /// <remarks>
    /// 顶层可以是单个对象、对象数组，或带 "@graph" 的对象（常见于网页内嵌的
    /// schema.org 数据）。三者都按同一套字段规则抽取；@type 允许是字符串或
    /// 字符串数组，数组时取第一项，便于快速分类。
    /// </remarks>
    class JsonLdItemParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonLdItemParser() = delete;
        /// <summary>解析 JSON-LD 文本。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="items">输出条目列表（追加写入）。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>新增条目个数。</returns>
        static SizeType Parse(StringView text, Collections::List<JsonLdItem>& items,
                              String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(String(text), document, {}, error))
            {
                return 0;
            }
            const SizeType before = items.Count();
            const Serialization::JsonElement root = document.RootElement();
            if (root.IsArray())
            {
                const Collections::List<Serialization::JsonElement> array = root.EnumerateArray();
                for (SizeType index = 0; index < array.Count(); ++index)
                {
                    AppendItem(array[index], items);
                }
                return items.Count() - before;
            }
            if (root.IsObject())
            {
                Serialization::JsonElement graph;
                if (root.TryGetProperty("@graph", graph) && graph.IsArray())
                {
                    const Collections::List<Serialization::JsonElement> array =
                        graph.EnumerateArray();
                    for (SizeType index = 0; index < array.Count(); ++index)
                    {
                        AppendItem(array[index], items);
                    }
                    return items.Count() - before;
                }
                AppendItem(root, items);
            }
            return items.Count() - before;
        }
    private:
        /// <summary>从对象抽取一个条目。</summary>
        /// <param name="element">JSON 对象。</param>
        /// <param name="items">输出列表。</param>
        static void AppendItem(const Serialization::JsonElement& element,
                               Collections::List<JsonLdItem>& items)
        {
            if (!element.IsObject()) { return; }
            JsonLdItem item;
            Serialization::JsonElement value;
            if (element.TryGetProperty("@type", value))
            {
                if (value.IsString()) { item.Type = value.GetString(); }
                else if (value.IsArray())
                {
                    const Collections::List<Serialization::JsonElement> array =
                        value.EnumerateArray();
                    if (array.Count() > 0 && array[0].IsString())
                    {
                        item.Type = array[0].GetString();
                    }
                }
            }
            if (element.TryGetProperty("@id", value) && value.IsString())
            {
                item.Id = value.GetString();
            }
            if (element.TryGetProperty("name", value) && value.IsString())
            {
                item.Name = value.GetString();
            }
            if (item.Type.IsEmpty() && item.Id.IsEmpty() && item.Name.IsEmpty()) { return; }
            items.PushBack(std::move(item));
        }
    };
}
#endif  // ASL_FORMATS_JSONLDITEM_H
