// ASL/Formats/AtomFeed.h
// Atom 1.0 订阅源
#ifndef ASL_FORMATS_ATOMFEED_H
#define ASL_FORMATS_ATOMFEED_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>Atom 条目。</summary>
    struct AtomEntry
    {
        /// <summary>条目标题。</summary>
        String Title;
        /// <summary>条目 ID。</summary>
        String Id;
        /// <summary>备用链接（rel 缺省或 alternate）。</summary>
        String Link;
        /// <summary>更新时间。</summary>
        String Updated;
        /// <summary>摘要。</summary>
        String Summary;
    };

    /// <summary>Atom 1.0 订阅源文档。</summary>
    struct AtomFeedDocument
    {
        /// <summary>feed 标题。</summary>
        String Title;
        /// <summary>feed ID。</summary>
        String Id;
        /// <summary>feed 更新时间。</summary>
        String Updated;
        /// <summary>条目列表。</summary>
        Collections::List<AtomEntry> Entries;
    };

    /// <summary>Atom 1.0 解析器。</summary>
    class AtomFeed final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AtomFeed() = delete;
        /// <summary>解析 Atom 文档。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="document">输出文档。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, AtomFeedDocument& document, String* error = nullptr)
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
            if (!EqualsLocal(root.Name(), StringView("feed")))
            {
                if (error != nullptr) { *error = String("根元素必须是 feed"); }
                return false;
            }
            AtomFeedDocument parsed;
            parsed.Title = ChildText(root, StringView("title"));
            parsed.Id = ChildText(root, StringView("id"));
            parsed.Updated = ChildText(root, StringView("updated"));
            const Collections::List<Xml::Linq::XElement>& children = root.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (!EqualsLocal(children[index].Name(), StringView("entry"))) { continue; }
                AtomEntry entry;
                entry.Title = ChildText(children[index], StringView("title"));
                entry.Id = ChildText(children[index], StringView("id"));
                entry.Updated = ChildText(children[index], StringView("updated"));
                entry.Summary = ChildText(children[index], StringView("summary"));
                entry.Link = LinkHref(children[index]);
                parsed.Entries.PushBack(std::move(entry));
            }
            document = std::move(parsed);
            return true;
        }
        /// <summary>生成最短合法 Atom 文档。</summary>
        /// <param name="document">文档。</param>
        /// <returns>XML 文本。</returns>
        static String Write(const AtomFeedDocument& document)
        {
            String text;
            text.Append(StringView("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"));
            text.Append(StringView("<feed xmlns=\"http://www.w3.org/2005/Atom\">\n"));
            AppendElement(text, StringView("title"), document.Title);
            AppendElement(text, StringView("id"), document.Id);
            AppendElement(text, StringView("updated"), document.Updated);
            for (SizeType index = 0; index < document.Entries.Count(); ++index)
            {
                const AtomEntry& entry = document.Entries[index];
                text.Append(StringView("  <entry>\n"));
                AppendElement(text, StringView("title"), entry.Title);
                AppendElement(text, StringView("id"), entry.Id);
                if (!entry.Link.IsEmpty())
                {
                    text.Append(StringView("    <link href=\""));
                    text.Append(Escape(entry.Link));
                    text.Append(StringView("\"/>\n"));
                }
                AppendElement(text, StringView("updated"), entry.Updated);
                AppendElement(text, StringView("summary"), entry.Summary);
                text.Append(StringView("  </entry>\n"));
            }
            text.Append(StringView("</feed>\n"));
            return text;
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
        /// <summary>取 entry 中 rel 为 alternate 或缺省的链接。</summary>
        /// <param name="entry">条目元素。</param>
        /// <returns>href；不存在返回空串。</returns>
        static String LinkHref(const Xml::Linq::XElement& entry)
        {
            const Collections::List<Xml::Linq::XElement>& children = entry.Elements();
            String fallback;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (!EqualsLocal(children[index].Name(), StringView("link"))) { continue; }
                const Collections::List<Xml::Linq::XAttribute>& attributes = children[index].Attributes();
                String href;
                String rel;
                for (SizeType a = 0; a < attributes.Count(); ++a)
                {
                    if (EqualsLocal(attributes[a].Name(), StringView("href")))
                    {
                        href = attributes[a].Value();
                    }
                    else if (EqualsLocal(attributes[a].Name(), StringView("rel")))
                    {
                        rel = attributes[a].Value();
                    }
                }
                if (href.IsEmpty()) { continue; }
                if (rel.IsEmpty() || rel == String("alternate")) { return href; }
                if (fallback.IsEmpty()) { fallback = href; }
            }
            return fallback;
        }
        /// <summary>追加带转义的简单元素。</summary>
        /// <param name="text">输出文本。</param>
        /// <param name="name">元素名。</param>
        /// <param name="value">元素文本。</param>
        static void AppendElement(String& text, StringView name, const String& value)
        {
            if (value.IsEmpty()) { return; }
            text.Append(StringView("  <"));
            text.Append(name);
            text.Append(StringView(">"));
            text.Append(Escape(value));
            text.Append(StringView("</"));
            text.Append(name);
            text.Append(StringView(">\n"));
        }
        /// <summary>XML 文本转义。</summary>
        /// <param name="value">原文。</param>
        /// <returns>转义文本。</returns>
        static String Escape(const String& value)
        {
            String result;
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                switch (value[index])
                {
                case '&': result.Append(StringView("&amp;")); break;
                case '<': result.Append(StringView("&lt;")); break;
                case '>': result.Append(StringView("&gt;")); break;
                case '"': result.Append(StringView("&quot;")); break;
                default: result.PushBack(value[index]); break;
                }
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_ATOMFEED_H
