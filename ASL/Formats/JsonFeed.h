// ASL/Formats/JsonFeed.h
// JSON Feed 1.1
#ifndef ASL_FORMATS_JSONFEED_H
#define ASL_FORMATS_JSONFEED_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JSON Feed 条目。</summary>
    struct JsonFeedItem
    {
        /// <summary>条目 ID。</summary>
        String Id;
        /// <summary>标题。</summary>
        String Title;
        /// <summary>链接。</summary>
        String Url;
        /// <summary>内容摘要。</summary>
        String Summary;
    };

    /// <summary>JSON Feed 文档。</summary>
    struct JsonFeedDocument
    {
        /// <summary>版本（如 https://jsonfeed.org/version/1.1）。</summary>
        String Version;
        /// <summary>标题。</summary>
        String Title;
        /// <summary>站点主页。</summary>
        String HomePageUrl;
        /// <summary>订阅源地址。</summary>
        String FeedUrl;
        /// <summary>条目列表。</summary>
        Collections::List<JsonFeedItem> Items;
    };

    /// <summary>JSON Feed 解析器。</summary>
    class JsonFeed final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonFeed() = delete;
        /// <summary>解析 JSON Feed。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="document">输出文档。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, JsonFeedDocument& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument parsed;
            if (!Serialization::JsonDocument::TryParse(String(text), parsed, {}, error))
            {
                return false;
            }
            const Serialization::JsonElement root = parsed.RootElement();
            if (!root.IsObject())
            {
                if (error != nullptr) { *error = String("根必须是对象"); }
                return false;
            }
            JsonFeedDocument result;
            Serialization::JsonElement element;
            if (root.TryGetProperty("version", element)) { result.Version = element.GetString(); }
            if (root.TryGetProperty("title", element)) { result.Title = element.GetString(); }
            if (root.TryGetProperty("home_page_url", element))
            {
                result.HomePageUrl = element.GetString();
            }
            if (root.TryGetProperty("feed_url", element)) { result.FeedUrl = element.GetString(); }
            if (root.TryGetProperty("items", element) && element.IsArray())
            {
                const Collections::List<Serialization::JsonElement> items = element.EnumerateArray();
                for (SizeType index = 0; index < items.Count(); ++index)
                {
                    JsonFeedItem item;
                    ReadString(items[index], "id", item.Id);
                    ReadString(items[index], "title", item.Title);
                    ReadString(items[index], "url", item.Url);
                    ReadString(items[index], "summary", item.Summary);
                    result.Items.PushBack(std::move(item));
                }
            }
            document = std::move(result);
            return true;
        }
        /// <summary>统计条目数。</summary>
        /// <param name="document">文档。</param>
        /// <returns>条目数。</returns>
        [[nodiscard]] static SizeType ItemCount(const JsonFeedDocument& document) noexcept
        {
            return document.Items.Count();
        }
        /// <summary>按 ID 查找条目。</summary>
        /// <param name="document">文档。</param>
        /// <param name="id">条目 ID。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const JsonFeedItem* FindItem(const JsonFeedDocument& document,
                                                          StringView id)
        {
            for (SizeType index = 0; index < document.Items.Count(); ++index)
            {
                if (document.Items[index].Id == String(id)) { return &document.Items[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>读取字符串属性。</summary>
        /// <param name="element">对象元素。</param>
        /// <param name="name">属性名。</param>
        /// <param name="target">输出。</param>
        static void ReadString(const Serialization::JsonElement& element, const char* name,
                               String& target)
        {
            Serialization::JsonElement value;
            if (element.TryGetProperty(name, value) && value.IsString())
            {
                target = value.GetString();
            }
        }
    };
}
#endif  // ASL_FORMATS_JSONFEED_H
