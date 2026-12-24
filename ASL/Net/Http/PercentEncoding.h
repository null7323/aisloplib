#pragma once

// ============================================================================
//  ASL/Net/Http/PercentEncoding.h
//  RFC 3986 百分号编码 / 解码
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    Uri.h 里的 EscapeDataString / UnescapeDataString 只服务 URI 自身，且是
//    单模式（只保留 unreserved）、宽松解码。HTTP 侧需要的粒度更细：路径片段
//    要保留 pchar 子集，查询值还要保留 '/' 与 '?'，另需一个能区分「非法转义」
//    的严格解码。若直接复用 Uri.h，本头就得反向包含 Uri.h，而 Uri.h 又依赖
//    路径/查询语义，容易形成循环。所以这里自包含实现，不引用 Uri.h。
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 编码逐字节进行，不做 UTF-8 码点感知：非 ASCII 字节各自编成 %XX，
//      多个字节拼起来恰好就是该字符的 UTF-8 百分号形式（RFC 3986 §2.1）。
//    * 十六进制一律大写（RFC 3986 §2.1 推荐）。
//    * 解码不处理 '+' → 空格：那是 application/x-www-form-urlencoded 的
//      表单语义，不属于 URI 通用语法，本模块不猜调用方意图。
//    * 全部接口不抛异常；失败通过返回值表达。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"

namespace ASL::Net::Http
{
    /// <summary>百分号编码的字符保留级别。</summary>
    enum class PercentEncodingMode : UInt8
    {
        /// <summary>最严格：除 unreserved（A-Z a-z 0-9 - _ . ~）外全部编码。</summary>
        Component,

        /// <summary>路径片段：额外保留 pchar 中的 ':' '@' 与子分隔符 ! $ &amp; ' ( ) * + , ; =。</summary>
        PathSegment,

        /// <summary>查询值：在 PathSegment 基础上再保留 '/' 与 '?'。</summary>
        QueryValue,
    };

    /// <summary>RFC 3986 百分号编码与解码工具。</summary>
    /// <remarks>
    /// 编码只依赖「保留集」，解码只依赖十六进制判定，二者都不需要缓冲区以外的状态，
    /// 因此全部为静态函数，便于在编解码器、重定向、签名拼接等路径上直接调用。
    /// </remarks>
    class PercentEncoding final
    {
    public:
        /// <summary>按指定模式对字节串做百分号编码。</summary>
        /// <param name="value">待编码的字节串（UTF-8 或任意二进制）。</param>
        /// <param name="mode">保留级别，默认按组件（最严格）处理。</param>
        /// <returns>编码结果，十六进制为大写。</returns>
        /// <remarks>
        /// 空输入返回空串。非 ASCII 字节不按码点处理，逐字节编码；
        /// 例如 "中" 的 UTF-8 三字节会变成 "%E4%B8%AD"。
        /// </remarks>
        [[nodiscard]] static String Encode(StringView value,
                                           PercentEncodingMode mode = PercentEncodingMode::Component)
        {
            static constexpr char HexDigits[] = "0123456789ABCDEF";

            String encoded;
            encoded.Reserve(value.Length());
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const unsigned char byte = static_cast<unsigned char>(value[i]);
                if (IsAllowed(byte, mode))
                {
                    encoded.PushBack(static_cast<char>(byte));
                    continue;
                }
                encoded.PushBack('%');
                encoded.PushBack(HexDigits[(byte >> 4) & 0x0F]);
                encoded.PushBack(HexDigits[byte & 0x0F]);
            }
            return encoded;
        }

        /// <summary>严格解码：遇到非法 %XX 序列即失败。</summary>
        /// <param name="value">待解码的字节串。</param>
        /// <param name="out">成功时写入解码结果。</param>
        /// <returns>全部 %XX 合法时 true；否则 false。</returns>
        /// <remarks>
        /// 失败时 <paramref name="out"/> 保持调用前的值不变（不会被清空或部分写入），
        /// 因为结果先累积在临时缓冲里，只有整串校验通过才一次性赋值。
        /// '%' 后不足两位十六进制（含串尾孤立的 '%'）同样视为非法。
        /// 允许 <paramref name="out"/> 与 <paramref name="value"/> 指向同一对象。
        /// </remarks>
        [[nodiscard]] static bool TryDecode(StringView value, String& out)
        {
            String decoded;
            decoded.Reserve(value.Length());
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char character = value[i];
                if (character != '%')
                {
                    decoded.PushBack(character);
                    continue;
                }

                // 剩余长度不足 3 说明 '%' 后凑不出两位十六进制。
                if (value.Length() - i < 3)
                {
                    return false;
                }

                const int high = HexValue(value[i + 1]);
                const int low = HexValue(value[i + 2]);
                if (high < 0 || low < 0)
                {
                    return false;
                }

                decoded.PushBack(static_cast<char>((high << 4) | low));
                i += 2;
            }

            out = static_cast<String&&>(decoded);
            return true;
        }

        /// <summary>宽松解码：非法 % 序列原样保留，其余正常解码。</summary>
        /// <param name="value">待解码的字节串。</param>
        /// <returns>解码结果；无法识别的 '%' 按字面字符保留。</returns>
        /// <remarks>
        /// 适用于修复被重复编码或手工拼接过的输入，例如日志、重定向 Location。
        /// 与 <see cref="TryDecode"/> 一样，不把 '+' 解释为空格。
        /// </remarks>
        [[nodiscard]] static String DecodeLenient(StringView value)
        {
            String decoded;
            decoded.Reserve(value.Length());
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char character = value[i];
                if (character == '%' && value.Length() - i >= 3)
                {
                    const int high = HexValue(value[i + 1]);
                    const int low = HexValue(value[i + 2]);
                    if (high >= 0 && low >= 0)
                    {
                        decoded.PushBack(static_cast<char>((high << 4) | low));
                        i += 2;
                        continue;
                    }
                }

                // 非法或缺字符的 '%' 走这里：原样写入，后续字符照常处理。
                decoded.PushBack(character);
            }
            return decoded;
        }

    private:
        /// <summary>判断字节是否为 RFC 3986 的 unreserved 字符。</summary>
        /// <param name="character">待判定的字节。</param>
        /// <returns>属于 unreserved 时 true。</returns>
        [[nodiscard]] static bool IsUnreserved(unsigned char character) noexcept
        {
            return (character >= 'A' && character <= 'Z') ||
                   (character >= 'a' && character <= 'z') ||
                   (character >= '0' && character <= '9') ||
                   character == '-' || character == '_' || character == '.' || character == '~';
        }

        /// <summary>判断字节是否为 RFC 3986 的子分隔符（sub-delims）。</summary>
        /// <param name="character">待判定的字节。</param>
        /// <returns>属于 sub-delims 时 true。</returns>
        [[nodiscard]] static bool IsSubDelimiter(unsigned char character) noexcept
        {
            switch (character)
            {
                case '!':
                case '$':
                case '&':
                case '\'':
                case '(':
                case ')':
                case '*':
                case '+':
                case ',':
                case ';':
                case '=':
                    return true;
                default:
                    return false;
            }
        }

        /// <summary>按模式判断字节是否可原样输出。</summary>
        /// <param name="character">待判定的字节。</param>
        /// <param name="mode">保留级别。</param>
        /// <returns>无需编码时 true。</returns>
        /// <remarks>
        /// pchar = unreserved / pct-encoded / sub-delims / ":" / "@"；
        /// PathSegment 保留 pchar，QueryValue 在 pchar 之外再放开 '/' 与 '?'。
        /// </remarks>
        [[nodiscard]] static bool IsAllowed(unsigned char character, PercentEncodingMode mode) noexcept
        {
            if (IsUnreserved(character))
            {
                return true;
            }
            if (mode == PercentEncodingMode::Component)
            {
                return false;
            }
            if (character == ':' || character == '@' || IsSubDelimiter(character))
            {
                return true;
            }
            if (mode == PercentEncodingMode::QueryValue)
            {
                return character == '/' || character == '?';
            }
            return false;
        }

        /// <summary>把单个十六进制字符转成数值。</summary>
        /// <param name="character">十六进制字符，大小写均可。</param>
        /// <returns>0..15；非十六进制字符返回 -1。</returns>
        [[nodiscard]] static int HexValue(char character) noexcept
        {
            if (character >= '0' && character <= '9')
            {
                return character - '0';
            }
            if (character >= 'a' && character <= 'f')
            {
                return character - 'a' + 10;
            }
            if (character >= 'A' && character <= 'F')
            {
                return character - 'A' + 10;
            }
            return -1;
        }
    };
}  // namespace ASL::Net::Http
