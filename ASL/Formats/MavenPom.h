// ASL/Formats/MavenPom.h
// Maven POM 坐标与依赖
#ifndef ASL_FORMATS_MAVENPOM_H
#define ASL_FORMATS_MAVENPOM_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>Maven 依赖坐标。</summary>
    struct MavenDependency
    {
        /// <summary>groupId。</summary>
        String GroupId;
        /// <summary>artifactId。</summary>
        String ArtifactId;
        /// <summary>version。</summary>
        String Version;
        /// <summary>scope。</summary>
        String Scope;
    };

    /// <summary>POM 摘要。</summary>
    struct MavenPomInfo
    {
        /// <summary>groupId（可能继承自 parent）。</summary>
        String GroupId;
        /// <summary>artifactId。</summary>
        String ArtifactId;
        /// <summary>version（可能继承自 parent）。</summary>
        String Version;
        /// <summary>packaging。</summary>
        String Packaging;
        /// <summary>parent groupId。</summary>
        String ParentGroupId;
        /// <summary>parent artifactId。</summary>
        String ParentArtifactId;
        /// <summary>parent version。</summary>
        String ParentVersion;
        /// <summary>依赖列表。</summary>
        Collections::List<MavenDependency> Dependencies;

        /// <summary>拼接 groupId:artifactId:version 坐标（缺失部分留空段）。</summary>
        /// <returns>坐标字符串。</returns>
        [[nodiscard]] String Coordinate() const
        {
            String result = GroupId;
            result.Append(StringView(":"));
            result.Append(ArtifactId);
            result.Append(StringView(":"));
            result.Append(Version);
            return result;
        }
    };

    /// <summary>POM 解析器。</summary>
    class MavenPom final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MavenPom() = delete;
        /// <summary>解析 pom.xml。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, MavenPomInfo& info, String* error = nullptr)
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
            if (!EqualsLocal(root.Name(), StringView("project")))
            {
                if (error != nullptr) { *error = String("根元素必须是 project"); }
                return false;
            }
            MavenPomInfo parsed;
            parsed.GroupId = ChildText(root, StringView("groupId"));
            parsed.ArtifactId = ChildText(root, StringView("artifactId"));
            parsed.Version = ChildText(root, StringView("version"));
            parsed.Packaging = ChildText(root, StringView("packaging"));
            const Xml::Linq::XElement* parent = FindChild(root, StringView("parent"));
            if (parent != nullptr)
            {
                parsed.ParentGroupId = ChildText(*parent, StringView("groupId"));
                parsed.ParentArtifactId = ChildText(*parent, StringView("artifactId"));
                parsed.ParentVersion = ChildText(*parent, StringView("version"));
                if (parsed.GroupId.IsEmpty()) { parsed.GroupId = parsed.ParentGroupId; }
                if (parsed.Version.IsEmpty()) { parsed.Version = parsed.ParentVersion; }
            }
            const Xml::Linq::XElement* dependencies = FindChild(root, StringView("dependencies"));
            if (dependencies != nullptr)
            {
                const Collections::List<Xml::Linq::XElement>& children = dependencies->Elements();
                for (SizeType index = 0; index < children.Count(); ++index)
                {
                    if (!EqualsLocal(children[index].Name(), StringView("dependency"))) { continue; }
                    MavenDependency dependency;
                    dependency.GroupId = ChildText(children[index], StringView("groupId"));
                    dependency.ArtifactId = ChildText(children[index], StringView("artifactId"));
                    dependency.Version = ChildText(children[index], StringView("version"));
                    dependency.Scope = ChildText(children[index], StringView("scope"));
                    parsed.Dependencies.PushBack(std::move(dependency));
                }
            }
            info = std::move(parsed);
            return true;
        }
        /// <summary>按 artifactId 查找依赖。</summary>
        /// <param name="info">POM 摘要。</param>
        /// <param name="artifactId">构件名。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const MavenDependency* FindDependency(const MavenPomInfo& info,
                                                                   StringView artifactId)
        {
            for (SizeType index = 0; index < info.Dependencies.Count(); ++index)
            {
                if (info.Dependencies[index].ArtifactId == String(artifactId))
                {
                    return &info.Dependencies[index];
                }
            }
            return nullptr;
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
#endif  // ASL_FORMATS_MAVENPOM_H
