#pragma once

// ============================================================================
//  Extension/StringTemplate.h
//  轻量变量模板（Mustache 风格的 {{ name }} 子集）
//
//  语法
//  --------------------------------------------------------------------------
//    {{ name }}              变量替换，名字两侧空白会被去掉
//    {{ name | upper }}      过滤器，可用 | 串联：upper / lower / html / url / trim
//    \{{ name }}             转义，原样输出 "{{ name }}"
//    未闭合的 {{ 原样保留；不提供区段/循环/偏模板（那是模板引擎的活）。
//
//  缺失变量
//  --------------------------------------------------------------------------
//    MissingVariablePolicy::KeepPlaceholder（默认）保留原占位符，
//    Empty 输出空串，Throw 抛 InvalidOperationException；
//    Render(resolver) 允许在 Set 之外再挂一个按名字取值的回调。
//
//  过滤器
//  --------------------------------------------------------------------------
//    html 转义 & &lt; &gt; " '；url 按 RFC 3986 保留 A-Z a-z 0-9 - . _ ~，
//    其余字节按 UTF-8 原样百分号编码（不做 Unicode 归一化）。
// ============================================================================

#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Runtime/Exceptions.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>缺失变量的处理策略。</summary>
    enum class MissingVariablePolicy : UInt8
    {
        /// <summary>保留原始占位符文本。</summary>
        KeepPlaceholder,
        /// <summary>输出空串。</summary>
        Empty,
        /// <summary>抛 InvalidOperationException。</summary>
        Throw
    };

    /// <summary>轻量变量模板渲染器。</summary>
    class StringTemplate final
    {
    private:
        /// <summary>模板原文。</summary>
        String template_;
        /// <summary>已设置的变量名。</summary>
        std::vector<String> keys_;
        /// <summary>对应的变量值。</summary>
        std::vector<String> values_;
        /// <summary>缺失变量策略。</summary>
        MissingVariablePolicy policy_ = MissingVariablePolicy::KeepPlaceholder;

        /// <summary>去掉首尾 ASCII 空白。</summary>
        /// <param name="text">输入文本。</param>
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

        /// <summary>按 | 拆分（不处理引号内的 |，本模板没有引号语法）。</summary>
        /// <param name="body">占位符内容。</param>
        /// <returns>分段列表。</returns>
        [[nodiscard]] static std::vector<std::string> SplitFilters(const std::string& body)
        {
            std::vector<std::string> parts;
            SizeType start = 0;
            for (SizeType i = 0; i <= body.size(); ++i)
            {
                if (i == body.size() || body[i] == '|')
                {
                    parts.push_back(Trim(body.substr(start, i - start)));
                    start = i + 1;
                }
            }
            return parts;
        }

        /// <summary>应用单个过滤器。</summary>
        /// <param name="filter">过滤器名。</param>
        /// <param name="value">输入输出值。</param>
        static void ApplyFilter(const std::string& filter, std::string& value)
        {
            if (filter == "upper")
            {
                for (char& character : value)
                {
                    character = static_cast<char>(std::toupper(
                        static_cast<unsigned char>(character)));
                }
            }
            else if (filter == "lower")
            {
                for (char& character : value)
                {
                    character = static_cast<char>(std::tolower(
                        static_cast<unsigned char>(character)));
                }
            }
            else if (filter == "trim")
            {
                value = Trim(value);
            }
            else if (filter == "html")
            {
                std::string escaped;
                for (char character : value)
                {
                    switch (character)
                    {
                        case '&': escaped += "&amp;"; break;
                        case '<': escaped += "&lt;"; break;
                        case '>': escaped += "&gt;"; break;
                        case '"': escaped += "&quot;"; break;
                        case '\'': escaped += "&#39;"; break;
                        default: escaped.push_back(character); break;
                    }
                }
                value = escaped;
            }
            else if (filter == "url")
            {
                static constexpr char hex[] = "0123456789ABCDEF";
                std::string encoded;
                for (char character : value)
                {
                    const unsigned char byte = static_cast<unsigned char>(character);
                    const bool unreserved =
                        (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') ||
                        (byte >= '0' && byte <= '9') || byte == '-' || byte == '.' ||
                        byte == '_' || byte == '~';
                    if (unreserved) { encoded.push_back(character); }
                    else
                    {
                        encoded.push_back('%');
                        encoded.push_back(hex[byte >> 4]);
                        encoded.push_back(hex[byte & 0x0F]);
                    }
                }
                value = encoded;
            }
            // 未知过滤器按「忽略」处理，保证模板不会因为笔误整段报错
        }

        /// <summary>按名字查找变量值。</summary>
        /// <param name="name">变量名。</param>
        /// <param name="value">值输出。</param>
        /// <returns>找到时 true。</returns>
        [[nodiscard]] bool TryFind(const std::string& name, std::string& value) const
        {
            const String key(name.c_str(), name.size());
            for (SizeType i = 0; i < keys_.size(); ++i)
            {
                if (keys_[i] == key)
                {
                    value.assign(values_[i].Data(), values_[i].Length());
                    return true;
                }
            }
            return false;
        }

        /// <summary>把 std::string 转成 ASL::String。</summary>
        /// <param name="text">输入。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String ToXclString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

    public:
        /// <summary>由模板文本构造。</summary>
        /// <param name="text">模板。</param>
        explicit StringTemplate(const String& text) : template_(text)
        {}

        /// <summary>设置变量（同名覆盖）。</summary>
        /// <param name="key">变量名。</param>
        /// <param name="value">变量值。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        StringTemplate& Set(const String& key, const String& value)
        {
            for (SizeType i = 0; i < keys_.size(); ++i)
            {
                if (keys_[i] == key)
                {
                    values_[i] = value;
                    return *this;
                }
            }
            keys_.push_back(key);
            values_.push_back(value);
            return *this;
        }

        /// <summary>设置缺失变量策略。</summary>
        /// <param name="policy">策略。</param>
        /// <returns>自身引用。</returns>
        StringTemplate& SetMissingPolicy(MissingVariablePolicy policy) noexcept
        {
            policy_ = policy;
            return *this;
        }

        /// <summary>当前缺失变量策略。</summary>
        /// <returns>策略。</returns>
        [[nodiscard]] MissingVariablePolicy MissingPolicy() const noexcept
        {
            return policy_;
        }

        /// <summary>清空已设置的变量。</summary>
        void ClearValues() noexcept
        {
            keys_.clear();
            values_.clear();
        }

        /// <summary>已设置的变量数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType VariableCount() const noexcept { return keys_.size(); }

        /// <summary>占位符数量（不含转义的 \{{）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType PlaceholderCount() const noexcept
        {
            const std::string source(template_.Data(), template_.Length());
            SizeType count = 0;
            for (SizeType i = 0; i + 1 < source.size(); ++i)
            {
                if (source[i] == '\\' && i + 2 < source.size() &&
                    source[i + 1] == '{' && source[i + 2] == '{')
                {
                    i += 2;
                    continue;
                }
                if (source[i] == '{' && source[i + 1] == '{' &&
                    source.find("}}", i + 2) != std::string::npos)
                {
                    ++count;
                    i = static_cast<SizeType>(source.find("}}", i + 2)) + 1;
                }
            }
            return count;
        }

        /// <summary>渲染模板（只使用 Set 的变量）。</summary>
        /// <returns>渲染结果。</returns>
        [[nodiscard]] String Render() const
        {
            return RenderWith(Delegate<String(const String&)>());
        }

        /// <summary>渲染模板，并对缺失变量调用 resolver。</summary>
        /// <param name="resolver">按名字返回值的回调；空回调表示不使用。</param>
        /// <returns>渲染结果。</returns>
        [[nodiscard]] String RenderWith(
            const Delegate<String(const String&)>& resolver) const
        {
            const std::string source(template_.Data(), template_.Length());
            std::string output;
            output.reserve(source.size());
            SizeType i = 0;
            while (i < source.size())
            {
                if (i + 2 < source.size() && source[i] == '\\' &&
                    source[i + 1] == '{' && source[i + 2] == '{')
                {
                    output += "{{";
                    i += 3;
                    continue;
                }
                if (i + 1 < source.size() && source[i] == '{' && source[i + 1] == '{')
                {
                    const SizeType closing = static_cast<SizeType>(source.find("}}", i + 2));
                    if (closing == std::string::npos)
                    {
                        output.append(source, i, source.size() - i);
                        break;
                    }
                    const std::string original = source.substr(i, closing + 2 - i);
                    const std::vector<std::string> parts = SplitFilters(
                        source.substr(i + 2, closing - i - 2));
                    const std::string name = parts.empty() ? std::string() : parts[0];
                    std::string value;
                    bool found = !name.empty() && TryFind(name, value);
                    if (!found && resolver && !name.empty())
                    {
                        const String resolved = resolver(ToXclString(name));
                        value.assign(resolved.Data(), resolved.Length());
                        found = true;
                    }
                    if (!found)
                    {
                        if (policy_ == MissingVariablePolicy::Throw)
                        {
                            ASL::Runtime::ThrowHelpers::ThrowInvalidOperation(
                                "missing template variable");
                        }
                        if (policy_ == MissingVariablePolicy::KeepPlaceholder)
                        {
                            output += original;
                            i = closing + 2;
                            continue;
                        }
                    }
                    for (SizeType p = 1; p < parts.size(); ++p)
                    {
                        ApplyFilter(parts[p], value);
                    }
                    output += value;
                    i = closing + 2;
                    continue;
                }
                output.push_back(source[i]);
                ++i;
            }
            return ToXclString(output);
        }

        /// <summary>HTML 转义（也可单独使用）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>转义结果。</returns>
        [[nodiscard]] static String EscapeHtml(const String& text)
        {
            std::string value(text.Data(), text.Length());
            ApplyFilter("html", value);
            return ToXclString(value);
        }

        /// <summary>URL 百分号编码（也可单独使用）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>编码结果。</returns>
        [[nodiscard]] static String EncodeUrl(const String& text)
        {
            std::string value(text.Data(), text.Length());
            ApplyFilter("url", value);
            return ToXclString(value);
        }
    };
}
