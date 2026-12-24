// ASL/Formats/X3dScene.h
// X3D 场景摘要
#ifndef ASL_FORMATS_X3DSCENE_H
#define ASL_FORMATS_X3DSCENE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>X3D 场景摘要。</summary>
    struct X3dSceneSummary
    {
        /// <summary>规范版本（version 属性）。</summary>
        String Version;
        /// <summary>档次（profile 属性）。</summary>
        String Profile;
        /// <summary>Shape 节点个数。</summary>
        SizeType ShapeCount = 0;
        /// <summary>Transform 节点个数。</summary>
        SizeType TransformCount = 0;
        /// <summary>Group 节点个数。</summary>
        SizeType GroupCount = 0;
    };

    /// <summary>X3D 场景解析器。</summary>
    /// <remarks>
    /// X3D 的节点名字母大小写敏感，但实际文件里既有 &lt;Shape&gt; 也有
    /// &lt;shape&gt;，所以比较前统一折叠到小写。遍历整棵树并按名字计数，
    /// 不区分节点出现在 Scene 的哪一层。
    /// </remarks>
    class X3dScene final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        X3dScene() = delete;
        /// <summary>解析 X3D 文档。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="summary">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, X3dSceneSummary& summary, String* error = nullptr)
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
            if (!EqualsIgnoreCase(root.Name().LocalName(), StringView("X3D")))
            {
                if (error != nullptr) { *error = String("根元素必须是 X3D"); }
                return false;
            }
            X3dSceneSummary result;
            const Collections::List<Xml::Linq::XAttribute>& attributes = root.Attributes();
            for (SizeType index = 0; index < attributes.Count(); ++index)
            {
                const String name = attributes[index].Name().LocalName();
                if (EqualsIgnoreCase(name.SubView(0), StringView("version")))
                {
                    result.Version = attributes[index].Value();
                }
                else if (EqualsIgnoreCase(name.SubView(0), StringView("profile")))
                {
                    result.Profile = attributes[index].Value();
                }
            }
            Collect(root, result);
            summary = std::move(result);
            return true;
        }
        /// <summary>可渲染节点总数。</summary>
        /// <param name="summary">摘要。</param>
        /// <returns>Shape 节点个数。</returns>
        [[nodiscard]] static SizeType RenderableCount(const X3dSceneSummary& summary) noexcept
        {
            return summary.ShapeCount;
        }
    private:
        /// <summary>递归计数。</summary>
        /// <param name="element">当前元素。</param>
        /// <param name="summary">输出摘要。</param>
        static void Collect(const Xml::Linq::XElement& element, X3dSceneSummary& summary)
        {
            const Collections::List<Xml::Linq::XElement>& children = element.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const String name = children[index].Name().LocalName();
                if (EqualsIgnoreCase(name.SubView(0), StringView("shape"))) { ++summary.ShapeCount; }
                else if (EqualsIgnoreCase(name.SubView(0), StringView("transform")))
                {
                    ++summary.TransformCount;
                }
                else if (EqualsIgnoreCase(name.SubView(0), StringView("group")))
                {
                    ++summary.GroupCount;
                }
                Collect(children[index], summary);
            }
        }
        /// <summary>忽略大小写比较。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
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
    };
}
#endif  // ASL_FORMATS_X3DSCENE_H
