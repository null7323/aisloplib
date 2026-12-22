// ASL/Formats/EpubOpf.h
// EPUB 2/3 包文档（OPF）
#ifndef ASL_FORMATS_EPUBOPF_H
#define ASL_FORMATS_EPUBOPF_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>OPF 清单项。</summary>
    struct OpfItem
    {
        /// <summary>条目 ID。</summary>
        String Id;
        /// <summary>相对路径。</summary>
        String Href;
        /// <summary>媒体类型。</summary>
        String MediaType;
        /// <summary>属性串（如 cover-image）。</summary>
        String Properties;
    };

    /// <summary>OPF 包文档。</summary>
    struct EpubOpfDocument
    {
        /// <summary>package 版本。</summary>
        String Version;
        /// <summary>dc:title。</summary>
        String Title;
        /// <summary>dc:language。</summary>
        String Language;
        /// <summary>dc:identifier。</summary>
        String Identifier;
        /// <summary>清单项。</summary>
        Collections::List<OpfItem> Manifest;
        /// <summary>spine 引用的清单 ID 顺序。</summary>
        Collections::List<String> Spine;
    };

    /// <summary>OPF 解析器。</summary>
    class EpubOpf final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EpubOpf() = delete;
        /// <summary>解析 OPF 文本。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="document">输出文档。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, EpubOpfDocument& document, String* error = nullptr)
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
            if (!EqualsLocal(root.Name(), StringView("package")))
            {
                if (error != nullptr) { *error = String("根元素必须是 package"); }
                return false;
            }
            EpubOpfDocument parsed;
            String attribute;
            if (TryGetAttribute(root, StringView("version"), attribute)) { parsed.Version = attribute; }
            const Xml::Linq::XElement* metadata = FindChild(root, StringView("metadata"));
            if (metadata != nullptr)
            {
                parsed.Title = ChildText(*metadata, StringView("title"));
                parsed.Language = ChildText(*metadata, StringView("language"));
                parsed.Identifier = ChildText(*metadata, StringView("identifier"));
            }
            const Xml::Linq::XElement* manifest = FindChild(root, StringView("manifest"));
            if (manifest != nullptr)
            {
                const Collections::List<Xml::Linq::XElement>& items = manifest->Elements();
                for (SizeType index = 0; index < items.Count(); ++index)
                {
                    if (!EqualsLocal(items[index].Name(), StringView("item"))) { continue; }
                    OpfItem item;
                    if (TryGetAttribute(items[index], StringView("id"), attribute)) { item.Id = attribute; }
                    if (TryGetAttribute(items[index], StringView("href"), attribute)) { item.Href = attribute; }
                    if (TryGetAttribute(items[index], StringView("media-type"), attribute))
                    {
                        item.MediaType = attribute;
                    }
                    if (TryGetAttribute(items[index], StringView("properties"), attribute))
                    {
                        item.Properties = attribute;
                    }
                    parsed.Manifest.PushBack(std::move(item));
                }
            }
            const Xml::Linq::XElement* spine = FindChild(root, StringView("spine"));
            if (spine != nullptr)
            {
                const Collections::List<Xml::Linq::XElement>& references = spine->Elements();
                for (SizeType index = 0; index < references.Count(); ++index)
                {
                    if (!EqualsLocal(references[index].Name(), StringView("itemref"))) { continue; }
                    if (TryGetAttribute(references[index], StringView("idref"), attribute))
                    {
                        parsed.Spine.PushBack(attribute);
                    }
                }
            }
            document = std::move(parsed);
            return true;
        }
        /// <summary>按 ID 查找清单项。</summary>
        /// <param name="document">文档。</param>
        /// <param name="id">清单 ID。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const OpfItem* FindItem(const EpubOpfDocument& document, StringView id)
        {
            for (SizeType index = 0; index < document.Manifest.Count(); ++index)
            {
                if (document.Manifest[index].Id == String(id)) { return &document.Manifest[index]; }
            }
            return nullptr;
        }
        /// <summary>统计阅读顺序中缺失的清单引用数。</summary>
        /// <param name="document">文档。</param>
        /// <returns>缺失数量。</returns>
        [[nodiscard]] static SizeType MissingSpineItems(const EpubOpfDocument& document)
        {
            SizeType missing = 0;
            for (SizeType index = 0; index < document.Spine.Count(); ++index)
            {
                if (FindItem(document, StringView(document.Spine[index])) == nullptr) { ++missing; }
            }
            return missing;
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
        /// <summary>按本地名取属性。</summary>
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
    };
}
#endif  // ASL_FORMATS_EPUBOPF_H
