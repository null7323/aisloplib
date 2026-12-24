#pragma once

// ============================================================================
//  ASL/Net/Http/Headers.h
//  System.Net.Http.Headers 的强类型头部值
//
//  包含类型（均为值语义，可直接放进容器）
//  --------------------------------------------------------------------------
//    NameValueHeaderValue            name[=value]，参数基础单元
//    MediaTypeHeaderValue            Content-Type：mediaType + parameters
//    MediaTypeWithQualityHeaderValue Accept：增加 q 值
//    ContentDispositionHeaderValue   attachment/form-data + RFC 5987 filename*
//    ContentRangeHeaderValue         "bytes 0-99/200" / "bytes */200"
//    RangeItemHeaderValue            0-99 / -500 / 500-
//    RangeHeaderValue                "bytes=0-99, 200-299"
//    AuthenticationHeaderValue       "Basic dXNlcjpwYXNz"
//    EntityTagHeaderValue            "\"abc\"" / "W/\"abc\""
//    CacheControlHeaderValue         no-store / max-age / private=... 等
//
//  语义来源
//  --------------------------------------------------------------------------
//  解析与 ToString 的规范输出均以**真实 .NET 10 System.Net.Http.Headers**
//  生成的向量为准（tests/HttpHeadersOracle 由 dotnet 10.0.401 生成，不做
//  "自己跟自己比"）。几个容易踩坑、已按 .NET 对齐的点：
//    * NameValueHeaderValue::Value 保留原始引号与反斜杠转义原文；
//      ContentDisposition 的 Name/FileName 则去掉引号并反转义。
//    * 参数列表序列化为 "; " 分隔，Range 列表为 ", " 分隔（.NET 会规范化）。
//    * CacheControlHeaderValue::ToString 使用固定指令顺序，与输入顺序无关。
//    * q 值是"无符号十进制数"才被识别；q=1.5 合法，q=-1/q=abc 保留原文
//      但 Quality() 返回 false。
//    * 解析失败统一抛 Runtime::FormatException；TryParse 不抛。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Collections/List.h"

#include <cstdlib>

namespace ASL::Net::Http::Headers
{
    namespace HeadersDetail
    {
        /// <summary>按 RFC 9110 判断字符是否属于 token（头部标识符或某些参数值）。</summary>
        /// <param name="c">待判断的单字节字符。</param>
        /// <returns>字母数字或 <c>!#$%&amp;'*+-.^_`|~</c> 返回 true。</returns>
        [[nodiscard]] inline bool IsTokenChar(char c) noexcept
        {
            const unsigned char u = static_cast<unsigned char>(c);
            if ((u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z')
                || (u >= '0' && u <= '9')) { return true; }
            switch (c)
            {
                case '!': case '#': case '$': case '%': case '&': case '\'':
                case '*': case '+': case '-': case '.': case '^': case '_':
                case '`': case '|': case '~':
                    return true;
                default:
                    return false;
            }
        }

        /// <summary>判断是否为可选空白（OWS）：仅空格或制表符。</summary>
        /// <param name="c">待判断字符。</param>
        /// <returns>空格或制表符返回 true。</returns>
        [[nodiscard]] inline bool IsOws(char c) noexcept { return c == ' ' || c == '\t'; }

        /// <summary>原地跳过 text 中从 pos 开始的连续 OWS。</summary>
        /// <param name="text">输入字符串。</param>
        /// <param name="pos">当前位置，被推进到第一个非空白字符。</param>
        inline void SkipOws(const String& text, SizeType& pos) noexcept
        {
            while (pos < text.Length() && IsOws(text[pos])) { ++pos; }
        }

        /// <summary>从 pos 读取一个 token，成功时把结果写入 out 并前移 pos。</summary>
        /// <param name="text">输入字符串。</param>
        /// <param name="pos">当前位置，成功时被推进到 token 之后。</param>
        /// <param name="out">接收读到的 token。</param>
        /// <returns>读到至少一个 token 字符返回 true。</returns>
        [[nodiscard]] inline bool TryReadToken(const String& text, SizeType& pos, String& out)
        {
            const SizeType start = pos;
            while (pos < text.Length() && IsTokenChar(text[pos])) { ++pos; }
            if (pos == start) { return false; }
            out = text.SubString(start, pos - start);
            return true;
        }

        /// <summary>读取 quoted-string，保留从首个 '"' 到闭合 '"' 的**原文**（含引号和转义）</summary>
        /// <param name="text">输入字符串。</param>
        /// <param name="pos">当前位置，须指向开头引号；成功时推进到闭合引号之后。</param>
        /// <param name="out">接收含首尾引号的原始文本。</param>
        /// <returns>读到合法的闭合引号返回 true，未闭合返回 false。</returns>
        [[nodiscard]] inline bool TryReadQuotedStringRaw(const String& text, SizeType& pos, String& out)
        {
            if (pos >= text.Length() || text[pos] != '"') { return false; }
            const SizeType start = pos;
            ++pos;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                if (text[pos] == '\\')
                {
                    ++pos;
                    if (pos >= text.Length()) { return false; }
                    ++pos;
                    continue;
                }
                if (text[pos] == '"')
                {
                    ++pos;
                    out = text.SubString(start, pos - start);
                    return true;
                }
                ++pos;
            }
            return false;
        }

        /// <summary>
        /// 去掉外层引号。注意：.NET 的 ContentDisposition.Name / FileName
        /// **只剥首尾引号，不还原反斜杠转义**（"a\"b" → a\"b），与此保持一致。
        /// </summary>
        /// <param name="value">待去引号的值；长度不足或首尾非引号时原样返回。</param>
        /// <returns>去掉首尾引号后的文本。</returns>
        [[nodiscard]] inline String Unquote(const String& value)
        {
            if (value.Length() < 2 || value[0] != '"' || value[value.Length() - 1] != '"')
            {
                return value;
            }
            return value.SubString(1, value.Length() - 2);
        }

        /// <summary>判断值是否必须加引号才能作为 token 参数值。</summary>
        /// <param name="value">待判断的字符串。</param>
        /// <returns>空串或含非 token 字符返回 true。</returns>
        [[nodiscard]] inline bool NeedsQuoting(const String& value) noexcept
        {
            if (value.IsEmpty()) { return true; }
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                if (!IsTokenChar(value[i])) { return true; }
            }
            return false;
        }

        /// <summary>需要时加引号，并转义内部的双引号与反斜杠</summary>
        /// <param name="value">待处理的值；本身是合法 token 时不加引号。</param>
        /// <returns>必要时为带转义的 quoted-string，否则原值。</returns>
        [[nodiscard]] inline String QuoteIfNeeded(const String& value)
        {
            if (!NeedsQuoting(value)) { return value; }
            StringBuilder builder;
            builder.Append('"');
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                if (value[i] == '"' || value[i] == '\\') { builder.Append('\\'); }
                builder.Append(value[i]);
            }
            builder.Append('"');
            return builder.ToStringMove();
        }

        /// <summary>按 ASCII 忽略大小写比较字符串与 null 结尾的字面量。</summary>
        /// <param name="left">待比较的字符串。</param>
        /// <param name="right">null 结尾的比较文本，通常是一个指令或参数名。</param>
        /// <returns>两串忽略大小写后完全相同返回 true。</returns>
        [[nodiscard]] inline bool EqualsIgnoreCase(const String& left, const char* right) noexcept
        {
            SizeType i = 0;
            for (; i < left.Length() && right[i] != '\0'; ++i)
            {
                char a = left[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                char b = right[i];
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return i == left.Length() && right[i] == '\0';
        }

        /// <summary>去掉字符串首尾的可选空白（OWS）。</summary>
        /// <param name="text">待处理的字符串。</param>
        /// <returns>首尾空白被剥离的子串。</returns>
        [[nodiscard]] inline String TrimOws(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && IsOws(text[start])) { ++start; }
            while (end > start && IsOws(text[end - 1])) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>严格解析无符号十进制整数（不接受 +/- / 空）</summary>
        /// <param name="text">仅含数字的文本，可为空。</param>
        /// <param name="value">成功时写入解析值；失败时不保证其值。</param>
        /// <returns>全为数字且不溢出 UInt64 返回 true。</returns>
        [[nodiscard]] inline bool TryParseUInt64(const String& text, UInt64& value) noexcept
        {
            if (text.IsEmpty()) { return false; }
            value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (value > (static_cast<UInt64>(-1) - digit) / 10) { return false; }
                value = value * 10 + digit;
            }
            return true;
        }

        /// <summary>把无符号 64 位整数转成十进制字符串。</summary>
        /// <param name="value">要转换的非负整数。</param>
        /// <returns>无前导零的十进制文本。</returns>
        [[nodiscard]] inline String FromUInt64(UInt64 value)
        {
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            } while (value != 0);
            String result;
            StringBuilder builder;
            for (SizeType i = length; i > 0; --i) { builder.Append(buffer[i - 1]); }
            result = builder.ToString();
            return result;
        }

        /// <summary>对字符串计算 FNV-1a 64 位哈希，供各头部值 GetHashCode 使用。</summary>
        /// <param name="text">输入文本，按字节逐字符处理。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] inline UInt64 Fnv1a(const String& text) noexcept
        {
            UInt64 hash = 1469598103934665603ull;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ull;
            }
            return hash;
        }

        /// <summary>把一个值混合进已有的 64 位哈希（原地更新）。</summary>
        /// <param name="hash">累积哈希，被原地更新。</param>
        /// <param name="value">要混入的新值。</param>
        inline void HashCombine(UInt64& hash, UInt64 value) noexcept
        {
            hash ^= value + 0x9E3779B97F4A7C15ull + (hash << 6) + (hash >> 2);
        }

        /// <summary>把十六进制字符转成 0..15 的数值。</summary>
        /// <param name="c">字符，大小写均可。</param>
        /// <returns>对应数值；非十六进制字符返回 -1。</returns>
        [[nodiscard]] inline int HexDigit(char c) noexcept
        {
            if (c >= '0' && c <= '9') { return c - '0'; }
            if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
            if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
            return -1;
        }

        /// <summary>RFC 5987 解码：charset'lang'pct-encoded，支持 UTF-8 与 ISO-8859-1</summary>
        /// <param name="raw">参数原始文本，不符合 charset'lang'value 形式时无法解码。</param>
        /// <returns>解码后的文本；不合规返回空串。</returns>
        [[nodiscard]] inline String DecodeExtendedValue(const String& raw)
        {
            // .NET 只在值符合 RFC 5987 的 charset'lang'value 形式时才解码；
            // 不合规（无分隔符、整个是 quoted-string）时 FileNameStar 返回空串。
            if (raw.IsEmpty() || raw[0] == '"') { return String(); }
            const SizeType first = raw.IndexOf('\'');
            if (first == InvalidIndex || first == 0) { return String(); }
            const SizeType second = raw.IndexOf('\'', first + 1);
            if (second == InvalidIndex) { return String(); }

            const String charset = raw.SubString(0, first).ToLower();
            const bool utf8 = charset == "utf-8" || charset == "utf8";
            const bool latin1 = charset == "iso-8859-1" || charset == "latin1" || charset == "l1";

            StringBuilder builder;
            for (SizeType i = second + 1; i < raw.Length(); ++i)
            {
                if (raw[i] == '%' && i + 2 < raw.Length())
                {
                    const int high = HexDigit(raw[i + 1]);
                    const int low = HexDigit(raw[i + 2]);
                    if (high >= 0 && low >= 0)
                    {
                        const Byte byte = static_cast<Byte>((high << 4) | low);
                        if (latin1 && byte >= 0x80u)
                        {
                            builder.Append(static_cast<char>(0xC0u | (byte >> 6)));
                            builder.Append(static_cast<char>(0x80u | (byte & 0x3Fu)));
                        }
                        else
                        {
                            builder.Append(static_cast<char>(byte));
                        }
                        i += 2;
                        continue;
                    }
                }
                builder.Append(raw[i]);
            }
            (void)utf8;   // UTF-8 字节流本身就是 String 的存储形式，无需转换
            return builder.ToStringMove();
        }

        /// <summary>RFC 5987 编码：UTF-8 字节里除 attr-char 外都转成 %XX</summary>
        /// <param name="value">要编码的原始文本。</param>
        /// <returns>形如 <c>utf-8''...</c> 的编码串。</returns>
        [[nodiscard]] inline String EncodeExtendedValue(const String& value)
        {
            static const char digits[] = "0123456789ABCDEF";
            StringBuilder builder;
            builder.Append("utf-8''");
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const unsigned char c = static_cast<unsigned char>(value[i]);
                const bool attrChar = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
                                   || (c >= '0' && c <= '9')
                                   || c == '!' || c == '#' || c == '$' || c == '&'
                                   || c == '+' || c == '-' || c == '.' || c == '^'
                                   || c == '_' || c == '`' || c == '|' || c == '~';
                if (attrChar)
                {
                    builder.Append(static_cast<char>(c));
                }
                else
                {
                    builder.Append('%');
                    builder.Append(digits[(c >> 4) & 0xF]);
                    builder.Append(digits[c & 0xF]);
                }
            }
            return builder.ToStringMove();
        }
    }  // namespace HeadersDetail

    // ========================================================================
    //  NameValueHeaderValue —— name[=value]
    // ========================================================================
    /// <summary>类型 <c>NameValueHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class NameValueHeaderValue
    {
    private:
        /// <summary>参数名，作为 token 直接输出。</summary>
        String nameValue;
        String valueValue;      // 空串表示没有 '='；含引号时保留原文

    public:
        /// <summary>构造名为空、无值的项。</summary>
        NameValueHeaderValue() = default;

        /// <summary>构造只有名称、没有 '=' 的项。</summary>
        /// <param name="name">参数名 token。</param>
        explicit NameValueHeaderValue(const String& name) : nameValue(name) {}

        /// <summary>构造 name=value 形式的项。</summary>
        /// <param name="name">参数名 token。</param>
        /// <param name="value">参数值，含引号时保留原文。</param>
        NameValueHeaderValue(const String& name, const String& value)
            : nameValue(name), valueValue(value) {}

        /// <summary>获取参数名。</summary>
        /// <returns>名称 token。</returns>
        [[nodiscard]] const String& Name() const noexcept { return nameValue; }
        /// <summary>设置参数名。</summary>
        /// <param name="value">新的名称。</param>
        void SetName(const String& value) { nameValue = value; }

        /// <summary>获取参数值原文。</summary>
        /// <returns>值文本；无值时为空串。</returns>
        [[nodiscard]] const String& Value() const noexcept { return valueValue; }
        /// <summary>设置参数值；传空串等同于移除 '='。</summary>
        /// <param name="value">新的值文本。</param>
        void SetValue(const String& value) { valueValue = value; }

        /// <summary>判断该项是否带 '=' 值。</summary>
        /// <returns>值非空返回 true。</returns>
        [[nodiscard]] bool HasValue() const noexcept { return !valueValue.IsEmpty(); }

        /// <summary>解析 name[=value] 文本，'=' 两侧容忍空白。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">成功时写入解析结果。</param>
        /// <returns>格式合法且无多余字符返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, NameValueHeaderValue& result)
        {
            SizeType pos = 0;
            HeadersDetail::SkipOws(text, pos);
            String name;
            if (!HeadersDetail::TryReadToken(text, pos, name)) { return false; }
            HeadersDetail::SkipOws(text, pos);   // .NET 在 '=' 两侧容忍 OWS

            String value;
            if (pos < text.Length() && text[pos] == '=')
            {
                ++pos;
                HeadersDetail::SkipOws(text, pos);
                if (pos >= text.Length()) { return false; }
                if (text[pos] == '"')
                {
                    if (!HeadersDetail::TryReadQuotedStringRaw(text, pos, value)) { return false; }
                }
                else
                {
                    if (!HeadersDetail::TryReadToken(text, pos, value)) { return false; }
                }
            }
            HeadersDetail::SkipOws(text, pos);
            if (pos != text.Length()) { return false; }

            result = NameValueHeaderValue(name, value);
            return true;
        }

        /// <summary>解析 name[=value] 文本，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的项。</returns>
        [[nodiscard]] static NameValueHeaderValue Parse(const String& text)
        {
            NameValueHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid NameValueHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>按 .NET 规范输出 name 或 name=value。</summary>
        /// <returns>序列化后的字符串，无值时只有名称。</returns>
        [[nodiscard]] String ToString() const
        {
            if (valueValue.IsEmpty()) { return nameValue; }
            return nameValue + String("=") + valueValue;
        }

        /// <summary>按序列化文本逐字符比较两项。</summary>
        /// <param name="other">要比较的项。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const NameValueHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const NameValueHeaderValue& other) const { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const NameValueHeaderValue& other) const { return !Equals(other); }

        /// <summary>基于序列化文本的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(HeadersDetail::Fnv1a(ToString()));
        }
    };

    namespace HeadersDetail
    {
        /// <summary>别名 <c>ParameterList</c>：等价于声明中的目标类型。</summary>
        using ParameterList = Collections::List<NameValueHeaderValue>;

        /// <summary>解析 "; name[=value]" 序列；返回是否成功，参数追加到 parameters</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="pos">起始位置，成功时推进到参数序列之后。</param>
        /// <param name="parameters">解析出的参数被追加到该列表，不先清空。</param>
        /// <returns>全部参数合法返回 true；尾随分号或非参数内容返回 false。</returns>
        inline bool TryParseParameters(const String& text, SizeType& pos, ParameterList& parameters)
        {
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                SkipOws(text, pos);
                if (pos >= text.Length()) { return false; }   // 尾随 ';' 非法
                if (text[pos] != ';') { return false; }
                ++pos;
                SkipOws(text, pos);

                String name;
                if (!TryReadToken(text, pos, name)) { return false; }
                String value;
                SkipOws(text, pos);
                if (pos < text.Length() && text[pos] == '=')
                {
                    ++pos;
                    SkipOws(text, pos);
                    if (pos >= text.Length()) { return false; }
                    if (text[pos] == '"')
                    {
                        if (!TryReadQuotedStringRaw(text, pos, value)) { return false; }
                        SkipOws(text, pos);
                        // 引号后只能跟 ';' 或结尾，token 拼在后面是非法的
                        if (pos < text.Length() && text[pos] != ';') { return false; }
                    }
                    else if (!TryReadToken(text, pos, value)) { return false; }
                    else { SkipOws(text, pos); if (pos < text.Length() && text[pos] != ';') { return false; } }
                }
                parameters.PushBack(NameValueHeaderValue(name, value));
            }
            return true;
        }

        /// <summary>把参数列表按 "; " 分隔追加到 builder，与 .NET 输出一致。</summary>
        /// <param name="builder">接收输出的字符串构造器。</param>
        /// <param name="parameters">要序列化的参数，顺序不变。</param>
        inline void AppendParameters(StringBuilder& builder, const ParameterList& parameters)
        {
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                builder.Append("; ");
                builder.Append(parameters[i].ToString());
            }
        }

        /// <summary>函数 <c>FindParameter</c>：按参数完成对应操作。</summary>
        /// <param name="parameters">输入参数 <c>parameters</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline const String* FindParameter(const ParameterList& parameters,
                                                         const char* name) noexcept
        {
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                if (EqualsIgnoreCase(parameters[i].Name(), name))
                {
                    return &parameters[i].Value();
                }
            }
            return nullptr;
        }
    }  // namespace HeadersDetail

    // ========================================================================
    //  MediaTypeHeaderValue —— "text/plain; charset=utf-8"
    // ========================================================================
    /// <summary>类型 <c>MediaTypeHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class MediaTypeHeaderValue
    {
    public:
        /// <summary>虚析构：本类有虚函数（AppendExtra），派生类可能经基类指针销毁。</summary>
        virtual ~MediaTypeHeaderValue() = default;

    protected:
        /// <summary>媒体类型文本，形如 "type/subtype"。</summary>
        String mediaTypeValue;
        /// <summary>随附的参数列表。</summary>
        HeadersDetail::ParameterList parameters;

        /// <summary>钩子节点：派生类在此追加额外序列化内容，基类默认无操作。</summary>
        /// <param name="builder">正在构建输出的字符串构造器。</param>
        virtual void AppendExtra(StringBuilder& builder) const { (void)builder; }

        /// <summary>钩子节点：派生类返回参与哈希的额外状态，默认 0。</summary>
        /// <returns>派生类特有的哈希分量。</returns>
        [[nodiscard]] virtual UInt64 ExtraHash() const noexcept { return 0; }

    public:
        /// <summary>构造无媒体类型的空值。</summary>
        MediaTypeHeaderValue() = default;

        /// <summary>由完整的 "type/subtype" 字符串构造。</summary>
        /// <param name="mediaType">媒体类型文本，通常为 type/subtype 形式。</param>
        explicit MediaTypeHeaderValue(const String& mediaType) : mediaTypeValue(mediaType) {}

        /// <summary>由类型与子类型两部分构造，自动拼接斜杠。</summary>
        /// <param name="type">主类型，如 "text"。</param>
        /// <param name="subtype">子类型，如 "plain"。</param>
        MediaTypeHeaderValue(const String& type, const String& subtype)
            : mediaTypeValue(type + String("/") + subtype) {}

        /// <summary>获取媒体类型文本。</summary>
        /// <returns>形如 "type/subtype" 的字符串。</returns>
        [[nodiscard]] const String& MediaType() const noexcept { return mediaTypeValue; }
        /// <summary>设置媒体类型文本。</summary>
        /// <param name="value">新的 type/subtype 文本。</param>
        void SetMediaType(const String& value) { mediaTypeValue = value; }

        /// <summary>获取参数列表（只读）。</summary>
        /// <returns>常量参数列表引用。</returns>
        [[nodiscard]] const HeadersDetail::ParameterList& Parameters() const noexcept
        {
            return parameters;
        }

        /// <summary>获取参数列表（可修改）。</summary>
        /// <returns>参数列表的可变引用。</returns>
        [[nodiscard]] HeadersDetail::ParameterList& Parameters() noexcept { return parameters; }

        /// <summary>获取 charset 参数值。</summary>
        /// <returns>charset 值；不存在时为空串。</returns>
        [[nodiscard]] String CharSet() const
        {
            const String* found = HeadersDetail::FindParameter(parameters, "charset");
            return found ? *found : String();
        }

        /// <summary>设置 charset 参数，已存在则覆盖。</summary>
        /// <param name="value">字符集名，如 "utf-8"。</param>
        void SetCharSet(const String& value)
        {
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                if (HeadersDetail::EqualsIgnoreCase(parameters[i].Name(), "charset"))
                {
                    parameters[i].SetValue(value);
                    return;
                }
            }
            parameters.PushBack(NameValueHeaderValue(String("charset"), value));
        }

        /// <summary>解析 "type/subtype[; param=value...]"，不抛异常。</summary>
        /// <param name="text">待解析的媒体类型文本。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, MediaTypeHeaderValue& result)
        {
            SizeType pos = 0;
            HeadersDetail::SkipOws(text, pos);
            String type;
            if (!HeadersDetail::TryReadToken(text, pos, type)) { return false; }
            if (pos >= text.Length() || text[pos] != '/') { return false; }
            ++pos;
            String subtype;
            if (!HeadersDetail::TryReadToken(text, pos, subtype)) { return false; }
            HeadersDetail::SkipOws(text, pos);

            MediaTypeHeaderValue parsed(type + String("/") + subtype);
            if (!HeadersDetail::TryParseParameters(text, pos, parsed.parameters)) { return false; }
            result = parsed;
            return true;
        }

        /// <summary>解析媒体类型文本，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的媒体类型。</returns>
        [[nodiscard]] static MediaTypeHeaderValue Parse(const String& text)
        {
            MediaTypeHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid MediaTypeHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>按 .NET 规范序列化：媒体类型、参数及派生类的额外部分。</summary>
        /// <returns>规范化后的头部值字符串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(mediaTypeValue);
            HeadersDetail::AppendParameters(builder, parameters);
            AppendExtra(builder);
            return builder.ToStringMove();
        }

        /// <summary>按序列化文本比较两个媒体类型。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const MediaTypeHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>基于序列化文本与派生类额外状态的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            UInt64 hash = HeadersDetail::Fnv1a(ToString());
            HeadersDetail::HashCombine(hash, ExtraHash());
            return static_cast<SizeType>(hash);
        }
    };

    // ========================================================================
    //  MediaTypeWithQualityHeaderValue —— 增加 q 值
    // ========================================================================
    /// <summary>类型 <c>MediaTypeWithQualityHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class MediaTypeWithQualityHeaderValue : public MediaTypeHeaderValue
    {
    private:
        /// <summary>q 值的原始文本。</summary>
        String qualityText;
        /// <summary>是否存在可识别的 q 值。</summary>
        bool hasQuality = false;

        /// <summary>判断文本是否为无符号十进制数（可含一个小数点）。</summary>
        /// <param name="text">待判断的 q 值文本。</param>
        /// <returns>至少一位数字且只含数字与最多一个点返回 true。</returns>
        [[nodiscard]] static bool IsUnsignedDecimal(const String& text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            bool dotSeen = false;
            bool digitSeen = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] >= '0' && text[i] <= '9') { digitSeen = true; continue; }
                if (text[i] == '.' && !dotSeen) { dotSeen = true; continue; }
                return false;
            }
            return digitSeen;
        }

    protected:
        /// <summary>q 已保存在 parameters 中由基类统一输出，此处无需追加。</summary>
        /// <param name="builder">输出构造器，本实现忽略。</param>
        void AppendExtra(StringBuilder& builder) const override
        {
            (void)builder;   // q 已保存在 parameters 中，由基类统一输出
        }

        /// <summary>把 q 文本混入哈希以区分不同质量值。</summary>
        /// <returns>qualityText 的 FNV 哈希。</returns>
        [[nodiscard]] UInt64 ExtraHash() const noexcept override
        {
            return HeadersDetail::Fnv1a(qualityText);
        }

    public:
        /// <summary>构造无媒体类型的空值。</summary>
        MediaTypeWithQualityHeaderValue() = default;
        /// <summary>由完整媒体类型文本构造，q 值可在之后解析获得。</summary>
        /// <param name="mediaType">type/subtype 形式的文本。</param>
        explicit MediaTypeWithQualityHeaderValue(const String& mediaType)
            : MediaTypeHeaderValue(mediaType) {}

        /// <summary>是否有可识别的 q 值（q=-1 / q=abc 会保留在参数里但返回 false）</summary>
        /// <returns>存在合法 q 参数返回 true。</returns>
        [[nodiscard]] bool HasQuality() const noexcept { return hasQuality; }

        /// <summary>获取 q 值的原始文本。</summary>
        /// <returns>q 文本；不存在时为空串。</returns>
        [[nodiscard]] const String& Quality() const noexcept { return qualityText; }

        /// <summary>获取 q 值的数值形式。</summary>
        /// <returns>转换为浮点的质量值；无合法 q 时返回 0.0。</returns>
        [[nodiscard]] Float64 QualityValue() const noexcept
        {
            return hasQuality ? std::strtod(qualityText.CStr(), nullptr) : 0.0;
        }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="result">输入参数 <c>result</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(const String& text,
                                           MediaTypeWithQualityHeaderValue& result)
        {
            MediaTypeHeaderValue base;
            if (!MediaTypeHeaderValue::TryParse(text, base)) { return false; }
            MediaTypeWithQualityHeaderValue parsed;
            parsed.mediaTypeValue = base.MediaType();
            parsed.parameters = base.Parameters();
            for (SizeType i = 0; i < parsed.parameters.Count(); ++i)
            {
                if (HeadersDetail::EqualsIgnoreCase(parsed.parameters[i].Name(), "q")
                    && IsUnsignedDecimal(parsed.parameters[i].Value()))
                {
                    parsed.qualityText = parsed.parameters[i].Value();
                    parsed.hasQuality = true;
                    break;
                }
            }
            result = parsed;
            return true;
        }

        /// <summary>解析带 q 值的媒体类型，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的值。</returns>
        [[nodiscard]] static MediaTypeWithQualityHeaderValue Parse(const String& text)
        {
            MediaTypeWithQualityHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid MediaTypeWithQualityHeaderValue: ") + text);
            }
            return result;
        }
    };

    // ========================================================================
    //  ContentDispositionHeaderValue
    // ========================================================================
    /// <summary>类型 <c>ContentDispositionHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class ContentDispositionHeaderValue
    {
    private:
        /// <summary>处置类型，如 "attachment" 或 "form-data"。</summary>
        String dispositionType;
        /// <summary>随附参数列表。</summary>
        HeadersDetail::ParameterList parameters;

        /// <summary>Name / FileName 的 getter：去引号并反转义；setter：保留原文并按需加引号</summary>
        /// <param name="key">参数名，如 "name" 或 "filename"。</param>
        /// <returns>去引号后的参数值；不存在返回空串。</returns>
        [[nodiscard]] String GetUnquoted(const char* key) const
        {
            const String* found = HeadersDetail::FindParameter(parameters, key);
            return found ? HeadersDetail::Unquote(*found) : String();
        }

        /// <summary>设置一个参数值，必要时加引号并转义；已存在则覆盖。</summary>
        /// <param name="key">参数名。</param>
        /// <param name="value">原始值，非 token 时会被加引号。</param>
        void SetQuoted(const char* key, const String& value)
        {
            const String quoted = HeadersDetail::QuoteIfNeeded(value);
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                if (HeadersDetail::EqualsIgnoreCase(parameters[i].Name(), key))
                {
                    parameters[i].SetValue(quoted);
                    return;
                }
            }
            parameters.PushBack(NameValueHeaderValue(String(key), quoted));
        }

    public:
        /// <summary>构造处置类型为空的默认值。</summary>
        ContentDispositionHeaderValue() = default;
        /// <summary>由处置类型构造（如 "attachment"）。</summary>
        /// <param name="type">处置类型 token。</param>
        explicit ContentDispositionHeaderValue(const String& type) : dispositionType(type) {}

        /// <summary>获取处置类型。</summary>
        /// <returns>如 "attachment" 或 "form-data"。</returns>
        [[nodiscard]] const String& DispositionType() const noexcept { return dispositionType; }
        /// <summary>设置处置类型。</summary>
        /// <param name="value">新的处置类型。</param>
        void SetDispositionType(const String& value) { dispositionType = value; }

        /// <summary>获取参数列表（只读）。</summary>
        /// <returns>常量参数列表引用。</returns>
        [[nodiscard]] const HeadersDetail::ParameterList& Parameters() const noexcept
        {
            return parameters;
        }
        /// <summary>获取参数列表（可修改）。</summary>
        /// <returns>参数列表的可变引用。</returns>
        [[nodiscard]] HeadersDetail::ParameterList& Parameters() noexcept { return parameters; }

        /// <summary>获取 name 参数值。</summary>
        /// <returns>去引号后的名称；不存在返回空串。</returns>
        [[nodiscard]] String Name() const { return GetUnquoted("name"); }
        /// <summary>设置 name 参数。</summary>
        /// <param name="value">字段名称，必要时加引号。</param>
        void SetName(const String& value) { SetQuoted("name", value); }

        /// <summary>获取 filename 参数值。</summary>
        /// <returns>去引号后的文件名；不存在返回空串。</returns>
        [[nodiscard]] String FileName() const { return GetUnquoted("filename"); }
        /// <summary>设置 filename 参数。</summary>
        /// <param name="value">文件名，必要时加引号。</param>
        void SetFileName(const String& value) { SetQuoted("filename", value); }

        /// <summary>filename* 返回**解码后**的文本（.NET 语义）</summary>
        /// <returns>RFC 5987 解码后的文件名；参数不存在或不合规返回空串。</returns>
        [[nodiscard]] String FileNameStar() const
        {
            const String* found = HeadersDetail::FindParameter(parameters, "filename*");
            return found ? HeadersDetail::DecodeExtendedValue(*found) : String();
        }

        /// <summary>设置 filename*，按 RFC 5987 编码为 utf-8''%XX</summary>
        /// <param name="value">原始文件名文本。</param>
        void SetFileNameStar(const String& value)
        {
            const String encoded = HeadersDetail::EncodeExtendedValue(value);
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                if (HeadersDetail::EqualsIgnoreCase(parameters[i].Name(), "filename*"))
                {
                    parameters[i].SetValue(encoded);
                    return;
                }
            }
            parameters.PushBack(NameValueHeaderValue(String("filename*"), encoded));
        }

        /// <summary>判断是否存在合法的非负整数 size 参数。</summary>
        /// <returns>size 参数存在且可解析返回 true。</returns>
        [[nodiscard]] bool HasSize() const
        {
            const String* found = HeadersDetail::FindParameter(parameters, "size");
            UInt64 ignored = 0;
            return found && HeadersDetail::TryParseUInt64(*found, ignored);
        }

        /// <summary>获取 size 参数值。</summary>
        /// <returns>字节数；参数不存在或不合法返回 0。</returns>
        [[nodiscard]] UInt64 SizeValue() const
        {
            const String* found = HeadersDetail::FindParameter(parameters, "size");
            UInt64 value = 0;
            if (found) { (void)HeadersDetail::TryParseUInt64(*found, value); }
            return value;
        }

        /// <summary>设置 size 参数（字节数），已存在则覆盖。</summary>
        /// <param name="value">非负字节数。</param>
        void SetSize(UInt64 value)
        {
            const String text = HeadersDetail::FromUInt64(value);
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                if (HeadersDetail::EqualsIgnoreCase(parameters[i].Name(), "size"))
                {
                    parameters[i].SetValue(text);
                    return;
                }
            }
            parameters.PushBack(NameValueHeaderValue(String("size"), text));
        }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="result">输入参数 <c>result</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(const String& text,
                                           ContentDispositionHeaderValue& result)
        {
            SizeType pos = 0;
            HeadersDetail::SkipOws(text, pos);
            String type;
            if (!HeadersDetail::TryReadToken(text, pos, type)) { return false; }
            HeadersDetail::SkipOws(text, pos);

            ContentDispositionHeaderValue parsed(type);
            if (!HeadersDetail::TryParseParameters(text, pos, parsed.parameters)) { return false; }
            result = parsed;
            return true;
        }

        /// <summary>解析内容处置头，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的值。</returns>
        [[nodiscard]] static ContentDispositionHeaderValue Parse(const String& text)
        {
            ContentDispositionHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid ContentDispositionHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>按 .NET 规范序列化处置类型与参数。</summary>
        /// <returns>规范化后的头部值。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(dispositionType);
            HeadersDetail::AppendParameters(builder, parameters);
            return builder.ToStringMove();
        }

        /// <summary>按序列化文本比较两项。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const ContentDispositionHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>基于序列化文本的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(HeadersDetail::Fnv1a(ToString()));
        }
    };

    // ========================================================================
    //  ContentRangeHeaderValue —— "bytes 0-99/200" / "bytes */200"
    // ========================================================================
    /// <summary>类型 <c>ContentRangeHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class ContentRangeHeaderValue
    {
    private:
        /// <summary>范围单位，默认 "bytes"。</summary>
        String unitValue = "bytes";
        /// <summary>范围起始偏移。</summary>
        UInt64 fromValue = 0;
        /// <summary>范围结束偏移（含）。</summary>
        UInt64 toValue = 0;
        /// <summary>资源总长度。</summary>
        UInt64 lengthValue = 0;
        /// <summary>是否给出了具体区间。</summary>
        bool hasRange = false;
        /// <summary>是否给出了总长度。</summary>
        bool hasLength = false;

    public:
        /// <summary>构造无区间、无长度的空值。</summary>
        ContentRangeHeaderValue() = default;

        /// <summary>完整区间 + 总长度</summary>
        /// <param name="from">区间起始偏移（含）。</param>
        /// <param name="to">区间结束偏移（含），须不小于 from 且小于 length。</param>
        /// <param name="length">资源总长度，须大于 to。</param>
        /// <remarks><para>违反约束时抛 <c>ArgumentOutOfRangeException</c>。</para></remarks>
        ContentRangeHeaderValue(UInt64 from, UInt64 to, UInt64 length)
            : fromValue(from), toValue(to), lengthValue(length),
              hasRange(true), hasLength(true)
        {
            Validate();
        }

        /// <summary>只有总长度："bytes */200"</summary>
        /// <param name="length">资源总长度。</param>
        explicit ContentRangeHeaderValue(UInt64 length)
            : lengthValue(length), hasLength(true)
        {
            Validate();
        }

        /// <summary>区间 + 未知总长度："bytes 0-99/*"</summary>
        /// <param name="from">区间起始偏移（含）。</param>
        /// <param name="to">区间结束偏移（含），须不小于 from。</param>
        /// <returns>仅含区间、无总长度的值。</returns>
        static ContentRangeHeaderValue FromRange(UInt64 from, UInt64 to)
        {
            ContentRangeHeaderValue result;
            result.fromValue = from;
            result.toValue = to;
            result.hasRange = true;
            result.Validate();
            return result;
        }

        /// <summary>获取范围单位。</summary>
        /// <returns>单位文本，默认 "bytes"。</returns>
        [[nodiscard]] const String& Unit() const noexcept { return unitValue; }
        /// <summary>设置范围单位。</summary>
        /// <param name="value">单位文本，如 "bytes"。</param>
        void SetUnit(const String& value) { unitValue = value; }
        /// <summary>判断是否给出了具体区间。</summary>
        /// <returns>有区间返回 true；否则输出为 "*"。</returns>
        [[nodiscard]] bool HasRange() const noexcept { return hasRange; }
        /// <summary>判断是否给出了总长度。</summary>
        /// <returns>有总长度返回 true。</returns>
        [[nodiscard]] bool HasLength() const noexcept { return hasLength; }
        /// <summary>获取区间起始偏移。</summary>
        /// <returns>起始偏移；无区间时无意义。</returns>
        [[nodiscard]] UInt64 From() const noexcept { return fromValue; }
        /// <summary>获取区间结束偏移（含）。</summary>
        /// <returns>结束偏移；无区间时无意义。</returns>
        [[nodiscard]] UInt64 To() const noexcept { return toValue; }
        /// <summary>获取资源总长度。</summary>
        /// <returns>总长度；未提供时为 0。</returns>
        [[nodiscard]] UInt64 Length() const noexcept { return lengthValue; }

    private:
        /// <summary>校验区间与长度的一致性。</summary>
        /// <remarks><para>to 小于 from，或 to 不小于总长度时抛 <c>ArgumentOutOfRangeException</c>。</para></remarks>
        void Validate() const
        {
            if (hasRange && toValue < fromValue)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("ContentRange: 'to' must not be less than 'from'."));
            }
            if (hasRange && hasLength && toValue >= lengthValue)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("ContentRange: range must lie within the total length."));
            }
        }

    public:
        /// <summary>解析形如 "bytes 0-99/200" 或 "bytes */200" 的内容范围。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>格式合法且区间落在长度内返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, ContentRangeHeaderValue& result)
        {
            SizeType pos = 0;
            HeadersDetail::SkipOws(text, pos);
            String unit;
            if (!HeadersDetail::TryReadToken(text, pos, unit)) { return false; }
            if (pos >= text.Length() || !HeadersDetail::IsOws(text[pos])) { return false; }
            HeadersDetail::SkipOws(text, pos);

            ContentRangeHeaderValue parsed;
            parsed.unitValue = unit;

            String rangePart;
            if (pos < text.Length() && text[pos] == '*')
            {
                ++pos;
            }
            else
            {
                UInt64 from = 0;
                const SizeType numberStart = pos;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                if (pos == numberStart
                    || !HeadersDetail::TryParseUInt64(text.SubString(numberStart, pos - numberStart), from))
                {
                    return false;
                }
                if (pos >= text.Length() || text[pos] != '-') { return false; }
                ++pos;
                const SizeType toStart = pos;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                if (pos == toStart) { return false; }
                UInt64 to = 0;
                if (!HeadersDetail::TryParseUInt64(text.SubString(toStart, pos - toStart), to))
                {
                    return false;
                }
                parsed.fromValue = from;
                parsed.toValue = to;
                parsed.hasRange = true;
                (void)rangePart;
            }

            if (pos >= text.Length() || text[pos] != '/') { return false; }
            ++pos;
            HeadersDetail::SkipOws(text, pos);

            if (pos < text.Length() && text[pos] == '*')
            {
                ++pos;
            }
            else
            {
                const SizeType lengthStart = pos;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                if (pos == lengthStart) { return false; }
                UInt64 length = 0;
                if (!HeadersDetail::TryParseUInt64(text.SubString(lengthStart, pos - lengthStart), length))
                {
                    return false;
                }
                parsed.lengthValue = length;
                parsed.hasLength = true;
            }
            HeadersDetail::SkipOws(text, pos);
            if (pos != text.Length()) { return false; }

            // 校验：to >= from，且若给出总长度则 to < length
            if (parsed.hasRange && parsed.toValue < parsed.fromValue) { return false; }
            if (parsed.hasRange && parsed.hasLength && parsed.toValue >= parsed.lengthValue)
            {
                return false;
            }
            result = parsed;
            return true;
        }

        /// <summary>解析内容范围文本，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的值。</returns>
        [[nodiscard]] static ContentRangeHeaderValue Parse(const String& text)
        {
            ContentRangeHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid ContentRangeHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>按 .NET 规范输出 "unit from-to/length"，缺失部分用 * 表示。</summary>
        /// <returns>序列化后的头部值。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(unitValue);
            builder.Append(' ');
            if (hasRange)
            {
                builder.Append(HeadersDetail::FromUInt64(fromValue));
                builder.Append('-');
                builder.Append(HeadersDetail::FromUInt64(toValue));
            }
            else
            {
                builder.Append('*');
            }
            builder.Append('/');
            if (hasLength) { builder.Append(HeadersDetail::FromUInt64(lengthValue)); }
            else { builder.Append('*'); }
            return builder.ToStringMove();
        }

        /// <summary>按序列化文本比较两项。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const ContentRangeHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>基于序列化文本的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(HeadersDetail::Fnv1a(ToString()));
        }
    };

    // ========================================================================
    //  RangeItemHeaderValue / RangeHeaderValue
    // ========================================================================
    /// <summary>类型 <c>RangeItemHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class RangeItemHeaderValue
    {
    private:
        /// <summary>是否指定了起始偏移。</summary>
        bool hasFrom = false;
        /// <summary>是否指定了结束偏移（后缀模式下为计数）。</summary>
        bool hasTo = false;
        /// <summary>起始偏移。</summary>
        UInt64 fromValue = 0;
        /// <summary>结束偏移或后缀长度。</summary>
        UInt64 toValue = 0;

    public:
        /// <summary>构造空范围项。</summary>
        RangeItemHeaderValue() = default;

        /// <summary>构造闭区间 [from, to]。</summary>
        /// <param name="from">起始偏移（含）。</param>
        /// <param name="to">结束偏移（含）。</param>
        RangeItemHeaderValue(UInt64 from, UInt64 to)
            : hasFrom(true), hasTo(true), fromValue(from), toValue(to) {}

        /// <summary>构造从指定偏移到末尾的开放区间（如 "500-"）。</summary>
        /// <param name="from">起始偏移。</param>
        /// <returns>只有起始值的范围项。</returns>
        [[nodiscard]] static RangeItemHeaderValue FromStart(UInt64 from)
        {
            RangeItemHeaderValue result;
            result.hasFrom = true;
            result.fromValue = from;
            return result;
        }

        /// <summary>构造后缀范围（如 "-500"，表示最后 500 个字节）。</summary>
        /// <param name="count">从末尾起的字节数。</param>
        /// <returns>只有结束值的范围项。</returns>
        [[nodiscard]] static RangeItemHeaderValue Suffix(UInt64 count)
        {
            RangeItemHeaderValue result;
            result.hasTo = true;
            result.toValue = count;
            return result;
        }

        /// <summary>判断是否指定了起始偏移。</summary>
        /// <returns>有起始值返回 true。</returns>
        [[nodiscard]] bool HasFrom() const noexcept { return hasFrom; }
        /// <summary>判断是否指定了结束偏移或后缀长度。</summary>
        /// <returns>有结束值返回 true。</returns>
        [[nodiscard]] bool HasTo() const noexcept { return hasTo; }
        /// <summary>获取起始偏移。</summary>
        /// <returns>起始值；未指定时为 0。</returns>
        [[nodiscard]] UInt64 From() const noexcept { return fromValue; }
        /// <summary>获取结束偏移或后缀长度。</summary>
        /// <returns>结束值；未指定时为 0。</returns>
        [[nodiscard]] UInt64 To() const noexcept { return toValue; }

        /// <summary>按 "from-to" 格式输出，缺失端留空。</summary>
        /// <returns>如 "0-99"、"500-" 或 "-500"。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            if (hasFrom) { builder.Append(HeadersDetail::FromUInt64(fromValue)); }
            builder.Append('-');
            if (hasTo) { builder.Append(HeadersDetail::FromUInt64(toValue)); }
            return builder.ToStringMove();
        }

        /// <summary>按序列化文本比较两项。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const RangeItemHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }
    };

    /// <summary>类型 <c>RangeHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class RangeHeaderValue
    {
    private:
        /// <summary>范围单位，默认 "bytes"。</summary>
        String unitValue = "bytes";
        /// <summary>一个或多个范围项。</summary>
        Collections::List<RangeItemHeaderValue> ranges;

    public:
        /// <summary>构造无范围项的空值。</summary>
        RangeHeaderValue() = default;

        /// <summary>构造含单个闭区间的 Range 头。</summary>
        /// <param name="from">起始偏移（含）。</param>
        /// <param name="to">结束偏移（含）。</param>
        RangeHeaderValue(UInt64 from, UInt64 to)
        {
            ranges.PushBack(RangeItemHeaderValue(from, to));
        }

        /// <summary>获取范围单位。</summary>
        /// <returns>单位文本，默认 "bytes"。</returns>
        [[nodiscard]] const String& Unit() const noexcept { return unitValue; }
        /// <summary>设置范围单位。</summary>
        /// <param name="value">单位文本。</param>
        void SetUnit(const String& value) { unitValue = value; }

        /// <summary>获取范围项列表（只读）。</summary>
        /// <returns>常量列表引用。</returns>
        [[nodiscard]] const Collections::List<RangeItemHeaderValue>& Ranges() const noexcept
        {
            return ranges;
        }
        /// <summary>获取范围项列表（可修改）。</summary>
        /// <returns>列表的可变引用。</returns>
        [[nodiscard]] Collections::List<RangeItemHeaderValue>& Ranges() noexcept { return ranges; }

        /// <summary>解析 "bytes=0-99, 200-299" 形式的 Range 头。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>至少一个合法范围项且无多余字符返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, RangeHeaderValue& result)
        {
            SizeType pos = 0;
            HeadersDetail::SkipOws(text, pos);
            String unit;
            if (!HeadersDetail::TryReadToken(text, pos, unit)) { return false; }
            HeadersDetail::SkipOws(text, pos);
            if (pos >= text.Length() || text[pos] != '=') { return false; }
            ++pos;

            RangeHeaderValue parsed;
            parsed.unitValue = unit;

            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                HeadersDetail::SkipOws(text, pos);
                if (pos >= text.Length()) { break; }
                if (text[pos] == ',') { ++pos; continue; }   // .NET 容忍空项

                // 第一个数字（可为空，表示后缀范围）
                SizeType numberStart = pos;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                const bool hasFrom = pos > numberStart;
                UInt64 from = 0;
                if (hasFrom && !HeadersDetail::TryParseUInt64(
                                   text.SubString(numberStart, pos - numberStart), from))
                {
                    return false;
                }
                HeadersDetail::SkipOws(text, pos);
                if (pos >= text.Length() || text[pos] != '-') { return false; }
                ++pos;
                HeadersDetail::SkipOws(text, pos);

                const SizeType toStart = pos;
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                const bool hasTo = pos > toStart;
                UInt64 to = 0;
                if (hasTo && !HeadersDetail::TryParseUInt64(text.SubString(toStart, pos - toStart), to))
                {
                    return false;
                }
                if (!hasFrom && !hasTo) { return false; }
                HeadersDetail::SkipOws(text, pos);

                if (hasFrom && hasTo)
                {
                    if (to < from) { return false; }
                    parsed.ranges.PushBack(RangeItemHeaderValue(from, to));
                }
                else if (hasFrom)
                {
                    parsed.ranges.PushBack(RangeItemHeaderValue::FromStart(from));
                }
                else
                {
                    parsed.ranges.PushBack(RangeItemHeaderValue::Suffix(to));
                }

                if (pos < text.Length() && text[pos] == ',') { ++pos; continue; }
                if (pos != text.Length()) { return false; }
                break;
            }

            if (parsed.ranges.Count() == 0) { return false; }
            result = parsed;
            return true;
        }

        /// <summary>解析 Range 头文本，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的值。</returns>
        [[nodiscard]] static RangeHeaderValue Parse(const String& text)
        {
            RangeHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException, String("Invalid RangeHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>按 "unit=r1, r2" 格式输出，范围项以 ", " 分隔。</summary>
        /// <returns>规范化后的头部值。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(unitValue);
            builder.Append('=');
            const SizeType rangesCount = ranges.Count();
            for (SizeType i = 0; i < rangesCount; ++i)
            {
                if (i != 0) { builder.Append(", "); }
                builder.Append(ranges[i].ToString());
            }
            return builder.ToStringMove();
        }

        /// <summary>按序列化文本比较两项。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const RangeHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>基于序列化文本的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(HeadersDetail::Fnv1a(ToString()));
        }
    };

    // ========================================================================
    //  AuthenticationHeaderValue —— "Basic dXNlcjpwYXNz"
    // ========================================================================
    /// <summary>类型 <c>AuthenticationHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class AuthenticationHeaderValue
    {
    private:
        /// <summary>认证方案名，如 "Basic" 或 "Bearer"。</summary>
        String schemeValue;
        /// <summary>方案的参数负载，如 Base64 凭据。</summary>
        String parameterValue;

    public:
        /// <summary>构造方案为空的默认项。</summary>
        AuthenticationHeaderValue() = default;
        /// <summary>构造只有方案、没有参数的认证头。</summary>
        /// <param name="scheme">认证方案名 token。</param>
        explicit AuthenticationHeaderValue(const String& scheme) : schemeValue(scheme) {}
        /// <summary>构造带参数的认证头。</summary>
        /// <param name="scheme">认证方案名 token。</param>
        /// <param name="parameter">参数负载，原样输出。</param>
        AuthenticationHeaderValue(const String& scheme, const String& parameter)
            : schemeValue(scheme), parameterValue(parameter) {}

        /// <summary>获取认证方案名。</summary>
        /// <returns>方案名字符串。</returns>
        [[nodiscard]] const String& Scheme() const noexcept { return schemeValue; }
        /// <summary>设置认证方案名。</summary>
        /// <param name="value">新的方案名。</param>
        void SetScheme(const String& value) { schemeValue = value; }
        /// <summary>获取参数负载。</summary>
        /// <returns>参数文本；无参数时为空串。</returns>
        [[nodiscard]] const String& Parameter() const noexcept { return parameterValue; }
        /// <summary>设置参数负载。</summary>
        /// <param name="value">新的参数文本。</param>
        void SetParameter(const String& value) { parameterValue = value; }

        /// <summary>解析 "scheme [parameter]" 认证头，只去掉参数首尾空白。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>读到合法方案 token 返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, AuthenticationHeaderValue& result)
        {
            SizeType pos = 0;
            HeadersDetail::SkipOws(text, pos);
            String scheme;
            if (!HeadersDetail::TryReadToken(text, pos, scheme)) { return false; }
            if (pos >= text.Length()) { result = AuthenticationHeaderValue(scheme); return true; }
            if (!HeadersDetail::IsOws(text[pos])) { return false; }

            // .NET 只去掉参数首尾 OWS，内部连续空白保持原样（不折叠）。
            String parameter = HeadersDetail::TrimOws(text.SubString(pos, text.Length() - pos));
            if (parameter.IsEmpty()) { result = AuthenticationHeaderValue(scheme); return true; }
            result = AuthenticationHeaderValue(scheme, parameter);
            return true;
        }

        /// <summary>解析认证头，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的值。</returns>
        [[nodiscard]] static AuthenticationHeaderValue Parse(const String& text)
        {
            AuthenticationHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid AuthenticationHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>输出 "scheme" 或 "scheme parameter"。</summary>
        /// <returns>序列化后的认证头。</returns>
        [[nodiscard]] String ToString() const
        {
            if (parameterValue.IsEmpty()) { return schemeValue; }
            return schemeValue + String(" ") + parameterValue;
        }

        /// <summary>按序列化文本比较两项。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const AuthenticationHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>基于序列化文本的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(HeadersDetail::Fnv1a(ToString()));
        }
    };

    // ========================================================================
    //  EntityTagHeaderValue —— "\"abc\"" / "W/\"abc\""
    // ========================================================================
    /// <summary>类型 <c>EntityTagHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class EntityTagHeaderValue
    {
    private:
        /// <summary>实体标签文本，始终含首尾引号。</summary>
        String tagValue;
        /// <summary>是否为弱标签（前缀 W/）。</summary>
        bool weak = false;

    public:
        /// <summary>构造标签为空的默认项。</summary>
        EntityTagHeaderValue() = default;

        /// <summary>构造实体标签，自动为未加引号的 tag 补引号。</summary>
        /// <param name="tag">标签文本，可带或不带引号。</param>
        /// <param name="isWeak">是否为弱标签；弱标签输出前缀 "W/"。</param>
        explicit EntityTagHeaderValue(const String& tag, bool isWeak = false)
            : tagValue(NormalizeTag(tag)), weak(isWeak) {}

        /// <summary>不带引号时自动补上（.NET 构造语义）</summary>
        /// <param name="tag">标签文本；已有首尾引号时原样返回。</param>
        /// <returns>带首尾引号的规范标签。</returns>
        [[nodiscard]] static String NormalizeTag(const String& tag)
        {
            if (tag.Length() >= 2 && tag[0] == '"' && tag[tag.Length() - 1] == '"')
            {
                return tag;
            }
            return String("\"") + tag + String("\"");
        }

        /// <summary>获取带引号的标签文本。</summary>
        /// <returns>规范标签文本。</returns>
        [[nodiscard]] const String& Tag() const noexcept { return tagValue; }
        /// <summary>设置标签，自动补齐首尾引号。</summary>
        /// <param name="value">标签文本。</param>
        void SetTag(const String& value) { tagValue = NormalizeTag(value); }
        /// <summary>判断是否为弱标签。</summary>
        /// <returns>弱标签返回 true。</returns>
        [[nodiscard]] bool IsWeak() const noexcept { return weak; }
        /// <summary>设置弱标签标志。</summary>
        /// <param name="value">true 输出 "W/" 前缀。</param>
        void SetIsWeak(bool value) noexcept { weak = value; }

        /// <summary>解析 "\"abc\"" 或 "W/\"abc\"" 形式的实体标签。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>读到合法 quoted-string 且无多余字符返回 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, EntityTagHeaderValue& result)
        {
            SizeType pos = 0;
            HeadersDetail::SkipOws(text, pos);
            bool isWeak = false;
            if (pos + 1 < text.Length() && (text[pos] == 'W' || text[pos] == 'w')
                && text[pos + 1] == '/')
            {
                isWeak = true;
                pos += 2;
            }
            String tag;
            if (!HeadersDetail::TryReadQuotedStringRaw(text, pos, tag)) { return false; }
            HeadersDetail::SkipOws(text, pos);
            if (pos != text.Length()) { return false; }
            result = EntityTagHeaderValue(tag, isWeak);
            return true;
        }

        /// <summary>解析实体标签，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的值。</returns>
        [[nodiscard]] static EntityTagHeaderValue Parse(const String& text)
        {
            EntityTagHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid EntityTagHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>弱标签输出 "W/" 加 quoted-string，强标签只输出 quoted-string。</summary>
        /// <returns>序列化后的实体标签。</returns>
        [[nodiscard]] String ToString() const
        {
            return weak ? (String("W/") + tagValue) : tagValue;
        }

        /// <summary>按序列化文本比较两项（弱标签与强标签视为不同）。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const EntityTagHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>基于序列化文本的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(HeadersDetail::Fnv1a(ToString()));
        }
    };

    // ========================================================================
    //  CacheControlHeaderValue
    //
    //  ToString 采用 .NET 的固定顺序（与输入顺序无关）：
    //    no-store, no-transform, only-if-cached, public, must-revalidate,
    //    proxy-revalidate, no-cache[, "headers"], max-age, s-maxage,
    //    max-stale[=n], min-fresh, private[, "headers"], extensions
    //  时间属性用 Int64 秒表示，-1 表示"未设置"（对应 TimeSpan? 的 null）。
    // ========================================================================
    /// <summary>类型 <c>CacheControlHeaderValue</c>：职责与用法见下列公开成员。</summary>
    class CacheControlHeaderValue
    {
    public:
        /// <summary>时间属性未设置的哨兵值，对应 .NET TimeSpan? 的 null。</summary>
        static constexpr Int64 Unset = -1;

    private:
        /// <summary>no-store 指令开关。</summary>
        bool noStore = false;
        /// <summary>no-transform 指令开关。</summary>
        bool noTransform = false;
        /// <summary>only-if-cached 指令开关。</summary>
        bool onlyIfCached = false;
        /// <summary>public 指令开关。</summary>
        bool publicFlag = false;
        /// <summary>must-revalidate 指令开关。</summary>
        bool mustRevalidate = false;
        /// <summary>proxy-revalidate 指令开关。</summary>
        bool proxyRevalidate = false;
        /// <summary>no-cache 指令开关。</summary>
        bool noCache = false;
        /// <summary>max-stale 指令开关。</summary>
        bool maxStale = false;
        /// <summary>private 指令开关。</summary>
        bool privateFlag = false;
        /// <summary>max-age 秒数，Unset 表示未设置。</summary>
        Int64 maxAgeSeconds = Unset;
        /// <summary>s-maxage 秒数。</summary>
        Int64 sharedMaxAgeSeconds = Unset;
        /// <summary>max-stale 的秒数上限。</summary>
        Int64 maxStaleLimitSeconds = Unset;
        /// <summary>min-fresh 秒数。</summary>
        Int64 minFreshSeconds = Unset;
        /// <summary>no-cache 指令携带的头字段列表。</summary>
        Collections::List<String> noCacheHeaders;
        /// <summary>private 指令携带的头字段列表。</summary>
        Collections::List<String> privateHeaders;
        /// <summary>未知扩展指令。</summary>
        HeadersDetail::ParameterList extensions;

        /// <summary>用 ", " 拼接头字段名列表。</summary>
        /// <param name="values">要拼接的字段名列表。</param>
        /// <returns>逗号空格分隔的字段名串。</returns>
        [[nodiscard]] static String JoinHeaders(const Collections::List<String>& values)
        {
            StringBuilder builder;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (i != 0) { builder.Append(", "); }
                builder.Append(values[i]);
            }
            return builder.ToStringMove();
        }

        /// <summary>.NET 把 TimeSpan 秒数限制在 Int32 范围内</summary>
        /// <param name="text">无符号整数形式的秒数文本。</param>
        /// <param name="out">成功时写入解析出的秒数。</param>
        /// <returns>为合法无符号整数且不超过 Int32 上限返回 true。</returns>
        [[nodiscard]] static bool TrySeconds(const String& text, Int64& out) noexcept
        {
            UInt64 value = 0;
            if (!HeadersDetail::TryParseUInt64(text, value) || value > 2147483647ull) { return false; }
            out = static_cast<Int64>(value);
            return true;
        }

        /// <summary>返回 false 表示该指令的值不合法（.NET 会抛 FormatException）</summary>
        /// <param name="name">指令名，大小写不敏感。</param>
        /// <param name="value">指令值，仅当 hasValue 为 true 时有效。</param>
        /// <param name="hasValue">是否带 '=' 值；布尔指令不接受值，max-age 等必须带值。</param>
        /// <returns>指令被成功应用返回 true；值非法返回 false。</returns>
        bool Apply(const String& name, const String& value, bool hasValue)
        {
            const bool noStoreName = HeadersDetail::EqualsIgnoreCase(name, "no-store");
            const bool noTransformName = HeadersDetail::EqualsIgnoreCase(name, "no-transform");
            const bool onlyIfCachedName = HeadersDetail::EqualsIgnoreCase(name, "only-if-cached");
            const bool publicName = HeadersDetail::EqualsIgnoreCase(name, "public");
            const bool mustRevalidateName = HeadersDetail::EqualsIgnoreCase(name, "must-revalidate");
            const bool proxyRevalidateName = HeadersDetail::EqualsIgnoreCase(name, "proxy-revalidate");
            const bool noCacheName = HeadersDetail::EqualsIgnoreCase(name, "no-cache");
            const bool maxStaleName = HeadersDetail::EqualsIgnoreCase(name, "max-stale");
            const bool privateName = HeadersDetail::EqualsIgnoreCase(name, "private");
            const bool maxAgeName = HeadersDetail::EqualsIgnoreCase(name, "max-age");
            const bool sharedName = HeadersDetail::EqualsIgnoreCase(name, "s-maxage");
            const bool minFreshName = HeadersDetail::EqualsIgnoreCase(name, "min-fresh");
            const bool isKnown = noStoreName || noTransformName || onlyIfCachedName || publicName
                              || mustRevalidateName || proxyRevalidateName || noCacheName
                              || maxStaleName || privateName || maxAgeName || sharedName
                              || minFreshName;

            if (!hasValue)
            {
                // max-age / s-maxage / min-fresh 必须带值；其余布尔指令可独立出现
                if (maxAgeName || sharedName || minFreshName) { return false; }
                if (noStoreName) { noStore = true; }
                else if (noTransformName) { noTransform = true; }
                else if (onlyIfCachedName) { onlyIfCached = true; }
                else if (publicName) { publicFlag = true; }
                else if (mustRevalidateName) { mustRevalidate = true; }
                else if (proxyRevalidateName) { proxyRevalidate = true; }
                else if (noCacheName) { noCache = true; }
                else if (maxStaleName) { maxStale = true; }
                else if (privateName) { privateFlag = true; }
                else { extensions.PushBack(NameValueHeaderValue(name)); }
                return true;
            }

            const bool isQuoted = value.Length() >= 2 && value[0] == '"';
            // 纯布尔指令不接受值；no-cache / private 只接受非空 quoted-string
            if (noStoreName || noTransformName || onlyIfCachedName || publicName
                || mustRevalidateName || proxyRevalidateName) { return false; }

            if (noCacheName || privateName)
            {
                if (!isQuoted || value.Length() <= 2) { return false; }
                Collections::List<String>& target = noCacheName ? noCacheHeaders : privateHeaders;
                if (noCacheName) { noCache = true; } else { privateFlag = true; }
                const String unquoted = HeadersDetail::Unquote(value);
                const auto parts = unquoted.Split(',');
                for (SizeType i = 0; i < parts.Count(); ++i)
                {
                    const String part = HeadersDetail::TrimOws(parts[i]);
                    if (part.IsEmpty()) { return false; }
                    target.PushBack(part);
                }
                return true;
            }

            if (maxAgeName || sharedName || minFreshName || maxStaleName)
            {
                if (isQuoted) { return false; }
                Int64 seconds = Unset;
                if (!TrySeconds(value, seconds)) { return false; }
                if (maxStaleName) { maxStale = true; maxStaleLimitSeconds = seconds; }
                else if (maxAgeName) { maxAgeSeconds = seconds; }
                else if (sharedName) { sharedMaxAgeSeconds = seconds; }
                else { minFreshSeconds = seconds; }
                return true;
            }

            // 未知指令带值：.NET 收进 Extensions；空值非法
            if (value.IsEmpty()) { return false; }
            extensions.PushBack(NameValueHeaderValue(name, value));
            (void)isKnown;
            return true;
        }

    public:
        /// <summary>构造所有指令均未设置的默认值。</summary>
        CacheControlHeaderValue() = default;

        /// <summary>获取 no-store 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool NoStore() const noexcept { return noStore; }
        /// <summary>设置 no-store 指令。</summary>
        /// <param name="v">true 启用。</param>
        void SetNoStore(bool v) noexcept { noStore = v; }
        /// <summary>获取 no-transform 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool NoTransform() const noexcept { return noTransform; }
        /// <summary>设置 no-transform 指令。</summary>
        /// <param name="v">true 启用。</param>
        void SetNoTransform(bool v) noexcept { noTransform = v; }
        /// <summary>获取 only-if-cached 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool OnlyIfCached() const noexcept { return onlyIfCached; }
        /// <summary>设置 only-if-cached 指令。</summary>
        /// <param name="v">true 启用。</param>
        void SetOnlyIfCached(bool v) noexcept { onlyIfCached = v; }
        /// <summary>获取 public 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool Public() const noexcept { return publicFlag; }
        /// <summary>设置 public 指令。</summary>
        /// <param name="v">true 启用。</param>
        void SetPublic(bool v) noexcept { publicFlag = v; }
        /// <summary>获取 must-revalidate 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool MustRevalidate() const noexcept { return mustRevalidate; }
        /// <summary>设置 must-revalidate 指令。</summary>
        /// <param name="v">true 启用。</param>
        void SetMustRevalidate(bool v) noexcept { mustRevalidate = v; }
        /// <summary>获取 proxy-revalidate 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool ProxyRevalidate() const noexcept { return proxyRevalidate; }
        /// <summary>设置 proxy-revalidate 指令。</summary>
        /// <param name="v">true 启用。</param>
        void SetProxyRevalidate(bool v) noexcept { proxyRevalidate = v; }
        /// <summary>获取 no-cache 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool NoCache() const noexcept { return noCache; }
        /// <summary>设置 no-cache 指令；具体头字段可用 <c>NoCacheHeaders</c> 指定。</summary>
        /// <param name="v">true 启用。</param>
        void SetNoCache(bool v) noexcept { noCache = v; }
        /// <summary>获取 max-stale 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool MaxStale() const noexcept { return maxStale; }
        /// <summary>设置 max-stale 指令；秒数上限可用 <c>SetMaxStaleLimitSeconds</c> 指定。</summary>
        /// <param name="v">true 启用。</param>
        void SetMaxStale(bool v) noexcept { maxStale = v; }
        /// <summary>获取 private 指令是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool Private() const noexcept { return privateFlag; }
        /// <summary>设置 private 指令；具体头字段可用 <c>PrivateHeaders</c> 指定。</summary>
        /// <param name="v">true 启用。</param>
        void SetPrivate(bool v) noexcept { privateFlag = v; }

        /// <summary>获取 max-age 秒数。</summary>
        /// <returns>秒数；未设置返回 <c>Unset</c>。</returns>
        [[nodiscard]] Int64 MaxAgeSeconds() const noexcept { return maxAgeSeconds; }
        /// <summary>设置 max-age 秒数。</summary>
        /// <param name="v">非负秒数；负值等价于 <c>Unset</c>（取消该指令）。</param>
        void SetMaxAgeSeconds(Int64 v) { maxAgeSeconds = v < 0 ? Unset : v; }
        /// <summary>获取 s-maxage 秒数。</summary>
        /// <returns>秒数；未设置返回 <c>Unset</c>。</returns>
        [[nodiscard]] Int64 SharedMaxAgeSeconds() const noexcept { return sharedMaxAgeSeconds; }
        /// <summary>设置 s-maxage 秒数。</summary>
        /// <param name="v">非负秒数；负值取消该指令。</param>
        void SetSharedMaxAgeSeconds(Int64 v) { sharedMaxAgeSeconds = v < 0 ? Unset : v; }
        /// <summary>获取 max-stale 的秒数上限。</summary>
        /// <returns>秒数；未设置返回 <c>Unset</c>。</returns>
        [[nodiscard]] Int64 MaxStaleLimitSeconds() const noexcept { return maxStaleLimitSeconds; }
        /// <summary>设置 max-stale 的秒数上限。</summary>
        /// <param name="v">非负秒数；负值取消秒数上限。</param>
        void SetMaxStaleLimitSeconds(Int64 v) { maxStaleLimitSeconds = v < 0 ? Unset : v; }
        /// <summary>获取 min-fresh 秒数。</summary>
        /// <returns>秒数；未设置返回 <c>Unset</c>。</returns>
        [[nodiscard]] Int64 MinFreshSeconds() const noexcept { return minFreshSeconds; }
        /// <summary>设置 min-fresh 秒数。</summary>
        /// <param name="v">非负秒数；负值取消该指令。</param>
        void SetMinFreshSeconds(Int64 v) { minFreshSeconds = v < 0 ? Unset : v; }

        /// <summary>获取 no-cache 指令指定的头字段列表（只读）。</summary>
        /// <returns>字段名列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<String>& NoCacheHeaders() const noexcept
        {
            return noCacheHeaders;
        }
        /// <summary>获取 private 指令指定的头字段列表（只读）。</summary>
        /// <returns>字段名列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<String>& PrivateHeaders() const noexcept
        {
            return privateHeaders;
        }
        /// <summary>获取未知扩展指令列表。</summary>
        /// <returns>扩展参数的常量引用。</returns>
        [[nodiscard]] const HeadersDetail::ParameterList& Extensions() const noexcept
        {
            return extensions;
        }
        /// <summary>获取 no-cache 头字段列表（可修改）。</summary>
        /// <returns>字段名列表的可变引用。</returns>
        [[nodiscard]] Collections::List<String>& NoCacheHeaders() noexcept { return noCacheHeaders; }
        /// <summary>获取 private 头字段列表（可修改）。</summary>
        /// <returns>字段名列表的可变引用。</returns>
        [[nodiscard]] Collections::List<String>& PrivateHeaders() noexcept { return privateHeaders; }

        /// <summary>解析逗号分隔的 Cache-Control 指令列表，不抛异常。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>所有指令均合法返回 true；任一指令值非法返回 false。</returns>
        [[nodiscard]] static bool TryParse(const String& text, CacheControlHeaderValue& result)
        {
            CacheControlHeaderValue parsed;
            SizeType pos = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                HeadersDetail::SkipOws(text, pos);
                if (pos >= text.Length()) { break; }
                if (text[pos] == ',') { ++pos; continue; }

                String name;
                if (!HeadersDetail::TryReadToken(text, pos, name)) { return false; }
                HeadersDetail::SkipOws(text, pos);
                String value;
                bool hasValue = false;
                if (pos < text.Length() && text[pos] == '=')
                {
                    ++pos;
                    HeadersDetail::SkipOws(text, pos);
                    if (pos >= text.Length()) { return false; }
                    if (text[pos] == '"')
                    {
                        if (!HeadersDetail::TryReadQuotedStringRaw(text, pos, value)) { return false; }
                    }
                    else if (!HeadersDetail::TryReadToken(text, pos, value)) { return false; }
                    hasValue = true;
                    HeadersDetail::SkipOws(text, pos);
                }
                if (!parsed.Apply(name, value, hasValue)) { return false; }
                if (pos < text.Length() && text[pos] == ',') { ++pos; continue; }
                if (pos != text.Length()) { return false; }
                break;
            }
            result = parsed;
            return true;
        }

        /// <summary>解析 Cache-Control 文本，失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析出的值。</returns>
        [[nodiscard]] static CacheControlHeaderValue Parse(const String& text)
        {
            CacheControlHeaderValue result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Invalid CacheControlHeaderValue: ") + text);
            }
            return result;
        }

        /// <summary>按 .NET 固定指令顺序序列化（与输入顺序无关）。</summary>
        /// <returns>逗号空格分隔的指令串。</returns>
        [[nodiscard]] String ToString() const
        {
            Collections::List<String> parts;
            if (noStore) { parts.PushBack(String("no-store")); }
            if (noTransform) { parts.PushBack(String("no-transform")); }
            if (onlyIfCached) { parts.PushBack(String("only-if-cached")); }
            if (publicFlag) { parts.PushBack(String("public")); }
            if (mustRevalidate) { parts.PushBack(String("must-revalidate")); }
            if (proxyRevalidate) { parts.PushBack(String("proxy-revalidate")); }
            if (noCache)
            {
                if (noCacheHeaders.Count() != 0)
                {
                    parts.PushBack(String("no-cache=\"") + JoinHeaders(noCacheHeaders) + String("\""));
                }
                else { parts.PushBack(String("no-cache")); }
            }
            if (maxAgeSeconds != Unset)
            {
                parts.PushBack(String("max-age=") + HeadersDetail::FromUInt64(
                    static_cast<UInt64>(maxAgeSeconds)));
            }
            if (sharedMaxAgeSeconds != Unset)
            {
                parts.PushBack(String("s-maxage=") + HeadersDetail::FromUInt64(
                    static_cast<UInt64>(sharedMaxAgeSeconds)));
            }
            if (maxStale)
            {
                if (maxStaleLimitSeconds != Unset)
                {
                    parts.PushBack(String("max-stale=") + HeadersDetail::FromUInt64(
                        static_cast<UInt64>(maxStaleLimitSeconds)));
                }
                else { parts.PushBack(String("max-stale")); }
            }
            if (minFreshSeconds != Unset)
            {
                parts.PushBack(String("min-fresh=") + HeadersDetail::FromUInt64(
                    static_cast<UInt64>(minFreshSeconds)));
            }
            if (privateFlag)
            {
                if (privateHeaders.Count() != 0)
                {
                    parts.PushBack(String("private=\"") + JoinHeaders(privateHeaders) + String("\""));
                }
                else { parts.PushBack(String("private")); }
            }
            const SizeType extensionsCount = extensions.Count();
            for (SizeType i = 0; i < extensionsCount; ++i)
            {
                parts.PushBack(extensions[i].ToString());
            }
            return JoinHeaders(parts);
        }

        /// <summary>按规范序列化文本比较两项。</summary>
        /// <param name="other">要比较的值。</param>
        /// <returns>ToString 相同返回 true。</returns>
        [[nodiscard]] bool Equals(const CacheControlHeaderValue& other) const
        {
            return ToString() == other.ToString();
        }

        /// <summary>基于序列化文本的哈希。</summary>
        /// <returns>与 Equals 一致的哈希值。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(HeadersDetail::Fnv1a(ToString()));
        }
    };
}  // namespace ASL::Net::Http::Headers
