// 直接用 clang 编译单个头文件做自包含检查时，#pragma once 会触发
// -Wpragma-once-outside-header；正常作为头文件包含时不会出现该警告。
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wpragma-once-outside-header"
#endif

#pragma once

// ============================================================================
//  ASL/Configuration/ConfigurationBuilder.h
//  分层配置（对应 Microsoft.Extensions.Configuration）
//
//  内容
//  --------------------------------------------------------------------------
//    IConfigurationProvider                  只读配置源
//    IRefreshableConfigurationProvider       可重新读取的配置源
//    InMemoryConfigurationProvider           内存键值源
//    EnvironmentVariablesProvider            环境变量源（支持前缀映射）
//    CommandLineConfigurationProvider        命令行参数源
//    JsonConfigurationProvider               JSON 扁平化源
//    ConfigurationView                    带前缀的只读视图
//    ConfigurationRoot                       多源叠加与优先级查询
//    ConfigurationBuilder                    组装并移交所有权
//    ConfigurationChangeToken                变更通知令牌
//
//  约定
//  --------------------------------------------------------------------------
//  * 键一律大小写不敏感：所有 provider 内部统一保存小写键；
//  * 层级分隔符为冒号，"Section:Sub:Key" 表示三级路径；
//  * 后加入的 provider 优先级更高，同名键由后者覆盖；
//  * 全程不抛异常：JSON 解析失败经 error 输出参数报告。
//
//  用法
//  --------------------------------------------------------------------------
//      String error;
//      ConfigurationRoot root = ConfigurationBuilder()
//          .AddJson(jsonText, error)
//          .AddCommandLine(args)
//          .Build();
//      Int64 port = root.GetInt64("Server:Port", 8080);
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Serialization/Json.h"
#include "../String.h"
#include "../Text/LexicalCast.h"

#include <cstdio>
#include <utility>

#if ASL_PLATFORM_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#endif

namespace ASL::Configuration
{
    // 说明：本头的分段视图叫 ConfigurationView。ConfigurationManager.h 里已有
    // ConfigurationSection，两者若同名，ASL.h 一次性引入整个 Configuration 模块时
    // 会直接重定义。语义上与 .NET 的 IConfigurationSection 一致。

    namespace Detail
    {
        /// <summary>把配置键规范化为内部保存形式：去掉首尾空白并转为小写。</summary>
        /// <param name="key">调用方给出的键，允许混合大小写。</param>
        /// <returns>可用于字典查找的小写键；输入为空时返回空串。</returns>
        [[nodiscard]] inline String NormalizeKey(const String& key)
        {
            return key.Trim().ToLower();
        }

        /// <summary>把无符号序号转成十进制文本，供数组下标扁平化使用。</summary>
        /// <param name="index">数组元素的零基下标。</param>
        /// <returns>十进制数字串。</returns>
        [[nodiscard]] inline String IndexText(SizeType index)
        {
            char buffer[32];
            const int written = std::snprintf(buffer, sizeof(buffer), "%llu",
                                              static_cast<unsigned long long>(index));
            return String(buffer, static_cast<SizeType>(written > 0 ? written : 0));
        }

        /// <summary>把 JSON 叶子值转成配置文本。</summary>
        /// <param name="value">已解析的 JSON 值，调用方保证它不是对象或数组。</param>
        /// <returns>字符串原样返回，布尔为 true/false，数字用最短往返表示，null 为空串。</returns>
        [[nodiscard]] inline String ScalarText(const Serialization::JsonValue& value)
        {
            switch (value.Type())
            {
            case Serialization::JsonType::String:
                return value.StringValue();
            case Serialization::JsonType::Boolean:
                return value.AsBoolean() ? String("true") : String("false");
            case Serialization::JsonType::Number:
                return value.ToText();
            case Serialization::JsonType::Null:
            default:
                return String();
            }
        }

        /// <summary>把两段路径拼成层级键。</summary>
        /// <param name="prefix">已有的父路径，可为空。</param>
        /// <param name="segment">追加的子路径，可为空。</param>
        /// <returns>prefix 非空时为 "prefix:segment"，否则为 segment。</returns>
        [[nodiscard]] inline String JoinKey(const String& prefix, const String& segment)
        {
            return prefix.IsEmpty() ? segment : prefix + String(":") + segment;
        }
    }  // namespace Detail

    // ========================================================================
    //  配置源接口
    // ========================================================================
    /// <summary>只读取值的配置源；键比较大小写不敏感，层级用冒号分隔。</summary>
    class IConfigurationProvider
    {
    public:
        /// <summary>虚析构保证经基类指针删除具体 provider 时资源被正确释放。</summary>
        virtual ~IConfigurationProvider() = default;

        /// <summary>按大小写不敏感的键查找值。</summary>
        /// <param name="key">完整层级键，如 "Logging:Level"。</param>
        /// <param name="out">命中时写入对应值的输出参数。</param>
        /// <returns>找到键返回 true，否则返回 false 且不修改 out。</returns>
        [[nodiscard]] virtual bool TryGet(const String& key, String& out) const = 0;

        /// <summary>列出本 provider 当前持有的全部键。</summary>
        /// <returns>键列表；顺序由具体 provider 决定，不保证已排序。</returns>
        [[nodiscard]] virtual Collections::List<String> Keys() const = 0;
    };

    /// <summary>可选接口：实现者能被 ConfigurationRoot::Reload 触发重新读取。</summary>
    /// <remarks>没有重新读取概念的 provider（如内存源）不应实现本接口。</remarks>
    class IRefreshableConfigurationProvider
    {
    public:
        /// <summary>虚析构保证经本接口指针删除对象时行为正确。</summary>
        virtual ~IRefreshableConfigurationProvider() = default;

        /// <summary>用构造或上次加载时保存的输入重新填充数据。</summary>
        /// <remarks>重新读取失败时保留原有数据，避免配置瞬间清空。</remarks>
        virtual void Refresh() = 0;
    };

    // ========================================================================
    //  InMemoryConfigurationProvider
    // ========================================================================
    /// <summary>用字典保存配置的内存源，键在写入时统一转小写。</summary>
    class InMemoryConfigurationProvider final : public IConfigurationProvider
    {
    public:
        /// <summary>构造空的内存源。</summary>
        InMemoryConfigurationProvider() = default;

        /// <summary>用已有键值字典初始化内存源。</summary>
        /// <param name="initial">初始条目；若多个键仅大小写不同，后遍历到的覆盖先前的。</param>
        explicit InMemoryConfigurationProvider(
            const Collections::Dictionary<String, String>& initial)
        {
            for (auto it = initial.Begin(); it != initial.End(); ++it)
            {
                Set(it->First, it->Second);
            }
        }

        /// <summary>写入或覆盖一个键值对。</summary>
        /// <param name="key">完整层级键；空白键被忽略。</param>
        /// <param name="value">要保存的值，按原样保留。</param>
        void Set(const String& key, const String& value)
        {
            const String normalized = Detail::NormalizeKey(key);
            if (!normalized.IsEmpty())
            {
                (void)values.InsertOrAssign(normalized, value);
            }
        }

        /// <summary>按大小写不敏感的键查找值。</summary>
        /// <param name="key">完整层级键。</param>
        /// <param name="out">命中时写入对应值。</param>
        /// <returns>找到返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& out) const override
        {
            const String* found = values.TryGetValue(Detail::NormalizeKey(key));
            if (found == nullptr)
            {
                return false;
            }
            out = *found;
            return true;
        }

        /// <summary>列出当前持有的全部小写键。</summary>
        /// <returns>键列表，顺序取决于内部字典。</returns>
        [[nodiscard]] Collections::List<String> Keys() const override
        {
            Collections::List<String> keys;
            for (auto it = values.Begin(); it != values.End(); ++it)
            {
                keys.PushBack(it->First);
            }
            return keys;
        }

        /// <summary>删除一个键；键不存在时不产生任何效果。</summary>
        /// <param name="key">待删除的完整层级键，大小写不敏感。</param>
        void Remove(const String& key)
        {
            (void)values.Remove(Detail::NormalizeKey(key));
        }

    private:
        /// <summary>以小写键保存的配置条目。</summary>
        Collections::Dictionary<String, String> values;
    };

    // ========================================================================
    //  EnvironmentVariablesProvider
    // ========================================================================
    /// <summary>读取进程环境变量的源；双下划线映射为层级冒号。</summary>
    class EnvironmentVariablesProvider final : public IConfigurationProvider,
                                                public IRefreshableConfigurationProvider
    {
    public:
        /// <summary>重新从进程环境读取；使用上一次 Load 的前缀。</summary>
        /// <remarks>未成功加载过时保持现有数据不变。</remarks>
        void Refresh() override
        {
            if (hasPrefix)
            {
                (void)Load(storedPrefix);
            }
        }

        /// <summary>枚举环境变量并映射到配置键；每次调用会清空旧数据。</summary>
        /// <param name="prefix">只接收以该前缀加双下划线开头的变量，如 "ASL" 匹配 "ASL__A__B"；
        /// 前缀末尾的下划线会被忽略。传空串时读入全部环境变量。</param>
        /// <returns>成功枚举到环境块返回 true；平台 API 失败返回 false。</returns>
        [[nodiscard]] bool Load(const String& prefix = String())
        {
            Collections::Dictionary<String, String> loaded;
            String basePrefix = prefix.ToLower();
            while (!basePrefix.IsEmpty() && basePrefix[basePrefix.Length() - 1] == '_')
            {
                basePrefix = basePrefix.SubString(0, basePrefix.Length() - 1);
            }

#if ASL_PLATFORM_WINDOWS
            wchar_t* block = ::GetEnvironmentStringsW();
            if (block == nullptr)
            {
                return false;
            }
            for (const wchar_t* entry = block; *entry != L'\0';)
            {
                const wchar_t* equals = entry;
                while (*equals != L'\0' && *equals != L'=')
                {
                    ++equals;
                }
                const wchar_t* end = equals;
                while (*end != L'\0')
                {
                    ++end;
                }
                if (*equals == L'=')
                {
                    const String name = FromWide(entry, static_cast<int>(equals - entry));
                    const String value = FromWide(equals + 1, static_cast<int>(end - equals - 1));
                    Apply(loaded, basePrefix, name, value);
                }
                entry = end + 1;
            }
            (void)::FreeEnvironmentStringsW(block);
#else
            extern char** environ;
            if (environ == nullptr)
            {
                return false;
            }
            for (char** entry = environ; *entry != nullptr; ++entry)
            {
                const char* equals = *entry;
                while (*equals != '\0' && *equals != '=')
                {
                    ++equals;
                }
                if (*equals == '=')
                {
                    const String name(*entry, static_cast<SizeType>(equals - *entry));
                    const String value(equals + 1);
                    Apply(loaded, basePrefix, name, value);
                }
            }
#endif
            values = loaded;
            storedPrefix = prefix;
            hasPrefix = true;
            return true;
        }

        /// <summary>按大小写不敏感的键查找值。</summary>
        /// <param name="key">完整层级键。</param>
        /// <param name="out">命中时写入对应值。</param>
        /// <returns>找到返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& out) const override
        {
            const String* found = values.TryGetValue(Detail::NormalizeKey(key));
            if (found == nullptr)
            {
                return false;
            }
            out = *found;
            return true;
        }

        /// <summary>列出当前持有的全部配置键。</summary>
        /// <returns>键列表，顺序取决于枚举顺序。</returns>
        [[nodiscard]] Collections::List<String> Keys() const override
        {
            Collections::List<String> keys;
            for (auto it = values.Begin(); it != values.End(); ++it)
            {
                keys.PushBack(it->First);
            }
            return keys;
        }

    private:
        /// <summary>把一条环境变量按前缀规则写入结果字典。</summary>
        /// <param name="target">要写入的字典。</param>
        /// <param name="basePrefix">已规范化的前缀，空串表示接收全部变量。</param>
        /// <param name="name">环境变量名，大小写任意。</param>
        /// <param name="value">环境变量值。</param>
        static void Apply(Collections::Dictionary<String, String>& target,
                          const String& basePrefix, const String& name, const String& value)
        {
            const String lowerName = name.ToLower();
            String rest;
            if (!basePrefix.IsEmpty())
            {
                if (!lowerName.StartsWith(basePrefix))
                {
                    return;
                }
                rest = lowerName.SubString(basePrefix.Length());
                if (rest.Length() < 3 || rest[0] != '_' || rest[1] != '_')
                {
                    return;
                }
                rest = rest.SubString(2);
            }
            else
            {
                rest = lowerName;
            }
            if (!rest.IsEmpty())
            {
                (void)target.InsertOrAssign(rest.Replace(String("__"), String(":")), value);
            }
        }

#if ASL_PLATFORM_WINDOWS
        /// <summary>把 Windows UTF-16 环境块片段转成 UTF-8 字符串。</summary>
        /// <param name="text">片段起始位置。</param>
        /// <param name="length">字符数，不含结尾 NUL。</param>
        /// <returns>转换后的字符串；转换失败返回空串。</returns>
        [[nodiscard]] static String FromWide(const wchar_t* text, int length)
        {
            if (text == nullptr || length <= 0)
            {
                return String();
            }
            const int bytes = ::WideCharToMultiByte(CP_UTF8, 0, text, length,
                                                     nullptr, 0, nullptr, nullptr);
            if (bytes <= 0)
            {
                return String();
            }
            Collections::List<char> buffer;
            buffer.Resize(static_cast<SizeType>(bytes));
            const int written = ::WideCharToMultiByte(CP_UTF8, 0, text, length,
                                                       buffer.Data(), bytes, nullptr, nullptr);
            return written > 0 ? String(buffer.Data(), static_cast<SizeType>(written)) : String();
        }
#endif

        /// <summary>以小写键保存的配置条目。</summary>
        Collections::Dictionary<String, String> values;
        /// <summary>最近一次成功加载使用的前缀，供 Refresh 复用。</summary>
        String storedPrefix;
        /// <summary>是否曾经成功加载过，决定 Refresh 是否执行。</summary>
        bool hasPrefix = false;
    };

    // ========================================================================
    //  CommandLineConfigurationProvider
    // ========================================================================
    /// <summary>解析命令行选项的源，支持多种前缀写法。</summary>
    /// <remarks>
    /// 支持 --key=value、--key value、/key:value 与单独的 --key（值为 true）。
    /// --key 后的下一个参数仅在它不以 -- 或 / 开头时才被当作值；
    /// 重复键由最后出现的选项覆盖。其他参数一律忽略。
    /// </remarks>
    class CommandLineConfigurationProvider final : public IConfigurationProvider,
                                                   public IRefreshableConfigurationProvider
    {
    public:
        /// <summary>解析一组命令行参数并替换现有数据。</summary>
        /// <param name="args">参数列表，可包含程序名等非选项参数。</param>
        /// <returns>解析入口总是返回 true；没有可识别选项时得到空配置。</returns>
        [[nodiscard]] bool Parse(const Collections::List<String>& args)
        {
            values.Clear();
            storedArgs = args;
            for (SizeType i = 0; i < args.Count(); ++i)
            {
                const String& argument = args[i];
                if (argument.StartsWith(String("--")))
                {
                    const String body = argument.SubString(2);
                    if (body.IsEmpty())
                    {
                        continue;
                    }
                    const SizeType equals = body.IndexOf('=');
                    if (equals != InvalidIndex)
                    {
                        Assign(body.SubString(0, equals), body.SubString(equals + 1));
                    }
                    else if (i + 1 < args.Count() && !LooksLikeOption(args[i + 1]))
                    {
                        Assign(body, args[++i]);
                    }
                    else
                    {
                        Assign(body, String("true"));
                    }
                }
                else if (argument.StartsWith(String("/")))
                {
                    const String body = argument.SubString(1);
                    if (body.IsEmpty())
                    {
                        continue;
                    }
                    const SizeType colon = body.IndexOf(':');
                    if (colon != InvalidIndex)
                    {
                        Assign(body.SubString(0, colon), body.SubString(colon + 1));
                    }
                    else
                    {
                        Assign(body, String("true"));
                    }
                }
            }
            return true;
        }

        /// <summary>用上一次 Parse 的参数重新解析。</summary>
        void Refresh() override
        {
            (void)Parse(storedArgs);
        }

        /// <summary>按大小写不敏感的键查找值。</summary>
        /// <param name="key">完整层级键。</param>
        /// <param name="out">命中时写入对应值。</param>
        /// <returns>找到返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& out) const override
        {
            const String* found = values.TryGetValue(Detail::NormalizeKey(key));
            if (found == nullptr)
            {
                return false;
            }
            out = *found;
            return true;
        }

        /// <summary>列出当前持有的全部配置键。</summary>
        /// <returns>键列表，顺序与命令行出现顺序一致。</returns>
        [[nodiscard]] Collections::List<String> Keys() const override
        {
            Collections::List<String> keys;
            for (auto it = values.Begin(); it != values.End(); ++it)
            {
                keys.PushBack(it->First);
            }
            return keys;
        }

    private:
        /// <summary>判断某个参数是否应视为新选项而不是前一个选项的值。</summary>
        /// <param name="argument">待判断的参数。</param>
        /// <returns>以双横线或斜线开头返回 true。</returns>
        [[nodiscard]] static bool LooksLikeOption(const String& argument)
        {
            return argument.StartsWith(String("--")) || argument.StartsWith(String("/"));
        }

        /// <summary>规范化键后写入或覆盖条目。</summary>
        /// <param name="key">选项名，允许大小写混合。</param>
        /// <param name="value">选项值，按原样保存。</param>
        void Assign(const String& key, const String& value)
        {
            const String normalized = Detail::NormalizeKey(key);
            if (!normalized.IsEmpty())
            {
                (void)values.InsertOrAssign(normalized, value);
            }
        }

        /// <summary>以小写键保存的配置条目。</summary>
        Collections::Dictionary<String, String> values;
        /// <summary>最近一次解析的原始参数，供 Refresh 复用。</summary>
        Collections::List<String> storedArgs;
    };

    // ========================================================================
    //  JsonConfigurationProvider
    // ========================================================================
    /// <summary>把嵌套 JSON 展开成层级配置键的源。</summary>
    class JsonConfigurationProvider final : public IConfigurationProvider,
                                            public IRefreshableConfigurationProvider
    {
    public:
        /// <summary>解析 JSON 文本并把对象与数组递归展开为扁平键。</summary>
        /// <param name="jsonText">待解析的 JSON 文本，根节点须为对象。</param>
        /// <param name="out">成功时写入展开结果，失败时保持原样。</param>
        /// <param name="error">成功时写为空串，失败时写入含偏移量的错误描述。</param>
        /// <returns>解析并展开成功返回 true；语法错误或根节点不是对象返回 false。</returns>
        [[nodiscard]] static bool Load(const String& jsonText, JsonConfigurationProvider& out,
                                       String& error)
        {
            Serialization::JsonValue root;
            String parseError;
            if (!Serialization::JsonValue::TryParse(jsonText, root, &parseError))
            {
                error = parseError;
                return false;
            }
            if (!root.IsObject())
            {
                error = String("JSON root must be an object");
                return false;
            }

            Collections::Dictionary<String, String> loaded;
            Flatten(root, String(), loaded);
            out.values = loaded;
            out.sourceText = jsonText;
            out.hasSource = true;
            error = String();
            return true;
        }

        /// <summary>用上一次成功加载的 JSON 文本重新展开。</summary>
        /// <remarks>未成功加载过时保持现有数据不变。</remarks>
        void Refresh() override
        {
            if (hasSource)
            {
                String ignored;
                (void)Load(sourceText, *this, ignored);
            }
        }

        /// <summary>按大小写不敏感的键查找值。</summary>
        /// <param name="key">完整层级键。</param>
        /// <param name="out">命中时写入对应值。</param>
        /// <returns>找到返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& out) const override
        {
            const String* found = values.TryGetValue(Detail::NormalizeKey(key));
            if (found == nullptr)
            {
                return false;
            }
            out = *found;
            return true;
        }

        /// <summary>列出当前持有的全部配置键。</summary>
        /// <returns>键列表，顺序取决于 JSON 成员顺序。</returns>
        [[nodiscard]] Collections::List<String> Keys() const override
        {
            Collections::List<String> keys;
            for (auto it = values.Begin(); it != values.End(); ++it)
            {
                keys.PushBack(it->First);
            }
            return keys;
        }

    private:
        /// <summary>递归展开一个 JSON 值，对象追加成员名、数组追加十进制下标。</summary>
        /// <param name="value">当前 JSON 节点。</param>
        /// <param name="prefix">父路径，根节点传空串。</param>
        /// <param name="output">累计写入的扁平键值字典。</param>
        static void Flatten(const Serialization::JsonValue& value, const String& prefix,
                            Collections::Dictionary<String, String>& output)
        {
            if (value.IsObject())
            {
                const Serialization::JsonValue::ObjectStorage& members = value.Members();
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    const String key = Detail::JoinKey(prefix, Detail::NormalizeKey(members[i].First));
                    if (!key.IsEmpty())
                    {
                        Flatten(members[i].Second, key, output);
                    }
                }
                return;
            }
            if (value.IsArray())
            {
                const Serialization::JsonValue::ArrayStorage& items = value.Items();
                for (SizeType i = 0; i < items.Count(); ++i)
                {
                    Flatten(items[i], Detail::JoinKey(prefix, Detail::IndexText(i)), output);
                }
                return;
            }
            if (!prefix.IsEmpty())
            {
                (void)output.InsertOrAssign(Detail::NormalizeKey(prefix), Detail::ScalarText(value));
            }
        }

        /// <summary>以小写键保存的配置条目。</summary>
        Collections::Dictionary<String, String> values;
        /// <summary>最近一次成功加载的 JSON 文本，供 Refresh 复用。</summary>
        String sourceText;
        /// <summary>是否曾经成功加载过。</summary>
        bool hasSource = false;
    };

    // ========================================================================
    //  ConfigurationRoot / ConfigurationView
    // ========================================================================
    class ConfigurationRoot;

    /// <summary>某个层级前缀的只读配置视图，不拥有 ConfigurationRoot。</summary>
    /// <remarks>视图持有的是裸指针，必须在对应的 root 之前销毁。</remarks>
    class ConfigurationView final
    {
    public:
        /// <summary>用相对键在所属节内查找值，找不到时返回给定默认值。</summary>
        /// <param name="relativeKey">相对于本节前缀的键，不带节前缀。</param>
        /// <param name="fallback">键不存在时返回的默认值。</param>
        /// <returns>命中的配置值或 fallback。</returns>
        [[nodiscard]] String GetString(const String& relativeKey,
                                       const String& fallback = String()) const;

        /// <summary>列出本节下所有键，已剥离节前缀并保持排序去重。</summary>
        /// <returns>相对键列表；本节没有键时返回空列表。</returns>
        [[nodiscard]] Collections::List<String> Keys() const;

    private:
        /// <summary>字段 <c>ConfigurationRoot</c>：保存所属类型的状态。</summary>
        friend class ConfigurationRoot;

        /// <summary>用所属 root 与已规范化的节前缀构造视图。</summary>
        /// <param name="owner">提供数据的 root，不得为空。</param>
        /// <param name="sectionPrefix">已转小写的节前缀。</param>
        ConfigurationView(const ConfigurationRoot* owner, String sectionPrefix)
            : root(owner)
            , prefix(std::move(sectionPrefix))
        {}

        /// <summary>提供数据的配置根节点，仅作观察。</summary>
        const ConfigurationRoot* root;
        /// <summary>本节对应的小写前缀。</summary>
        String prefix;
    };

    /// <summary>按加入顺序叠加多个配置源的只读视图。</summary>
    /// <remarks>
    /// 后加入的 provider 优先级更高；默认不接管外部 provider 的所有权，
    /// 调用方必须保证外部 provider 的生命周期长于本对象。
    /// 析构时只释放通过 owns 参数移交或由 builder 转移而来的 provider。
    /// </remarks>
    class ConfigurationRoot final
    {
    public:
        /// <summary>构造不含任何配置源的空 root。</summary>
        ConfigurationRoot() = default;

        /// <summary>析构时释放被本对象拥有的配置源。</summary>
        ~ConfigurationRoot() = default;

        /// <summary>构造 <c>ConfigurationRoot</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ConfigurationRoot&amp;</c>。</param>
        ConfigurationRoot(const ConfigurationRoot&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ConfigurationRoot&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ConfigurationRoot& operator=(const ConfigurationRoot&) = delete;

        /// <summary>移动构造，把配置源所有权转移到新对象。</summary>
        /// <param name="other">源对象，移动后不再持有配置源。</param>
        ConfigurationRoot(ConfigurationRoot&& other) noexcept = default;

        /// <summary>移动赋值，先释放本对象已有的配置源再接管源对象的内容。</summary>
        /// <param name="other">源对象，移动后不再持有配置源。</param>
        /// <returns>本对象的引用。</returns>
        ConfigurationRoot& operator=(ConfigurationRoot&& other) noexcept = default;

        /// <summary>追加一个配置源；后加入者在查询时优先。</summary>
        /// <param name="provider">配置源指针，不可为空。</param>
        /// <param name="owns">为 true 时本对象负责在析构时释放该 provider；
        /// 默认 false，适用于栈上或由其他对象持有的外部 provider。</param>
        void AddProvider(IConfigurationProvider* provider, bool owns = false)
        {
            if (provider == nullptr)
            {
                return;
            }
            providers.PushBack(provider);
            if (owns)
            {
                owned.PushBack(Memory::UniquePointer<IConfigurationProvider>(provider));
            }
        }

        /// <summary>按从高到低的优先级查找键。</summary>
        /// <param name="key">完整层级键，大小写不敏感。</param>
        /// <param name="out">命中时写入值。</param>
        /// <returns>任一 provider 命中即返回 true；全部未命中返回 false。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& out) const
        {
            const String normalized = Detail::NormalizeKey(key);
            for (SizeType i = providers.Count(); i > 0; --i)
            {
                if (providers[i - 1]->TryGet(normalized, out))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>读取字符串值。</summary>
        /// <param name="key">完整层级键，大小写不敏感。</param>
        /// <param name="fallback">键不存在时返回的默认值。</param>
        /// <returns>命中的配置值或 fallback。</returns>
        [[nodiscard]] String GetString(const String& key,
                                       const String& fallback = String()) const
        {
            String value;
            return TryGet(key, value) ? value : fallback;
        }

        /// <summary>读取布尔值，识别 1/0 与 true/false（大小写不敏感）。</summary>
        /// <param name="key">完整层级键。</param>
        /// <param name="fallback">键缺失或文本无法解析时返回的默认值。</param>
        /// <returns>解析得到的布尔值或 fallback。</returns>
        [[nodiscard]] bool GetBool(const String& key, bool fallback = false) const
        {
            String text;
            bool result = fallback;
            return TryGet(key, text) && Text::TryLexicalCast<bool>(text, result)
                ? result : fallback;
        }

        /// <summary>读取 64 位整数，仅接受十进制整串。</summary>
        /// <param name="key">完整层级键。</param>
        /// <param name="fallback">键缺失、溢出或文本无法解析时返回的默认值。</param>
        /// <returns>解析得到的整数或 fallback。</returns>
        [[nodiscard]] Int64 GetInt64(const String& key, Int64 fallback = 0) const
        {
            String text;
            Int64 result = fallback;
            return TryGet(key, text) && Text::TryLexicalCast<Int64>(text, result)
                ? result : fallback;
        }

        /// <summary>读取双精度浮点数，小数点按不变文化的点号解释。</summary>
        /// <param name="key">完整层级键。</param>
        /// <param name="fallback">键缺失或文本无法解析时返回的默认值。</param>
        /// <returns>解析得到的浮点数或 fallback。</returns>
        [[nodiscard]] double GetDouble(const String& key, double fallback = 0.0) const
        {
            String text;
            double result = fallback;
            return TryGet(key, text) && Text::TryLexicalCast<double>(text, result)
                ? result : fallback;
        }

        /// <summary>汇总所有 provider 的键，去重并按字典序升序排列。</summary>
        /// <returns>去重排序后的键列表。</returns>
        [[nodiscard]] Collections::List<String> Keys() const
        {
            Collections::Dictionary<String, bool> seen;
            const SizeType providersCount = providers.Count();
            for (SizeType i = 0; i < providersCount; ++i)
            {
                const Collections::List<String> providerKeys = providers[i]->Keys();
                for (SizeType j = 0; j < providerKeys.Count(); ++j)
                {
                    (void)seen.InsertOrAssign(Detail::NormalizeKey(providerKeys[j]), true);
                }
            }
            Collections::List<String> result;
            for (auto it = seen.Begin(); it != seen.End(); ++it)
            {
                result.PushBack(it->First);
            }
            result.Sort([](const String& left, const String& right)
            {
                return left.CompareTo(right) < 0;
            });
            return result;
        }

        /// <summary>取得某个层级前缀的只读视图。</summary>
        /// <param name="prefix">节前缀，大小写不敏感；空串表示整棵配置树。</param>
        /// <returns>绑定到本 root 的视图；调用方须保证视图不比本 root 活得更久。</returns>
        [[nodiscard]] ConfigurationView GetSection(const String& prefix) const;

        /// <summary>通知所有支持刷新的 provider 重新读取其原始输入。</summary>
        /// <remarks>未实现 IRefreshableConfigurationProvider 的源保持不变；刷新失败保留旧值。</remarks>
        void Reload()
        {
            for (SizeType i = 0; i < providers.Count(); ++i)
            {
                auto* refreshable = dynamic_cast<IRefreshableConfigurationProvider*>(providers[i]);
                if (refreshable != nullptr)
                {
                    refreshable->Refresh();
                }
            }
        }

    private:
        /// <summary>全部配置源，按加入顺序存放，末尾者优先级最高。</summary>
        Collections::List<IConfigurationProvider*> providers;
        /// <summary>由本对象负责释放的配置源，与 providers 中的指针共享所有权语义。</summary>
        Collections::List<Memory::UniquePointer<IConfigurationProvider>> owned;
    };

    /// <summary>函数 <c>GetString</c>：按参数完成对应操作。</summary>
    /// <param name="relativeKey">输入参数 <c>relativeKey</c>。</param>
    /// <param name="fallback">输入参数 <c>fallback</c>。</param>
    /// <returns>操作结果。</returns>
    inline String ConfigurationView::GetString(const String& relativeKey,
                                                  const String& fallback) const
    {
        return root->GetString(Detail::JoinKey(prefix, relativeKey), fallback);
    }

    /// <summary>函数 <c>Keys</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<String> ConfigurationView::Keys() const
    {
        Collections::List<String> result;
        const Collections::List<String> all = root->Keys();
        if (prefix.IsEmpty())
        {
            return all;
        }
        const String sectionPrefix = prefix + String(":");
        for (SizeType i = 0; i < all.Count(); ++i)
        {
            if (all[i].StartsWith(sectionPrefix))
            {
                result.PushBack(all[i].SubString(sectionPrefix.Length()));
            }
        }
        return result;
    }

    /// <summary>函数 <c>GetSection</c>：按参数完成对应操作。</summary>
    /// <param name="prefix">输入参数 <c>prefix</c>。</param>
    /// <returns>操作结果。</returns>
    inline ConfigurationView ConfigurationRoot::GetSection(const String& prefix) const
    {
        return ConfigurationView(this, Detail::NormalizeKey(prefix));
    }

    // ========================================================================
    //  ConfigurationBuilder
    // ========================================================================
    /// <summary>按顺序组装配置源，并把所有权一次性移交给 Build 返回的 root。</summary>
    class ConfigurationBuilder final
    {
    public:
        /// <summary>构造不含配置源的 builder。</summary>
        ConfigurationBuilder() = default;

        /// <summary>构造 <c>ConfigurationBuilder</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ConfigurationBuilder&amp;</c>。</param>
        ConfigurationBuilder(const ConfigurationBuilder&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ConfigurationBuilder&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ConfigurationBuilder& operator=(const ConfigurationBuilder&) = delete;

        /// <summary>移动构造，把尚未移交的配置源转移到新 builder。</summary>
        /// <param name="other">源 builder，移动后不再持有配置源。</param>
        ConfigurationBuilder(ConfigurationBuilder&& other) noexcept = default;

        /// <summary>移动赋值，接管源 builder 尚未移交的配置源。</summary>
        /// <param name="other">源 builder，移动后不再持有配置源。</param>
        /// <returns>本对象的引用。</returns>
        ConfigurationBuilder& operator=(ConfigurationBuilder&& other) noexcept = default;

        /// <summary>加入一个空的内存源，可用返回前的引用继续写入——如需写入请改用 provider 指针。</summary>
        /// <returns>本 builder 的引用，支持链式调用。</returns>
        ConfigurationBuilder& AddInMemory()
        {
            providers.PushBack(Memory::MakeUnique<InMemoryConfigurationProvider>());
            return *this;
        }

        /// <summary>加入环境变量源并立即加载。</summary>
        /// <param name="prefix">要剥离的环境变量前缀，如 "ASL"；空串读入全部变量。</param>
        /// <returns>本 builder 的引用；加载失败时该源为空。</returns>
        ConfigurationBuilder& AddEnvironmentVariables(const String& prefix = String())
        {
            auto provider = Memory::MakeUnique<EnvironmentVariablesProvider>();
            (void)provider->Load(prefix);
            providers.PushBack(std::move(provider));
            return *this;
        }

        /// <summary>加入命令行源并立即解析参数。</summary>
        /// <param name="args">命令行参数列表。</param>
        /// <returns>本 builder 的引用，支持链式调用。</returns>
        ConfigurationBuilder& AddCommandLine(const Collections::List<String>& args)
        {
            auto provider = Memory::MakeUnique<CommandLineConfigurationProvider>();
            (void)provider->Parse(args);
            providers.PushBack(std::move(provider));
            return *this;
        }

        /// <summary>加入 JSON 源并立即展开；解析失败时不加入任何源。</summary>
        /// <param name="jsonText">待解析的 JSON 文本。</param>
        /// <param name="error">成功时写为空串，失败时写入错误描述。</param>
        /// <returns>本 builder 的引用；调用方可检查 error 判断是否加入成功。</returns>
        ConfigurationBuilder& AddJson(const String& jsonText, String& error)
        {
            auto provider = Memory::MakeUnique<JsonConfigurationProvider>();
            if (JsonConfigurationProvider::Load(jsonText, *provider, error))
            {
                providers.PushBack(std::move(provider));
            }
            return *this;
        }

        /// <summary>交出全部配置源的所有权并构造 root；builder 随后变为空。</summary>
        /// <returns>拥有全部已加入配置源的 root；重复调用只会得到空 root。</returns>
        [[nodiscard]] ConfigurationRoot Build()
        {
            ConfigurationRoot root;
            for (SizeType i = 0; i < providers.Count(); ++i)
            {
                if (providers[i] != nullptr)
                {
                    root.AddProvider(providers[i].Get(), true);
                    (void)providers[i].Release();
                }
            }
            providers.Clear();
            return root;
        }

        /// <summary>返回尚未移交的配置源数量。</summary>
        /// <returns>已加入但尚未被 Build 取走的配置源个数。</returns>
        [[nodiscard]] SizeType ProviderCount() const noexcept
        {
            return providers.Count();
        }

    private:
        /// <summary>builder 持有的配置源，Build 时逐个释放所有权。</summary>
        Collections::List<Memory::UniquePointer<IConfigurationProvider>> providers;
    };

    // ========================================================================
    //  ConfigurationChangeToken
    // ========================================================================
    /// <summary>一次性变更通知令牌：首次触发后回调只执行一次，之后不再触发。</summary>
    /// <remarks>
    /// 回调按注册顺序调用；RaiseChanged 之前注册的回调在首次触发时执行，
    /// 之后的回调不再执行（可在注册前先检查 HasChanged）。回调抛出的异常不会传播。
    /// </remarks>
    class ConfigurationChangeToken final
    {
    public:
        /// <summary>首次触发所有已注册回调并把状态置为已变更；重复调用无效。</summary>
        void RaiseChanged()
        {
            if (changed)
            {
                return;
            }
            changed = true;
            for (SizeType i = 0; i < callbacks.Count(); ++i)
            {
                (void)callbacks[i].TryInvoke();
            }
            callbacks.Clear();
        }

        /// <summary>判断令牌是否已经触发过。</summary>
        /// <returns>触发过返回 true，否则返回 false。</returns>
        [[nodiscard]] bool HasChanged() const noexcept
        {
            return changed;
        }

        /// <summary>注册一个无参回调。</summary>
        /// <param name="callback">要注册的委托，可为空委托（触发时跳过）。</param>
        /// <remarks>令牌已触发后注册不会被调用。</remarks>
        void AddCallback(Delegate<void()> callback)
        {
            if (changed)
            {
                return;
            }
            callbacks.PushBack(std::move(callback));
        }

    private:
        /// <summary>已注册且尚未执行的回调。</summary>
        Collections::List<Delegate<void()>> callbacks;
        /// <summary>是否已经触发过变更。</summary>
        bool changed = false;
    };

}  // namespace ASL::Configuration

#if defined(__clang__)
    #pragma clang diagnostic pop
#endif
