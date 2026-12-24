#pragma once

// ============================================================================
//  ASL/Formats/EnvFile.h
//  dotenv（.env）文件解析与写出
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Formats 下已有 INI / TOML / YAML，但部署与本地开发最常用的 .env 仍缺位：它看起来
//  像 INI，语义却不同——值支持单/双引号、双引号内变量展开、行尾注释与可选的
//  export 前缀。把它们当 INI 解析会得到带引号的字面量，配置悄悄失效。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * KEY=VALUE、可选 "export " 前缀、整行注释与行尾注释、空行、CRLF/LF/CR、BOM；
//  * 单引号原样、双引号转义（\n \r \t \\ \"）并展开 $VAR / ${VAR}；
//  * 变量只展开到"本文件中此前已定义的键"，不会读取进程环境（避免部署串味）；
//  * 未定义变量可配置为置空或原样保留；重复键可拒绝或覆盖。
//
//  失败语义
//  --------------------------------------------------------------------------
//  Parse 失败时清空文档并返回带行号的 error；Serialize 总是成功。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>

namespace ASL::Formats
{
    /// <summary>dotenv 解析与写出的策略。</summary>
    struct EnvFileOptions final
    {
        /// <summary>是否接受行首的 "export " 前缀。</summary>
        bool AllowExportPrefix = true;
        /// <summary>是否跳过以 '#' 开头的整行注释。</summary>
        bool AllowComments = true;
        /// <summary>是否解析未引号值中的行尾注释（要求 '#' 前有空白）。</summary>
        bool AllowInlineComments = true;
        /// <summary>是否展开双引号值中的 $VAR 与 ${VAR}。</summary>
        bool ExpandVariables = true;
        /// <summary>变量未定义时是否保留原始文本；为 false 时替换为空串。</summary>
        bool KeepUndefinedVariables = false;
        /// <summary>遇到重复键时是否允许后者覆盖前者。</summary>
        bool AllowDuplicateKeys = true;
        /// <summary>写出时使用的行尾。</summary>
        String LineEnding = String("\n");
    };

    // ========================================================================
    //  EnvDocument
    // ========================================================================
    /// <summary>一份 dotenv 文档：按键保存最终值，可解析、修改、重新序列化。</summary>
    /// <remarks>
    /// 变量展开按出现顺序进行，因此后定义的变量不会影响前面的值；这样同一份文件
    /// 无论从第一行读到最后一行，还是逐条写入，结果都一致。
    /// </remarks>
    class EnvDocument final
    {
    private:
        /// <summary>一个键及其解析后的值。</summary>
        struct Entry
        {
            /// <summary>键名（原样）。</summary>
            String Name;
            /// <summary>解析后的值（变量已展开、引号已去除）。</summary>
            String Value;
        };

        /// <summary>解析与写出策略。</summary>
        EnvFileOptions options_;
        /// <summary>按首次出现顺序保存的条目。</summary>
        Collections::List<Entry> entries_;
        /// <summary>键名到序号的索引。</summary>
        Collections::Dictionary<String, SizeType> index_;

        /// <summary>生成带行号的错误串。</summary>
        /// <param name="line">从 1 开始的行号。</param>
        /// <param name="reason">错误原因。</param>
        /// <param name="error">输出串。</param>
        static void SetError(SizeType line, const char* reason, String& error)
        {
            char prefix[48];
            std::snprintf(prefix, sizeof(prefix), "dotenv line %llu: ",
                          static_cast<unsigned long long>(line));
            error = String(prefix) + String(reason);
        }

        /// <summary>在已有条目中展开变量引用。</summary>
        /// <param name="text">待展开的文本。</param>
        /// <returns>展开后的文本。</returns>
        /// <remarks>
        /// 只查本文件此前已定义的键；不读进程环境。这保证同一份 .env 在 CI、容器、
        /// 开发机上的解析结果只取决于文件内容，不会因为外部环境变量不同而漂移。
        /// </remarks>
        [[nodiscard]] String Expand(const String& text) const noexcept
        {
            String result;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                if (text[index] != '$' || index + 1 >= text.Length())
                {
                    const char current = text[index];
                    result += String(&current, 1);
                    ++index;
                    continue;
                }

                SizeType nameStart = index + 1;
                SizeType nameEnd = nameStart;
                if (text[nameStart] == '{')
                {
                    ++nameStart;
                    nameEnd = nameStart;
                    while (nameEnd < text.Length() && text[nameEnd] != '}')
                    {
                        ++nameEnd;
                    }
                    if (nameEnd >= text.Length())
                    {
                        // 缺少右花括号：把 '$' 当字面量，后面的文本照常处理。
                        result += String("$");
                        ++index;
                        continue;
                    }
                    const String name = text.SubString(nameStart, nameEnd - nameStart);
                    SizeType found = 0;
                    if (index_.TryGetValue(name, found))
                    {
                        result += entries_[found].Value;
                    }
                    else if (options_.KeepUndefinedVariables)
                    {
                        result += String("$");
                        result += text.SubString(index + 1, nameEnd - index);
                    }
                    index = nameEnd + 1;
                    continue;
                }

                while (nameEnd < text.Length() &&
                       ((text[nameEnd] >= 'A' && text[nameEnd] <= 'Z') ||
                        (text[nameEnd] >= 'a' && text[nameEnd] <= 'z') ||
                        (text[nameEnd] >= '0' && text[nameEnd] <= '9') ||
                        text[nameEnd] == '_'))
                {
                    ++nameEnd;
                }
                if (nameEnd == nameStart)
                {
                    result += String("$");
                    ++index;
                    continue;
                }
                const String name = text.SubString(nameStart, nameEnd - nameStart);
                SizeType found = 0;
                if (index_.TryGetValue(name, found))
                {
                    result += entries_[found].Value;
                }
                else if (options_.KeepUndefinedVariables)
                {
                    result += text.SubString(index, nameEnd - index);
                }
                index = nameEnd;
            }
            return result;
        }

        /// <summary>解析等号右侧的值。</summary>
        /// <param name="raw">等号右侧原文。</param>
        /// <param name="line">当前行号。</param>
        /// <param name="value">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool ParseValue(const String& raw, SizeType line, String& value, String& error) const
        {
            const String trimmed = String(raw.Trim());
            value = String();
            if (trimmed.IsEmpty())
            {
                return true;
            }

            if (trimmed[0] == '\'')
            {
                const SizeType close = trimmed.IndexOf('\'', 1);
                if (close == static_cast<SizeType>(-1))
                {
                    SetError(line, "unterminated single-quoted value", error);
                    return false;
                }
                value = trimmed.SubString(1, close - 1);   // 单引号内不做转义与展开
                return true;
            }

            if (trimmed[0] != '"')
            {
                SizeType end = trimmed.Length();
                if (options_.AllowInlineComments)
                {
                    // '#' 只有前面是空白才是注释，"a#b" 仍然是值的一部分。
                    for (SizeType index = 1; index < trimmed.Length(); ++index)
                    {
                        if (trimmed[index] == '#' &&
                            (trimmed[index - 1] == ' ' || trimmed[index - 1] == '\t'))
                        {
                            end = index;
                            break;
                        }
                    }
                }
                const String plain = String(trimmed.SubString(0, end).Trim());
                value = options_.ExpandVariables ? Expand(plain) : plain;
                return true;
            }

            SizeType index = 1;
            while (index < trimmed.Length())
            {
                const char ch = trimmed[index];
                if (ch == '"')
                {
                    const String tail = String(trimmed.SubString(index + 1).Trim());
                    if (!tail.IsEmpty() && (!options_.AllowInlineComments || tail[0] != '#'))
                    {
                        SetError(line, "unexpected text after quoted value", error);
                        return false;
                    }
                    value = options_.ExpandVariables ? Expand(value) : value;
                    return true;
                }
                if (ch == '\\' && index + 1 < trimmed.Length())
                {
                    const char next = trimmed[index + 1];
                    switch (next)
                    {
                    case 'n': value += String("\n"); break;
                    case 'r': value += String("\r"); break;
                    case 't': value += String("\t"); break;
                    case '"': value += String("\""); break;
                    case '\\': value += String("\\"); break;
                    default:
                        SetError(line, "unsupported escape sequence", error);
                        return false;
                    }
                    index += 2;
                    continue;
                }
                value += String(&ch, 1);
                ++index;
            }
            SetError(line, "unterminated double-quoted value", error);
            return false;
        }

        /// <summary>写出时判断值是否需要加引号。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>需要引号返回 true。</returns>
        [[nodiscard]] static bool NeedsQuotes(const String& value) noexcept
        {
            if (value.IsEmpty())
            {
                return true;
            }
            if (value[0] == ' ' || value[0] == '\t' ||
                value[value.Length() - 1] == ' ' || value[value.Length() - 1] == '\t')
            {
                return true;
            }
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                const char ch = value[index];
                if (ch == '"' || ch == '\'' || ch == '\\' || ch == '\r' ||
                    ch == '\n' || ch == '#' || ch == '$')
                {
                    return true;
                }
            }
            return false;
        }

    public:
        /// <summary>构造空文档。</summary>
        /// <param name="options">解析与写出策略。</param>
        explicit EnvDocument(EnvFileOptions options = EnvFileOptions())
            : options_(options)
        {}

        /// <summary>解析 .env 文本。</summary>
        /// <param name="text">完整文件内容。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true；失败时文档清空。</returns>
        /// <remarks>
        /// 键名只允许字母、数字与下划线；这不是苛求——shell 的环境变量本来就不能
        /// 包含空格或等号，接受它们只会生成无法被任何进程使用的键。
        /// </remarks>
        bool Parse(const String& text, String& error)
        {
            error = String();
            entries_.Clear();
            index_.Clear();

            SizeType position = 0;
            if (text.Length() >= 3 &&
                static_cast<UInt8>(text[0]) == 0xEFu &&
                static_cast<UInt8>(text[1]) == 0xBBu &&
                static_cast<UInt8>(text[2]) == 0xBFu)
            {
                position = 3;
            }

            SizeType line = 1;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                const SizeType lineStart = position;
                while (position < text.Length() && text[position] != '\n' && text[position] != '\r')
                {
                    ++position;
                }
                const String raw = text.SubString(lineStart, position - lineStart);
                if (position < text.Length())
                {
                    if (text[position] == '\r' && position + 1 < text.Length() &&
                        text[position + 1] == '\n')
                    {
                        position += 2;
                    }
                    else
                    {
                        ++position;
                    }
                }

                String content = String(raw.Trim());
                if (content.IsEmpty())
                {
                    ++line;
                    continue;
                }
                if (options_.AllowComments && content[0] == '#')
                {
                    ++line;
                    continue;
                }
                if (options_.AllowExportPrefix && content.StartsWith(String("export ")))
                {
                    content = String(content.SubString(7).Trim());
                }

                const SizeType equals = content.IndexOf('=');
                if (equals == static_cast<SizeType>(-1) || equals == 0)
                {
                    SetError(line, "expected KEY=VALUE", error);
                    entries_.Clear();
                    index_.Clear();
                    return false;
                }
                const String key = String(content.SubString(0, equals).Trim());
                for (SizeType i = 0; i < key.Length(); ++i)
                {
                    const char ch = key[i];
                    const bool valid = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                                       (ch >= '0' && ch <= '9') || ch == '_';
                    if (!valid)
                    {
                        SetError(line, "invalid character in key", error);
                        entries_.Clear();
                        index_.Clear();
                        return false;
                    }
                }

                String value;
                if (!ParseValue(content.SubString(equals + 1), line, value, error))
                {
                    entries_.Clear();
                    index_.Clear();
                    return false;
                }

                SizeType existing = 0;
                if (index_.TryGetValue(key, existing))
                {
                    if (!options_.AllowDuplicateKeys)
                    {
                        SetError(line, "duplicate key", error);
                        entries_.Clear();
                        index_.Clear();
                        return false;
                    }
                    entries_[existing].Value = value;
                }
                else
                {
                    Entry entry;
                    entry.Name = key;
                    entry.Value = value;
                    index_.SetItem(key, entries_.Count());
                    entries_.Add(entry);
                }
                ++line;
            }
            return true;
        }

        /// <summary>序列化为 .env 文本。</summary>
        /// <returns>按键首次出现顺序写出的内容。</returns>
        [[nodiscard]] String Serialize() const
        {
            String output;
            const SizeType entries_Count = entries_.Count();
            for (SizeType i = 0; i < entries_Count; ++i)
            {
                output += entries_[i].Name;
                output += String("=");
                const String& value = entries_[i].Value;
                if (!NeedsQuotes(value))
                {
                    output += value;
                }
                else
                {
                    output += String("\"");
                    for (SizeType j = 0; j < value.Length(); ++j)
                    {
                        const char ch = value[j];
                        switch (ch)
                        {
                        case '\n': output += String("\\n"); break;
                        case '\r': output += String("\\r"); break;
                        case '\t': output += String("\\t"); break;
                        case '"': output += String("\\\""); break;
                        case '\\': output += String("\\\\"); break;
                        default: output += String(&ch, 1); break;
                        }
                    }
                    output += String("\"");
                }
                output += options_.LineEnding;
            }
            return output;
        }

        /// <summary>判断键是否存在。</summary>
        /// <param name="key">键名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const String& key) const noexcept
        {
            SizeType index = 0;
            return index_.TryGetValue(key, index);
        }

        /// <summary>取得键数量。</summary>
        /// <returns>文档中的键个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries_.Count();
        }

        /// <summary>按键名读取值。</summary>
        /// <param name="key">键名。</param>
        /// <param name="defaultValue">缺失时返回的值。</param>
        /// <returns>找到返回值，否则返回默认值。</returns>
        [[nodiscard]] String Get(const String& key, const String& defaultValue = String()) const noexcept
        {
            SizeType index = 0;
            if (!index_.TryGetValue(key, index))
            {
                return defaultValue;
            }
            return entries_[index].Value;
        }

        /// <summary>取得第 index 个键名。</summary>
        /// <param name="index">键序号。</param>
        /// <returns>键名；越界返回空串。</returns>
        [[nodiscard]] String KeyAt(SizeType index) const noexcept
        {
            return (index < entries_.Count()) ? entries_[index].Name : String();
        }

        /// <summary>设置键值；键不存在时追加。</summary>
        /// <param name="key">键名，不能为空且只能含字母、数字与下划线。</param>
        /// <param name="value">值。</param>
        /// <returns>成功返回 true；键名非法返回 false。</returns>
        bool Set(const String& key, const String& value)
        {
            if (key.IsEmpty())
            {
                return false;
            }
            const SizeType keyLength = key.Length();
            for (SizeType i = 0; i < keyLength; ++i)
            {
                const char ch = key[i];
                const bool valid = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                                   (ch >= '0' && ch <= '9') || ch == '_';
                if (!valid)
                {
                    return false;
                }
            }
            SizeType index = 0;
            if (index_.TryGetValue(key, index))
            {
                entries_[index].Value = value;
            }
            else
            {
                Entry entry;
                entry.Name = key;
                entry.Value = value;
                index_.SetItem(key, entries_.Count());
                entries_.Add(entry);
            }
            return true;
        }

        /// <summary>删除一个键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true；不存在返回 false。</returns>
        bool Remove(const String& key)
        {
            SizeType index = 0;
            if (!index_.TryGetValue(key, index))
            {
                return false;
            }
            entries_.RemoveAt(static_cast<Int32>(index));
            index_.Clear();
            for (SizeType i = 0; i < entries_.Count(); ++i)
            {
                index_.SetItem(entries_[i].Name, i);
            }
            return true;
        }

        /// <summary>清空文档。</summary>
        void Clear() noexcept
        {
            entries_.Clear();
            index_.Clear();
        }
    };
}  // namespace ASL::Formats
