#pragma once

// ============================================================================
//  ASL/Net/UriBuilder.h
//  URI 构造器（对应 System.UriBuilder，.NET 10 语义）
//
//  与只读的 Uri 不同，UriBuilder 把 scheme / host / port / path / query /
//  fragment / userinfo 都拆成可读写属性，改完再一次性生成 Uri。
//
//  语义要点（对照 .NET 10 文档）
//  --------------------------------------------------------------------------
//  1. 默认构造得到 http://localhost/；Port = -1 表示"用 scheme 默认端口"，
//     ToString() 不输出端口。若显式把 Port 设成该 scheme 的默认端口（如
//     http 的 80），ToString() 同样省略——与 .NET 一致。
//  2. Query / Fragment 的 getter 在非空时**包含**前导 '?' / '#'；setter
//     遵循 .NET 5+ 规则：只在缺失时补前导符，传 "?a=1" 不会被写成 "??a=1"。
//     传空串或单独一个 '?' / '#' 表示清空。
//  3. Path 至少是 "/"，setter 会自动补前导 '/' 并对路径中的空格等非法字符
//     做百分号编码（幂等：已编码的 %XX 不会被二次转义）。
//  4. 本库 Uri 内部把 query / fragment 存成**不含**前导符的形式，Builder
//     在两者之间负责转换；userinfo 也拆成 UserName / Password 两个属性。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Uri.h"

namespace ASL::Net
{
    /// <summary>类型 <c>UriBuilder</c>：职责与用法见下列公开成员。</summary>
    class UriBuilder
    {
    private:
        /// <summary>保存 <c>schemeValue</c> 的状态；类型与取值范围见声明。</summary>
        String schemeValue;
        /// <summary>保存 <c>hostValue</c> 的状态；类型与取值范围见声明。</summary>
        String hostValue;
        /// <summary>保存 <c>portValue</c> 的状态；类型与取值范围见声明。</summary>
        int portValue;
        /// <summary>保存 <c>pathValue</c> 的状态；类型与取值范围见声明。</summary>
        String pathValue;
        String queryValue;       // 不含前导 '?'
        String fragmentValue;    // 不含前导 '#'
        /// <summary>保存 <c>userNameValue</c> 的状态；类型与取值范围见声明。</summary>
        String userNameValue;
        /// <summary>保存 <c>passwordValue</c> 的状态；类型与取值范围见声明。</summary>
        String passwordValue;

        /// <summary>与 Uri::DefaultPortFor 保持同一张表</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static int DefaultPortFor(const String& name) noexcept
        {
            if (name == "http" || name == "ws") { return 80; }
            if (name == "https" || name == "wss") { return 443; }
            if (name == "ftp") { return 21; }
            if (name == "smtp") { return 25; }
            if (name == "ssh") { return 22; }
            return -1;
        }

        /// <summary>判断 <c>IsSchemeCharacter</c> 描述的条件是否成立。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsSchemeCharacter(char character) noexcept
        {
            return (character >= 'a' && character <= 'z')
                || (character >= 'A' && character <= 'Z')
                || (character >= '0' && character <= '9')
                || character == '+' || character == '-' || character == '.';
        }

        /// <summary>提供 <c>EscapePath</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String EscapePath(const String& value)
        {
            String text = value;
            if (text.IsEmpty() || text[0] != '/')
            {
                text = String("/") + text;
            }

            StringBuilder builder;
            static const char digits[] = "0123456789ABCDEF";
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool needsEscape = c == ' ' || c == '"' || c == '<' || c == '>'
                                      || c == '\\' || c == '^' || c == '`' || c == '{'
                                      || c == '|' || c == '}';
                if (!needsEscape)
                {
                    builder.Append(c);
                }
                else
                {
                    builder.Append('%');
                    builder.Append(digits[(static_cast<unsigned char>(c) >> 4) & 0xF]);
                    builder.Append(digits[static_cast<unsigned char>(c) & 0xF]);
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>去掉最多一个前导符；单独一个 '?' / '#' 视为清空</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="prefix">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String StripPrefix(const String& value, char prefix)
        {
            if (value.IsEmpty()) { return String(); }
            if (value.Length() == 1 && value[0] == prefix) { return String(); }
            if (value[0] == prefix) { return value.SubString(1); }
            return value;
        }

        /// <summary>设置 <c>SetFromUri</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetFromUri(const Uri& uri)
        {
            schemeValue = uri.Scheme();
            hostValue = uri.Host();
            portValue = uri.Port();
            pathValue = EscapePath(uri.AbsolutePath());
            queryValue = StripPrefix(uri.Query(), '?');
            fragmentValue = StripPrefix(uri.Fragment(), '#');

            const String& info = uri.UserInfo();
            const SizeType colon = info.IndexOf(':');
            if (colon == InvalidIndex)
            {
                userNameValue = info;
                passwordValue = String();
            }
            else
            {
                userNameValue = info.SubString(0, colon);
                passwordValue = info.SubString(colon + 1);
            }
        }

    public:
        /// <summary>默认构造：http://localhost/</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UriBuilder()
            : schemeValue("http")
            , hostValue("localhost")
            , portValue(-1)
            , pathValue("/")
        {}

        /// <summary>提供 <c>UriBuilder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UriBuilder(const String& uri)
            : schemeValue("http")
            , hostValue("localhost")
            , portValue(-1)
            , pathValue("/")
        {
            Uri parsed(uri);
            SetFromUri(parsed);
        }

        /// <summary>提供 <c>UriBuilder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UriBuilder(const char* uri) : UriBuilder(String(uri)) {}

        /// <summary>提供 <c>UriBuilder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UriBuilder(const Uri& uri)
            : schemeValue("http")
            , hostValue("localhost")
            , portValue(-1)
            , pathValue("/")
        {
            /// <summary>函数 <c>SetFromUri</c>：按参数完成对应操作。</summary>
            /// <param name="uri">输入参数 <c>uri</c>。</param>
            /// <returns>操作结果。</returns>
            SetFromUri(uri);
        }

        /// <summary>.NET 的五参数构造：extraValue 以 '#' 开头是 fragment，以 '?' 开头是 query</summary>
        UriBuilder(const String& scheme, const String& host, int port,
                   const String& path, const String& extraValue)
            : schemeValue("http")
            , hostValue("localhost")
            , portValue(-1)
            , pathValue("/")
        {
            SetScheme(scheme);
            SetHost(host);
            SetPort(port);
            SetPath(path);
            if (!extraValue.IsEmpty())
            {
                if (extraValue[0] == '#') { SetFragment(extraValue); }
                else if (extraValue[0] == '?') { SetQuery(extraValue); }
                else
                {
                    ASL_THROW(Runtime::ArgumentException,
                              String("UriBuilder: extra value must start with '?' or '#'."));
                }
            }
        }

        /// <summary>提供 <c>UriBuilder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="scheme">其类型与用途由方法签名决定。</param>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <param name="port">其类型与用途由方法签名决定。</param>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UriBuilder(const String& scheme, const String& host, int port, const String& path)
            : UriBuilder(scheme, host, port, path, String()) {}

        /// <summary>提供 <c>UriBuilder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="scheme">其类型与用途由方法签名决定。</param>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <param name="port">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UriBuilder(const String& scheme, const String& host, int port)
            : UriBuilder(scheme, host, port, String("/")) {}

        /// <summary>提供 <c>UriBuilder</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="scheme">其类型与用途由方法签名决定。</param>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UriBuilder(const String& scheme, const String& host)
            : UriBuilder(scheme, host, -1) {}

        // --------------------------------------------------------------------
        //  属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Scheme</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Scheme() const noexcept { return schemeValue; }

        /// <summary>设置 <c>SetScheme</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetScheme(const String& value)
        {
            if (value.IsEmpty()
                || !((value[0] >= 'a' && value[0] <= 'z') || (value[0] >= 'A' && value[0] <= 'Z')))
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("UriBuilder: scheme must start with a letter."));
            }
            for (SizeType i = 1; i < value.Length(); ++i)
            {
                if (!IsSchemeCharacter(value[i]))
                {
                    ASL_THROW(Runtime::ArgumentException,
                              String("UriBuilder: invalid character in scheme."));
                }
            }
            schemeValue = value.ToLower();
        }

        /// <summary>提供 <c>Host</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Host() const noexcept { return hostValue; }
        /// <summary>设置 <c>SetHost</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetHost(const String& value) { hostValue = value; }

        /// <summary>提供 <c>Port</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] int Port() const noexcept { return portValue; }

        /// <summary>设置 <c>SetPort</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPort(int value)
        {
            if (value < -1 || value > 65535)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("UriBuilder: port must be -1 or in [0, 65535]."));
            }
            portValue = value;
        }

        /// <summary>提供 <c>Path</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Path() const noexcept { return pathValue; }
        /// <summary>设置 <c>SetPath</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPath(const String& value) { pathValue = EscapePath(value); }

        /// <summary>非空时返回带前导 '?' 的查询串</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Query() const
        {
            return queryValue.IsEmpty() ? String() : (String("?") + queryValue);
        }

        /// <summary>设置 <c>SetQuery</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetQuery(const String& value) { queryValue = StripPrefix(value, '?'); }

        /// <summary>非空时返回带前导 '#' 的片段</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Fragment() const
        {
            return fragmentValue.IsEmpty() ? String() : (String("#") + fragmentValue);
        }

        /// <summary>设置 <c>SetFragment</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetFragment(const String& value) { fragmentValue = StripPrefix(value, '#'); }

        /// <summary>提供 <c>UserName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& UserName() const noexcept { return userNameValue; }
        /// <summary>设置 <c>SetUserName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetUserName(const String& value) { userNameValue = value; }

        /// <summary>提供 <c>Password</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Password() const noexcept { return passwordValue; }
        /// <summary>设置 <c>SetPassword</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPassword(const String& value) { passwordValue = value; }

        // --------------------------------------------------------------------
        //  生成
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(schemeValue);
            builder.Append("://");

            if (!userNameValue.IsEmpty() || !passwordValue.IsEmpty())
            {
                builder.Append(userNameValue);
                if (!passwordValue.IsEmpty())
                {
                    builder.Append(':');
                    builder.Append(passwordValue);
                }
                builder.Append('@');
            }

            if (!hostValue.IsEmpty() && hostValue[0] != '['
                && hostValue.IndexOf(':') != InvalidIndex)
            {
                builder.Append('[');
                builder.Append(hostValue);
                builder.Append(']');
            }
            else
            {
                builder.Append(hostValue);
            }

            const int defaultPort = DefaultPortFor(schemeValue);
            if (portValue != -1 && portValue != defaultPort)
            {
                builder.Append(':');
                builder.Append(static_cast<Int64>(portValue));
            }

            builder.Append(pathValue);
            if (!queryValue.IsEmpty())
            {
                builder.Append('?');
                builder.Append(queryValue);
            }
            if (!fragmentValue.IsEmpty())
            {
                builder.Append('#');
                builder.Append(fragmentValue);
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>ToUri</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Uri ToUri() const { return Uri(ToString()); }

        /// <summary>对应 .NET 的 .Uri 属性（C++ 里不能与类型同名，另留 ToUri 别名）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Uri GetUri() const { return ToUri(); }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const UriBuilder& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const UriBuilder& other) const { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const UriBuilder& other) const { return !Equals(other); }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            const String text = ToString();
            UInt64 hash = 1469598103934665603ull;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ull;
            }
            return static_cast<SizeType>(hash ^ (hash >> 32));
        }
    };
}  // namespace ASL::Net
