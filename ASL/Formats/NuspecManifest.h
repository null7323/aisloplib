// ASL/Formats/NuspecManifest.h
// NuGet .nuspec 清单
#ifndef ASL_FORMATS_NUSPECMANIFEST_H
#define ASL_FORMATS_NUSPECMANIFEST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>NuGet 依赖。</summary>
    struct NuspecDependency
    {
        /// <summary>依赖 ID。</summary>
        String Id;
        /// <summary>版本范围。</summary>
        String Version;
    };

    /// <summary>.nuspec 摘要。</summary>
    struct NuspecManifest
    {
        /// <summary>包 ID。</summary>
        String Id;
        /// <summary>版本。</summary>
        String Version;
        /// <summary>作者。</summary>
        String Authors;
        /// <summary>描述。</summary>
        String Description;
        /// <summary>依赖列表。</summary>
        Collections::List<NuspecDependency> Dependencies;
    };

    /// <summary>.nuspec 解析器。</summary>
    class NuspecManifestParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NuspecManifestParser() = delete;
        /// <summary>解析 nuspec。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="manifest">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, NuspecManifest& manifest, String* error = nullptr)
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
            NuspecManifest result;
            const Xml::Linq::XElement* metadata = FindChild(root, StringView("metadata"));
            if (metadata == nullptr)
            {
                if (error != nullptr) { *error = String("缺少 metadata"); }
                return false;
            }
            result.Id = ChildText(*metadata, StringView("id"));
            result.Version = ChildText(*metadata, StringView("version"));
            result.Authors = ChildText(*metadata, StringView("authors"));
            result.Description = ChildText(*metadata, StringView("description"));
            const Xml::Linq::XElement* dependencies = FindChild(*metadata, StringView("dependencies"));
            if (dependencies != nullptr) { Collect(*dependencies, result.Dependencies); }
            manifest = std::move(result);
            return true;
        }
    private:
        /// <summary>收集依赖（支持分组）。</summary>
        /// <param name="element">dependencies 或其子分组。</param>
        /// <param name="dependencies">输出依赖。</param>
        static void Collect(const Xml::Linq::XElement& element,
                            Collections::List<NuspecDependency>& dependencies)
        {
            const Collections::List<Xml::Linq::XElement>& children = element.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (EqualsLocal(children[index].Name(), StringView("group")))
                {
                    Collect(children[index], dependencies);
                    continue;
                }
                if (!EqualsLocal(children[index].Name(), StringView("dependency"))) { continue; }
                NuspecDependency dependency;
                String attribute;
                if (TryGetAttribute(children[index], StringView("id"), attribute))
                {
                    dependency.Id = attribute;
                }
                if (TryGetAttribute(children[index], StringView("version"), attribute))
                {
                    dependency.Version = attribute;
                }
                if (!dependency.Id.IsEmpty()) { dependencies.PushBack(std::move(dependency)); }
            }
        }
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
#endif  // ASL_FORMATS_NUSPECMANIFEST_H
