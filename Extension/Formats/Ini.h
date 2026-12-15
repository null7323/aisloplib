#pragma once

// ============================================================================
//  Extension/Ini.h
//  INI 配置文件的解析与序列化（宽松的 .INI 方言）
//
//  规则
//  --------------------------------------------------------------------------
//  * [section] 开一个新节；节前的键归入默认节（名字为空串）；
//  * key=value 与 key:value 都识别，键和值首尾空白被去掉；
//  * ; 与 # 开头的整行是注释；行内注释只在空白之后才生效；
//  * 值可以用 "..." 包裹，写入时含空白/分号/井号/引号的值自动加引号；
//  * 重复节合并、重复键覆盖（保留最后一次的值）；
//  * 序列化时按插入顺序输出，节之间空一行。
//
//  刻意不做的事：不做类型推断（值一律是 String）、不做 ${} 插值、
//  不做转义序列解析（引号内只处理 "" → "）。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <utility>

namespace ASL::Formats::Ini
{
    /// <summary>INI 键值项。</summary>
    struct IniEntry
    {
        /// <summary>键。</summary>
        String Key;
        /// <summary>值。</summary>
        String Value;
    };

    /// <summary>INI 节。</summary>
    struct IniSection
    {
        /// <summary>节名；默认节为空串。</summary>
        String Name;
        /// <summary>该节下的所有键值项。</summary>
        Collections::List<IniEntry> Entries;
    };

    namespace IniDetail
    {
        /// <summary>判断是否为 ASCII 空白。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>是空白时返回 true。</returns>
        [[nodiscard]] inline bool IsSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n';
        }

        /// <summary>去掉字符串首尾空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的文本。</returns>
        [[nodiscard]] inline String Trim(const String& text)
        {
            const char* data = text.CStr();
            const SizeType length = text.Length();
            SizeType first = 0;
            while (first < length && IsSpace(data[first])) { ++first; }
            SizeType last = length;
            while (last > first && IsSpace(data[last - 1])) { --last; }
            return text.SubString(first, last - first);
        }

        /// <summary>判断字符是否需要在写入时加引号。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>需要加引号时返回 true。</returns>
        [[nodiscard]] inline bool NeedsQuote(char value) noexcept
        {
            return IsSpace(value) || value == ';' || value == '#' || value == '"' || value == '=';
        }

        /// <summary>按 INI 规则写出一个值（必要时加引号并转义内部引号）。</summary>
        /// <param name="target">输出缓冲。</param>
        /// <param name="value">待写出的值。</param>
        inline void AppendValue(String& target, const String& value)
        {
            const char* data = value.CStr();
            const SizeType length = value.Length();
            bool quoted = false;
            for (SizeType i = 0; i < length; ++i)
            {
                if (NeedsQuote(data[i])) { quoted = true; break; }
            }
            if (!quoted)
            {
                for (SizeType i = 0; i < length; ++i) { target.PushBack(data[i]); }
                return;
            }
            target.PushBack('"');
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == '"') { target.PushBack('"'); }
                target.PushBack(data[i]);
            }
            target.PushBack('"');
        }
    }  // namespace IniDetail

    /// <summary>可读写、可序列化的 INI 文档。</summary>
    class IniDocument final
    {
    private:
        /// <summary>保存 <c>sections_</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<IniSection> sections_;

        /// <summary>按名字查找节；找不到返回 InvalidIndex。</summary>
        /// <param name="name">节名。</param>
        /// <returns>节下标。</returns>
        [[nodiscard]] SizeType FindSection(const String& name) const
        {
            for (SizeType i = 0; i < sections_.Count(); ++i)
            {
                if (sections_[i].Name == name) { return i; }
            }
            return InvalidIndex;
        }

        /// <summary>按名字取节，不存在则创建。</summary>
        /// <param name="name">节名。</param>
        /// <returns>节引用。</returns>
        IniSection& EnsureSection(const String& name)
        {
            const SizeType found = FindSection(name);
            if (found != InvalidIndex) { return sections_[found]; }
            IniSection fresh;
            fresh.Name = name;
            sections_.Add(fresh);
            return sections_[sections_.Count() - 1];
        }

        /// <summary>在节内按键查找；找不到返回 InvalidIndex。</summary>
        /// <param name="section">节。</param>
        /// <param name="key">键名。</param>
        /// <returns>键值项下标。</returns>
        [[nodiscard]] static SizeType FindKey(const IniSection& section, const String& key)
        {
            for (SizeType i = 0; i < section.Entries.Count(); ++i)
            {
                if (section.Entries[i].Key == key) { return i; }
            }
            return InvalidIndex;
        }

    public:
        /// <summary>构造空文档。</summary>
        IniDocument() = default;

        /// <summary>从 INI 文本解析文档；坏行直接跳过。</summary>
        /// <param name="text">INI 文本。</param>
        /// <returns>解析后的文档。</returns>
        [[nodiscard]] static IniDocument Parse(const String& text)
        {
            IniDocument document;
            IniSection* current = &document.EnsureSection(String());
            const char* data = text.CStr();
            const SizeType length = text.Length();
            String line;
            for (SizeType i = 0; i <= length; ++i)
            {
                if (i < length && data[i] != '\n')
                {
                    line.PushBack(data[i]);
                    continue;
                }
                const String trimmed = IniDetail::Trim(line);
                line.Clear();
                if (!trimmed.IsEmpty())
                {
                    const char first = trimmed.CStr()[0];
                    if (first == '[' && trimmed.Length() >= 2 &&
                        trimmed.CStr()[trimmed.Length() - 1] == ']')
                    {
                        const String name = IniDetail::Trim(
                            trimmed.SubString(1, trimmed.Length() - 2));
                        current = &document.EnsureSection(name);
                    }
                    else if (first != ';' && first != '#')
                    {
                        // 找分隔符；行内注释必须出现在空白之后
                        SizeType separator = InvalidIndex;
                        SizeType comment = InvalidIndex;
                        const char* raw = trimmed.CStr();
                        for (SizeType k = 0; k < trimmed.Length(); ++k)
                        {
                            const char c = raw[k];
                            if (separator == InvalidIndex && (c == '=' || c == ':'))
                            {
                                separator = k;
                                continue;
                            }
                            if ((c == ';' || c == '#') &&
                                (k == 0 || IniDetail::IsSpace(raw[k - 1])))
                            {
                                comment = k;
                                break;
                            }
                        }
                        if (separator != InvalidIndex)
                        {
                            const SizeType valueEnd =
                                (comment != InvalidIndex && comment > separator)
                                    ? comment : trimmed.Length();
                            String key = IniDetail::Trim(trimmed.SubString(0, separator));
                            String value = IniDetail::Trim(
                                trimmed.SubString(separator + 1, valueEnd - separator - 1));
                            const char* valueData = value.CStr();
                            if (value.Length() >= 2 && valueData[0] == '"' &&
                                valueData[value.Length() - 1] == '"')
                            {
                                String inner = value.SubString(1, value.Length() - 2);
                                String unescaped;
                                const char* innerData = inner.CStr();
                                for (SizeType k = 0; k < inner.Length(); ++k)
                                {
                                    if (innerData[k] == '"' && k + 1 < inner.Length() &&
                                        innerData[k + 1] == '"') { ++k; }
                                    unescaped.PushBack(innerData[k]);
                                }
                                value = std::move(unescaped);
                            }
                            if (!key.IsEmpty())
                            {
                                const SizeType existing = FindKey(*current, key);
                                IniEntry entry;
                                entry.Key = std::move(key);
                                entry.Value = std::move(value);
                                if (existing != InvalidIndex)
                                {
                                    current->Entries[existing] = std::move(entry);
                                }
                                else
                                {
                                    current->Entries.Add(std::move(entry));
                                }
                            }
                        }
                    }
                }
            }
            return document;
        }

        /// <summary>查询键值。</summary>
        /// <param name="section">节名；空串表示默认节。</param>
        /// <param name="key">键名。</param>
        /// <param name="value">输出参数。</param>
        /// <returns>存在时返回 true。</returns>
        [[nodiscard]] bool TryGet(const String& section, const String& key, String& value) const
        {
            const SizeType sectionIndex = FindSection(section);
            if (sectionIndex == InvalidIndex) { return false; }
            const IniSection& found = sections_[sectionIndex];
            const SizeType keyIndex = FindKey(found, key);
            if (keyIndex == InvalidIndex) { return false; }
            value = found.Entries[keyIndex].Value;
            return true;
        }

        /// <summary>查询键值，不存在时返回默认值。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <param name="defaultValue">兜底值。</param>
        /// <returns>键值或默认值。</returns>
        [[nodiscard]] String Get(const String& section, const String& key,
                                 const String& defaultValue = String()) const
        {
            String value;
            return TryGet(section, key, value) ? value : defaultValue;
        }

        /// <summary>写入或覆盖一个键值。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <param name="value">值。</param>
        void Set(const String& section, const String& key, const String& value)
        {
            IniSection& target = EnsureSection(section);
            const SizeType existing = FindKey(target, key);
            IniEntry entry;
            entry.Key = key;
            entry.Value = value;
            if (existing != InvalidIndex)
            {
                target.Entries[existing] = std::move(entry);
            }
            else
            {
                target.Entries.Add(std::move(entry));
            }
        }

        /// <summary>删除一个键。</summary>
        /// <param name="section">节名。</param>
        /// <param name="key">键名。</param>
        /// <returns>确实删除了键时返回 true。</returns>
        bool Remove(const String& section, const String& key)
        {
            const SizeType sectionIndex = FindSection(section);
            if (sectionIndex == InvalidIndex) { return false; }
            IniSection& target = sections_[sectionIndex];
            const SizeType keyIndex = FindKey(target, key);
            if (keyIndex == InvalidIndex) { return false; }
            target.Entries.RemoveAt(static_cast<Int32>(keyIndex));
            return true;
        }

        /// <summary>列出所有节名（按插入顺序）。</summary>
        /// <returns>节名列表。</returns>
        [[nodiscard]] Collections::List<String> SectionNames() const
        {
            Collections::List<String> result;
            for (SizeType i = 0; i < sections_.Count(); ++i)
            {
                result.Add(sections_[i].Name);
            }
            return result;
        }

        /// <summary>列出某节下的所有键（按插入顺序）。</summary>
        /// <param name="section">节名。</param>
        /// <returns>键名列表；节不存在时为空。</returns>
        [[nodiscard]] Collections::List<String> Keys(const String& section) const
        {
            Collections::List<String> result;
            const SizeType sectionIndex = FindSection(section);
            if (sectionIndex == InvalidIndex) { return result; }
            const IniSection& found = sections_[sectionIndex];
            for (SizeType i = 0; i < found.Entries.Count(); ++i)
            {
                result.Add(found.Entries[i].Key);
            }
            return result;
        }

        /// <summary>序列化为 INI 文本。</summary>
        /// <returns>可再次被 Parse 读回的文本。</returns>
        [[nodiscard]] String ToString() const
        {
            String output;
            for (SizeType i = 0; i < sections_.Count(); ++i)
            {
                const IniSection& section = sections_[i];
                if (!section.Name.IsEmpty())
                {
                    if (!output.IsEmpty()) { output.PushBack('\n'); }
                    output.PushBack('[');
                    const char* name = section.Name.CStr();
                    for (SizeType k = 0; k < section.Name.Length(); ++k) { output.PushBack(name[k]); }
                    output.PushBack(']');
                    output.PushBack('\n');
                }
                for (SizeType k = 0; k < section.Entries.Count(); ++k)
                {
                    const IniEntry& entry = section.Entries[k];
                    const char* key = entry.Key.CStr();
                    for (SizeType n = 0; n < entry.Key.Length(); ++n) { output.PushBack(key[n]); }
                    output.PushBack('=');
                    IniDetail::AppendValue(output, entry.Value);
                    output.PushBack('\n');
                }
            }
            return output;
        }

        /// <summary>节的数量。</summary>
        /// <returns>节数（含默认节）。</returns>
        [[nodiscard]] SizeType SectionCount() const noexcept { return sections_.Count(); }

        /// <summary>清空文档。</summary>
        void Clear() noexcept { sections_.Clear(); }
    };
}  // namespace ASL::Formats::Ini
