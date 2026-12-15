#pragma once

// ============================================================================
//  Extension/EnvFile.h
//  EnvironmentFile —— .env / dotenv 文件解析（12-factor app 配置）
//
//  支持的语法
//  --------------------------------------------------------------------------
//    KEY=value                    基本键值；键须为 [A-Za-z_][A-Za-z0-9_]*
//    export KEY=value             可选 export 前缀
//    # 注释 / 空行                 跳过
//    KEY="a b\nline"              双引号：处理 \n \r \t \\ \" \$ \' 转义
//    KEY='a $b'                   单引号：原样，不做转义也不做变量展开
//    KEY=value # 行内注释         仅当 # 前有空白时才算注释
//    KEY=${OTHER:-default}        变量展开：${NAME} / ${NAME:-默认} / $NAME
//                                 引用**先前**已解析的键，未定义取空串/默认值
//
//  约定
//  --------------------------------------------------------------------------
//    * 只解析到内存表，不修改进程环境变量（读配置不该有全局副作用）；
//    * 重复键按最后一次出现覆盖，Keys() 保持首次出现顺序；
//    * 非法行静默跳过（不抛异常），非法字符的键也跳过；
//    * 反斜杠只在双引号值里被解释为转义，Windows 路径无需双重转义。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Configuration
{
    /// <summary>.env 文件解析结果（内存键值表）。</summary>
    class EnvironmentFile final
    {
    private:
        /// <summary>键值对（按首次出现顺序）。</summary>
        std::vector<std::pair<std::string, std::string>> entries_;

        /// <summary>去掉首尾 ASCII 空白。</summary>
        /// <param name="text">输入。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType begin = 0;
            SizeType end = text.size();
            while (begin < end && std::isspace(static_cast<unsigned char>(text[begin])) != 0)
            {
                ++begin;
            }
            while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0)
            {
                --end;
            }
            return text.substr(begin, end - begin);
        }

        /// <summary>键是否合法。</summary>
        /// <param name="key">键。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsValidKey(const std::string& key)
        {
            if (key.empty()) { return false; }
            const unsigned char first = static_cast<unsigned char>(key[0]);
            if (!(std::isalpha(first) != 0 || first == '_')) { return false; }
            for (char character : key)
            {
                const unsigned char byte = static_cast<unsigned char>(character);
                if (!(std::isalnum(byte) != 0 || byte == '_')) { return false; }
            }
            return true;
        }

        /// <summary>查找已解析的键。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值输出。</param>
        /// <returns>找到时 true。</returns>
        [[nodiscard]] bool Lookup(const std::string& key, std::string& value) const
        {
            for (SizeType i = entries_.size(); i > 0; --i)
            {
                if (entries_[i - 1].first == key)
                {
                    value = entries_[i - 1].second;
                    return true;
                }
            }
            return false;
        }

        /// <summary>设置键值（同名覆盖，保留首次位置）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Store(const std::string& key, const std::string& value)
        {
            for (auto& entry : entries_)
            {
                if (entry.first == key)
                {
                    entry.second = value;
                    return;
                }
            }
            entries_.emplace_back(key, value);
        }

        /// <summary>变量展开：${NAME} / ${NAME:-default} / $NAME。</summary>
        /// <param name="text">输入文本（可含哨兵字符 \x01 表示转义的 $）。</param>
        /// <returns>展开结果。</returns>
        [[nodiscard]] std::string Expand(const std::string& text) const
        {
            std::string result;
            SizeType i = 0;
            while (i < text.size())
            {
                if (text[i] == '\x01')
                {
                    result.push_back('$');
                    ++i;
                    continue;
                }
                if (text[i] != '$')
                {
                    result.push_back(text[i]);
                    ++i;
                    continue;
                }
                if (i + 1 < text.size() && text[i + 1] == '{')
                {
                    const SizeType closing = text.find('}', i + 2);
                    if (closing == std::string::npos)
                    {
                        result.push_back('$');
                        ++i;
                        continue;
                    }
                    const std::string body = text.substr(i + 2, closing - i - 2);
                    const SizeType separator = body.find(":-");
                    const std::string name = separator == std::string::npos
                                             ? body : body.substr(0, separator);
                    const std::string fallback = separator == std::string::npos
                                                ? std::string() : body.substr(separator + 2);
                    std::string value;
                    if (Lookup(name, value)) { result += value; }
                    else { result += fallback; }
                    i = closing + 1;
                    continue;
                }
                SizeType end = i + 1;
                while (end < text.size())
                {
                    const unsigned char byte = static_cast<unsigned char>(text[end]);
                    if (!(std::isalnum(byte) != 0 || byte == '_')) { break; }
                    ++end;
                }
                if (end == i + 1)
                {
                    result.push_back('$');
                    ++i;
                    continue;
                }
                std::string value;
                if (Lookup(text.substr(i + 1, end - i - 1), value)) { result += value; }
                i = end;
            }
            return result;
        }

        /// <summary>处理双引号值里的转义序列。</summary>
        /// <param name="text">输入。</param>
        /// <returns>转义后的文本。</returns>
        [[nodiscard]] static std::string Unescape(const std::string& text)
        {
            std::string result;
            for (SizeType i = 0; i < text.size(); ++i)
            {
                if (text[i] != '\\' || i + 1 >= text.size())
                {
                    result.push_back(text[i]);
                    continue;
                }
                ++i;
                switch (text[i])
                {
                    case 'n': result.push_back('\n'); break;
                    case 'r': result.push_back('\r'); break;
                    case 't': result.push_back('\t'); break;
                    case '\\': result.push_back('\\'); break;
                    case '"': result.push_back('"'); break;
                    case '\'': result.push_back('\''); break;
                    case '$': result.push_back('\x01'); break;   // 阻止后续展开
                    default:
                        result.push_back('\\');
                        result.push_back(text[i]);
                        break;
                }
            }
            return result;
        }

        /// <summary>解析一行（不含换行符）。</summary>
        /// <param name="line">行文本。</param>
        void ParseLine(const std::string& line)
        {
            std::string content = Trim(line);
            if (content.empty() || content[0] == '#') { return; }
            if (content.compare(0, 7, "export ") == 0)
            {
                content = Trim(content.substr(7));
            }
            const SizeType equals = content.find('=');
            if (equals == std::string::npos) { return; }
            const std::string key = Trim(content.substr(0, equals));
            if (!IsValidKey(key)) { return; }
            std::string raw = content.substr(equals + 1);
            // 去掉值前面的空白，但保留引号内部
            SizeType start = 0;
            while (start < raw.size() &&
                   std::isspace(static_cast<unsigned char>(raw[start])) != 0)
            {
                ++start;
            }
            raw = raw.substr(start);
            std::string value;
            if (!raw.empty() && raw[0] == '\'')
            {
                const SizeType closing = raw.find('\'', 1);
                value = closing == std::string::npos ? raw.substr(1) :
                        raw.substr(1, closing - 1);
                Store(key, value);                   // 单引号：不展开、不转义
                return;
            }
            if (!raw.empty() && raw[0] == '"')
            {
                SizeType closing = 1;
                while (closing < raw.size())
                {
                    if (raw[closing] == '\\') { closing += 2; continue; }
                    if (raw[closing] == '"') { break; }
                    ++closing;
                }
                value = Unescape(raw.substr(1, std::min(closing, raw.size()) - 1));
            }
            else
            {
                SizeType comment = std::string::npos;
                for (SizeType i = 1; i < raw.size(); ++i)
                {
                    if (raw[i] == '#' &&
                        std::isspace(static_cast<unsigned char>(raw[i - 1])) != 0)
                    {
                        comment = i;
                        break;
                    }
                }
                if (comment != std::string::npos) { raw = raw.substr(0, comment); }
                value = Trim(raw);
            }
            Store(key, Expand(value));
        }

    public:
        /// <summary>构造空配置表。</summary>
        EnvironmentFile() = default;

        /// <summary>解析整段 .env 文本（可重复调用，后解析的键覆盖同名前值）。</summary>
        /// <param name="text">文件内容。</param>
        void Parse(const String& text)
        {
            const std::string source(text.Data(), text.Length());
            SizeType start = 0;
            while (start <= source.size())
            {
                const SizeType newline = source.find('\n', start);
                const SizeType end = newline == std::string::npos ? source.size() : newline;
                std::string line = source.substr(start, end - start);
                if (!line.empty() && line.back() == '\r') { line.pop_back(); }
                ParseLine(line);
                if (newline == std::string::npos) { break; }
                start = newline + 1;
            }
        }

        /// <summary>按键读取，找不到时返回 false。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值输出。</param>
        /// <returns>找到时 true。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& value) const
        {
            const std::string needle(key.Data(), key.Length());
            for (SizeType i = entries_.size(); i > 0; --i)
            {
                if (entries_[i - 1].first == needle)
                {
                    const std::string& found = entries_[i - 1].second;
                    value = String(found.data(), found.size());
                    return true;
                }
            }
            return false;
        }

        /// <summary>按键读取，找不到时返回给定默认值。</summary>
        /// <param name="key">键。</param>
        /// <param name="fallback">默认值。</param>
        /// <returns>值。</returns>
        [[nodiscard]] String Get(const String& key, const String& fallback) const
        {
            String result;
            return TryGet(key, result) ? result : fallback;
        }

        /// <summary>是否包含某键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool Contains(const String& key) const
        {
            String unused;
            return TryGet(key, unused);
        }

        /// <summary>键值数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>全部键（按首次出现顺序）。</summary>
        /// <returns>键列表。</returns>
        [[nodiscard]] Collections::List<String> Keys() const
        {
            Collections::List<String> result;
            for (const auto& entry : entries_)
            {
                result.Add(String(entry.first.data(), entry.first.size()));
            }
            return result;
        }

        /// <summary>直接设置一个键值（同名覆盖）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Set(const String& key, const String& value)
        {
            Store(std::string(key.Data(), key.Length()),
                  std::string(value.Data(), value.Length()));
        }

        /// <summary>清空配置表。</summary>
        void Clear() noexcept { entries_.clear(); }
    };
}
