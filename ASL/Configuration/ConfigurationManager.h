#pragma once

// ============================================================================
//  ASL/Configuration/ConfigurationManager.h
//  .config 配置文件 —— 对应 System.Configuration
//
//  内容
//  --------------------------------------------------------------------------
//    ConfigurationErrorsException
//    AppSettingsSection             <appSettings><add key="" value=""/></appSettings>
//    ConnectionStringSettings       <connectionStrings><add name="" connectionString=""
//                                                          providerName=""/></connectionStrings>
//    ConfigurationSection           自定义节：一组 key/value
//    Configuration                  一份配置文件（可加载 / 保存）
//    ConfigurationManager           进程级默认配置（对应 ConfigurationManager）
//
//  说明
//  --------------------------------------------------------------------------
//  * 解析的是标准 .NET 风格的 XML（<configuration> 根节点）；
//  * 保存时会重新生成同样结构的 XML（缩进两空格）；
//  * 不做节处理器（SectionHandler）与继承（configSource / machine.config 合并）。
//
//  用法
//  --------------------------------------------------------------------------
//      Configuration config = Configuration::LoadFromFile("app.config");
//      String value = config.AppSettings().Get("Timeout");
//
//      ConfigurationManager::SetConfigurationFile("app.config");
//      String db = ConfigurationManager::ConnectionStrings()["Main"].ConnectionString;
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Collections/Dictionary.h"
#include "../IO/File.h"
#include "../Xml/XmlNode.h"

#include <utility>

namespace ASL::Configuration
{
    /// <summary>类型 <c>ConfigurationErrorsException</c>：职责与用法见下列公开成员。</summary>
    class ConfigurationErrorsException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>ConfigurationErrorsException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConfigurationErrorsException() noexcept
            : Runtime::SystemException(String("Configuration error"))
        {}

        /// <summary>提供 <c>ConfigurationErrorsException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ConfigurationErrorsException(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}
    };

    // ========================================================================
    //  AppSettingsSection
    // ========================================================================
    /// <summary>类型 <c>AppSettingsSection</c>：职责与用法见下列公开成员。</summary>
    class AppSettingsSection
    {
    public:
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries.Count(); }

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String Get(const String& key) const
        {
            const String* value = entries.TryGetValue(key);
            return value != nullptr ? *value : String();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="key">输入参数 <c>key</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] String operator[](const String& key) const { return Get(key); }

        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set(const String& key, const String& value) { entries.InsertOrAssign(key, value); }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& key) const { return entries.ContainsKey(key); }

        /// <summary>提供 <c>Keys</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<String> Keys() const
        {
            Collections::List<String> keys;
            for (auto it = entries.Begin(); it != entries.End(); ++it)
            {
                keys.PushBack(it->First);
            }
            return keys;
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Remove(const String& key) { entries.Remove(key); }
        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() { entries.Clear(); }

    private:
        friend class Configuration;

        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, String> entries;
    };

    // ========================================================================
    //  ConnectionStringSettings
    // ========================================================================
    /// <summary>类型 <c>ConnectionStringSettings</c>：职责与用法见下列公开成员。</summary>
    class ConnectionStringSettings
    {
    public:
        /// <summary>提供 <c>ConnectionStringSettings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConnectionStringSettings() = default;

        /// <summary>构造 <c>ConnectionStringSettings</c>：按参数初始化实例。</summary>
        /// <param name="settingsName">输入参数 <c>settingsName</c>。</param>
        /// <param name="settingsConnectionString">输入参数 <c>settingsConnectionString</c>。</param>
        /// <param name="settingsProviderName">输入参数 <c>settingsProviderName</c>。</param>
        ConnectionStringSettings(String settingsName, String settingsConnectionString,
                                 String settingsProviderName = String())
            : name(std::move(settingsName))
            , connectionString(std::move(settingsConnectionString))
            , providerName(std::move(settingsProviderName))
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name; }
        /// <summary>提供 <c>ConnectionString</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ConnectionString() const noexcept { return connectionString; }
        /// <summary>提供 <c>ProviderName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ProviderName() const noexcept { return providerName; }

        /// <summary>设置 <c>SetConnectionString</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetConnectionString(const String& value) { connectionString = value; }
        /// <summary>设置 <c>SetProviderName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetProviderName(const String& value) { providerName = value; }

    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        String name;
        /// <summary>保存 <c>connectionString</c> 的状态；类型与取值范围见声明。</summary>
        String connectionString;
        /// <summary>保存 <c>providerName</c> 的状态；类型与取值范围见声明。</summary>
        String providerName;
    };

    /// <summary>类型 <c>ConnectionStringSettingsCollection</c>：职责与用法见下列公开成员。</summary>
    class ConnectionStringSettingsCollection
    {
    public:
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return items.Count(); }
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return items.IsEmpty(); }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="settings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const ConnectionStringSettings& settings)
        {
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (items[i].Name().CompareTo(settings.Name()) == 0)
                {
                    items[i] = settings;
                    return;
                }
            }
            items.PushBack(settings);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ConnectionStringSettings operator[](SizeType index) const { return items[index]; }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ConnectionStringSettings operator[](const String& name) const
        {
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (items[i].Name().CompareTo(name) == 0)
                {
                    return items[i];
                }
            }
            return ConnectionStringSettings();
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& name) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i].Name().CompareTo(name) == 0)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() { items.Clear(); }

        /// <summary>提供 <c>Items</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<ConnectionStringSettings>& Items() const noexcept
        {
            return items;
        }

    private:
        friend class Configuration;

        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<ConnectionStringSettings> items;
    };

    // ========================================================================
    //  ConfigurationSection
    // ========================================================================
    /// <summary>类型 <c>ConfigurationSection</c>：职责与用法见下列公开成员。</summary>
    class ConfigurationSection
    {
    public:
        /// <summary>提供 <c>ConfigurationSection</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConfigurationSection() = default;
        /// <summary>提供 <c>ConfigurationSection</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="sectionName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ConfigurationSection(String sectionName) : name(std::move(sectionName)) {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name; }

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String Get(const String& key) const
        {
            const String* value = entries.TryGetValue(key);
            return value != nullptr ? *value : String();
        }

        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set(const String& key, const String& value) { entries.InsertOrAssign(key, value); }
        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& key) const { return entries.ContainsKey(key); }
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries.Count(); }

        /// <summary>提供 <c>Keys</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<String> Keys() const
        {
            Collections::List<String> keys;
            for (auto it = entries.Begin(); it != entries.End(); ++it)
            {
                keys.PushBack(it->First);
            }
            return keys;
        }

    private:
        friend class Configuration;

        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        String name;
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, String> entries;
    };

    // ========================================================================
    //  Configuration
    // ========================================================================
    /// <summary>类型 <c>Configuration</c>：职责与用法见下列公开成员。</summary>
    class Configuration
    {
    public:
        /// <summary>提供 <c>Configuration</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Configuration() = default;

        /// <summary>提供 <c>AppSettings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] AppSettingsSection& AppSettings() noexcept { return appSettings; }
        /// <summary>提供 <c>AppSettings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const AppSettingsSection& AppSettings() const noexcept { return appSettings; }

        /// <summary>提供 <c>ConnectionStrings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConnectionStringSettingsCollection& ConnectionStrings() noexcept
        {
            return connectionStrings;
        }
        /// <summary>提供 <c>ConnectionStrings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const ConnectionStringSettingsCollection& ConnectionStrings() const noexcept
        {
            return connectionStrings;
        }

        /// <summary>取（必要时创建）自定义节</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConfigurationSection& Sections(const String& name)
        {
            for (SizeType i = 0; i < customSections.Count(); ++i)
            {
                if (customSections[i].Name().CompareTo(name) == 0)
                {
                    return customSections[i];
                }
            }
            customSections.PushBack(ConfigurationSection(name));
            return customSections[customSections.Count() - 1];
        }

        /// <summary>获取 <c>GetSection</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConfigurationSection* GetSection(const String& name)
        {
            for (SizeType i = 0; i < customSections.Count(); ++i)
            {
                if (customSections[i].Name().CompareTo(name) == 0)
                {
                    return &customSections[i];
                }
            }
            return nullptr;
        }

        /// <summary>获取 <c>GetSection</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const ConfigurationSection* GetSection(const String& name) const
        {
            const SizeType customSectionsCount = customSections.Count();
            for (SizeType i = 0; i < customSectionsCount; ++i)
            {
                if (customSections[i].Name().CompareTo(name) == 0)
                {
                    return &customSections[i];
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>FilePath</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& FilePath() const noexcept { return filePath; }

        // ---- 加载 / 保存 ---------------------------------------------------
        /// <summary>执行 <c>LoadFromFile</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Configuration LoadFromFile(const String& path)
        {
            if (!IO::File::Exists(path))
            {
                Runtime::ThrowHelper::Throw<ConfigurationErrorsException>(String("Configuration file not found: ") + path);
            }
            Configuration configuration;
            configuration.filePath = path;
            configuration.Parse(IO::File::ReadAllText(path));
            return configuration;
        }

        /// <summary>执行 <c>LoadFromXml</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Configuration LoadFromXml(const String& xml)
        {
            Configuration configuration;
            configuration.Parse(xml);
            return configuration;
        }

        /// <summary>执行 <c>Save</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Save(const String& path) const
        {
            return IO::File::WriteAllText(path, ToXml());
        }

        /// <summary>提供 <c>ToXml</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToXml() const
        {
            StringBuilder builder;
            builder.Append("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
            builder.Append("<configuration>\n");

            if (!appSettings.entries.IsEmpty())
            {
                builder.Append("  <appSettings>\n");
                for (auto it = appSettings.entries.Begin(); it != appSettings.entries.End(); ++it)
                {
                    builder.Append("    <add key=\"");
                    builder.Append(EscapeAttribute(it->First));
                    builder.Append("\" value=\"");
                    builder.Append(EscapeAttribute(it->Second));
                    builder.Append("\" />\n");
                }
                builder.Append("  </appSettings>\n");
            }

            if (!connectionStrings.items.IsEmpty())
            {
                builder.Append("  <connectionStrings>\n");
                for (SizeType i = 0; i < connectionStrings.items.Count(); ++i)
                {
                    const ConnectionStringSettings& settings = connectionStrings.items[i];
                    builder.Append("    <add name=\"");
                    builder.Append(EscapeAttribute(settings.Name()));
                    builder.Append("\" connectionString=\"");
                    builder.Append(EscapeAttribute(settings.ConnectionString()));
                    builder.Append("\" providerName=\"");
                    builder.Append(EscapeAttribute(settings.ProviderName()));
                    builder.Append("\" />\n");
                }
                builder.Append("  </connectionStrings>\n");
            }

            const SizeType customSectionsCount = customSections.Count();
            for (SizeType i = 0; i < customSectionsCount; ++i)
            {
                const ConfigurationSection& section = customSections[i];
                builder.Append("  <");
                builder.Append(section.Name());
                builder.Append(">\n");
                for (auto it = section.entries.Begin(); it != section.entries.End(); ++it)
                {
                    builder.Append("    <add key=\"");
                    builder.Append(EscapeAttribute(it->First));
                    builder.Append("\" value=\"");
                    builder.Append(EscapeAttribute(it->Second));
                    builder.Append("\" />\n");
                }
                builder.Append("  </");
                builder.Append(section.Name());
                builder.Append(">\n");
            }

            builder.Append("</configuration>\n");
            return builder.ToStringMove();
        }

    private:
        /// <summary>提供 <c>EscapeAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String EscapeAttribute(const String& text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '&': builder.Append("&amp;"); break;
                case '<': builder.Append("&lt;"); break;
                case '>': builder.Append("&gt;"); break;
                case '"': builder.Append("&quot;"); break;
                default: builder.Append(text[i]); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Parse(const String& xml)
        {
            Xml::XmlDocument document;
            document.LoadXml(xml);
            Xml::XmlElement* root = document.DocumentElement();
            if (root == nullptr || root->LocalName().CompareTo(String("configuration")) != 0)
            {
                Runtime::ThrowHelper::Throw<ConfigurationErrorsException>(
                    String("Root element must be <configuration>."));
            }

            for (Xml::XmlNode* node : root->ChildNodes())
            {
                if (node == nullptr || node->NodeType() != Xml::XmlNodeType::Element)
                {
                    continue;
                }
                Xml::XmlElement& section = *static_cast<Xml::XmlElement*>(node);
                const String& sectionName = section.LocalName();
                if (sectionName.CompareTo(String("appSettings")) == 0)
                {
                    ParseKeyValueSection(section, appSettings.entries);
                }
                else if (sectionName.CompareTo(String("connectionStrings")) == 0)
                {
                    for (Xml::XmlNode* child : section.ChildNodes())
                    {
                        if (child == nullptr || child->NodeType() != Xml::XmlNodeType::Element)
                        {
                            continue;
                        }
                        Xml::XmlElement& element = *static_cast<Xml::XmlElement*>(child);
                        if (element.LocalName().CompareTo(String("add")) != 0)
                        {
                            continue;
                        }
                        connectionStrings.Add(ConnectionStringSettings(
                            element.GetAttribute(String("name")),
                            element.GetAttribute(String("connectionString")),
                            element.GetAttribute(String("providerName"))));
                    }
                }
                else
                {
                    ConfigurationSection& custom = Sections(sectionName);
                    ParseKeyValueSection(section, custom.entries);
                }
            }
        }

        static void ParseKeyValueSection(Xml::XmlElement& section,
                                         Collections::Dictionary<String, String>& output)
        {
            for (Xml::XmlNode* node : section.ChildNodes())
            {
                if (node == nullptr || node->NodeType() != Xml::XmlNodeType::Element)
                {
                    continue;
                }
                Xml::XmlElement& element = *static_cast<Xml::XmlElement*>(node);
                if (element.LocalName().CompareTo(String("add")) != 0)
                {
                    continue;
                }
                const String key = element.GetAttribute(String("key"));
                if (!key.IsEmpty())
                {
                    output.InsertOrAssign(key, element.GetAttribute(String("value")));
                }
            }
        }

        /// <summary>保存 <c>filePath</c> 的状态；类型与取值范围见声明。</summary>
        String filePath;
        /// <summary>保存 <c>appSettings</c> 的状态；类型与取值范围见声明。</summary>
        AppSettingsSection appSettings;
        /// <summary>保存 <c>connectionStrings</c> 的状态；类型与取值范围见声明。</summary>
        ConnectionStringSettingsCollection connectionStrings;
        /// <summary>保存 <c>customSections</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<ConfigurationSection> customSections;
    };

    // ========================================================================
    //  ConfigurationManager —— 进程级默认配置
    // ========================================================================
    /// <summary>类型 <c>ConfigurationManager</c>：职责与用法见下列公开成员。</summary>
    class ConfigurationManager
    {
    public:
        /// <summary>设置 <c>SetConfigurationFile</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetConfigurationFile(const String& path)
        {
            currentFile() = path;
            loaded() = false;
            cache() = Configuration();
        }

        /// <summary>提供 <c>ConfigurationFile</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const String& ConfigurationFile()
        {
            return currentFile();
        }

        /// <summary>执行 <c>OpenExeConfiguration</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Configuration& OpenExeConfiguration()
        {
            EnsureLoaded();
            return cache();
        }

        /// <summary>提供 <c>AppSettings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static AppSettingsSection AppSettings()
        {
            EnsureLoaded();
            return cache().AppSettings();
        }

        /// <summary>提供 <c>ConnectionStrings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ConnectionStringSettingsCollection ConnectionStrings()
        {
            EnsureLoaded();
            return cache().ConnectionStrings();
        }

        /// <summary>获取 <c>GetSection</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static ConfigurationSection* GetSection(const String& name)
        {
            EnsureLoaded();
            return cache().GetSection(name);
        }

        /// <summary>重新从磁盘读取（修改配置文件后调用）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void Refresh()
        {
            loaded() = false;
            cache() = Configuration();
        }

    private:
        /// <summary>提供 <c>currentFile</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String& currentFile()
        {
            static String path = String("app.config");
            return path;
        }

        /// <summary>提供 <c>loaded</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool& loaded()
        {
            static bool value = false;
            return value;
        }

        /// <summary>提供 <c>cache</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Configuration& cache()
        {
            static Configuration configuration;
            return configuration;
        }

        /// <summary>提供 <c>EnsureLoaded</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void EnsureLoaded()
        {
            if (loaded())
            {
                return;
            }
            loaded() = true;
            if (IO::File::Exists(currentFile()))
            {
                cache() = Configuration::LoadFromFile(currentFile());
            }
        }
    };

}  // namespace ASL::Configuration
