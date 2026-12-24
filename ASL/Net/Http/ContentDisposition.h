#pragma once

// ============================================================================
//  ASL/Net/Http/ContentDisposition.h
//  Content-Disposition 头（RFC 6266 / RFC 2183）
//
//  职责
//  --------------------------------------------------------------------------
//    * 解析 `inline` / `attachment` / 自定义 token 形式的处置类型
//    * 解析并解码 `name`、`filename`、`filename*`（RFC 5987 ext-value）
//    * 生成符合 RFC 6266 的头值：非 ASCII 文件名同时给出 ASCII fallback
//      与 `filename*=UTF-8''...`，供老客户端与严格客户端各取所需
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 头值可能出现在 HTTP 响应（下载）与 multipart/form-data 的每个分段
//      （RFC 7578），两者语法同源，本类不区分调用场景
//    * `filename` 与 `filename*` 同时出现时按 RFC 6266 §4.3 的优先级规则，
//      以 `filename*` 的解码结果为准；`FileName` 与 `FileNameExtended`
//      两个字段都会被填充，`FileNameWasExtended` 标记生效来源
//    * ext-value 的百分号解码中 `+` 是普通字符，**不**代表空格
//    * 解析失败不抛异常，返回 false 并写入 error；失败时 result 保持原样
//    * 未知参数按 `key=value` 原文（保留引号与转义）追加到 Extensions，
//      因此 Format(TryParse(x)) 不会丢弃发送方附带的扩展参数
//
//  依赖：Core/Types.h、String.h、Collections/List.h 与标准库
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/List.h"

namespace ASL::Net::Http
{
    // ========================================================================
    //  ContentDisposition —— 头值的数据形态
    // ========================================================================
    /// <summary>
    /// Content-Disposition 头值的结构化表示。
    /// </summary>
    /// <remarks>
    /// 字段全部为值语义，可直接拷贝、放进容器或作为返回值。
    /// </remarks>
    struct ContentDisposition final
    {
        /// <summary>处置类型（disposition-type）：inline / attachment / 自定义 token。</summary>
        String Type = String("attachment");

        /// <summary>name 参数（表单字段名，去引号并反转义）。</summary>
        String Name;

        /// <summary>
        /// 生效的文件名。若原串来自 <c>filename*</c>，此字段是解码后的结果；
        /// 否则是 <c>filename</c> 去引号、反转义后的结果。
        /// </summary>
        String FileName;

        /// <summary>
        /// <c>filename*</c> 的 RFC 5987 值解码后的结果；头里没有
        /// <c>filename*</c> 时为空。若同时存在 <c>filename</c> 与
        /// <c>filename*</c>，按 RFC 6266 §4.3 的优先级规则，两者都会填充，
        /// 但 <see cref="FileName"/> 取本字段的值（extended 形式优先，
        /// 与参数在头里出现的先后顺序无关）。
        /// </summary>
        String FileNameExtended;

        /// <summary><see cref="FileName"/> 的取值是否来自 <c>filename*</c>（即是否为 ext-value 解码结果）。</summary>
        bool FileNameWasExtended = false;

        /// <summary>
        /// 未能识别的参数，按 <c>key=value</c> 原文保存（引号与反斜杠转义保持
        /// 发送方原样），用于无损往返与未知扩展（如 multipart 分段的
        /// <c>form-data; name="file"; filename="a.txt"</c> 之外的私有参数）。
        /// </summary>
        Collections::List<String> Extensions;
    };

    // ========================================================================
    //  ContentDispositionParser —— 解析与生成
    // ========================================================================
    /// <summary>
    /// Content-Disposition 头值的解析器与生成器（无状态，全部静态成员）。
    /// </summary>
    class ContentDispositionParser final
    {
    public:
        /// <summary>
        /// 解析 Content-Disposition 头值。
        /// </summary>
        /// <param name="headerValue">头值本体（不含头名与冒号，可带首尾 OWS）。</param>
        /// <param name="result">解析成功时写入；失败时保持原样。</param>
        /// <param name="error">失败时写入非空错误说明；成功时被清空。</param>
        /// <returns>解析成功返回 true。</returns>
        /// <remarks>
        /// 处置类型大小写不敏感：<c>INLINE</c> / <c>Attachment</c> 会规范化为
        /// 小写；其他 token（如 <c>form-data</c>）原样保留，不因"不认识"而拒绝。
        /// 支持 <c>name=value</c>、<c>name="quoted\"value"</c>（<c>\"</c> 与
        /// <c>\\</c> 转义）以及 <c>filename*=UTF-8''%E4%B8%AD.txt</c>。
        /// </remarks>
        [[nodiscard]] static bool TryParse(StringView headerValue,
                                           ContentDisposition& result,
                                           String& error);

        /// <summary>
        /// 生成 Content-Disposition 头值。
        /// </summary>
        /// <param name="disposition">待序列化的数据。</param>
        /// <returns>头值文本（不含头名与冒号）。</returns>
        /// <remarks>
        /// 文件名只含可打印 ASCII 且不含 <c>"</c> / <c>\</c> 时输出
        /// <c>filename="x"</c>；否则输出 ASCII fallback（非 ASCII 码点替换为
        /// <c>_</c>）加 <c>filename*=UTF-8''...</c> 双参数，确保两端都能取到名字。
        /// 生成的串可直接被 <see cref="TryParse"/> 还原。
        /// </remarks>
        [[nodiscard]] static String Format(const ContentDisposition& disposition);

        /// <summary>
        /// 按 RFC 5987 解码 ext-value：<c>charset'lang'percent-encoded</c>。
        /// </summary>
        /// <param name="value">待解码的 ext-value；外层多余的引号会被忽略。</param>
        /// <param name="out">成功时为解码后的 UTF-8 文本；失败时被清空。</param>
        /// <returns>成功返回 true；字符集不受支持或百分号转义非法时返回 false。</returns>
        /// <remarks>
        /// 支持 <c>UTF-8</c> 与 <c>ISO-8859-1</c>（后者按 Latin-1 转成 UTF-8 输出）。
        /// 语言标记被忽略；<c>+</c> 按字面量处理，不做空格替换。
        /// </remarks>
        [[nodiscard]] static bool TryDecodeExtendedValue(StringView value, String& out);
    };

    // ========================================================================
    //  内部实现细节
    // ========================================================================
    namespace ContentDispositionDetail
    {
        /// <summary>RFC 7230 的 OWS：空格或水平制表符。</summary>
        /// <param name="value">待判断的字符。</param>
        /// <returns>是 OWS 时 true。</returns>
        [[nodiscard]] inline bool IsOws(char value) noexcept
        {
            return value == ' ' || value == '\t';
        }

        /// <summary>RFC 7230 的 tchar：token 允许出现的字符。</summary>
        /// <param name="value">待判断的字符。</param>
        /// <returns>是 token 字符时 true。</returns>
        [[nodiscard]] inline bool IsTokenChar(char value) noexcept
        {
            const unsigned char u = static_cast<unsigned char>(value);
            if ((u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9'))
            {
                return true;
            }
            switch (value)
            {
                case '!': case '#': case '$': case '%': case '&': case '\'':
                case '*': case '+': case '-': case '.': case '^': case '_':
                case '`': case '|': case '~':
                    return true;
                default:
                    return false;
            }
        }

        /// <summary>ASCII 小写化（只处理 A-Z，非 ASCII 字节原样返回）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] inline char ToLowerAscii(char value) noexcept
        {
            return (value >= 'A' && value <= 'Z') ? static_cast<char>(value - 'A' + 'a') : value;
        }

        /// <summary>忽略大小写比较一个视图与 ASCII 字面量（不分配、不抛异常）。</summary>
        /// <param name="value">待比较的视图。</param>
        /// <param name="ascii">以 '\0' 结尾的 ASCII 期望值。</param>
        /// <returns>完全相等（忽略大小写）时 true。</returns>
        [[nodiscard]] inline bool EqualsIgnoreCase(StringView value, const char* ascii) noexcept
        {
            SizeType i = 0;
            for (; i < value.Length() && ascii[i] != '\0'; ++i)
            {
                if (ToLowerAscii(value[i]) != ToLowerAscii(ascii[i]))
                {
                    return false;
                }
            }
            return i == value.Length() && ascii[i] == '\0';
        }

        /// <summary>跳过前导 OWS。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="pos">游标，就地前移。</param>
        inline void SkipOws(StringView text, SizeType& pos) noexcept
        {
            while (pos < text.Length() && IsOws(text[pos]))
            {
                ++pos;
            }
        }

        /// <summary>去掉首尾 OWS。</summary>
        /// <param name="text">源视图。</param>
        /// <returns>收窄后的视图（不拷贝）。</returns>
        [[nodiscard]] inline StringView TrimOws(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && IsOws(text[start]))
            {
                ++start;
            }
            while (end > start && IsOws(text[end - 1]))
            {
                --end;
            }
            return text.SubView(start, end - start);
        }

        /// <summary>从游标处读一个 token；不前进时返回空视图。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="pos">游标，就地前移到 token 之后。</param>
        /// <returns>token 视图（指向源文本）。</returns>
        [[nodiscard]] inline StringView ReadToken(StringView text, SizeType& pos) noexcept
        {
            const SizeType start = pos;
            while (pos < text.Length() && IsTokenChar(text[pos]))
            {
                ++pos;
            }
            return text.SubView(start, pos - start);
        }

        /// <summary>读取带引号的字符串，并还原 <c>\"</c> 与 <c>\\</c> 转义。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="pos">游标，进入时必须指向开引号，返回时指向闭引号之后。</param>
        /// <param name="out">解码结果。</param>
        /// <param name="error">失败时的错误说明。</param>
        /// <returns>读到闭合引号返回 true。</returns>
        [[nodiscard]] inline bool ReadQuotedString(StringView text,
                                                   SizeType& pos,
                                                   String& out,
                                                   String& error)
        {
            ++pos;   // 跳过开引号
            out = String();
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                const char current = text[pos];
                if (current == '"')
                {
                    ++pos;
                    return true;
                }
                if (current == '\\')
                {
                    ++pos;
                    if (pos >= text.Length())
                    {
                        error = String("引号字符串以孤立的反斜杠结尾");
                        return false;
                    }
                    out.Append(text[pos]);
                    ++pos;
                    continue;
                }
                out.Append(current);
                ++pos;
            }
            error = String("引号字符串缺少闭合引号");
            return false;
        }

        /// <summary>
        /// 读取参数值：quoted-string（解码转义）或 token（原样）。
        /// </summary>
        /// <param name="text">源文本。</param>
        /// <param name="pos">游标，返回时指向值之后。</param>
        /// <param name="decoded">去引号、反转义后的值。</param>
        /// <param name="error">失败时的错误说明。</param>
        /// <returns>读取成功返回 true；空值也视为成功。</returns>
        [[nodiscard]] inline bool ReadParameterValue(StringView text,
                                                     SizeType& pos,
                                                     String& decoded,
                                                     String& error)
        {
            if (pos < text.Length() && text[pos] == '"')
            {
                return ReadQuotedString(text, pos, decoded, error);
            }

            const SizeType valueStart = pos;
            while (pos < text.Length() && IsTokenChar(text[pos]))
            {
                ++pos;
            }
            decoded = String(text.SubView(valueStart, pos - valueStart));
            return true;
        }

        /// <summary>十六进制数字转数值；非法字符返回 -1。</summary>
        /// <param name="value">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] inline int HexValue(char value) noexcept
        {
            if (value >= '0' && value <= '9')
            {
                return value - '0';
            }
            if (value >= 'a' && value <= 'f')
            {
                return value - 'a' + 10;
            }
            if (value >= 'A' && value <= 'F')
            {
                return value - 'A' + 10;
            }
            return -1;
        }

        /// <summary>把一个 Latin-1 字节按 UTF-8 语义追加（0x80 以上编成两字节）。</summary>
        /// <param name="out">目标串。</param>
        /// <param name="byte">原始字节。</param>
        inline void AppendLatin1AsUtf8(String& out, unsigned char byte)
        {
            if (byte < 0x80u)
            {
                out.Append(static_cast<char>(byte));
                return;
            }
            out.Append(static_cast<char>(0xC0u | (byte >> 6)));
            out.Append(static_cast<char>(0x80u | (byte & 0x3Fu)));
        }

        /// <summary>RFC 5987 ext-value 的实际解码实现。</summary>
        /// <param name="value">ext-value 文本（外层引号应已剥掉）。</param>
        /// <param name="out">解码结果；失败时清空。</param>
        /// <param name="error">失败时的错误说明。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] inline bool DecodeExtendedValueImpl(StringView value,
                                                          String& out,
                                                          String& error)
        {
            out = String();

            // 宽松处理：部分发送方会给整个 ext-value 加引号，这里剥一层
            if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
            {
                value = value.SubView(1, value.Length() - 2);
            }

            if (value.IsEmpty())
            {
                error = String("ext-value 为空");
                return false;
            }

            const SizeType charsetEnd = value.IndexOf('\'');
            if (charsetEnd == StringView::NPos)
            {
                error = String("ext-value 缺少 charset'lang' 分隔符");
                return false;
            }
            if (charsetEnd == 0)
            {
                error = String("ext-value 的字符集标识为空");
                return false;
            }

            const SizeType langOffset = value.SubView(charsetEnd + 1).IndexOf('\'');
            if (langOffset == StringView::NPos)
            {
                error = String("ext-value 缺少第二个 ' 分隔符");
                return false;
            }
            const SizeType payloadStart = charsetEnd + 1 + langOffset + 1;

            const StringView charset = value.SubView(0, charsetEnd);
            const bool isUtf8 = EqualsIgnoreCase(charset, "utf-8") || EqualsIgnoreCase(charset, "utf8");
            const bool isLatin1 = EqualsIgnoreCase(charset, "iso-8859-1")
                               || EqualsIgnoreCase(charset, "latin1")
                               || EqualsIgnoreCase(charset, "l1");
            if (!isUtf8 && !isLatin1)
            {
                error = String("ext-value 使用了不支持的字符集（仅支持 UTF-8 / ISO-8859-1）");
                return false;
            }

            for (SizeType i = payloadStart; i < value.Length(); ++i)
            {
                const char current = value[i];
                if (current != '%')
                {
                    // 注意：'+' 在此处是普通字符，不代表空格（与 x-www-form-urlencoded 不同）
                    out.Append(current);
                    continue;
                }

                if (i + 2 >= value.Length())
                {
                    error = String("ext-value 中的百分号转义不完整");
                    return false;
                }
                const int high = HexValue(value[i + 1]);
                const int low = HexValue(value[i + 2]);
                if (high < 0 || low < 0)
                {
                    error = String("ext-value 中存在非法的百分号转义");
                    return false;
                }
                const unsigned char byte =
                    static_cast<unsigned char>((high << 4) | low);
                if (isLatin1)
                {
                    AppendLatin1AsUtf8(out, byte);
                }
                else
                {
                    out.Append(static_cast<char>(byte));
                }
                i += 2;
            }
            return true;
        }

        /// <summary>RFC 5987 的 attr-char：放在 ext-value 里无需转义的字符。</summary>
        /// <param name="value">字节。</param>
        /// <returns>是 attr-char 时 true。</returns>
        [[nodiscard]] inline bool IsAttrChar(unsigned char value) noexcept
        {
            if ((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z')
                || (value >= '0' && value <= '9'))
            {
                return true;
            }
            switch (value)
            {
                case '!': case '#': case '$': case '&': case '+': case '-':
                case '.': case '^': case '_': case '`': case '|': case '~':
                    return true;
                default:
                    return false;
            }
        }

        /// <summary>按 RFC 5987 append 百分号编码的 UTF-8 字节流（不含 charset'' 前缀）。</summary>
        /// <param name="out">目标串。</param>
        /// <param name="value">原始 UTF-8 文本。</param>
        inline void AppendPercentEncoded(String& out, StringView value)
        {
            static const char digits[] = "0123456789ABCDEF";
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const unsigned char byte = static_cast<unsigned char>(value[i]);
                if (IsAttrChar(byte))
                {
                    out.Append(static_cast<char>(byte));
                    continue;
                }
                out.Append('%');
                out.Append(digits[(byte >> 4) & 0x0Fu]);
                out.Append(digits[byte & 0x0Fu]);
            }
        }

        /// <summary>判断名字能否安全地原样放进 quoted-string。</summary>
        /// <param name="value">候选名字。</param>
        /// <returns>全部为可打印 ASCII 且不含双引号 / 反斜杠时 true。</returns>
        [[nodiscard]] inline bool IsPlainAsciiName(StringView value) noexcept
        {
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const unsigned char byte = static_cast<unsigned char>(value[i]);
                if (byte >= 0x80u || byte < 0x20u || byte == 0x7Fu)
                {
                    return false;
                }
                if (value[i] == '"' || value[i] == '\\')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>输出带引号的值；可选的 ASCII 降级把非 ASCII 码点替换为 <c>_</c>。</summary>
        /// <param name="out">目标串。</param>
        /// <param name="value">原始文本。</param>
        /// <param name="asciiFallback">true 时把非 ASCII 码点折叠成单个 <c>_</c>。</param>
        inline void AppendQuotedValue(String& out, StringView value, bool asciiFallback)
        {
            out.Append('"');
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const unsigned char byte = static_cast<unsigned char>(value[i]);
                if (byte >= 0x80u)
                {
                    if (asciiFallback)
                    {
                        // 一个完整码点只占一个 '_'：起始字节落盘，续字节跳过。
                        // 但孤立续字节（前面不是续字节、也不是起始字节）也必须
                        // 落盘——否则 "%80%80" 这类非法 UTF-8 会让 fallback 变成
                        // 空串，最终生成 filename=""。
                        if ((byte & 0xC0u) != 0x80u)
                        {
                            out.Append('_');
                        }
                        else if (i == 0 || (static_cast<unsigned char>(value[i - 1]) & 0xC0u) != 0x80u)
                        {
                            out.Append('_');
                        }
                    }
                    else
                    {
                        out.Append(value[i]);
                    }
                    continue;
                }
                if (byte < 0x20u || byte == 0x7Fu)
                {
                    out.Append('_');
                    continue;
                }
                if (value[i] == '"' || value[i] == '\\')
                {
                    out.Append('\\');
                }
                out.Append(value[i]);
            }
            out.Append('"');
        }

        /// <summary>Format 的实际实现。</summary>
        /// <param name="disposition">待序列化的数据。</param>
        /// <returns>头值文本。</returns>
        [[nodiscard]] inline String FormatImpl(const ContentDisposition& disposition)
        {
            String result;

            // 1) 处置类型：空值回落到默认的 attachment，避免生成 " ; name=..."
            if (disposition.Type.IsEmpty())
            {
                result.Append("attachment");
            }
            else
            {
                result.Append(disposition.Type.View());
            }

            // 2) name 参数（表单字段名）
            if (!disposition.Name.IsEmpty())
            {
                result.Append("; name=");
                AppendQuotedValue(result, disposition.Name.View(), false);
            }

            // 3) filename：优先用解码后的 ext-value（若唯一来源就是 filename*）
            StringView fileName = disposition.FileName.View();
            if (fileName.IsEmpty() && !disposition.FileNameExtended.IsEmpty())
            {
                fileName = disposition.FileNameExtended.View();
            }

            if (!fileName.IsEmpty())
            {
                if (IsPlainAsciiName(fileName))
                {
                    // 纯 ASCII 且无需要转义的字符：只发 filename，兼容性最好
                    result.Append("; filename=");
                    AppendQuotedValue(result, fileName, false);
                }
                else
                {
                    // 非 ASCII：ASCII fallback 给老客户端，filename* 给严格客户端
                    result.Append("; filename=");
                    AppendQuotedValue(result, fileName, true);
                    result.Append("; filename*=UTF-8''");
                    AppendPercentEncoded(result, fileName);
                }
            }

            // 4) 未知参数按原文回写，保证往返不丢信息
            for (SizeType i = 0; i < disposition.Extensions.Count(); ++i)
            {
                result.Append("; ");
                result.Append(disposition.Extensions[i].View());
            }

            return result;
        }
    }  // namespace ContentDispositionDetail

    // ========================================================================
    //  ContentDispositionParser 的定义
    // ========================================================================
    /// <summary>解析头值；失败返回 false 并写 error。</summary>
    /// <param name="headerValue">头值本体。</param>
    /// <param name="result">解析结果，成功时才写入。</param>
    /// <param name="error">错误说明。</param>
    /// <returns>成功返回 true。</returns>
    [[nodiscard]] inline bool ContentDispositionParser::TryParse(StringView headerValue,
                                                                 ContentDisposition& result,
                                                                 String& error)
    {
        error = String();

        const StringView text = ContentDispositionDetail::TrimOws(headerValue);
        if (text.IsEmpty())
        {
            error = String("Content-Disposition 头值为空");
            return false;
        }

        SizeType pos = 0;
        const StringView typeToken = ContentDispositionDetail::ReadToken(text, pos);
        if (typeToken.IsEmpty())
        {
            error = String("Content-Disposition 缺少处置类型");
            return false;
        }

        ContentDisposition parsed;
        if (ContentDispositionDetail::EqualsIgnoreCase(typeToken, "inline"))
        {
            parsed.Type = String("inline");
        }
        else if (ContentDispositionDetail::EqualsIgnoreCase(typeToken, "attachment"))
        {
            parsed.Type = String("attachment");
        }
        else
        {
            // 自定义 token（含 form-data）原样保留，不因"不认识"而拒绝
            parsed.Type = String(typeToken);
        }

        bool sawFileName = false;
        bool sawExtended = false;
        String plainFileName;
        String extendedFileName;

        while (true)
        {
            ContentDispositionDetail::SkipOws(text, pos);
            if (pos >= text.Length())
            {
                break;
            }
            if (text[pos] != ';')
            {
                error = String("Content-Disposition 的参数之间缺少 ';'");
                return false;
            }
            ++pos;
            ContentDispositionDetail::SkipOws(text, pos);
            if (pos >= text.Length())
            {
                // 容忍尾随分号："attachment;"
                break;
            }

            const SizeType parameterStart = pos;
            const StringView parameterName = ContentDispositionDetail::ReadToken(text, pos);
            if (parameterName.IsEmpty())
            {
                error = String("Content-Disposition 中存在空的参数名");
                return false;
            }

            ContentDispositionDetail::SkipOws(text, pos);
            if (pos >= text.Length() || text[pos] != '=')
            {
                error = String("Content-Disposition 的参数缺少 '='");
                return false;
            }
            ++pos;
            ContentDispositionDetail::SkipOws(text, pos);

            String decoded;
            if (!ContentDispositionDetail::ReadParameterValue(text, pos, decoded, error))
            {
                return false;
            }

            // RFC 6266 §4.3：filename* 优先于 filename，且与出现顺序无关，因此
            // 这里只记录"见过哪个"，最终优先级在循环结束后统一裁决。

            if (ContentDispositionDetail::EqualsIgnoreCase(parameterName, "name"))
            {
                parsed.Name = decoded;
            }
            else if (ContentDispositionDetail::EqualsIgnoreCase(parameterName, "filename"))
            {
                plainFileName = decoded;
                sawFileName = true;
            }
            else if (ContentDispositionDetail::EqualsIgnoreCase(parameterName, "filename*"))
            {
                String decodedExtended;
                if (!ContentDispositionDetail::DecodeExtendedValueImpl(decoded.View(),
                                                                       decodedExtended,
                                                                       error))
                {
                    return false;
                }
                extendedFileName = decodedExtended;
                sawExtended = true;
            }
            else
            {
                // 未知参数：从参数名开头到值结尾整段原文保存（含引号与转义），
                // 使 Format 能原样回写，往返不丢信息。
                parsed.Extensions.Add(String(text.SubView(parameterStart, pos - parameterStart)));
            }
        }

        // RFC 6266 §4.3 的优先级裁决：filename* 存在时它总是生效（与参数先后
        // 顺序无关），plain filename 只作为发送方的兼容副本被覆盖；两个字段
        // 都会填充，调用方可用 FileNameWasExtended 判断 FileName 的来源。
        if (sawExtended)
        {
            parsed.FileName = extendedFileName;
            parsed.FileNameExtended = extendedFileName;
            parsed.FileNameWasExtended = true;
        }
        else if (sawFileName)
        {
            parsed.FileName = plainFileName;
            parsed.FileNameWasExtended = false;
        }

        result = parsed;
        return true;
    }

    /// <summary>生成头值。</summary>
    /// <param name="disposition">待序列化的数据。</param>
    /// <returns>头值文本。</returns>
    [[nodiscard]] inline String ContentDispositionParser::Format(const ContentDisposition& disposition)
    {
        return ContentDispositionDetail::FormatImpl(disposition);
    }

    /// <summary>RFC 5987 ext-value 解码。</summary>
    /// <param name="value">ext-value 文本。</param>
    /// <param name="out">解码结果。</param>
    /// <returns>成功返回 true。</returns>
    [[nodiscard]] inline bool ContentDispositionParser::TryDecodeExtendedValue(StringView value,
                                                                              String& out)
    {
        String error;
        return ContentDispositionDetail::DecodeExtendedValueImpl(value, out, error);
    }

}  // namespace ASL::Net::Http
