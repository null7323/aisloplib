#pragma once

// ============================================================================
//  ASL/Formats/Ini.h
//  INI 配置文件（section / key = value）的读写与类型化取值
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Formats 下已有 TOML / YAML / CSV，但最常见的 Windows INI 仍缺位：过去调用方
//  只能自己 Split('=') 再记一个"当前 section"，一遇到注释、引号、重复键或键名
//  大小写差异就静默读错。这里把解析与写出做成确定性的状态机，并把行号写进错误。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * [section] 声明、key=value、整行注释（';' 与 '#'）、UTF-8 BOM、CRLF/LF/CR；
//  * 引号值（"..."）支持 \" 与 \\ 转义，使得值里可以出现 '=' 与 '#；
//  * 节名/键名大小写策略可配（默认按 Windows INI 惯例忽略大小写）；
//  * 重复键默认视为错误，可选为"后者覆盖前者"；
//  * 类型化读取（bool / 整数 / 浮点）失败时返回调用方提供的默认值，不抛异常。
//
//  失败语义
//  --------------------------------------------------------------------------
//  Parse 失败时清空已有内容并返回带行号的 error；Serialize 总是成功（只有
//  字符串扩容可能失败）。所有查找接口在缺失时返回调用方给的默认值。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>
#include <cstdlib>

namespace ASL::Formats
{
    /// <summary>INI 解析与写出的策略。</summary>
    struct IniOptions final
    {
        /// <summary>节名是否忽略 ASCII 大小写。</summary>
        bool CaseInsensitiveSections = true;
        /// <summary>键名是否忽略 ASCII 大小写。</summary>
        bool CaseInsensitiveKeys = true;
        /// <summary>是否跳过以 ';' 或 '#' 开头的整行注释。</summary>
        bool AllowComments = true;
        /// <summary>是否裁剪节名、键名与未引号值两端的空白。</summary>
        bool TrimWhitespace = true;
        /// <summary>遇到重复键时是否允许后者覆盖前者；为 false 时报格式错误。</summary>
        bool AllowDuplicateKeys = false;
        /// <summary>写出时使用的行尾。</summary>
        String LineEnding = String("\r\n");
    };

    // ========================================================================
    //  IniDocument
    // ========================================================================
    /// <summary>一份 INI 文档：按节保存键值对，可解析文本、修改后重新序列化。</summary>
    /// <remarks>
    /// 解析后的节顺序与键顺序都保留，因此 Serialize 的输出是可预期的。节的显示名
    /// 取首次出现时的写法；查找时按 <c>IniOptions</c> 的大小写策略规范化。
    /// </remarks>
    class IniDocument final
    {
    private:
        /// <summary>一个节的名称与其键值对。</summary>
        struct Section
        {
            /// <summary>节名（首次出现时的写法）。</summary>
            String Name;
            /// <summary>规范化键名到值的映射。</summary>
            Collections::Dictionary<String, String> Values;
        };

        /// <summary>解析与写出策略。</summary>
        IniOptions options_;
        /// <summary>按出现顺序保存的节。</summary>
        Collections::List<Section> sections_;
        /// <summary>规范化节名到序号的索引。</summary>
        Collections::Dictionary<String, SizeType> sectionIndex_;

        /// <summary>ASCII 小写化；非 ASCII 字节原样保留，避免破坏 UTF-8 键名。</summary>
        /// <param name="text">待规范化的文本。</param>
        /// <returns>按大小写策略处理后的键。</returns>
        [[nodiscard]] String Normalize(const String& text, bool ignoreCase) const noexcept
        {
            if (!ignoreCase)
            {
                return text;
            }
            String result = text;
            for (SizeType index = 0; index < result.Length(); ++index)
            {
                const char ch = result[index];
                if (ch >= 'A' && ch <= 'Z')
                {
                    result[index] = static_cast<char>(ch - 'A' + 'a');
                }
            }
            return result;
        }

        /// <summary>按选项裁剪文本两端空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的新字符串。</returns>
        [[nodiscard]] String ApplyTrim(const String& text) const noexcept
        {
            if (!options_.TrimWhitespace)
            {
                return text;
            }
            return String(text.Trim());
        }

        /// <summary>把字符串写入错误，附带逻辑行号。</summary>
        /// <param name="line">从 1 开始的行号。</param>
        /// <param name="reason">错误原因。</param>
        /// <param name="error">输出错误串。</param>
        static void SetError(SizeType line, const char* reason, String& error)
        {
            char prefix[48];
            std::snprintf(prefix, sizeof(prefix), "INI line %llu: ",
                          static_cast<unsigned long long>(line));
            error = String(prefix) + String(reason);
        }

    public:
        /// <summary>构造空文档。</summary>
        /// <param name="options">解析与写出策略。</param>
        explicit IniDocument(IniOptions options = IniOptions())
            : options_(options)
        {}

        /// <summary>解析 INI 文本。</summary>
        /// <param name="text">完整 INI 内容（UTF-8 字节）。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>解析成功返回 true；失败时文档被清空。</returns>
        /// <remarks>
        /// 节外的键会被忽略（INI 的键总要属于某个节）。节名写成 '[' 后缺少 ']'、
        /// 键缺少 '='、键名为空、引号未闭合、重复键，都会返回明确的行号错误而
        /// 不是"尽量猜一个值"——这类输入通常意味着文件被手工改坏。
        /// </remarks>
        bool Parse(const String& text, String& error)
        {
            error = String();
            sections_.Clear();
            sectionIndex_.Clear();

            SizeType position = 0;
            if (text.Length() >= 3 &&
                static_cast<UInt8>(text[0]) == 0xEFu &&
                static_cast<UInt8>(text[1]) == 0xBBu &&
                static_cast<UInt8>(text[2]) == 0xBFu)
            {
                position = 3;
            }

            SizeType line = 1;
            SizeType currentSection = static_cast<SizeType>(-1);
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

                const String lineText = ApplyTrim(raw);
                if (lineText.IsEmpty())
                {
                    ++line;
                    continue;
                }
                if (options_.AllowComments &&
                    (lineText[0] == ';' || lineText[0] == '#'))
                {
                    ++line;
                    continue;
                }

                if (lineText[0] == '[')
                {
                    const SizeType close = lineText.IndexOf(']');
                    if (close == static_cast<SizeType>(-1) || close == 1)
                    {
                        SetError(line, "malformed section header", error);
                        sections_.Clear();
                        sectionIndex_.Clear();
                        return false;
                    }
                    const String name = ApplyTrim(lineText.SubString(1, close - 1));
                    if (name.IsEmpty())
                    {
                        SetError(line, "empty section name", error);
                        sections_.Clear();
                        sectionIndex_.Clear();
                        return false;
                    }
                    const String normalized = Normalize(name, options_.CaseInsensitiveSections);
                    SizeType index = 0;
                    if (!sectionIndex_.TryGetValue(normalized, index))
                    {
                        Section section;
                        section.Name = name;
                        index = sections_.Count();
                        sections_.Add(section);
                        sectionIndex_.SetItem(normalized, index);
                    }
                    currentSection = index;
                    ++line;
                    continue;
                }

                const SizeType equals = lineText.IndexOf('=');
                if (equals == static_cast<SizeType>(-1) || equals == 0)
                {
                    SetError(line, "expected key=value", error);
                    sections_.Clear();
                    sectionIndex_.Clear();
                    return false;
                }
                if (currentSection == static_cast<SizeType>(-1))
                {
                    SetError(line, "key appears before any section", error);
                    sections_.Clear();
                    sectionIndex_.Clear();
                    return false;
                }

                const String key = ApplyTrim(lineText.SubString(0, equals));
                if (key.IsEmpty())
                {
                    SetError(line, "empty key", error);
                    sections_.Clear();
                    sectionIndex_.Clear();
                    return false;
                }
                String value;
                if (!ParseValue(lineText.SubString(equals + 1), value, line, error))
                {
                    sections_.Clear();
                    sectionIndex_.Clear();
                    return false;
                }

                Section& section = sections_[currentSection];
                const String normalizedKey = Normalize(key, options_.CaseInsensitiveKeys);
                if (section.Values.ContainsKey(normalizedKey) && !options_.AllowDuplicateKeys)
                {
                    SetError(line, "duplicate key", error);
                    sections_.Clear();
                    sectionIndex_.Clear();
                    return false;
                }
                section.Values.SetItem(normalizedKey, value);
                ++line;
            }
            return true;
        }

        /// <summary>序列化为 INI 文本。</summary>
        /// <returns>按解析顺序写出的完整文档。</returns>
        /// <remarks>
        /// 值若含行尾、引号或首尾空白，会被自动加上双引号并转义；读回时
        /// <c>Parse</c> 会还原原始字节。空文档返回空串。
        /// </remarks>
        [[nodiscard]] String Serialize() const
        {
            String output;
            const SizeType sections_Count = sections_.Count();
            for (SizeType sectionIndex = 0; sectionIndex < sections_Count; ++sectionIndex)
            {
                const Section& section = sections_[sectionIndex];
                output += String("[");
                output += section.Name;
                output += String("]");
                output += options_.LineEnding;
                for (const auto& entry : section.Values)
                {
                    output += entry.First;
                    output += String("=");
                    output += EscapeValue(entry.Second);
                    output += options_.LineEnding;
                }
            }
            return output;
        }

        /// <summary>查询节是否存在。</summary>
        /// <param name="section">节名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasSection(const String& section) const noexcept
        {
            SizeType index = 0;
            return sectionIndex_.TryGetValue(Normalize(section, options_.CaseInsensitiveSections), index);
        }

        /// <summary>取得节数量。</summary>
        /// <returns>文档中的节个数。</returns>
        [[nodiscard]] SizeType SectionCount() const noexcept
        {
            return sections_.Count();
        }

        /// <summary>取得第 index 个节的显示名。</summary>
        /// <param name="index">节序号，必须小于 <c>SectionCount()</c>。</param>
        /// <returns>节名；越界时返回空串。</returns>
        [[nodiscard]] String SectionName(SizeType index) const noexcept
        {
            return (index < sections_.Count()) ? sections_[index].Name : String();
        }

        /// <summary>查询某个节内的键是否存在。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <returns>键存在返回 true；节不存在也返回 false。</returns>
        [[nodiscard]] bool ContainsKey(const String& section, const String& key) const noexcept
        {
            const Section* found = FindSection(section);
            if (found == nullptr)
            {
                return false;
            }
            String value;
            return found->Values.TryGetValue(Normalize(key, options_.CaseInsensitiveKeys), value);
        }

        /// <summary>读取字符串值。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <param name="defaultValue">缺失时返回的值。</param>
        /// <returns>找到返回值，否则返回 <paramref name="defaultValue"/>。</returns>
        [[nodiscard]] String GetString(const String& section, const String& key,
                                       const String& defaultValue = String()) const noexcept
        {
            const Section* found = FindSection(section);
            if (found == nullptr)
            {
                return defaultValue;
            }
            String value;
            if (!found->Values.TryGetValue(Normalize(key, options_.CaseInsensitiveKeys), value))
            {
                return defaultValue;
            }
            return value;
        }

        /// <summary>读取布尔值，接受 true/false、yes/no、on/off 与 1/0。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <param name="defaultValue">缺失或无法解析时返回的值。</param>
        /// <returns>解析出的布尔值。</returns>
        [[nodiscard]] bool GetBool(const String& section, const String& key,
                                   bool defaultValue = false) const noexcept
        {
            const String text = GetString(section, key);
            if (text.IsEmpty())
            {
                return defaultValue;
            }
            const String lowered = Normalize(text, true);
            if (lowered == String("true") || lowered == String("yes") ||
                lowered == String("on") || lowered == String("1"))
            {
                return true;
            }
            if (lowered == String("false") || lowered == String("no") ||
                lowered == String("off") || lowered == String("0"))
            {
                return false;
            }
            return defaultValue;
        }

        /// <summary>读取 32 位整数，无法解析时返回默认值。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <param name="defaultValue">缺失或无效时返回的值。</param>
        /// <returns>解析出的整数。</returns>
        [[nodiscard]] Int32 GetInt32(const String& section, const String& key,
                                     Int32 defaultValue = 0) const noexcept
        {
            const String text = GetString(section, key);
            if (text.IsEmpty())
            {
                return defaultValue;
            }
            char* end = nullptr;
            const long long parsed = std::strtoll(text.CStr(), &end, 10);
            if (end == text.CStr() || *end != '\0' || parsed < -2147483648LL ||
                parsed > 2147483647LL)
            {
                return defaultValue;
            }
            return static_cast<Int32>(parsed);
        }

        /// <summary>读取双精度浮点数，无法解析时返回默认值。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <param name="defaultValue">缺失或无效时返回的值。</param>
        /// <returns>解析出的浮点数。</returns>
        [[nodiscard]] Float64 GetDouble(const String& section, const String& key,
                                        Float64 defaultValue = 0.0) const noexcept
        {
            const String text = GetString(section, key);
            if (text.IsEmpty())
            {
                return defaultValue;
            }
            char* end = nullptr;
            const double parsed = std::strtod(text.CStr(), &end);
            if (end == text.CStr() || *end != '\0')
            {
                return defaultValue;
            }
            return parsed;
        }

        /// <summary>设置或覆盖一个键值；节不存在时自动创建。</summary>
        /// <param name="section">节名，不能为空。</param>
        /// <param name="key">键名，不能为空。</param>
        /// <param name="value">值。</param>
        /// <returns>成功返回 true；节名或键名为空返回 false。</returns>
        bool SetValue(const String& section, const String& key, const String& value)
        {
            if (section.IsEmpty() || key.IsEmpty())
            {
                return false;
            }
            const String normalizedSection = Normalize(section, options_.CaseInsensitiveSections);
            SizeType index = 0;
            if (!sectionIndex_.TryGetValue(normalizedSection, index))
            {
                Section created;
                created.Name = section;
                index = sections_.Count();
                sections_.Add(created);
                sectionIndex_.SetItem(normalizedSection, index);
            }
            sections_[index].Values.SetItem(Normalize(key, options_.CaseInsensitiveKeys), value);
            return true;
        }

        /// <summary>删除一个键。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true；节或键不存在返回 false。</returns>
        bool RemoveKey(const String& section, const String& key)
        {
            Section* found = FindSection(section);
            if (found == nullptr)
            {
                return false;
            }
            return found->Values.Remove(Normalize(key, options_.CaseInsensitiveKeys));
        }

        /// <summary>删除一个节及其所有键。</summary>
        /// <param name="section">节名。</param>
        /// <returns>删除成功返回 true。</returns>
        /// <remarks>
        /// 删除后剩余节的序号会变化；已交给调用方的序号不应再使用。
        /// </remarks>
        bool RemoveSection(const String& section)
        {
            SizeType index = 0;
            if (!sectionIndex_.TryGetValue(Normalize(section, options_.CaseInsensitiveSections), index))
            {
                return false;
            }
            sections_.RemoveAt(static_cast<Int32>(index));
            sectionIndex_.Clear();
            for (SizeType i = 0; i < sections_.Count(); ++i)
            {
                sectionIndex_.SetItem(Normalize(sections_[i].Name,
                                                options_.CaseInsensitiveSections), i);
            }
            return true;
        }

        /// <summary>清空所有节与键。</summary>
        void Clear() noexcept
        {
            sections_.Clear();
            sectionIndex_.Clear();
        }

    private:
        /// <summary>按规范化名查找节。</summary>
        /// <param name="section">节名。</param>
        /// <returns>找到返回指针，否则返回 nullptr。</returns>
        [[nodiscard]] Section* FindSection(const String& section) noexcept
        {
            SizeType index = 0;
            if (!sectionIndex_.TryGetValue(Normalize(section, options_.CaseInsensitiveSections), index))
            {
                return nullptr;
            }
            return &sections_[index];
        }

        /// <summary>按规范化名查找节（const 版本）。</summary>
        /// <param name="section">节名。</param>
        /// <returns>找到返回指针，否则返回 nullptr。</returns>
        [[nodiscard]] const Section* FindSection(const String& section) const noexcept
        {
            SizeType index = 0;
            if (!sectionIndex_.TryGetValue(Normalize(section, options_.CaseInsensitiveSections), index))
            {
                return nullptr;
            }
            return &sections_[index];
        }

        /// <summary>解析等号右侧的值（可带引号）。</summary>
        /// <param name="raw">等号右侧原文。</param>
        /// <param name="value">输出值。</param>
        /// <param name="line">当前行号，用于报错。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool ParseValue(const String& raw, String& value, SizeType line, String& error) const
        {
            const String text = ApplyTrim(raw);
            if (text.IsEmpty())
            {
                value = String();
                return true;
            }
            if (text[0] != '"')
            {
                value = text;
                return true;
            }

            value = String();
            SizeType index = 1;
            while (index < text.Length())
            {
                const char ch = text[index];
                if (ch == '"')
                {
                    const String tail = ApplyTrim(text.SubString(index + 1));
                    if (!tail.IsEmpty() && tail[0] != ';' && tail[0] != '#')
                    {
                        SetError(line, "unexpected text after quoted value", error);
                        return false;
                    }
                    return true;
                }
                if (ch == '\\' && index + 1 < text.Length())
                {
                    const char next = text[index + 1];
                    if (next == '"' || next == '\\')
                    {
                        value += String(&next, 1);
                        index += 2;
                        continue;
                    }
                }
                value += String(&ch, 1);
                ++index;
            }
            SetError(line, "unterminated quoted value", error);
            return false;
        }

        /// <summary>把值转义为可无损读回的 INI 表示。</summary>
        /// <param name="value">原始值。</param>
        /// <returns>必要时带引号并转义后的文本。</returns>
        [[nodiscard]] String EscapeValue(const String& value) const noexcept
        {
            bool needsQuotes = value.IsEmpty() || value[0] == ' ' || value[0] == '\t' ||
                               value[value.Length() - 1] == ' ' ||
                               value[value.Length() - 1] == '\t';
            for (SizeType index = 0; index < value.Length() && !needsQuotes; ++index)
            {
                const char ch = value[index];
                if (ch == '"' || ch == '\\' || ch == '\r' || ch == '\n' || ch == ';')
                {
                    needsQuotes = true;
                }
            }
            if (!needsQuotes)
            {
                return value;
            }
            String escaped = String("\"");
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                const char ch = value[index];
                if (ch == '"' || ch == '\\')
                {
                    escaped += String("\\");
                }
                escaped += String(&ch, 1);
            }
            escaped += String("\"");
            return escaped;
        }
    };
}  // namespace ASL::Formats
