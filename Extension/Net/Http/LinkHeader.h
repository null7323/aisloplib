#pragma once

// ============================================================================
//  Extension/Net/Http/LinkHeader.h
//  RFC 8288 的 Link 头解析与构建
//
//    * LinkHeader::TryParse(value, links, error) —— 解析一个或多个 Link 值
//    * LinkHeader::Build(links)                  —— 生成 Link 头文本
//    * LinkValue::TryGetParameter(name, out)     —— 大小写不敏感取参数
//    * LinkValue::HasRelation(relation)          —— 判断 rel 是否包含某关系
//
//  用途
//  --------------------------------------------------------------------------
//  分页（rel="next"/"prev"/"last"）、预加载（rel="preload"）、
//  RFC 6570 风格的资源发现都靠这个头。解析结果保留参数的**原始顺序**，
//  重复参数不会被合并（rel 可以出现多次，按 RFC 应当累加）。
//
//  设计边界
//  --------------------------------------------------------------------------
//  * 只做结构化解析，不解释 URI、不校验 scheme、不解析 rel 的注册表；
//  * 拒绝 CR/LF 和控制字符、未闭合的 `>`、未闭合的引号、空参数名；
//  * 引号参数支持 `\"` 与 `\\` 转义，构建时反向转义；
//  * token 字符集按 RFC 7230 的 tchar 定义。
// ============================================================================

#include "../../../ASL/Collections/List.h"
#include "../../../ASL/String.h"

#include <utility>

namespace ASL::Net::Http
{
    /// <summary>Link 的一个参数（name=value）。</summary>
    struct LinkParameter final
    {
        /// <summary>参数名。</summary>
        String Name;
        /// <summary>参数值（引号已去掉）。</summary>
        String Value;
    };

    /// <summary>一个 Link 值。</summary>
    struct LinkValue final
    {
        /// <summary>目标 URI（尖括号内的原文）。</summary>
        String Target;
        /// <summary>参数列表（保留原始顺序，允许重名）。</summary>
        Collections::List<LinkParameter> Parameters;

        /// <summary>按名字取第一个参数值（大小写不敏感）。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool TryGetParameter(StringView name, String& value) const
        {
            for (const LinkParameter& parameter : Parameters)
            {
                if (AsciiEqualsIgnoreCase(parameter.Name, name))
                {
                    value = parameter.Value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>判断 rel 参数是否包含某个关系（空格分隔的多个值都算）。</summary>
        /// <param name="relation">关系名，如 next。</param>
        /// <returns>包含时 true。</returns>
        [[nodiscard]] bool HasRelation(StringView relation) const
        {
            for (const LinkParameter& parameter : Parameters)
            {
                if (!AsciiEqualsIgnoreCase(parameter.Name, StringView("rel"))) { continue; }
                const String& text = parameter.Value;
                SizeType start = 0;
                while (start < text.Length())
                {
                    while (start < text.Length() && IsSpace(text[start])) { ++start; }
                    const SizeType begin = start;
                    while (start < text.Length() && !IsSpace(text[start])) { ++start; }
                    if (start > begin)
                    {
                        const StringView token(text.Data() + begin, start - begin);
                        if (AsciiEqualsIgnoreCase(token, relation)) { return true; }
                    }
                }
            }
            return false;
        }

    private:
        /// <summary>是否为空白。</summary>
        /// <param name="character">字符。</param>
        /// <returns>空格或制表符时 true。</returns>
        [[nodiscard]] static bool IsSpace(char character) noexcept
        {
            return character == ' ' || character == '\t';
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略 ASCII 大小写后相同时 true。</returns>
        [[nodiscard]] static bool AsciiEqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };

    /// <summary>Link 头解析与构建。</summary>
    class LinkHeader final
    {
    public:
        /// <summary>构造空的 Link 头。</summary>
        LinkHeader() = delete;

        /// <summary>解析 Link 头（可含多个逗号分隔的值）。</summary>
        /// <param name="text">头部值。</param>
        /// <param name="links">输出列表（解析前清空）。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Collections::List<LinkValue>& links,
                                           String& error)
        {
            links.Clear();
            error = String();
            SizeType position = 0;
            while (position < text.Length())
            {
                SkipOws(text, position);
                if (position >= text.Length()) { break; }
                if (text[position] != '<')
                {
                    error = String("expected '<' at start of link target");
                    return false;
                }
                ++position;
                const SizeType targetStart = position;
                while (position < text.Length() && text[position] != '>')
                {
                    const char character = text[position];
                    if (character == '\r' || character == '\n' ||
                        (static_cast<unsigned char>(character) < 0x20u && character != '\t'))
                    {
                        error = String("control character in link target");
                        links.Clear();
                        return false;
                    }
                    ++position;
                }
                if (position >= text.Length())
                {
                    error = String("unterminated link target");
                    links.Clear();
                    return false;
                }
                LinkValue link;
                link.Target = String(text.Data() + targetStart, position - targetStart);
                if (link.Target.Length() == 0)
                {
                    error = String("empty link target");
                    links.Clear();
                    return false;
                }
                ++position;

                for (;;)
                {
                    SkipOws(text, position);
                    if (position >= text.Length()) { break; }
                    if (text[position] == ',')
                    {
                        ++position;
                        break;
                    }
                    if (text[position] != ';')
                    {
                        error = String("expected ';' before link parameter");
                        links.Clear();
                        return false;
                    }
                    ++position;
                    SkipOws(text, position);
                    const SizeType nameStart = position;
                    while (position < text.Length() && IsTokenCharacter(text[position]))
                    {
                        ++position;
                    }
                    if (position == nameStart)
                    {
                        error = String("empty link parameter name");
                        links.Clear();
                        return false;
                    }
                    LinkParameter parameter;
                    parameter.Name = String(text.Data() + nameStart, position - nameStart);
                    SkipOws(text, position);
                    if (position < text.Length() && text[position] == '=')
                    {
                        ++position;
                        SkipOws(text, position);
                        if (!ParseValue(text, position, parameter.Value, error))
                        {
                            links.Clear();
                            return false;
                        }
                    }
                    link.Parameters.PushBack(std::move(parameter));
                }
                links.PushBack(std::move(link));
            }
            return true;
        }

        /// <summary>构建 Link 头文本。</summary>
        /// <param name="links">Link 列表。</param>
        /// <returns>头部值；多个 link 用 ", " 分隔。</returns>
        [[nodiscard]] static String Build(const Collections::List<LinkValue>& links)
        {
            String result;
            for (SizeType i = 0; i < links.Count(); ++i)
            {
                if (i != 0) { result.Append(String(", ")); }
                const LinkValue& link = links[i];
                result.Append('<');
                result.Append(link.Target);
                result.Append('>');
                for (const LinkParameter& parameter : link.Parameters)
                {
                    result.Append(String("; "));
                    result.Append(parameter.Name);
                    result.Append(String("=\""));
                    for (SizeType k = 0; k < parameter.Value.Length(); ++k)
                    {
                        const char character = parameter.Value[k];
                        if (character == '"' || character == '\\')
                        {
                            result.Append('\\');
                        }
                        result.Append(character);
                    }
                    result.Append('"');
                }
            }
            return result;
        }

    private:
        /// <summary>跳过可选空白。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标。</param>
        static void SkipOws(StringView text, SizeType& position) noexcept
        {
            while (position < text.Length() &&
                   (text[position] == ' ' || text[position] == '\t'))
            {
                ++position;
            }
        }

        /// <summary>是否为 token 字符（RFC 7230 tchar）。</summary>
        /// <param name="character">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsTokenCharacter(char character) noexcept
        {
            if (character >= 'a' && character <= 'z') { return true; }
            if (character >= 'A' && character <= 'Z') { return true; }
            if (character >= '0' && character <= '9') { return true; }
            switch (character)
            {
            case '!': case '#': case '$': case '%': case '&': case '\'':
            case '*': case '+': case '-': case '.': case '^': case '_':
            case '`': case '|': case '~':
                return true;
            default:
                return false;
            }
        }

        /// <summary>解析参数值（引号字符串或 token）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标（指向值起点）。</param>
        /// <param name="value">输出值。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ParseValue(StringView text, SizeType& position,
                                             String& value, String& error)
        {
            value = String();
            if (position < text.Length() && text[position] == '"')
            {
                ++position;
                while (position < text.Length() && text[position] != '"')
                {
                    char character = text[position];
                    if (character == '\\' && position + 1 < text.Length())
                    {
                        ++position;
                        character = text[position];
                    }
                    if (character == '\r' || character == '\n')
                    {
                        error = String("control character in quoted parameter");
                        return false;
                    }
                    value.Append(character);
                    ++position;
                }
                if (position >= text.Length())
                {
                    error = String("unterminated quoted parameter");
                    return false;
                }
                ++position;
                return true;
            }
            const SizeType start = position;
            while (position < text.Length() && IsTokenCharacter(text[position]))
            {
                ++position;
            }
            if (position == start)
            {
                error = String("empty link parameter value");
                return false;
            }
            value = String(text.Data() + start, position - start);
            return true;
        }
    };
}
