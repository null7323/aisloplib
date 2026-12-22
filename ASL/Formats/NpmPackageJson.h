// ASL/Formats/NpmPackageJson.h
// package.json 依赖与元数据
#ifndef ASL_FORMATS_NPMPACKAGEJSON_H
#define ASL_FORMATS_NPMPACKAGEJSON_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../Serialization/JsonDocument.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条依赖声明。</summary>
    struct NpmDependency
    {
        /// <summary>包名。</summary>
        String Name;
        /// <summary>版本范围。</summary>
        String Range;
    };

    /// <summary>package.json 摘要。</summary>
    struct NpmPackageInfo
    {
        /// <summary>name 字段。</summary>
        String Name;
        /// <summary>version 字段。</summary>
        String Version;
        /// <summary>main 字段。</summary>
        String Main;
        /// <summary>license 字段。</summary>
        String License;
        /// <summary>dependencies。</summary>
        Collections::List<NpmDependency> Dependencies;
        /// <summary>devDependencies。</summary>
        Collections::List<NpmDependency> DevDependencies;
        /// <summary>scripts 名称列表。</summary>
        Collections::List<String> Scripts;
    };

    /// <summary>package.json 解析器。</summary>
    class NpmPackageJson final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NpmPackageJson() = delete;
        /// <summary>解析 package.json。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, NpmPackageInfo& info, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(String(text), document, {}, error))
            {
                return false;
            }
            const Serialization::JsonElement root = document.RootElement();
            if (!root.IsObject())
            {
                if (error != nullptr) { *error = String("根必须是对象"); }
                return false;
            }
            NpmPackageInfo parsed;
            Serialization::JsonElement element;
            if (root.TryGetProperty("name", element)) { parsed.Name = element.GetString(); }
            if (root.TryGetProperty("version", element)) { parsed.Version = element.GetString(); }
            if (root.TryGetProperty("main", element)) { parsed.Main = element.GetString(); }
            if (root.TryGetProperty("license", element)) { parsed.License = element.GetString(); }
            CollectMap(root, "dependencies", parsed.Dependencies);
            CollectMap(root, "devDependencies", parsed.DevDependencies);
            if (root.TryGetProperty("scripts", element) && element.IsObject())
            {
                const Collections::List<Serialization::JsonProperty> properties = element.EnumerateObject();
                for (SizeType index = 0; index < properties.Count(); ++index)
                {
                    parsed.Scripts.PushBack(properties[index].Name);
                }
            }
            info = std::move(parsed);
            return true;
        }
        /// <summary>按名称查找依赖。</summary>
        /// <param name="dependencies">依赖列表。</param>
        /// <param name="name">包名。</param>
        /// <param name="range">输出版本范围。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool FindDependency(const Collections::List<NpmDependency>& dependencies,
                                                 StringView name, String& range)
        {
            for (SizeType index = 0; index < dependencies.Count(); ++index)
            {
                if (dependencies[index].Name == String(name))
                {
                    range = dependencies[index].Range;
                    return true;
                }
            }
            return false;
        }
    private:
        /// <summary>把一个对象属性收集为依赖列表。</summary>
        /// <param name="root">根元素。</param>
        /// <param name="propertyName">属性名。</param>
        /// <param name="dependencies">输出依赖。</param>
        static void CollectMap(const Serialization::JsonElement& root, const char* propertyName,
                               Collections::List<NpmDependency>& dependencies)
        {
            Serialization::JsonElement element;
            if (!root.TryGetProperty(propertyName, element) || !element.IsObject()) { return; }
            const Collections::List<Serialization::JsonProperty> properties = element.EnumerateObject();
            for (SizeType index = 0; index < properties.Count(); ++index)
            {
                NpmDependency dependency;
                dependency.Name = properties[index].Name;
                dependency.Range = properties[index].Value.GetString();
                dependencies.PushBack(std::move(dependency));
            }
        }
    };
}
#endif  // ASL_FORMATS_NPMPACKAGEJSON_H
