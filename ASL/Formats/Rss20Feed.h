// ASL/Formats/Rss20Feed.h
// RSS 2.0 订阅源
#ifndef ASL_FORMATS_RSS20FEED_H
#define ASL_FORMATS_RSS20FEED_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>RSS 条目。</summary>
    struct RssItem
    {
        /// <summary>标题。</summary>
        String Title;
        /// <summary>链接。</summary>
        String Link;
        /// <summary>GUID（去重键）。</summary>
        String Guid;
        /// <summary>发布时间（RFC 822 文本）。</summary>
        String PubDate;
        /// <summary>描述。</summary>
        String Description;
    };

    /// <summary>RSS 2.0 频道文档。</summary>
    struct Rss20Document
    {
        /// <summary>频道标题。</summary>
        String Title;
        /// <summary>频道链接。</summary>
        String Link;
        /// <summary>频道描述。</summary>
        String Description;
        /// <summary>语言。</summary>
        String Language;
        /// <summary>条目列表。</summary>
        Collections::List<RssItem> Items;
    };

    /// <summary>RSS 2.0 解析器。</summary>
    class Rss20Feed final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Rss20Feed() = delete;
        /// <summary>解析 RSS 文档。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="document">输出文档。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Rss20Document& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Xml::Linq::XElement root;
            try
            {
                root = Xml::Linq::XElement::Parse(String(text));
            }
            catch (...)
            {
                if (error != nullptr) { *error = String("XML 解析失败"); }
                return false;
            }
            if (!EqualsLocal(root.Name(), StringView("rss")))
            {
                if (error != nullptr) { *error = String("根元素必须是 rss"); }
                return false;
            }
            const Xml::Linq::XElement* channel = FindChild(root, StringView("channel"));
            if (channel == nullptr)
            {
                if (error != nullptr) { *error = String("缺少 channel"); }
                return false;
            }
            Rss20Document parsed;
            parsed.Title = ChildText(*channel, StringView("title"));
            parsed.Link = ChildText(*channel, StringView("link"));
            parsed.Description = ChildText(*channel, StringView("description"));
            parsed.Language = ChildText(*channel, StringView("language"));
            const Collections::List<Xml::Linq::XElement>& children = channel->Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (!EqualsLocal(children[index].Name(), StringView("item"))) { continue; }
                RssItem item;
                item.Title = ChildText(children[index], StringView("title"));
                item.Link = ChildText(children[index], StringView("link"));
                item.Guid = ChildText(children[index], StringView("guid"));
                item.PubDate = ChildText(children[index], StringView("pubDate"));
                item.Description = ChildText(children[index], StringView("description"));
                parsed.Items.PushBack(std::move(item));
            }
            document = std::move(parsed);
            return true;
        }
        /// <summary>统计条目数。</summary>
        /// <param name="document">文档。</param>
        /// <returns>条目数。</returns>
        [[nodiscard]] static SizeType ItemCount(const Rss20Document& document) noexcept
        {
            return document.Items.Count();
        }
    private:
        /// <summary>比较本地名（大小写不敏感）。</summary>
        /// <param name="name">元素名。</param>
        /// <param name="local">期望本地名。</param>
        /// <returns>一致返回 true。</returns>
        static bool EqualsLocal(const Xml::Linq::XName& name, StringView local)
        {
            String text = name.LocalName();
            if (text.Length() != local.Length()) { return false; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                char left = text[index];
                char right = local.Data()[index];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left - 'A' + 'a'); }
                if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right - 'A' + 'a'); }
                if (left != right) { return false; }
            }
            return true;
        }
        /// <summary>按本地名查找子元素。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="local">本地名。</param>
        /// <returns>子元素指针；不存在返回 nullptr。</returns>
        static const Xml::Linq::XElement* FindChild(const Xml::Linq::XElement& parent,
                                                    StringView local)
        {
            const Collections::List<Xml::Linq::XElement>& children = parent.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (EqualsLocal(children[index].Name(), local)) { return &children[index]; }
            }
            return nullptr;
        }
        /// <summary>取子元素文本。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="local">本地名。</param>
        /// <returns>文本（不存在返回空串）。</returns>
        static String ChildText(const Xml::Linq::XElement& parent, StringView local)
        {
            const Xml::Linq::XElement* child = FindChild(parent, local);
            return child == nullptr ? String() : child->Value();
        }
    };
}
#endif  // ASL_FORMATS_RSS20FEED_H
