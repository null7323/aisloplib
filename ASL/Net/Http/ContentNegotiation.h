#pragma once

// ============================================================================
//  ASL/Net/Http/ContentNegotiation.h
//  Accept / Accept-Encoding / Accept-Language 的 q 值与最佳匹配
//
//  为什么需要
//  --------------------------------------------------------------------------
//    Headers.h 的 MediaTypeWithQualityHeaderValue 能解析「单个」Accept 项，
//    但整条头部的逗号列表、q 值默认语义、specificity 排序、q=0 排除、
//    Accept-Encoding / Accept-Language 的 token 列表，以及「服务器该选哪个
//    候选」都还没有。本模块只做策略层，值对象仍复用 Headers.h。
//
//  重要：q 的默认语义
//  --------------------------------------------------------------------------
//    MediaTypeWithQualityHeaderValue::QualityValue() 在**没有 q 参数时返回
//    0.0**（见其 HasQuality() 注释），而 RFC 9110 规定缺省 q = 1.0。若直接
//    把 QualityValue() 当权重，未带 q 的 `text/html` 会被误判为「不可接受」。
//    本模块统一按 RFC 处理：无 q 参数 → 1.0，有 q → 解析并钳到 [0,1]。
//
//  匹配优先级（specificity 高者优先，而非 q 高者优先）
//  --------------------------------------------------------------------------
//    MediaType  精确 text/html(3) > text/*(2) > */*(1)
//    Encoding   精确 gzip(2)     > *(1)
//    Language   精确 en-US(3)    > 前缀 en(2) > *(1)
//    一个候选的最终 q 由「最具体的那条 Accept 项」决定；q=0 表示明确拒绝，
//    且更具体的拒绝优先于通配的接受。
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 空 Accept 头视为全部接受，直接返回服务器第一个候选；
//    * 所有候选 q 都为 0 或没有匹配 → TrySelect 返回 false（应回 406）；
//    * q 相同时按服务器候选顺序（offers 顺序）选择；
//    * 比较忽略 ASCII 大小写；media type 与带参数的候选只比较 `;` 前主值；
//    * 逗号切分跳过引号内的逗号；非法 q 值按 0（拒绝）处理。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "Headers.h"

#include <cstdlib>
#include <string>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>协商头的类别（决定 specificity 规则）。</summary>
    enum class NegotiationKind : UInt8
    {
        /// <summary>Accept：媒体类型。</summary>
        MediaType,
        /// <summary>Accept-Encoding：内容编码。</summary>
        Encoding,
        /// <summary>Accept-Language：语言标签。</summary>
        Language
    };

    /// <summary>解析后的单条 Accept 项。</summary>
    struct NegotiationOption
    {
        /// <summary>规范化后的值（主值，不含参数）。</summary>
        String Value;
        /// <summary>q 值（0..1）。</summary>
        Float64 Quality = 1.0;
        /// <summary>在原始头部中的顺序（从 0 起）。</summary>
        SizeType Order = 0;
        /// <summary>是否为通配符项。</summary>
        bool IsWildcard = false;
    };

    /// <summary>HTTP 主动内容协商。</summary>
    class ContentNegotiation final
    {
    private:
        /// <summary>字符是否为空白。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是空白时 true。</returns>
        [[nodiscard]] static bool IsSpace(char c) noexcept
        {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        }

        /// <summary>ASCII 大写转小写。</summary>
        /// <param name="c">字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char Lower(char c) noexcept
        {
            return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        }

        /// <summary>修剪并小写化字节串。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>规范化文本。</returns>
        [[nodiscard]] static std::string Normalize(const std::string& text)
        {
            SizeType start = 0;
            SizeType end = text.size();
            while (start < end && IsSpace(text[start])) { ++start; }
            while (end > start && IsSpace(text[end - 1])) { --end; }
            std::string result;
            for (SizeType i = start; i < end; ++i)
            {
                result.push_back(Lower(text[i]));
            }
            return result;
        }

        /// <summary>取 `;` 前的主值并规范化。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>主值。</returns>
        [[nodiscard]] static std::string MainValue(const std::string& text)
        {
            const SizeType semicolon = text.find(';');
            return Normalize(semicolon == std::string::npos
                           ? text : text.substr(0, semicolon));
        }

        /// <summary>从一条 Accept 项里提取 q 值。</summary>
        /// <param name="item">单条头部项。</param>
        /// <param name="hasQuality">输出：是否显式带 q 参数。</param>
        /// <returns>q 值（0..1）；非法按 0。</returns>
        [[nodiscard]] static Float64 ExtractQuality(const std::string& item,
                                                    bool& hasQuality)
        {
            hasQuality = false;
            SizeType position = 0;
            while (position < item.size())
            {
                const SizeType semicolon = item.find(';', position);
                const SizeType end = semicolon == std::string::npos
                                   ? item.size() : semicolon;
                const std::string parameter = Normalize(item.substr(position, end - position));
                const SizeType equals = parameter.find('=');
                if (equals != std::string::npos && Normalize(parameter.substr(0, equals)) == "q")
                {
                    std::string value = Normalize(parameter.substr(equals + 1));
                    if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
                    {
                        value = value.substr(1, value.size() - 2);
                    }
                    hasQuality = true;
                    char* stop = nullptr;
                    const double parsed = std::strtod(value.c_str(), &stop);
                    if (stop == value.c_str() || parsed < 0.0) { return 0.0; }
                    return parsed > 1.0 ? 1.0 : parsed;
                }
                if (semicolon == std::string::npos) { break; }
                position = semicolon + 1;
            }
            return 1.0;
        }

        /// <summary>按逗号切分（跳过引号内逗号）。</summary>
        /// <param name="header">整条头部值。</param>
        /// <returns>分项列表。</returns>
        [[nodiscard]] static std::vector<std::string> SplitItems(const std::string& header)
        {
            std::vector<std::string> result;
            std::string current;
            bool inQuotes = false;
            for (const char c : header)
            {
                if (c == '"') { inQuotes = !inQuotes; current.push_back(c); }
                else if (c == ',' && !inQuotes)
                {
                    if (!Normalize(current).empty()) { result.push_back(current); }
                    current.clear();
                }
                else { current.push_back(c); }
            }
            if (!Normalize(current).empty()) { result.push_back(current); }
            return result;
        }

        /// <summary>媒体类型取 type 部分。</summary>
        /// <param name="value">已规范化的 media type。</param>
        /// <returns>`/` 前的部分；无 `/` 时返回原值。</returns>
        [[nodiscard]] static std::string TypePart(const std::string& value)
        {
            const SizeType slash = value.find('/');
            return slash == std::string::npos ? value : value.substr(0, slash);
        }

        /// <summary>计算一条 Accept 项对候选的 specificity（0 表示不匹配）。</summary>
        /// <param name="option">已规范化的 Accept 值。</param>
        /// <param name="candidate">已规范化的候选值。</param>
        /// <param name="kind">协商类别。</param>
        /// <returns>specificity，0 为不匹配。</returns>
        [[nodiscard]] static SizeType Specificity(const std::string& option,
                                                  const std::string& candidate,
                                                  NegotiationKind kind)
        {
            if (option.empty() || candidate.empty()) { return 0; }
            if (option == "*" || option == "*/*") { return 1; }
            switch (kind)
            {
            case NegotiationKind::MediaType:
                if (option.size() > 2 && option.compare(option.size() - 2, 2, "/*") == 0)
                {
                    return option.substr(0, option.size() - 2) == TypePart(candidate) ? 2 : 0;
                }
                return option == candidate ? 3 : 0;
            case NegotiationKind::Language:
                if (option == candidate) { return 3; }
                if (candidate.size() > option.size() &&
                    candidate.compare(0, option.size(), option) == 0 &&
                    candidate[option.size()] == '-')
                {
                    return 2;
                }
                return 0;
            case NegotiationKind::Encoding:
            default:
                return option == candidate ? 2 : 0;
            }
        }

    public:
        /// <summary>解析整条 Accept 系列头部。</summary>
        /// <param name="header">头部值（可为空）。</param>
        /// <param name="kind">协商类别。</param>
        /// <returns>按原文顺序排列的项列表（含 q=0 项）。</returns>
        [[nodiscard]] static Collections::List<NegotiationOption> Parse(
            const String& header, NegotiationKind kind = NegotiationKind::MediaType)
        {
            Collections::List<NegotiationOption> result;
            const std::string text = header.IsEmpty()
                                   ? std::string()
                                   : std::string(header.Data(), header.Length());
            const std::vector<std::string> items = SplitItems(text);
            for (SizeType i = 0; i < items.size(); ++i)
            {
                bool hasQuality = false;
                const Float64 quality = ExtractQuality(items[i], hasQuality);
                std::string value = MainValue(items[i]);
                if (kind == NegotiationKind::MediaType)
                {
                    // 复用 Headers.h 的值对象做媒体类型解析与规范化
                    Headers::MediaTypeWithQualityHeaderValue parsed;
                    if (Headers::MediaTypeWithQualityHeaderValue::TryParse(
                            String(items[i].data(),
                                   static_cast<SizeType>(items[i].size())), parsed))
                    {
                        const String& main = parsed.MediaType();
                        value = Normalize(main.IsEmpty()
                                        ? std::string()
                                        : std::string(main.Data(), main.Length()));
                    }
                }
                if (value.empty()) { continue; }
                NegotiationOption option;
                option.Value = String(value.data(), static_cast<SizeType>(value.size()));
                option.Quality = hasQuality ? quality : 1.0;
                option.Order = i;
                option.IsWildcard = value == "*" || value == "*/*" ||
                                    (value.size() > 2 &&
                                     value.compare(value.size() - 2, 2, "/*") == 0);
                result.Add(option);
            }
            return result;
        }

        /// <summary>计算某候选在该 Accept 头下的最终 q 值。</summary>
        /// <param name="header">头部值（可为空）。</param>
        /// <param name="candidate">服务器候选（可带参数，只比较主值）。</param>
        /// <param name="kind">协商类别。</param>
        /// <returns>q 值；不匹配或明确拒绝时为 0。</returns>
        [[nodiscard]] static Float64 QualityOf(
            const String& header, const String& candidate,
            NegotiationKind kind = NegotiationKind::MediaType)
        {
            const std::string normalized = MainValue(
                candidate.IsEmpty() ? std::string()
                                    : std::string(candidate.Data(), candidate.Length()));
            if (normalized.empty()) { return 0.0; }
            const std::string headerText = header.IsEmpty()
                                         ? std::string()
                                         : std::string(header.Data(), header.Length());
            if (Normalize(headerText).empty()) { return 1.0; }   // 空头 = 全部接受
            const Collections::List<NegotiationOption> options = Parse(header, kind);
            SizeType bestSpecificity = 0;
            Float64 bestQuality = 0.0;
            for (SizeType i = 0; i < options.Count(); ++i)
            {
                const NegotiationOption& option = options[i];
                const std::string value(option.Value.Data(), option.Value.Length());
                const SizeType specificity = Specificity(value, normalized, kind);
                if (specificity == 0) { continue; }
                if (specificity > bestSpecificity)
                {
                    bestSpecificity = specificity;
                    bestQuality = option.Quality;
                }
            }
            return bestQuality;
        }

        /// <summary>从服务器候选中选出最合适的一个。</summary>
        /// <param name="header">请求头部值（可为空）。</param>
        /// <param name="offers">服务器支持的候选（按服务器优先级排列）。</param>
        /// <param name="selected">输出：选中的候选原文。</param>
        /// <param name="kind">协商类别。</param>
        /// <returns>存在可接受候选时 true；否则应回 406 Not Acceptable。</returns>
        [[nodiscard]] static bool TrySelect(
            const String& header, const Collections::List<String>& offers,
            String& selected, NegotiationKind kind = NegotiationKind::MediaType)
        {
            if (offers.IsEmpty()) { return false; }
            const bool emptyHeader = header.IsEmpty() ||
                Normalize(std::string(header.Data(), header.Length())).empty();
            if (emptyHeader)
            {
                selected = offers[0];
                return true;
            }
            Float64 bestQuality = 0.0;
            SizeType bestIndex = 0;
            bool found = false;
            for (SizeType i = 0; i < offers.Count(); ++i)
            {
                const Float64 quality = QualityOf(header, offers[i], kind);
                if (quality <= 0.0) { continue; }
                if (!found || quality > bestQuality)
                {
                    found = true;
                    bestQuality = quality;
                    bestIndex = i;
                }
            }
            if (!found) { return false; }
            selected = offers[bestIndex];
            return true;
        }
    };
}
