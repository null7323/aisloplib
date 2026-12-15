#pragma once

// ============================================================================
//  Extension/QueryString.h
//  QueryString —— URI 查询串解析 / 构造 / 百分号编解码
//
//  语义
//  --------------------------------------------------------------------------
//    * 解析接受 `a=1&b=2&a=3&flag`：重复键按出现顺序保留，缺 `=` 视为空值，
//      空段忽略；键与值都做百分号解码，`+` 也按空格处理（兼容表单编码）；
//    * 序列化对空格输出 `%20`（不是 `+`），其余按 RFC 3986 保留
//      A-Z a-z 0-9 - . _ ~，其它字节百分号大写编码，UTF-8 字节原样保留；
//    * 百分号解码遇到残缺转义（末尾单个 % 或非十六进制）时按字面字符保留，
//      不抛异常；
//    * 与 ASL::Net::Uri / UriTemplate 是互补关系：这里只管 query 片段。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>URI 查询串（保序、允许重复键）。</summary>
    class QueryString final
    {
    private:
        /// <summary>键值对。</summary>
        std::vector<std::pair<std::string, std::string>> pairs_;

        /// <summary>std::string 转 ASL::String。</summary>
        /// <param name="text">输入。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String ToXclString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>十六进制字符转数值，非法返回 -1。</summary>
        /// <param name="character">字符。</param>
        /// <returns>数值或 -1。</returns>
        [[nodiscard]] static Int32 HexValue(char character) noexcept
        {
            if (character >= '0' && character <= '9') { return character - '0'; }
            if (character >= 'A' && character <= 'F') { return character - 'A' + 10; }
            if (character >= 'a' && character <= 'f') { return character - 'a' + 10; }
            return -1;
        }

    public:
        /// <summary>构造空查询串。</summary>
        QueryString() = default;

        /// <summary>由查询串文本构造。</summary>
        /// <param name="query">查询串（可带前导 ?）。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static QueryString Parse(const String& query)
        {
            QueryString result;
            const std::string source(query.Data(), query.Length());
            SizeType start = source.empty() || source[0] != '?' ? 0 : 1;
            while (start <= source.size())
            {
                const SizeType separator = source.find('&', start);
                const SizeType end = separator == std::string::npos ? source.size() : separator;
                const std::string segment = source.substr(start, end - start);
                if (!segment.empty())
                {
                    const SizeType equals = segment.find('=');
                    const std::string key = equals == std::string::npos
                                            ? segment : segment.substr(0, equals);
                    const std::string value = equals == std::string::npos
                                              ? std::string() : segment.substr(equals + 1);
                    result.pairs_.emplace_back(DecodeBytes(key), DecodeBytes(value));
                }
                if (separator == std::string::npos) { break; }
                start = separator + 1;
            }
            return result;
        }

        /// <summary>百分号解码（+ 视作空格，残缺转义按字面保留）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static String Decode(const String& text)
        {
            const std::string source(text.Data(), text.Length());
            std::string decoded = DecodeBytes(source);
            return ToXclString(decoded);
        }

        /// <summary>百分号编码（RFC 3986 unreserved 集）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String Encode(const String& text)
        {
            const std::string source(text.Data(), text.Length());
            static constexpr char hex[] = "0123456789ABCDEF";
            std::string result;
            for (char character : source)
            {
                const unsigned char byte = static_cast<unsigned char>(character);
                const bool unreserved =
                    (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') ||
                    (byte >= '0' && byte <= '9') || byte == '-' || byte == '.' ||
                    byte == '_' || byte == '~';
                if (unreserved) { result.push_back(character); }
                else
                {
                    result.push_back('%');
                    result.push_back(hex[byte >> 4]);
                    result.push_back(hex[byte & 0x0F]);
                }
            }
            return ToXclString(result);
        }

        /// <summary>追加一个键值对（不覆盖已有同名键）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Add(const String& key, const String& value)
        {
            pairs_.emplace_back(std::string(key.Data(), key.Length()),
                                std::string(value.Data(), value.Length()));
        }

        /// <summary>设置键：删除所有同名项后追加一项。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Set(const String& key, const String& value)
        {
            Remove(key);
            Add(key, value);
        }

        /// <summary>删除所有同名键。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除的条目数。</returns>
        SizeType Remove(const String& key)
        {
            const std::string needle(key.Data(), key.Length());
            const SizeType before = pairs_.size();
            pairs_.erase(std::remove_if(pairs_.begin(), pairs_.end(),
                                        [&needle](const std::pair<std::string, std::string>& item)
                                        { return item.first == needle; }),
                         pairs_.end());
            return before - pairs_.size();
        }

        /// <summary>条目数（含重复键）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return pairs_.size(); }

        /// <summary>是否为空。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return pairs_.empty(); }

        /// <summary>是否含有某键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool Contains(const String& key) const
        {
            String unused;
            return TryGet(key, unused);
        }

        /// <summary>取某键的第一个值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值输出。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& value) const
        {
            const std::string needle(key.Data(), key.Length());
            for (const auto& item : pairs_)
            {
                if (item.first == needle)
                {
                    value = ToXclString(item.second);
                    return true;
                }
            }
            return false;
        }

        /// <summary>取某键的全部值。</summary>
        /// <param name="key">键。</param>
        /// <returns>值列表。</returns>
        [[nodiscard]] Collections::List<String> GetAll(const String& key) const
        {
            const std::string needle(key.Data(), key.Length());
            Collections::List<String> result;
            for (const auto& item : pairs_)
            {
                if (item.first == needle) { result.Add(ToXclString(item.second)); }
            }
            return result;
        }

        /// <summary>按键首次出现顺序返回去重键列表。</summary>
        /// <returns>键列表。</returns>
        [[nodiscard]] Collections::List<String> Keys() const
        {
            Collections::List<String> result;
            for (const auto& item : pairs_)
            {
                const String key = ToXclString(item.first);
                bool present = false;
                for (SizeType i = 0; i < result.Count(); ++i)
                {
                    if (result[i] == key) { present = true; break; }
                }
                if (!present) { result.Add(key); }
            }
            return result;
        }

        /// <summary>序列化为查询串（不含前导 ?）。</summary>
        /// <returns>编码后的查询串。</returns>
        [[nodiscard]] String ToString() const
        {
            std::string result;
            for (const auto& item : pairs_)
            {
                if (!result.empty()) { result.push_back('&'); }
                const String encodedKey = Encode(ToXclString(item.first));
                const String encodedValue = Encode(ToXclString(item.second));
                result.append(encodedKey.Data(), encodedKey.Length());
                result.push_back('=');
                result.append(encodedValue.Data(), encodedValue.Length());
            }
            return ToXclString(result);
        }

        /// <summary>清空所有条目。</summary>
        void Clear() noexcept { pairs_.clear(); }

    private:
        /// <summary>字节串百分号解码。</summary>
        /// <param name="source">输入。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static std::string DecodeBytes(const std::string& source)
        {
            std::string result;
            for (SizeType i = 0; i < source.size(); ++i)
            {
                if (source[i] == '+') { result.push_back(' '); continue; }
                if (source[i] != '%' || i + 2 >= source.size())
                {
                    result.push_back(source[i]);
                    continue;
                }
                const Int32 high = HexValue(source[i + 1]);
                const Int32 low = HexValue(source[i + 2]);
                if (high < 0 || low < 0)
                {
                    result.push_back(source[i]);
                    continue;
                }
                result.push_back(static_cast<char>((high << 4) | low));
                i += 2;
            }
            return result;
        }
    };
}
