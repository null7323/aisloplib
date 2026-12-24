// ASL/Formats/VcxprojFile.h
// MSBuild 工程（.vcxproj / .csproj）要素
#ifndef ASL_FORMATS_VCXPROJFILE_H
#define ASL_FORMATS_VCXPROJFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>工程文件摘要。</summary>
    struct VcxprojInfo
    {
        /// <summary>RootNamespace。</summary>
        String RootNamespace;
        /// <summary>ProjectGuid（含花括号原文）。</summary>
        String ProjectGuid;
        /// <summary>配置名（第一个 ItemGroup 中出现的 Condition）。</summary>
        String Configuration;
        /// <summary>平台名。</summary>
        String Platform;
        /// <summary>编译单元（ClCompile Include）。</summary>
        Collections::List<String> CompileItems;
        /// <summary>头文件（ClInclude Include）。</summary>
        Collections::List<String> IncludeItems;
        /// <summary>工程引用（ProjectReference Include）。</summary>
        Collections::List<String> ProjectReferences;
    };

    /// <summary>MSBuild 工程解析器。</summary>
    class VcxprojFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VcxprojFile() = delete;
        /// <summary>解析工程文件。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, VcxprojInfo& info, String* error = nullptr)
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
            if (!EqualsLocal(root.Name(), StringView("Project")))
            {
                if (error != nullptr) { *error = String("根元素必须是 Project"); }
                return false;
            }
            VcxprojInfo parsed;
            String attribute;
            if (TryGetAttribute(root, StringView("DefaultTargets"), attribute)) { (void)attribute; }
            const Xml::Linq::XElement* properties = FindChild(root, StringView("PropertyGroup"));
            if (properties != nullptr)
            {
                parsed.RootNamespace = ChildText(*properties, StringView("RootNamespace"));
                parsed.ProjectGuid = ChildText(*properties, StringView("ProjectGuid"));
                parsed.Configuration = ChildText(*properties, StringView("Configuration"));
                parsed.Platform = ChildText(*properties, StringView("Platform"));
            }
            const Collections::List<Xml::Linq::XElement>& groups = root.Elements();
            for (SizeType index = 0; index < groups.Count(); ++index)
            {
                if (!EqualsLocal(groups[index].Name(), StringView("ItemGroup"))) { continue; }
                const Collections::List<Xml::Linq::XElement>& items = groups[index].Elements();
                for (SizeType item = 0; item < items.Count(); ++item)
                {
                    String include;
                    if (!TryGetAttribute(items[item], StringView("Include"), include)) { continue; }
                    if (EqualsLocal(items[item].Name(), StringView("ClCompile")))
                    {
                        parsed.CompileItems.PushBack(include);
                    }
                    else if (EqualsLocal(items[item].Name(), StringView("ClInclude")))
                    {
                        parsed.IncludeItems.PushBack(include);
                    }
                    else if (EqualsLocal(items[item].Name(), StringView("ProjectReference")))
                    {
                        parsed.ProjectReferences.PushBack(include);
                    }
                }
            }
            info = std::move(parsed);
            return true;
        }
        /// <summary>判断工程是否包含指定源文件（路径比较大小写不敏感）。</summary>
        /// <param name="info">工程摘要。</param>
        /// <param name="path">源文件路径。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool ContainsSource(const VcxprojInfo& info, StringView path)
        {
            for (SizeType index = 0; index < info.CompileItems.Count(); ++index)
            {
                if (EqualsIgnoreCase(StringView(info.CompileItems[index]), path)) { return true; }
            }
            return false;
        }
    private:
        /// <summary>比较本地名。</summary>
        /// <param name="name">元素名。</param>
        /// <param name="local">期望本地名。</param>
        /// <returns>一致返回 true。</returns>
        static bool EqualsLocal(const Xml::Linq::XName& name, StringView local)
        {
            String text = name.LocalName();
            if (text.Length() != local.Length()) { return false; }
            return EqualsIgnoreCase(StringView(text), local);
        }
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相同返回 true。</returns>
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
#endif  // ASL_FORMATS_VCXPROJFILE_H
