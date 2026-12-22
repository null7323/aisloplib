// ASL/Formats/ColladaXml.h
// COLLADA 场景摘要
#ifndef ASL_FORMATS_COLLADAXML_H
#define ASL_FORMATS_COLLADAXML_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"
namespace ASL::Formats
{
    /// <summary>COLLADA 文档摘要。</summary>
    struct ColladaDocument
    {
        /// <summary>版本（version 属性）。</summary>
        String Version;
        /// <summary>上方向轴（up_axis）。</summary>
        String UpAxis;
        /// <summary>几何体个数。</summary>
        SizeType GeometryCount = 0;
        /// <summary>材质个数。</summary>
        SizeType MaterialCount = 0;
        /// <summary>可视化场景个数。</summary>
        SizeType VisualSceneCount = 0;
        /// <summary>节点个数。</summary>
        SizeType NodeCount = 0;
    };

    /// <summary>COLLADA 解析器。</summary>
    /// <remarks>
    /// COLLADA 的库元素（library_geometries、library_materials …）可以出现在
    /// 任意层级，因此用一次深度优先遍历按本地名计数，而不是写死路径。
    /// 命名空间前缀被忽略，只比较本地名，兼容不同导出器。
    /// </remarks>
    class ColladaXml final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColladaXml() = delete;
        /// <summary>解析 COLLADA 文档。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="document">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, ColladaDocument& document, String* error = nullptr)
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
            if (root.Name().LocalName() != String(StringView("COLLADA")))
            {
                if (error != nullptr) { *error = String("根元素必须是 COLLADA"); }
                return false;
            }
            ColladaDocument result;
            const Collections::List<Xml::Linq::XAttribute>& attributes = root.Attributes();
            for (SizeType index = 0; index < attributes.Count(); ++index)
            {
                const String name = attributes[index].Name().LocalName();
                if (name == String(StringView("version")))
                {
                    result.Version = attributes[index].Value();
                }
                else if (name == String(StringView("up_axis")))
                {
                    result.UpAxis = attributes[index].Value();
                }
            }
            Collect(root, result);
            document = std::move(result);
            return true;
        }
        /// <summary>几何体与材质总数。</summary>
        /// <param name="document">摘要。</param>
        /// <returns>几何体数加材质数。</returns>
        [[nodiscard]] static SizeType ContentCount(const ColladaDocument& document) noexcept
        {
            return document.GeometryCount + document.MaterialCount;
        }
    private:
        /// <summary>递归计数。</summary>
        /// <param name="element">当前元素。</param>
        /// <param name="document">输出摘要。</param>
        static void Collect(const Xml::Linq::XElement& element, ColladaDocument& document)
        {
            const Collections::List<Xml::Linq::XElement>& children = element.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const String name = children[index].Name().LocalName();
                if (name == String(StringView("geometry"))) { ++document.GeometryCount; }
                else if (name == String(StringView("material"))) { ++document.MaterialCount; }
                else if (name == String(StringView("visual_scene")))
                {
                    ++document.VisualSceneCount;
                }
                else if (name == String(StringView("node"))) { ++document.NodeCount; }
                Collect(children[index], document);
            }
        }
    };
}
#endif  // ASL_FORMATS_COLLADAXML_H
