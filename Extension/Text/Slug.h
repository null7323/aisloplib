#pragma once

// ============================================================================
//  Extension/Slug.h
//  URL 别名（slug）生成、拉丁转写与唯一化
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    Uri.h 做百分号编码、QueryString.h 做查询串编解码，但没有「把一篇文章
//    标题变成可放进路径的短标识」这一层。手写 slug 最常见的坑是：变音符号
//    直接被删掉（Café 变成 caf 而不是 cafe）、连续标点产生一串连字符、
//    按字节截断把 UTF-8 字符切坏、以及重名时简单追加 -1 又和已有别名撞上。
//
//  规则
//  --------------------------------------------------------------------------
//    * 先把常见拉丁扩展字母（含 ß / æ / ø / þ）转写为 ASCII，德语 ß 转 ss；
//      排版用的破折号 / 引号 / 省略号按分隔符或删除处理；
//    * ASCII 字母数字保留，其余字符折叠为单个分隔符，首尾分隔符去掉；
//    * KeepUnicode 为真时保留 CJK 统一表意文字原字节（UTF-8 三字节整体处理，
//      绝不按字节切断），其余非 ASCII 仍转写或丢弃；
//    * MaxLength 优先在最后一个完整词边界截断，只有首个词就超长才硬截断；
//    * StripStopWords 只影响英文常见虚词，且不会把 slug 清成空串；
//    * MakeUnique 从 -2 起顺延直到不与已有别名冲突。
//
//  命名空间按功能命名为 ASL::Text，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>slug 生成选项。</summary>
    struct SlugOptions
    {
        /// <summary>最大长度；0 表示不限制。</summary>
        UInt32 MaxLength = 80;
        /// <summary>分隔符，必须是 ASCII 非字母数字字符。</summary>
        char Separator = '-';
        /// <summary>是否把 ASCII 大写转小写。</summary>
        bool Lowercase = true;
        /// <summary>是否去掉英文常见虚词。</summary>
        bool StripStopWords = false;
        /// <summary>是否保留 CJK 统一表意文字。</summary>
        bool KeepUnicode = false;
    };

    /// <summary>URL 别名工具。</summary>
    class Slug final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>拉丁-1 码点转写为 ASCII（返回空串表示丢弃）。</summary>
        /// <param name="codepoint">U+00A0 到 U+00FF 的码点。</param>
        /// <param name="separator">是否应作为分隔符。</param>
        /// <returns>转写文本。</returns>
        [[nodiscard]] static std::string Latin1(UInt32 codepoint, bool& separator)
        {
            separator = false;
            if (codepoint >= 0xC0 && codepoint <= 0xC5) { return "A"; }
            if (codepoint >= 0xE0 && codepoint <= 0xE5) { return "a"; }
            if (codepoint == 0xC6) { return "AE"; }
            if (codepoint == 0xE6) { return "ae"; }
            if (codepoint == 0xC7) { return "C"; }
            if (codepoint == 0xE7) { return "c"; }
            if (codepoint >= 0xC8 && codepoint <= 0xCB) { return "E"; }
            if (codepoint >= 0xE8 && codepoint <= 0xEB) { return "e"; }
            if (codepoint >= 0xCC && codepoint <= 0xCF) { return "I"; }
            if (codepoint >= 0xEC && codepoint <= 0xEF) { return "i"; }
            if (codepoint == 0xD0) { return "D"; }
            if (codepoint == 0xF0) { return "d"; }
            if (codepoint == 0xD1) { return "N"; }
            if (codepoint == 0xF1) { return "n"; }
            if (codepoint >= 0xD2 && codepoint <= 0xD6) { return "O"; }
            if (codepoint >= 0xF2 && codepoint <= 0xF6) { return "o"; }
            if (codepoint == 0xD8) { return "O"; }
            if (codepoint == 0xF8) { return "o"; }
            if (codepoint >= 0xD9 && codepoint <= 0xDC) { return "U"; }
            if (codepoint >= 0xF9 && codepoint <= 0xFC) { return "u"; }
            if (codepoint == 0xDD) { return "Y"; }
            if (codepoint == 0xFD || codepoint == 0xFF) { return "y"; }
            if (codepoint == 0xDE) { return "TH"; }
            if (codepoint == 0xFE) { return "th"; }
            if (codepoint == 0xDF) { return "ss"; }
            if (codepoint == 0xD7 || codepoint == 0xF7 || codepoint == 0xA0 ||
                codepoint == 0xA9 || codepoint == 0xAE || codepoint == 0xB7)
            {
                separator = true;
                return std::string();
            }
            return std::string();
        }

        /// <summary>UTF-8 解码并转写（不可映射的多字节序列按选项处理）。</summary>
        /// <param name="source">原文。</param>
        /// <param name="keepUnicode">是否保留 CJK 原字节。</param>
        /// <returns>转写后的文本，分隔符统一写为空格。</returns>
        [[nodiscard]] static std::string TransliterateBytes(const std::string& source,
                                                            bool keepUnicode)
        {
            std::string result;
            std::string::size_type index = 0;
            while (index < source.size())
            {
                const unsigned char c = static_cast<unsigned char>(source[index]);
                if (c < 0x80) { result += static_cast<char>(c); ++index; continue; }
                const unsigned char c1 = index + 1 < source.size()
                                             ? static_cast<unsigned char>(source[index + 1])
                                             : 0;
                if (c >= 0xC2 && c <= 0xDF && (c1 & 0xC0) == 0x80)
                {
                    const UInt32 codepoint = (static_cast<UInt32>(c & 0x1F) << 6) |
                                             static_cast<UInt32>(c1 & 0x3F);
                    bool separator = false;
                    const std::string mapped = Latin1(codepoint, separator);
                    if (separator) { result += ' '; }
                    else { result += mapped; }
                    index += 2;
                    continue;
                }
                const unsigned char c2 = index + 2 < source.size()
                                             ? static_cast<unsigned char>(source[index + 2])
                                             : 0;
                if (c >= 0xE0 && c <= 0xEF && (c1 & 0xC0) == 0x80 &&
                    (c2 & 0xC0) == 0x80)
                {
                    const UInt32 codepoint =
                        (static_cast<UInt32>(c & 0x0F) << 12) |
                        (static_cast<UInt32>(c1 & 0x3F) << 6) |
                        static_cast<UInt32>(c2 & 0x3F);
                    if (codepoint >= 0x4E00 && codepoint <= 0x9FFF)
                    {
                        if (keepUnicode) { result.append(source, index, 3); }
                    }
                    else if (codepoint >= 0x2010 && codepoint <= 0x2015)
                    {
                        result += ' ';
                    }
                    else if (codepoint == 0x2026)
                    {
                        result += ' ';
                    }
                    // 排版引号等其它符号直接丢弃，不产生分隔符
                    index += 3;
                    continue;
                }
                // 非法 / 不支持的多字节序列：当作分隔符，避免把半个 UTF-8 字符写进去
                result += ' ';
                if (c >= 0xF0 && c <= 0xF7 && index + 3 < source.size())
                {
                    index += 4;
                }
                else { ++index; }
            }
            return result;
        }

        /// <summary>是否为英文虚词。</summary>
        /// <param name="word">小写词。</param>
        /// <returns>是虚词时 true。</returns>
        [[nodiscard]] static bool IsStopWord(const std::string& word)
        {
            static const char* const words[] = {
                "a", "an", "the", "of", "and", "or", "to", "in", "on",
                "for", "with", "at", "by", "from", "is", "as"};
            std::string lowered = word;
            for (char& c : lowered)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            for (const char* candidate : words)
            {
                if (lowered == candidate) { return true; }
            }
            return false;
        }

        /// <summary>按分隔符切词（跳过空片段）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="separator">分隔符。</param>
        /// <returns>词列表。</returns>
        [[nodiscard]] static std::vector<std::string> SplitWords(const std::string& text,
                                                                 char separator)
        {
            std::vector<std::string> result;
            std::string current;
            for (const char c : text)
            {
                if (c == separator)
                {
                    if (!current.empty()) { result.push_back(current); current.clear(); }
                }
                else { current += c; }
            }
            if (!current.empty()) { result.push_back(current); }
            return result;
        }

    public:
        /// <summary>拉丁转写（分隔符统一为空格）。</summary>
        /// <param name="text">原文。</param>
        /// <returns>转写后的文本。</returns>
        [[nodiscard]] static String Transliterate(const String& text)
        {
            return MakeString(TransliterateBytes(ToStd(text), false));
        }

        /// <summary>生成 URL 别名。</summary>
        /// <param name="text">原文。</param>
        /// <param name="options">生成选项。</param>
        /// <returns>slug；无可用字符时返回空串。</returns>
        [[nodiscard]] static String Generate(const String& text,
                                             const SlugOptions& options = SlugOptions())
        {
            const char separator = (options.Separator >= '!' && options.Separator <= '~' &&
                                    !((options.Separator >= 'a' && options.Separator <= 'z') ||
                                      (options.Separator >= 'A' && options.Separator <= 'Z') ||
                                      (options.Separator >= '0' && options.Separator <= '9')))
                                       ? options.Separator
                                       : '-';
            const std::string source = TransliterateBytes(ToStd(text), options.KeepUnicode);
            std::string result;
            for (SizeType i = 0; i < source.size(); ++i)
            {
                const unsigned char c = static_cast<unsigned char>(
                    source[static_cast<std::string::size_type>(i)]);
                if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
                {
                    result += static_cast<char>(c);
                }
                else if (c >= 'A' && c <= 'Z')
                {
                    result += options.Lowercase
                                  ? static_cast<char>(c - 'A' + 'a')
                                  : static_cast<char>(c);
                }
                else if (c >= 0x80 && options.KeepUnicode)
                {
                    // CJK 三字节整体写入
                    if (i + 2 < source.size())
                    {
                        result.append(source, static_cast<std::string::size_type>(i), 3);
                        i += 2;
                    }
                }
                else
                {
                    if (!result.empty() && result.back() != separator)
                    {
                        result += separator;
                    }
                }
            }
            while (!result.empty() && result.back() == separator) { result.pop_back(); }
            while (!result.empty() && result.front() == separator) { result.erase(0, 1); }

            if (options.StripStopWords)
            {
                const std::vector<std::string> words = SplitWords(result, separator);
                std::string filtered;
                for (const std::string& word : words)
                {
                    if (IsStopWord(word)) { continue; }
                    if (!filtered.empty()) { filtered += separator; }
                    filtered += word;
                }
                if (!filtered.empty()) { result = filtered; }
            }

            if (options.MaxLength > 0 && result.size() > options.MaxLength)
            {
                const std::string::size_type limit =
                    static_cast<std::string::size_type>(options.MaxLength);
                const std::string::size_type boundary = result.rfind(separator, limit);
                if (boundary != std::string::npos && boundary > 0)
                {
                    result = result.substr(0, boundary);
                }
                else
                {
                    // 硬截断必须回退到 UTF-8 字符边界，否则 KeepUnicode 时
                    // 会把三字节汉字切成半个字符（非法 UTF-8）。
                    std::string::size_type safe = limit;
                    while (safe > 0 &&
                           (static_cast<unsigned char>(result[safe]) & 0xC0) == 0x80)
                    {
                        --safe;
                    }
                    result = result.substr(0, safe);
                }
                while (!result.empty() && result.back() == separator) { result.pop_back(); }
            }
            return MakeString(result);
        }

        /// <summary>检查是否为规范 slug。</summary>
        /// <param name="text">待检文本。</param>
        /// <param name="separator">允许的分隔符。</param>
        /// <returns>符合规范时 true。</returns>
        [[nodiscard]] static bool IsValidSlug(const String& text, char separator = '-')
        {
            const std::string source = ToStd(text);
            if (source.empty() || source.front() == separator ||
                source.back() == separator) { return false; }
            bool previousSeparator = false;
            for (const char c : source)
            {
                if (c == separator)
                {
                    if (previousSeparator) { return false; }
                    previousSeparator = true;
                    continue;
                }
                previousSeparator = false;
                const bool lower = c >= 'a' && c <= 'z';
                const bool digit = c >= '0' && c <= '9';
                if (!lower && !digit) { return false; }
            }
            return true;
        }

        /// <summary>在已有别名集合中生成不冲突的别名。</summary>
        /// <param name="base">基础别名。</param>
        /// <param name="existing">已存在的别名。</param>
        /// <param name="separator">分隔符。</param>
        /// <returns>不冲突的别名。</returns>
        [[nodiscard]] static String MakeUnique(const String& base,
                                               const Collections::List<String>& existing,
                                               char separator = '-')
        {
            const std::string root = ToStd(base);
            auto conflicts = [&existing](const std::string& candidate)
            {
                for (SizeType i = 0; i < existing.Count(); ++i)
                {
                    const std::string value(existing[i].Data(), existing[i].Length());
                    if (value == candidate) { return true; }
                }
                return false;
            };
            if (!conflicts(root)) { return base; }
            for (UInt32 suffix = 2; suffix < 100000; ++suffix)
            {
                const std::string candidate = root + separator + std::to_string(suffix);
                if (!conflicts(candidate)) { return MakeString(candidate); }
            }
            return MakeString(root + separator + "100000");
        }
    };
}  // namespace ASL::Text
