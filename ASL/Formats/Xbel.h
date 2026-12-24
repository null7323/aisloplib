// ============================================================================
//  ASL/Formats/Xbel.h
//  XBEL 1.0 书签文件读写（XML Bookmark Exchange Language）。
//
//    * 节点三类：bookmark（href）、folder（可嵌套、folded）、separator；
//    * 每个节点可带 title/desc 与 added/modified 属性（原样保留）；
//    * 根元素必须是 xbel，未知子元素忽略，便于兼容扩展字段；
//    * XML 损坏或根元素不符时返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_XBEL_H
#define ASL_FORMATS_XBEL_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>XBEL 节点类型。</summary>
    enum class XbelNodeKind : UInt8
    {
        /// <summary>书签（带 href）。</summary>
        Bookmark = 0,
        /// <summary>文件夹（可含子节点）。</summary>
        Folder = 1,
        /// <summary>分隔线。</summary>
        Separator = 2
    };

    /// <summary>一个 XBEL 节点。</summary>
    struct XbelNode
    {
        /// <summary>节点类型。</summary>
        XbelNodeKind Kind = XbelNodeKind::Bookmark;
        /// <summary>可选 id。</summary>
        String Id;
        /// <summary>书签地址。</summary>
        String Href;
        /// <summary>标题。</summary>
        String Title;
        /// <summary>描述。</summary>
        String Description;
        /// <summary>添加时间（原样保留）。</summary>
        String Added;
        /// <summary>修改时间（原样保留）。</summary>
        String Modified;
        /// <summary>文件夹是否折叠。</summary>
        bool Folded = false;
        /// <summary>子节点（仅文件夹使用）。</summary>
        Collections::List<XbelNode> Children;

        /// <summary>递归统计节点数量（含自身）。</summary>
        /// <returns>节点数。</returns>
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

    /// <summary>一份 XBEL 文档。</summary>
    struct XbelDocument
    {
        /// <summary>版本（默认 1.0）。</summary>
        String Version = String("1.0");
        /// <summary>文档标题。</summary>
        String Title;
        /// <summary>文档描述。</summary>
        String Description;
        /// <summary>顶层节点。</summary>
        Collections::List<XbelNode> Nodes;

        /// <summary>递归统计书签数量。</summary>
        /// <returns>书签数。</returns>
        [[nodiscard]] Int32 BookmarkCount() const
        {
            Int32 total = 0;
            const SizeType NodesCount = Nodes.Count();
            for (SizeType index = 0; index < NodesCount; ++index)
            {
                total += CountBookmarks(Nodes[index]);
            }
            return total;
        }

    private:
        /// <summary>递归统计单个节点的书签数。</summary>
        /// <param name="node">节点。</param>
        /// <returns>书签数。</returns>
        static Int32 CountBookmarks(const XbelNode& node)
        {
            Int32 total = node.Kind == XbelNodeKind::Bookmark ? 1 : 0;
            for (SizeType index = 0; index < node.Children.Count(); ++index)
            {
                total += CountBookmarks(node.Children[index]);
            }
            return total;
        }
    };

    /// <summary>XBEL 编解码器。</summary>
    class Xbel final
    {
    public:
        /// <summary>解析 XBEL 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, XbelDocument& document, String* error = nullptr)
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
            if (!EqualsLocal(root.Name(), StringView("xbel")))
            {
                SetError(error, "根元素必须是 xbel");
                return false;
            }
            XbelDocument parsed;
            String value;
            if (TryGetAttribute(root, StringView("version"), value))
            {
                parsed.Version = value;
            }
            const Xml::Linq::XElement* title = FindChild(root, StringView("title"));
            if (title != nullptr) { parsed.Title = title->Value(); }
            const Xml::Linq::XElement* description = FindChild(root, StringView("desc"));
            if (description != nullptr) { parsed.Description = description->Value(); }
            if (!ParseNodes(root, parsed.Nodes, error)) { return false; }
            document = std::move(parsed);
            return true;
        }

        /// <summary>生成 XBEL 文本（含 XML 声明与缩进）。</summary>
        /// <param name="document">文档。</param>
        /// <returns>XBEL 文本。</returns>
        static String Write(const XbelDocument& document)
        {
            using Xml::Linq::XElement;
            using Xml::Linq::XName;
            XElement root(XName::Get(String("xbel")));
            root.SetAttributeValue(String("version"),
                                   document.Version.IsEmpty() ? String("1.0")
                                                              : document.Version);
            if (!document.Title.IsEmpty())
            {
                root.Add(XElement(XName::Get(String("title")), document.Title));
            }
            if (!document.Description.IsEmpty())
            {
                root.Add(XElement(XName::Get(String("desc")), document.Description));
            }
            for (SizeType index = 0; index < document.Nodes.Count(); ++index)
            {
                root.Add(NodeToElement(document.Nodes[index]));
            }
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
        /// <param name="local">期望本地名。</param>
        /// <returns>一致返回 true。</returns>
        static bool EqualsLocal(const Xml::Linq::XName& name, StringView local)
        {
            String text = name.LocalName();
            const SizeType colon = text.LastIndexOf(':');
            const StringView candidate(colon == InvalidIndex
                                           ? StringView(text)
                                           : StringView(text.Data() + colon + 1,
                                                        text.Length() - colon - 1));
            return candidate == local;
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

        /// <summary>解析父元素下的节点（递归）。</summary>
        /// <param name="parent">父元素。</param>
        /// <param name="nodes">输出节点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseNodes(const Xml::Linq::XElement& parent,
                               Collections::List<XbelNode>& nodes, String* error)
        {
            const Collections::List<Xml::Linq::XElement>& children = parent.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const Xml::Linq::XElement& child = children[index];
                XbelNode node;
                if (EqualsLocal(child.Name(), StringView("bookmark")))
                {
                    node.Kind = XbelNodeKind::Bookmark;
                }
                else if (EqualsLocal(child.Name(), StringView("folder")))
                {
                    node.Kind = XbelNodeKind::Folder;
                }
                else if (EqualsLocal(child.Name(), StringView("separator")))
                {
                    node.Kind = XbelNodeKind::Separator;
                }
                else
                {
                    continue;   // 未知元素忽略，兼容扩展
                }
                String value;
                if (TryGetAttribute(child, StringView("id"), value)) { node.Id = value; }
                if (TryGetAttribute(child, StringView("href"), value)) { node.Href = value; }
                if (TryGetAttribute(child, StringView("added"), value)) { node.Added = value; }
                if (TryGetAttribute(child, StringView("modified"), value))
                {
                    node.Modified = value;
                }
                if (TryGetAttribute(child, StringView("folded"), value))
                {
                    node.Folded = value == StringView("yes") || value == StringView("true") ||
                                  value == StringView("1");
                }
                const Xml::Linq::XElement* title = FindChild(child, StringView("title"));
                if (title != nullptr) { node.Title = title->Value(); }
                const Xml::Linq::XElement* description =
                    FindChild(child, StringView("desc"));
                if (description != nullptr) { node.Description = description->Value(); }
                if (node.Kind == XbelNodeKind::Folder)
                {
                    if (!ParseNodes(child, node.Children, error)) { return false; }
                }
                nodes.PushBack(std::move(node));
            }
            (void)error;
            return true;
        }

        /// <summary>节点转元素（递归）。</summary>
        /// <param name="node">节点。</param>
        /// <returns>元素。</returns>
        static Xml::Linq::XElement NodeToElement(const XbelNode& node)
        {
            using Xml::Linq::XElement;
            using Xml::Linq::XName;
            const String tag = node.Kind == XbelNodeKind::Bookmark
                                   ? String("bookmark")
                                   : (node.Kind == XbelNodeKind::Folder ? String("folder")
                                                                        : String("separator"));
            XElement element(XName::Get(tag));
            if (!node.Id.IsEmpty()) { element.SetAttributeValue(String("id"), node.Id); }
            if (!node.Href.IsEmpty())
            {
                element.SetAttributeValue(String("href"), node.Href);
            }
            if (!node.Added.IsEmpty())
            {
                element.SetAttributeValue(String("added"), node.Added);
            }
            if (!node.Modified.IsEmpty())
            {
                element.SetAttributeValue(String("modified"), node.Modified);
            }
            if (node.Kind == XbelNodeKind::Folder)
            {
                element.SetAttributeValue(String("folded"),
                                          node.Folded ? String("yes") : String("no"));
            }
            if (!node.Title.IsEmpty())
            {
                element.Add(XElement(XName::Get(String("title")), node.Title));
            }
            if (!node.Description.IsEmpty())
            {
                element.Add(XElement(XName::Get(String("desc")), node.Description));
            }
            for (SizeType index = 0; index < node.Children.Count(); ++index)
            {
                element.Add(NodeToElement(node.Children[index]));
            }
            return element;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_XBEL_H
