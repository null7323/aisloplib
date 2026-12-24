// ============================================================================
//  ASL/Formats/Opml.h
//  OPML 2.0 大纲文件读写（订阅列表、笔记大纲、思维导图导出）。
//
//    * head 中保留 title/dateCreated/dateModified/ownerName/ownerEmail；
//    * body 下 outline 可任意嵌套，属性保留 text/title/type/xmlUrl/htmlUrl；
//    * 属性名按 ASCII 大小写不敏感匹配（兼容 xmlurl / xmlUrl 两种写法）；
//    * 结构非法（根不是 opml、缺少 body、XML 损坏）返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_OPML_H
#define ASL_FORMATS_OPML_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>一条 OPML 大纲条目。</summary>
    struct OpmlOutline
    {
        /// <summary>显示文本（text 属性）。</summary>
        String Text;
        /// <summary>标题（title 属性，可空）。</summary>
        String Title;
        /// <summary>类型（rss/link/include 等）。</summary>
        String Type;
        /// <summary>订阅地址（xmlUrl）。</summary>
        String XmlUrl;
        /// <summary>站点地址（htmlUrl）。</summary>
        String HtmlUrl;
        /// <summary>子条目。</summary>
        Collections::List<OpmlOutline> Children;

        /// <summary>递归统计条目总数（含自身）。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] Int32 Count() const
        {
            Int32 total = 1;
            const SizeType ChildrenCount = Children.Count();
            for (SizeType index = 0; index < ChildrenCount; ++index)
            {
                total += Children[index].Count();
            }
            return total;
        }
    };

    /// <summary>一份 OPML 文档。</summary>
    struct OpmlDocument
    {
        /// <summary>版本（默认 2.0）。</summary>
        String Version = String("2.0");
        /// <summary>标题。</summary>
        String Title;
        /// <summary>创建时间（原样保留）。</summary>
        String DateCreated;
        /// <summary>修改时间（原样保留）。</summary>
        String DateModified;
        /// <summary>所有者名称。</summary>
        String OwnerName;
        /// <summary>所有者邮箱。</summary>
        String OwnerEmail;
        /// <summary>顶层条目。</summary>
        Collections::List<OpmlOutline> Outlines;

        /// <summary>递归统计所有条目数量。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] Int32 OutlineCount() const
        {
            Int32 total = 0;
            const SizeType OutlinesCount = Outlines.Count();
            for (SizeType index = 0; index < OutlinesCount; ++index)
            {
                total += Outlines[index].Count();
            }
            return total;
        }
    };

    /// <summary>OPML 编解码器。</summary>
    class Opml final
    {
    public:
        /// <summary>解析 OPML 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, OpmlDocument& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Xml::Linq::XElement root;
            try
            {
                root = Xml::Linq::XElement::Parse(String(text));
            }
            catch (...)
            {
                SetError(error, "XML 解析失败");
                return false;
            }
            if (!EqualsLocal(root.Name(), StringView("opml")))
            {
                SetError(error, "根元素必须是 opml");
                return false;
            }
            OpmlDocument parsed;
            String attributeValue;
            if (TryGetAttribute(root, StringView("version"), attributeValue))
            {
                parsed.Version = attributeValue;
            }
            const Xml::Linq::XElement* head = FindChild(root, StringView("head"));
            if (head != nullptr)
            {
                parsed.Title = ChildText(*head, StringView("title"));
                parsed.DateCreated = ChildText(*head, StringView("dateCreated"));
                parsed.DateModified = ChildText(*head, StringView("dateModified"));
                parsed.OwnerName = ChildText(*head, StringView("ownerName"));
                parsed.OwnerEmail = ChildText(*head, StringView("ownerEmail"));
            }
            const Xml::Linq::XElement* body = FindChild(root, StringView("body"));
            if (body == nullptr)
            {
                SetError(error, "缺少 body");
                return false;
            }
            if (!ParseOutlines(*body, parsed.Outlines, error)) { return false; }
            document = std::move(parsed);
            return true;
        }

        /// <summary>生成 OPML 文本（含 XML 声明与缩进）。</summary>
        /// <param name="document">文档。</param>
        /// <returns>OPML 文本。</returns>
        static String Write(const OpmlDocument& document)
        {
            using Xml::Linq::XElement;
            using Xml::Linq::XName;
            XElement root(XName::Get(String("opml")));
            root.SetAttributeValue(String("version"),
                                   document.Version.IsEmpty() ? String("2.0")
                                                              : document.Version);
            XElement head(XName::Get(String("head")));
            if (!document.Title.IsEmpty())
            {
                head.Add(XElement(XName::Get(String("title")), document.Title));
            }
            if (!document.DateCreated.IsEmpty())
            {
                head.Add(XElement(XName::Get(String("dateCreated")), document.DateCreated));
            }
            if (!document.DateModified.IsEmpty())
            {
                head.Add(XElement(XName::Get(String("dateModified")), document.DateModified));
            }
            if (!document.OwnerName.IsEmpty())
            {
                head.Add(XElement(XName::Get(String("ownerName")), document.OwnerName));
            }
            if (!document.OwnerEmail.IsEmpty())
            {
                head.Add(XElement(XName::Get(String("ownerEmail")), document.OwnerEmail));
            }
            root.Add(head);
            XElement body(XName::Get(String("body")));
            for (SizeType index = 0; index < document.Outlines.Count(); ++index)
            {
                body.Add(OutlineToElement(document.Outlines[index]));
            }
            root.Add(body);
            String text("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
            text.Append(root.ToIndentedString());
            text.PushBack('\n');
            return text;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>比较本地名（忽略前缀与命名空间）。</summary>
        /// <param name="name">元素/属性名。</param>
        /// <param name="local">期望本地名（ASCII 大小写不敏感）。</param>
        /// <returns>一致返回 true。</returns>
        static bool EqualsLocal(const Xml::Linq::XName& name, StringView local)
        {
            String text = name.LocalName();
            const SizeType colon = text.LastIndexOf(':');
            const StringView candidate(colon == InvalidIndex
                                           ? StringView(text)
                                           : StringView(text.Data() + colon + 1,
                                                        text.Length() - colon - 1));
            return EqualsIgnoreCase(candidate, local);
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相等返回 true。</returns>
        static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left.Data()[index];
                char b = right.Data()[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

        /// <summary>按本地名查找第一个子元素。</summary>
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

        /// <summary>取子元素文本（不存在返回空串）。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="local">本地名。</param>
        /// <returns>文本。</returns>
        static String ChildText(const Xml::Linq::XElement& parent, StringView local)
        {
            const Xml::Linq::XElement* child = FindChild(parent, local);
            return child == nullptr ? String() : child->Value();
        }

        /// <summary>按本地名取属性值。</summary>
        /// <param name="element">元素。</param>
        /// <param name="local">本地名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在返回 true。</returns>
        static bool TryGetAttribute(const Xml::Linq::XElement& element, StringView local,
                                    String& value)
        {
            const Collections::List<Xml::Linq::XAttribute>& attributes = element.Attributes();
            for (SizeType index = 0; index < attributes.Count(); ++index)
            {
                if (EqualsLocal(attributes[index].Name(), local))
                {
                    value = attributes[index].Value();
                    return true;
                }
            }
            return false;
        }

        /// <summary>解析一组 outline 子元素。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="outlines">输出条目。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseOutlines(const Xml::Linq::XElement& parent,
                                  Collections::List<OpmlOutline>& outlines, String* error)
        {
            const Collections::List<Xml::Linq::XElement>& children = parent.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (!EqualsLocal(children[index].Name(), StringView("outline"))) { continue; }
                OpmlOutline outline;
                String value;
                if (TryGetAttribute(children[index], StringView("text"), value))
                {
                    outline.Text = value;
                }
                if (TryGetAttribute(children[index], StringView("title"), value))
                {
                    outline.Title = value;
                }
                if (TryGetAttribute(children[index], StringView("type"), value))
                {
                    outline.Type = value;
                }
                if (TryGetAttribute(children[index], StringView("xmlUrl"), value))
                {
                    outline.XmlUrl = value;
                }
                if (TryGetAttribute(children[index], StringView("htmlUrl"), value))
                {
                    outline.HtmlUrl = value;
                }
                if (!ParseOutlines(children[index], outline.Children, error)) { return false; }
                outlines.PushBack(std::move(outline));
            }
            (void)error;
            return true;
        }

        /// <summary>条目转元素（递归）。</summary>
        /// <param name="outline">条目。</param>
        /// <returns>元素。</returns>
        static Xml::Linq::XElement OutlineToElement(const OpmlOutline& outline)
        {
            using Xml::Linq::XElement;
            using Xml::Linq::XName;
            XElement element(XName::Get(String("outline")));
            element.SetAttributeValue(String("text"), outline.Text);
            if (!outline.Title.IsEmpty())
            {
                element.SetAttributeValue(String("title"), outline.Title);
            }
            if (!outline.Type.IsEmpty())
            {
                element.SetAttributeValue(String("type"), outline.Type);
            }
            if (!outline.XmlUrl.IsEmpty())
            {
                element.SetAttributeValue(String("xmlUrl"), outline.XmlUrl);
            }
            if (!outline.HtmlUrl.IsEmpty())
            {
                element.SetAttributeValue(String("htmlUrl"), outline.HtmlUrl);
            }
            for (SizeType index = 0; index < outline.Children.Count(); ++index)
            {
                element.Add(OutlineToElement(outline.Children[index]));
            }
            return element;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_OPML_H
