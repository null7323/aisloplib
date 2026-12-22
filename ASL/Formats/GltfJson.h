// ASL/Formats/GltfJson.h
// glTF 2.0 资产摘要
#ifndef ASL_FORMATS_GLTFJSON_H
#define ASL_FORMATS_GLTFJSON_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>glTF 资产摘要。</summary>
    struct GltfAsset
    {
        /// <summary>规范版本（asset.version）。</summary>
        String Version;
        /// <summary>生成器名称。</summary>
        String Generator;
        /// <summary>网格个数。</summary>
        SizeType MeshCount = 0;
        /// <summary>节点个数。</summary>
        SizeType NodeCount = 0;
        /// <summary>材质个数。</summary>
        SizeType MaterialCount = 0;
        /// <summary>缓冲个数。</summary>
        SizeType BufferCount = 0;
        /// <summary>场景名称列表。</summary>
        Collections::List<String> SceneNames;
    };

    /// <summary>glTF 解析器。</summary>
    /// <remarks>
    /// 只读顶层计数与 asset 块，不解析 accessor 与二进制缓冲；
    /// 数组字段只取长度，因此对超大模型也不会把节点数据全部搬进内存。
    /// </remarks>
    class GltfJson final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GltfJson() = delete;
        /// <summary>解析 glTF JSON。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="asset">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, GltfAsset& asset, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument parsed;
            if (!Serialization::JsonDocument::TryParse(String(text), parsed, {}, error))
            {
                return false;
            }
            GltfAsset result;
            Serialization::JsonElement root = parsed.RootElement();
            Serialization::JsonElement element;
            if (root.TryGetProperty("asset", element) && element.IsObject())
            {
                Serialization::JsonElement version;
                if (element.TryGetProperty("version", version))
                {
                    result.Version = version.GetString();
                }
                Serialization::JsonElement generator;
                if (element.TryGetProperty("generator", generator))
                {
                    result.Generator = generator.GetString();
                }
            }
            result.MeshCount = ArrayLength(root, "meshes");
            result.NodeCount = ArrayLength(root, "nodes");
            result.MaterialCount = ArrayLength(root, "materials");
            result.BufferCount = ArrayLength(root, "buffers");
            if (root.TryGetProperty("scenes", element) && element.IsArray())
            {
                const Collections::List<Serialization::JsonElement> scenes =
                    element.EnumerateArray();
                for (SizeType index = 0; index < scenes.Count(); ++index)
                {
                    Serialization::JsonElement name;
                    if (scenes[index].TryGetProperty("name", name))
                    {
                        result.SceneNames.PushBack(name.GetString());
                    }
                }
            }
            asset = std::move(result);
            return true;
        }
        /// <summary>判断是否为 2.x 规范。</summary>
        /// <param name="asset">摘要。</param>
        /// <returns>版本以 2. 开头返回 true。</returns>
        [[nodiscard]] static bool IsVersion2(const GltfAsset& asset)
        {
            return asset.Version.StartsWith(StringView("2."));
        }
    private:
        /// <summary>取数组字段的长度。</summary>
        /// <param name="root">根元素。</param>
        /// <param name="name">字段名。</param>
        /// <returns>数组长度；缺失或非数组返回 0。</returns>
        static SizeType ArrayLength(const Serialization::JsonElement& root, const char* name)
        {
            Serialization::JsonElement element;
            if (!root.TryGetProperty(name, element) || !element.IsArray()) { return 0; }
            return element.EnumerateArray().Count();
        }
    };
}
#endif  // ASL_FORMATS_GLTFJSON_H
