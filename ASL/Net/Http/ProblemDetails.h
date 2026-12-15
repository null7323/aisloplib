#pragma once

// ============================================================================
//  ASL/Net/Http/ProblemDetails.h
//  RFC 7807 / RFC 9457 Problem Details for HTTP APIs
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    现有的 HttpHeaders 只负责头值、HttpStatusCode 只提供常量；「错误响应
//    该长什么样」没有统一载体。手写错误 JSON 通常会出现：字段名大小写不一致、
//    把 status 写成字符串、扩展成员与标准成员冲突、以及中文详情没有正确
//    JSON 转义。本头提供固定字段、固定顺序、可往返解析的 Problem Details。
//
//  约定
//  --------------------------------------------------------------------------
//    * 标准成员：type / title / status / detail / instance，均可选；
//      status 为 0 表示未设置，序列化时省略；
//    * 扩展成员按名称字典序输出，保证结果可重现；写入时拒绝与标准成员重名；
//    * 字符串扩展自动做 JSON 转义；数值 / 布尔 / null 扩展要求传入合法 JSON
//      原文（AddRawExtension），本头不猜测类型；
//    * 解析复用 JsonDocument；只保留标量扩展，数组 / 对象扩展会被忽略
//      （避免把半个 DOM 悄悄塞进错误体）；
//    * Content-Type 为 application/problem+json。
//
//  命名空间按功能命名为 ASL::Net::Http，不带 Extension 层。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Serialization/JsonDocument.h"
#include "../../String.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>RFC 7807 问题详情。</summary>
    class ProblemDetails final
    {
    private:
        /// <summary>问题类型 URI。</summary>
        String type_;
        /// <summary>简短标题。</summary>
        String title_;
        /// <summary>详细说明。</summary>
        String detail_;
        /// <summary>具体实例 URI。</summary>
        String instance_;
        /// <summary>HTTP 状态码；0 表示未设置。</summary>
        Int32 status_ = 0;
        /// <summary>扩展成员：名称 → 已渲染的 JSON 值原文。</summary>
        std::vector<std::pair<std::string, std::string>> extensions_;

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

        /// <summary>是否为标准成员名。</summary>
        /// <param name="name">成员名。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsStandardName(const std::string& name) noexcept
        {
            return name == "type" || name == "title" || name == "status" ||
                   name == "detail" || name == "instance";
        }

        /// <summary>JSON 字符串转义（含引号包裹）。</summary>
        /// <param name="text">原文。</param>
        /// <returns>带引号的 JSON 字符串。</returns>
        [[nodiscard]] static std::string Quote(const std::string& text)
        {
            static const char* const hex = "0123456789abcdef";
            std::string result;
            result += '"';
            for (const char c : text)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                switch (c)
                {
                    case '"': result += "\\\""; break;
                    case '\\': result += "\\\\"; break;
                    case '\b': result += "\\b"; break;
                    case '\f': result += "\\f"; break;
                    case '\n': result += "\\n"; break;
                    case '\r': result += "\\r"; break;
                    case '\t': result += "\\t"; break;
                    default:
                        if (u < 0x20)
                        {
                            result += "\\u00";
                            result += hex[(u >> 4) & 0x0F];
                            result += hex[u & 0x0F];
                        }
                        else { result += c; }
                        break;
                }
            }
            result += '"';
            return result;
        }

        /// <summary>校验原始 JSON 值是否明显合法（非空且不含控制字符）。</summary>
        /// <param name="raw">原文。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsPlausibleJson(const std::string& raw)
        {
            if (raw.empty()) { return false; }
            for (const char c : raw)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u < 0x20) { return false; }
            }
            return true;
        }

        /// <summary>追加一个字段（空值跳过）。</summary>
        /// <param name="output">输出。</param>
        /// <param name="first">是否为首个字段。</param>
        /// <param name="name">字段名。</param>
        /// <param name="value">已渲染的 JSON 值。</param>
        static void AppendField(std::string& output, bool& first, const char* name,
                                const std::string& value)
        {
            if (!first) { output += ','; }
            first = false;
            output += '"';
            output += name;
            output += "\":";
            output += value;
        }

    public:
        /// <summary>构造空问题详情。</summary>
        ProblemDetails() = default;

        /// <summary>以状态码与标题构造。</summary>
        /// <param name="status">HTTP 状态码。</param>
        /// <param name="title">简短标题。</param>
        ProblemDetails(Int32 status, const String& title) : title_(title), status_(status) {}

        /// <summary>媒体类型。</summary>
        /// <returns>application/problem+json。</returns>
        [[nodiscard]] static String MediaType() { return String("application/problem+json"); }

        /// <summary>Content-Type 头值（含 UTF-8 字符集）。</summary>
        /// <returns>头值。</returns>
        [[nodiscard]] String ContentType() const
        {
            return String("application/problem+json; charset=utf-8");
        }

        /// <summary>设置 type。</summary>
        /// <param name="value">URI 文本。</param>
        void SetType(const String& value) { type_ = value; }
        /// <summary>读取 type。</summary>
        /// <returns>URI 文本。</returns>
        [[nodiscard]] const String& Type() const noexcept { return type_; }

        /// <summary>设置 title。</summary>
        /// <param name="value">标题。</param>
        void SetTitle(const String& value) { title_ = value; }
        /// <summary>读取 title。</summary>
        /// <returns>标题。</returns>
        [[nodiscard]] const String& Title() const noexcept { return title_; }

        /// <summary>设置 detail。</summary>
        /// <param name="value">详情。</param>
        void SetDetail(const String& value) { detail_ = value; }
        /// <summary>读取 detail。</summary>
        /// <returns>详情。</returns>
        [[nodiscard]] const String& Detail() const noexcept { return detail_; }

        /// <summary>设置 instance。</summary>
        /// <param name="value">实例 URI。</param>
        void SetInstance(const String& value) { instance_ = value; }
        /// <summary>读取 instance。</summary>
        /// <returns>实例 URI。</returns>
        [[nodiscard]] const String& Instance() const noexcept { return instance_; }

        /// <summary>设置状态码。</summary>
        /// <param name="value">HTTP 状态码；0 表示不设置。</param>
        /// <returns>在 0 或 100 到 599 之间时 true。</returns>
        bool SetStatus(Int32 value)
        {
            if (value != 0 && (value < 100 || value > 599)) { return false; }
            status_ = value;
            return true;
        }
        /// <summary>读取状态码。</summary>
        /// <returns>状态码；0 表示未设置。</returns>
        [[nodiscard]] Int32 Status() const noexcept { return status_; }

        /// <summary>追加字符串扩展（自动 JSON 转义）。</summary>
        /// <param name="name">成员名，不能与标准成员重名。</param>
        /// <param name="value">字符串值。</param>
        /// <returns>名称合法时 true；同名会被覆盖。</returns>
        bool AddExtension(const String& name, const String& value)
        {
            const std::string key = ToStd(name);
            if (key.empty() || IsStandardName(key)) { return false; }
            return SetRendered(key, Quote(ToStd(value)));
        }

        /// <summary>追加原始 JSON 值扩展（用于数字 / 布尔 / null）。</summary>
        /// <param name="name">成员名，不能与标准成员重名。</param>
        /// <param name="rawJson">合法 JSON 值原文，如 42 / true / null。</param>
        /// <returns>名称与值都合法时 true；同名会被覆盖。</returns>
        bool AddRawExtension(const String& name, const String& rawJson)
        {
            const std::string key = ToStd(name);
            const std::string raw = ToStd(rawJson);
            if (key.empty() || IsStandardName(key) || !IsPlausibleJson(raw)) { return false; }
            return SetRendered(key, raw);
        }

        /// <summary>删除扩展成员。</summary>
        /// <param name="name">成员名。</param>
        /// <returns>原本存在时 true。</returns>
        bool RemoveExtension(const String& name)
        {
            const std::string key = ToStd(name);
            for (auto it = extensions_.begin(); it != extensions_.end(); ++it)
            {
                if (it->first == key) { extensions_.erase(it); return true; }
            }
            return false;
        }

        /// <summary>清空扩展成员。</summary>
        void ClearExtensions() noexcept { extensions_.clear(); }

        /// <summary>扩展成员数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType ExtensionCount() const noexcept
        {
            return static_cast<SizeType>(extensions_.size());
        }

        /// <summary>读取扩展成员的 JSON 值原文。</summary>
        /// <param name="name">成员名。</param>
        /// <param name="rawJson">找到时写入原文。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool TryGetExtension(const String& name, String& rawJson) const
        {
            const std::string key = ToStd(name);
            for (const auto& entry : extensions_)
            {
                if (entry.first == key) { rawJson = MakeString(entry.second); return true; }
            }
            return false;
        }

        /// <summary>读取字符串扩展（去引号并反转义）。</summary>
        /// <param name="name">成员名。</param>
        /// <param name="value">找到且为字符串时写入原文。</param>
        /// <returns>存在且是 JSON 字符串时 true。</returns>
        [[nodiscard]] bool TryGetStringExtension(const String& name, String& value) const
        {
            String raw;
            if (!TryGetExtension(name, raw)) { return false; }
            std::string unquoted;
            if (!Unquote(ToStd(raw), unquoted)) { return false; }
            value = MakeString(unquoted);
            return true;
        }

        /// <summary>是否结构有效（状态码为 0 或 100 到 599）。</summary>
        /// <returns>有效时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return status_ == 0 || (status_ >= 100 && status_ <= 599);
        }

        /// <summary>序列化为 JSON（标准成员固定顺序，扩展按名称排序）。</summary>
        /// <returns>JSON 文本。</returns>
        [[nodiscard]] String ToJson() const
        {
            std::string output = "{";
            bool first = true;
            if (!type_.IsEmpty()) { AppendField(output, first, "type", Quote(ToStd(type_))); }
            if (!title_.IsEmpty()) { AppendField(output, first, "title", Quote(ToStd(title_))); }
            if (status_ != 0)
            {
                AppendField(output, first, "status", std::to_string(status_));
            }
            if (!detail_.IsEmpty()) { AppendField(output, first, "detail", Quote(ToStd(detail_))); }
            if (!instance_.IsEmpty())
            {
                AppendField(output, first, "instance", Quote(ToStd(instance_)));
            }
            std::vector<std::pair<std::string, std::string>> ordered = extensions_;
            std::sort(ordered.begin(), ordered.end(),
                      [](const auto& left, const auto& right)
                      { return left.first < right.first; });
            for (const auto& entry : ordered)
            {
                AppendField(output, first, entry.first.c_str(), entry.second);
            }
            output += '}';
            return MakeString(output);
        }

        /// <summary>从 JSON 解析。</summary>
        /// <param name="json">JSON 文本。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>根为对象且解析成功时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& json, ProblemDetails& result)
        {
            Serialization::JsonDocument document;
            if (!Serialization::JsonDocument::TryParse(json, document)) { return false; }
            const Serialization::JsonElement root = document.RootElement();
            if (!root.IsObject()) { return false; }
            ProblemDetails parsed;
            const Collections::List<Serialization::JsonProperty> properties =
                root.EnumerateObject();
            for (SizeType i = 0; i < properties.Count(); ++i)
            {
                const Serialization::JsonProperty& property = properties[i];
                const std::string name = ToStd(property.Name);
                const Serialization::JsonElement& value = property.Value;
                if (name == "type" && value.IsString()) { parsed.type_ = value.GetString(); }
                else if (name == "title" && value.IsString())
                {
                    parsed.title_ = value.GetString();
                }
                else if (name == "status" && value.IsNumber())
                {
                    parsed.status_ = value.GetInt32();
                }
                else if (name == "detail" && value.IsString())
                {
                    parsed.detail_ = value.GetString();
                }
                else if (name == "instance" && value.IsString())
                {
                    parsed.instance_ = value.GetString();
                }
                else if (!IsStandardName(name))
                {
                    using Serialization::JsonValueKind;
                    switch (value.ValueKind())
                    {
                        case JsonValueKind::String:
                            parsed.extensions_.emplace_back(name,
                                                            Quote(ToStd(value.GetString())));
                            break;
                        case JsonValueKind::Number:
                        {
                            const double number = value.GetDouble();
                            std::string text = std::to_string(number);
                            // 去掉尾随零，保持 42 而不是 42.000000
                            if (text.find('.') != std::string::npos)
                            {
                                while (!text.empty() && text.back() == '0') { text.pop_back(); }
                                if (!text.empty() && text.back() == '.') { text.pop_back(); }
                            }
                            parsed.extensions_.emplace_back(name, text);
                            break;
                        }
                        case JsonValueKind::True:
                            parsed.extensions_.emplace_back(name, "true");
                            break;
                        case JsonValueKind::False:
                            parsed.extensions_.emplace_back(name, "false");
                            break;
                        case JsonValueKind::Null:
                            parsed.extensions_.emplace_back(name, "null");
                            break;
                        default:
                            break;
                    }
                }
            }
            result = parsed;
            return true;
        }

    private:
        /// <summary>把 JSON 字符串原文还原为普通文本。</summary>
        /// <param name="raw">带引号的 JSON 字符串。</param>
        /// <param name="output">还原结果。</param>
        /// <returns>是合法 JSON 字符串时 true。</returns>
        [[nodiscard]] static bool Unquote(const std::string& raw, std::string& output)
        {
            if (raw.size() < 2 || raw.front() != '"' || raw.back() != '"') { return false; }
            output.clear();
            for (std::string::size_type i = 1; i + 1 < raw.size(); ++i)
            {
                const char c = raw[i];
                if (c != '\\') { output += c; continue; }
                if (i + 1 >= raw.size() - 1) { return false; }
                const char escape = raw[++i];
                switch (escape)
                {
                    case '"': output += '"'; break;
                    case '\\': output += '\\'; break;
                    case '/': output += '/'; break;
                    case 'b': output += '\b'; break;
                    case 'f': output += '\f'; break;
                    case 'n': output += '\n'; break;
                    case 'r': output += '\r'; break;
                    case 't': output += '\t'; break;
                    case 'u':
                    {
                        if (i + 4 >= raw.size()) { return false; }
                        UInt32 codepoint = 0;
                        for (int k = 1; k <= 4; ++k)
                        {
                            const char digit = raw[i + static_cast<std::string::size_type>(k)];
                            UInt32 value = 0;
                            if (digit >= '0' && digit <= '9') { value = static_cast<UInt32>(digit - '0'); }
                            else if (digit >= 'a' && digit <= 'f') { value = static_cast<UInt32>(digit - 'a' + 10); }
                            else if (digit >= 'A' && digit <= 'F') { value = static_cast<UInt32>(digit - 'A' + 10); }
                            else { return false; }
                            codepoint = codepoint * 16 + value;
                        }
                        i += 4;
                        if (codepoint < 0x80)
                        {
                            output += static_cast<char>(codepoint);
                        }
                        else if (codepoint < 0x800)
                        {
                            output += static_cast<char>(0xC0 | (codepoint >> 6));
                            output += static_cast<char>(0x80 | (codepoint & 0x3F));
                        }
                        else
                        {
                            output += static_cast<char>(0xE0 | (codepoint >> 12));
                            output += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                            output += static_cast<char>(0x80 | (codepoint & 0x3F));
                        }
                        break;
                    }
                    default: return false;
                }
            }
            return true;
        }

        /// <summary>写入或覆盖一个已渲染的扩展值。</summary>
        /// <param name="name">成员名。</param>
        /// <param name="rendered">已渲染的 JSON 值。</param>
        /// <returns>恒为 true。</returns>
        bool SetRendered(const std::string& name, const std::string& rendered)
        {
            for (auto& entry : extensions_)
            {
                if (entry.first == name) { entry.second = rendered; return true; }
            }
            extensions_.emplace_back(name, rendered);
            return true;
        }
    };
}  // namespace ASL::Net::Http
