#pragma once

// ============================================================================
//  ASL/Resources/ResourceManager.h
//  资源与本地化字符串（对应 System.Resources）
//
//    ResourceSet      —— 某个 culture 下的一组 "键 → 字符串"
//    ResourceManager  —— 按 culture 回退链查找：zh-CN → zh → 不变文化
//
//  用法
//  --------------------------------------------------------------------------
//      Resources::ResourceManager manager(String("MyApp"));
//
//      Resources::ResourceSet english;
//      english.Add(String("Hello"), String("Hello"));
//
//      Resources::ResourceSet chinese;
//      chinese.Add(String("Hello"), String("你好"));
//
//      manager.AddResourceSet(String(), english);        // 不变文化
//      manager.AddResourceSet(String("zh"), chinese);
//
//      manager.GetString(String("Hello"), String("zh-CN"));   // → 你好
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 不做 .resources 二进制格式解析，资源集合直接由代码或 JSON 构造；
//  * 支持从 JSON 载入：{"zh-CN": {"Hello": "你好"}, "en": {"Hello": "Hello"}}。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Serialization/Json.h"
#include "../String.h"

#include <utility>

namespace ASL::Resources
{
    // ========================================================================
    //  ResourceSet
    // ========================================================================
    /// <summary>类型 <c>ResourceSet</c>：职责与用法见下列公开成员。</summary>
    class ResourceSet
    {
    private:
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, String> entries;

    public:
        /// <summary>提供 <c>ResourceSet</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ResourceSet() = default;

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return entries.IsEmpty();
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const String& name, const String& value)
        {
            entries.InsertOrAssign(name, value);
        }

        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const String& name, String& value) const
        {
            const String* found = entries.TryGetValue(name);
            if (found == nullptr)
            {
                return false;
            }
            value = *found;
            return true;
        }

        /// <summary>获取 <c>GetString</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetString(const String& name, const String& fallback = String()) const
        {
            String value;
            return TryGetValue(name, value) ? value : fallback;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& name) const
        {
            return entries.TryGetValue(name) != nullptr;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            entries.Clear();
        }

        /// <summary>提供 <c>Entries</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::Dictionary<String, String>& Entries() const noexcept
        {
            return entries;
        }
    };

    // ========================================================================
    //  ResourceManager
    // ========================================================================
    /// <summary>类型 <c>ResourceManager</c>：职责与用法见下列公开成员。</summary>
    class ResourceManager
    {
    private:
        /// <summary>保存 <c>baseName</c> 的状态；类型与取值范围见声明。</summary>
        String baseName;
        /// <summary>保存 <c>sets</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, ResourceSet> sets;
        /// <summary>保存 <c>neutralCulture</c> 的状态；类型与取值范围见声明。</summary>
        String neutralCulture;
        /// <summary>保存 <c>fallbackValue</c> 的状态；类型与取值范围见声明。</summary>
        String fallbackValue;

        /// <summary>提供 <c>ParentCulture</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="culture">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String ParentCulture(const String& culture)
        {
            for (SizeType i = culture.Length(); i > 0; --i)
            {
                if (culture[i - 1] == '-' || culture[i - 1] == '_')
                {
                    return culture.SubString(0, i - 1);
                }
            }
            return String();
        }

    public:
        /// <summary>提供 <c>ResourceManager</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ResourceManager(const String& name)
            : baseName(name)
        {
        }

        /// <summary>提供 <c>BaseName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& BaseName() const noexcept
        {
            return baseName;
        }

        /// <summary>查不到时返回的兜底值（默认空串）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetFallbackValue(const String& value)
        {
            fallbackValue = value;
        }

        /// <summary>载入某个 culture 的资源集（同名 culture 会被覆盖）</summary>
        /// <param name="culture">其类型与用途由方法签名决定。</param>
        /// <param name="set">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddResourceSet(const String& culture, ResourceSet set)
        {
            sets.InsertOrAssign(culture, std::move(set));
        }

        /// <summary>判断当前对象是否具有 <c>HasCulture</c> 描述的特征或成员。</summary>
        /// <param name="culture">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasCulture(const String& culture) const
        {
            return sets.TryGetValue(culture) != nullptr;
        }

        /// <summary>提供 <c>CultureCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType CultureCount() const noexcept
        {
            return sets.Count();
        }

        /// <summary>按 zh-CN → zh → 不变文化 的顺序查找</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="culture">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TryGetString(const String& name, const String& culture, String& value) const
        {
            String current = culture;
            while (true)
            {
                const ResourceSet* set = sets.TryGetValue(current);
                if (set != nullptr && set->TryGetValue(name, value))
                {
                    return true;
                }
                if (current.IsEmpty())
                {
                    return false;
                }
                current = ParentCulture(current);
            }
        }

        /// <summary>获取 <c>GetString</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetString(const String& name) const
        {
            String value;
            return TryGetString(name, neutralCulture, value) ? value : fallbackValue;
        }

        /// <summary>获取 <c>GetString</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="culture">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetString(const String& name, const String& culture) const
        {
            String value;
            return TryGetString(name, culture, value) ? value : fallbackValue;
        }

        /// <summary>取不到就抛 MissingManifestResourceException 语义的异常</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="culture">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetRequiredString(const String& name, const String& culture = String()) const
        {
            String value;
            if (!TryGetString(name, culture, value))
            {
                Runtime::ThrowHelper::Throw<Runtime::KeyNotFoundException>(
                    String("Resource not found: ") + name);
            }
            return value;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            sets.Clear();
        }

        // --------------------------------------------------------------------
        // 从 JSON 载入：{ "zh-CN": { "Hello": "你好" }, "en": { ... } }
        // --------------------------------------------------------------------
        /// <summary>函数 <c>FromJson</c>：按参数完成对应操作。</summary>
        /// <param name="jsonText">输入参数 <c>jsonText</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static ResourceManager FromJson(const String& jsonText,
                                                      const String& name = String("resources"))
        {
            ResourceManager manager(name);
            Serialization::JsonValue root;
            String error;
            if (!Serialization::JsonValue::TryParse(jsonText, root, &error, true))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("Invalid resource JSON: ") + error);
            }
            if (!root.IsObject())
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(
                    String("Resource JSON must be an object keyed by culture"));
            }
            const Serialization::JsonValue::ObjectStorage& cultures = root.Members();
            for (SizeType i = 0; i < cultures.Count(); ++i)
            {
                const String& culture = cultures[i].First;
                const Serialization::JsonValue& values = cultures[i].Second;
                ResourceSet set;
                if (values.IsObject())
                {
                    const Serialization::JsonValue::ObjectStorage& entries = values.Members();
                    for (SizeType j = 0; j < entries.Count(); ++j)
                    {
                        set.Add(entries[j].First, entries[j].Second.AsString());
                    }
                }
                manager.AddResourceSet(culture, std::move(set));
            }
            return manager;
        }
    };
}  // namespace ASL::Resources
