#pragma once

// ============================================================================
//  ASL/Net/Uri.h
//  统一资源标识符（对应 System.Uri 的常用子集）
//
//  支持的形式
//  --------------------------------------------------------------------------
//      scheme://[userinfo@]host[:port][/path][?query][#fragment]
//  例如：
//      https://user:pass@example.com:8443/api/v1/items?page=2#top
//      ftp://files.example.com/pub/data.bin
//
//  说明
//  --------------------------------------------------------------------------
//    * 只接受"绝对 URI"（必须带 scheme）；相对引用请用 Uri::Resolve；
//    * 默认端口按 scheme 补齐：http=80 / https=443 / ftp=21 / ws=80 / wss=443；
//    * Escape/Unescape 只处理百分号编码，不做非法字符校验——
//      需要严格校验时先调用 TryCreate 再编码。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>类型 <c>Uri</c>：职责与用法见下列公开成员。</summary>
    class Uri
    {
    private:
        /// <summary>保存 <c>scheme</c> 的状态；类型与取值范围见声明。</summary>
        String scheme;
        /// <summary>保存 <c>host</c> 的状态；类型与取值范围见声明。</summary>
        String host;
        /// <summary>保存 <c>userInfo</c> 的状态；类型与取值范围见声明。</summary>
        String userInfo;
        /// <summary>保存 <c>path</c> 的状态；类型与取值范围见声明。</summary>
        String path;
        /// <summary>保存 <c>query</c> 的状态；类型与取值范围见声明。</summary>
        String query;
        /// <summary>保存 <c>fragment</c> 的状态；类型与取值范围见声明。</summary>
        String fragment;
        /// <summary>保存 <c>port</c> 的状态；类型与取值范围见声明。</summary>
        int port;
        /// <summary>保存 <c>valid</c> 的状态；类型与取值范围见声明。</summary>
        bool valid;

        /// <summary>提供 <c>DefaultPortFor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="schemeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static int DefaultPortFor(const String& schemeName) noexcept
        {
            if (schemeName == "http" || schemeName == "ws") { return 80; }
            if (schemeName == "https" || schemeName == "wss") { return 443; }
            if (schemeName == "ftp") { return 21; }
            if (schemeName == "smtp") { return 25; }
            if (schemeName == "ssh") { return 22; }
            return -1;
        }

        /// <summary>判断 <c>IsSchemeCharacter</c> 描述的条件是否成立。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsSchemeCharacter(char character) noexcept
        {
            return (character >= 'a' && character <= 'z') ||
                   (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') ||
                   character == '+' || character == '-' || character == '.';
        }

        /// <summary>提供 <c>ToLowerCharacter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static char ToLowerCharacter(char character) noexcept
        {
            return (character >= 'A' && character <= 'Z')
                ? static_cast<char>(character - 'A' + 'a')
                : character;
        }

        /// <summary>提供 <c>ToLowerScheme</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static String ToLowerScheme(const String& text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                builder.Append(ToLowerCharacter(text[i]));
            }
            return builder.ToStringMove();
        }

        /// <summary>解析主机与端口：支持 [IPv6] 写法</summary>
        /// <param name="authority">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        bool ParseAuthority(const String& authority)
        {
            SizeType start = 0;
            SizeType at = InvalidIndex;
            const SizeType authorityLength = authority.Length();
            for (SizeType i = 0; i < authorityLength; ++i)
            {
                if (authority[i] == '@')
                {
                    at = i;
                }
            }
            if (at != InvalidIndex)
            {
                userInfo = authority.SubString(0, at);
                start = at + 1;
            }

            String hostPart = authority.SubString(start, authority.Length() - start);
            if (hostPart.IsEmpty())
            {
                return false;
            }

            if (hostPart[0] == '[')
            {
                SizeType close = InvalidIndex;
                for (SizeType i = 1; i < hostPart.Length(); ++i)
                {
                    if (hostPart[i] == ']')
                    {
                        close = i;
                        break;
                    }
                }
                if (close == InvalidIndex)
                {
                    return false;
                }
                host = hostPart.SubString(1, close - 1);
                if (close + 1 < hostPart.Length())
                {
                    if (hostPart[close + 1] != ':')
                    {
                        return false;
                    }
                    String portText = hostPart.SubString(close + 2, hostPart.Length() - close - 2);
                    port = 0;
                    for (SizeType i = 0; i < portText.Length(); ++i)
                    {
                        if (portText[i] < '0' || portText[i] > '9')
                        {
                            return false;
                        }
                        // 边加边夹紧到 65535：既防 int 有符号溢出（UB），也拒绝非法端口
                        if (port > (65535 - (portText[i] - '0')) / 10)
                        {
                            return false;
                        }
                        port = port * 10 + (portText[i] - '0');
                    }
                }
            }
            else
            {
                SizeType colon = InvalidIndex;
                for (SizeType i = 0; i < hostPart.Length(); ++i)
                {
                    if (hostPart[i] == ':')
                    {
                        colon = i;
                    }
                }
                if (colon == InvalidIndex)
                {
                    host = hostPart;
                }
                else
                {
                    host = hostPart.SubString(0, colon);
                    String portText = hostPart.SubString(colon + 1, hostPart.Length() - colon - 1);
                    if (portText.IsEmpty())
                    {
                        return false;
                    }
                    port = 0;
                    for (SizeType i = 0; i < portText.Length(); ++i)
                    {
                        if (portText[i] < '0' || portText[i] > '9')
                        {
                            return false;
                        }
                        // 与 IPv6 分支一致：夹紧到 65535，防有符号溢出与非法端口
                        if (port > (65535 - (portText[i] - '0')) / 10)
                        {
                            return false;
                        }
                        port = port * 10 + (portText[i] - '0');
                    }
                }
            }

            if (host.IsEmpty())
            {
                return false;
            }
            if (port < 0)
            {
                port = DefaultPortFor(scheme);
            }
            return true;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Parse(const String& text)
        {
            valid = false;
            port = -1;

            // scheme:
            SizeType colon = InvalidIndex;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == ':')
                {
                    colon = i;
                    break;
                }
                if (!IsSchemeCharacter(text[i]))
                {
                    return;
                }
            }
            if (colon == InvalidIndex || colon == 0)
            {
                return;
            }

            scheme = ToLowerScheme(text.SubString(0, colon));
            SizeType index = colon + 1;

            if (index + 1 < text.Length() && text[index] == '/' && text[index + 1] == '/')
            {
                index += 2;
                SizeType authorityEnd = index;
                while (authorityEnd < text.Length() &&
                       text[authorityEnd] != '/' && text[authorityEnd] != '?' && text[authorityEnd] != '#')
                {
                    ++authorityEnd;
                }
                if (!ParseAuthority(text.SubString(index, authorityEnd - index)))
                {
                    return;
                }
                index = authorityEnd;
            }

            if (index < text.Length() && text[index] == '/')
            {
                SizeType pathEnd = index;
                while (pathEnd < text.Length() && text[pathEnd] != '?' && text[pathEnd] != '#')
                {
                    ++pathEnd;
                }
                path = text.SubString(index, pathEnd - index);
                index = pathEnd;
            }
            else
            {
                path = String("/");
            }

            if (index < text.Length() && text[index] == '?')
            {
                ++index;
                SizeType queryEnd = index;
                while (queryEnd < text.Length() && text[queryEnd] != '#')
                {
                    ++queryEnd;
                }
                query = text.SubString(index, queryEnd - index);
                index = queryEnd;
            }

            if (index < text.Length() && text[index] == '#')
            {
                ++index;
                fragment = text.SubString(index, text.Length() - index);
                index = text.Length();
            }

            if (index != text.Length())
            {
                return;
            }
            valid = true;
        }

    public:
        /// <summary>提供 <c>Uri</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Uri() noexcept
            : port(-1)
            , valid(false)
        {}

        /// <summary>提供 <c>Uri</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Uri(const String& text)
            : port(-1)
            , valid(false)
        {
            Parse(text);
            if (!valid)
            {
                Runtime::ThrowHelper::Throw<Runtime::UriFormatException>(String("Invalid URI: ") + text);
            }
        }

        /// <summary>提供 <c>Uri</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Uri(const char* text)
            : Uri(String(text))
        {}

        /// <summary>尝试完成 <c>TryCreate</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryCreate(const String& text, Uri& result)
        {
            Uri candidate;
            candidate.Parse(text);
            if (!candidate.valid)
            {
                return false;
            }
            result = candidate;
            return true;
        }

        /// <summary>判断 <c>IsAbsoluteUri</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsAbsoluteUri() const noexcept
        {
            return valid;
        }

        /// <summary>提供 <c>Scheme</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Scheme() const noexcept
        {
            return scheme;
        }

        /// <summary>提供 <c>Host</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Host() const noexcept
        {
            return host;
        }

        /// <summary>提供 <c>UserInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& UserInfo() const noexcept
        {
            return userInfo;
        }

        /// <summary>提供 <c>AbsolutePath</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& AbsolutePath() const noexcept
        {
            return path;
        }

        /// <summary>提供 <c>Query</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Query() const noexcept
        {
            return query;
        }

        /// <summary>提供 <c>Fragment</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Fragment() const noexcept
        {
            return fragment;
        }

        /// <summary>显式端口；未写时返回 scheme 的默认端口（未知 scheme 返回 -1）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int Port() const noexcept
        {
            return port;
        }

        /// <summary>判断 <c>IsDefaultPort</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDefaultPort() const noexcept
        {
            return port == DefaultPortFor(scheme);
        }

        /// <summary>提供 <c>Authority</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Authority() const
        {
            StringBuilder builder;
            if (!userInfo.IsEmpty())
            {
                builder.Append(userInfo);
                builder.Append('@');
            }
            if (host.Length() > 0 && host[0] != '[')
            {
                // IPv6 字面量需要重新加方括号
                bool ipv6Literal = false;
                const SizeType hostLength = host.Length();
                for (SizeType i = 0; i < hostLength; ++i)
                {
                    if (host[i] == ':')
                    {
                        ipv6Literal = true;
                        break;
                    }
                }
                if (ipv6Literal)
                {
                    builder.Append('[');
                    builder.Append(host);
                    builder.Append(']');
                }
                else
                {
                    builder.Append(host);
                }
            }
            else
            {
                builder.Append(host);
            }

            if (!IsDefaultPort() && port > 0)
            {
                builder.Append(':');
                builder.Append(static_cast<Int64>(port));
            }
            return builder.ToStringMove();
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (!valid)
            {
                return String();
            }
            StringBuilder builder;
            builder.Append(scheme);
            builder.Append("://");
            builder.Append(Authority());
            builder.Append(path);
            if (!query.IsEmpty())
            {
                builder.Append('?');
                builder.Append(query);
            }
            if (!fragment.IsEmpty())
            {
                builder.Append('#');
                builder.Append(fragment);
            }
            return builder.ToStringMove();
        }

        // --------------------------------------------------------------------
        //  相对引用解析
        // --------------------------------------------------------------------
        /// <summary>按 RFC 3986 §5.2 的规则合并相对引用</summary>
        /// <param name="relative">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Uri Resolve(const String& relative) const
        {
            Uri absolute;
            if (Uri::TryCreate(relative, absolute))
            {
                return absolute;   // 本身就是绝对 URI
            }

            Uri result;
            result.scheme = scheme;
            result.host = host;
            result.userInfo = userInfo;
            result.port = port;
            result.valid = true;

            if (!relative.IsEmpty() && relative[0] == '/')
            {
                // 绝对路径
                SizeType end = 0;
                while (end < relative.Length() && relative[end] != '?' && relative[end] != '#')
                {
                    ++end;
                }
                result.path = RemoveDotSegments(relative.SubString(0, end));
                result.query = ExtractQuery(relative, end);
                result.fragment = ExtractFragment(relative);
                return result;
            }

            // 相对路径：与当前目录拼接
            SizeType slash = InvalidIndex;
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                if (path[i] == '/')
                {
                    slash = i;
                }
            }
            String directory = slash == InvalidIndex ? String("/") : path.SubString(0, slash + 1);

            SizeType end = 0;
            while (end < relative.Length() && relative[end] != '?' && relative[end] != '#')
            {
                ++end;
            }
            result.path = RemoveDotSegments(directory + relative.SubString(0, end));
            result.query = ExtractQuery(relative, end);
            result.fragment = ExtractFragment(relative);
            return result;
        }

        /// <summary>按 RFC 3986 §5.2.4 去掉 "." 与 ".." 段</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String RemoveDotSegments(const String& path)
        {
            Collections::List<Collections::Span<const char>> segments;
            bool trailingSlash = false;
            SizeType index = 0;
            SizeType length = path.Length();

            while (index < length)
            {
                while (index < length && path[index] == '/')
                {
                    ++index;
                }
                if (index >= length)
                {
                    trailingSlash = true;
                    break;
                }

                SizeType start = index;
                while (index < length && path[index] != '/')
                {
                    ++index;
                }
                SizeType segmentLength = index - start;

                if (segmentLength == 1 && path[start] == '.')
                {
                    trailingSlash = true;
                    continue;
                }
                if (segmentLength == 2 && path[start] == '.' && path[start + 1] == '.')
                {
                    if (!segments.IsEmpty())
                    {
                        segments.PopBack();
                    }
                    trailingSlash = true;
                    continue;
                }
                segments.PushBack(Collections::Span<const char>(path.CStr() + start, segmentLength));
                trailingSlash = false;
            }

            StringBuilder builder;
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                builder.Append('/');
                builder.Append(segments[i].Data(), segments[i].Count());
            }
            if (trailingSlash || builder.IsEmpty())
            {
                builder.Append('/');
            }
            return builder.ToStringMove();
        }

    private:
        /// <summary>提供 <c>ExtractQuery</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ExtractQuery(const String& text, SizeType start)
        {
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if (text[i] == '?')
                {
                    SizeType end = i + 1;
                    while (end < text.Length() && text[end] != '#')
                    {
                        ++end;
                    }
                    return text.SubString(i + 1, end - i - 1);
                }
            }
            return String();
        }

        /// <summary>提供 <c>ExtractFragment</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ExtractFragment(const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '#')
                {
                    return text.SubString(i + 1, text.Length() - i - 1);
                }
            }
            return String();
        }

    public:
        // --------------------------------------------------------------------
        //  百分号编码
        // --------------------------------------------------------------------
        /// <summary>对查询/路径片段做百分号编码（保留 RFC 3986 的非保留字符）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String EscapeDataString(const String& text)
        {
            static const char* hexDigits = "0123456789ABCDEF";
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                Byte character = static_cast<Byte>(text[i]);
                bool unreserved = (character >= 'A' && character <= 'Z') ||
                                  (character >= 'a' && character <= 'z') ||
                                  (character >= '0' && character <= '9') ||
                                  character == '-' || character == '_' || character == '.' || character == '~';
                if (unreserved)
                {
                    builder.Append(static_cast<char>(character));
                }
                else
                {
                    builder.Append('%');
                    builder.Append(hexDigits[(character >> 4) & 0x0F]);
                    builder.Append(hexDigits[character & 0x0F]);
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>还原百分号编码；非法转义原样保留</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String UnescapeDataString(const String& text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '%' && i + 2 < text.Length())
                {
                    int high = HexValue(text[i + 1]);
                    int low = HexValue(text[i + 2]);
                    if (high >= 0 && low >= 0)
                    {
                        builder.Append(static_cast<char>((high << 4) | low));
                        i += 2;
                        continue;
                    }
                }
                builder.Append(text[i]);
            }
            return builder.ToStringMove();
        }

    private:
        /// <summary>提供 <c>HexValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int HexValue(char character) noexcept
        {
            if (character >= '0' && character <= '9') { return character - '0'; }
            if (character >= 'a' && character <= 'f') { return character - 'a' + 10; }
            if (character >= 'A' && character <= 'F') { return character - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net
