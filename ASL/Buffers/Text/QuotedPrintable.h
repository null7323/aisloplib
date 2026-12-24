#pragma once

// ============================================================================
//  ASL/Buffers/Text/QuotedPrintable.h
//  Quoted-Printable —— MIME 传输编码（RFC 2045 §6.7）
//
//  与编码家族的分工
//  --------------------------------------------------------------------------
//  Base16/32/58/64 把任意字节变成"纯字母数字"，适合二进制；
//  Quoted-Printable 反过来：**大部分 ASCII 文本保持可读**，只把不安全的
//  字节写成 `=XX`。邮件正文、MIME 头、只含少量非 ASCII 的文本用它最省事，
//  也便于在日志/调试器里直接读。
//
//  规则
//  --------------------------------------------------------------------------
//  编码：
//    * 33..126 且不是 '=' 的可打印字符原样输出；
//    * '='、控制字符、>=0x80 的字节 → `=XX`（大写十六进制）；
//    * 空格 / 制表符默认也编码为 `=20` / `=09`。RFC 只要求**行尾**空白
//      必须编码，但"总是编码"更简单且永远合法，避免"行尾判断 + 软换行"
//      的交互错误；需要更紧凑可关掉 EncodeWhitespace；
//    * 行超过 MaxLineLength（默认 76）时插入软换行 `=` + CRLF/LF；
//      预留 '=' 本身的一列，不会超长；
//    * 输入里的 CR/LF 默认保留为硬换行并重置列计数，
//      EncodeLineEndings=true 时改为全部编码成 `=0D` / `=0A`。
//
//  解码：
//    * `=XX` → 一个字节（大小写十六进制都接受）；
//    * `=\r\n` / `=\n` → 软换行，直接丢弃；
//    * 裸 CR/LF 原样保留；
//    * 截断的 `=4`、非法 `=ZZ`、`=\rX` 一律失败；
//    * 失败时**清空输出**，绝不留部分结果，并给出错误文本。
//
//  刻意不做的：不解析 MIME 头里的 encoded-word（`=?utf-8?...?=` 属于
//  RFC 2047）、不做字符集转换、不校验 8 位字节是否合法 UTF-8。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

namespace ASL::Buffers::Text
{
    /// <summary>Quoted-Printable 编码选项。</summary>
    struct QuotedPrintableOptions final
    {
        /// <summary>最大行宽（含软换行的 '='），最小 4。</summary>
        SizeType MaxLineLength = 76;
        /// <summary>软换行用 CRLF（false 时用 LF）。</summary>
        bool UseCrLf = true;
        /// <summary>把输入中的 CR/LF 也编码成 =0D/=0A。</summary>
        bool EncodeLineEndings = false;
        /// <summary>总是把空格/制表符编码为 =20/=09。</summary>
        bool EncodeWhitespace = true;
    };

    /// <summary>Quoted-Printable 编解码。</summary>
    class QuotedPrintable final
    {
    public:
        /// <summary>编码选项。</summary>
        using Options = QuotedPrintableOptions;

        /// <summary>把字节序列编码为 Quoted-Printable 文本。</summary>
        [[nodiscard]] static String Encode(const Byte* data, SizeType length,
                                           const Options& options = Options())
        {
            String result;
            if (data == nullptr || length == 0)
            {
                return result;
            }

            const SizeType limit = options.MaxLineLength < 4 ? 4 : options.MaxLineLength;
            const String softBreak = options.UseCrLf ? String("=\r\n") : String("=\n");
            SizeType column = 0;

            auto emit = [&](const char* token, SizeType size)
            {
                // 预留软换行 '=' 的一列
                if (column != 0 && column + size + 1 > limit)
                {
                    result += softBreak;
                    column = 0;
                }
                result += String(token, size);
                column += size;
            };

            for (SizeType i = 0; i < length; ++i)
            {
                const Byte value = data[i];
                if (!options.EncodeLineEndings && (value == '\r' || value == '\n'))
                {
                    const char raw = static_cast<char>(value);
                    result += String(&raw, 1);
                    column = 0;
                    continue;
                }
                if (NeedsEscape(value, options.EncodeWhitespace))
                {
                    const String escaped = EscapeOf(value);
                    emit(escaped.Data(), escaped.Length());
                }
                else
                {
                    const char raw = static_cast<char>(value);
                    emit(&raw, 1);
                }
            }
            return result;
        }

        /// <summary>把字符串（按 UTF-8 字节）编码为 Quoted-Printable 文本。</summary>
        [[nodiscard]] static String Encode(StringView text,
                                           const Options& options = Options())
        {
            return Encode(reinterpret_cast<const Byte*>(text.Data()), text.Length(), options);
        }

        /// <summary>解码为字节序列；失败时清空 output 并写 error。</summary>
        [[nodiscard]] static bool TryDecode(StringView text,
                                            Collections::List<Byte>& output,
                                            String& error)
        {
            output.Clear();
            output.Reserve(text.Length());
            error.Clear();
            error.Reserve(text.Length());
            const SizeType length = text.Length();
            SizeType position = 0;
            while (position < length)
            {
                const char current = text[position];
                if (current != '=')
                {
                    output.PushBack(static_cast<Byte>(static_cast<unsigned char>(current)));
                    ++position;
                    continue;
                }

                ++position;
                if (position >= length)
                {
                    return Fail(output, error, "truncated '=' escape at end of input");
                }
                if (text[position] == '\n')
                {
                    ++position;                      // 软换行（LF）
                    continue;
                }
                if (text[position] == '\r')
                {
                    if (position + 1 >= length || text[position + 1] != '\n')
                    {
                        return Fail(output, error, "carriage return in escape is not followed by LF");
                    }
                    position += 2;                   // 软换行（CRLF）
                    continue;
                }
                if (position + 1 >= length)
                {
                    return Fail(output, error, "truncated '=X' escape");
                }
                const Int32 high = HexValue(text[position]);
                const Int32 low = HexValue(text[position + 1]);
                if (high < 0 || low < 0)
                {
                    return Fail(output, error, "invalid hexadecimal digits after '='");
                }
                output.PushBack(static_cast<Byte>(high * 16 + low));
                position += 2;
            }
            return true;
        }

        /// <summary>解码为字符串（可含嵌入 NUL）；失败时清空 output。</summary>
        [[nodiscard]] static bool TryDecodeToString(StringView text, String& output,
                                                    String& error)
        {
            Collections::List<Byte> bytes;
            if (!TryDecode(text, bytes, error))
            {
                output.Clear();
                return false;
            }
            output = String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
            return true;
        }

    private:
        [[nodiscard]] static bool NeedsEscape(Byte value, bool encodeWhitespace) noexcept
        {
            if (value == '=' || value < 33 || value > 126)
            {
                return true;
            }
            return encodeWhitespace && (value == ' ' || value == '\t');
        }

        [[nodiscard]] static String EscapeOf(Byte value) noexcept
        {
            static constexpr char digits[] = "0123456789ABCDEF";
            const char token[3] = {'=', digits[value >> 4], digits[value & 0x0Fu]};
            return String(token, 3);
        }

        [[nodiscard]] static Int32 HexValue(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return value - '0'; }
            if (value >= 'A' && value <= 'F') { return value - 'A' + 10; }
            if (value >= 'a' && value <= 'f') { return value - 'a' + 10; }
            return -1;
        }

        static bool Fail(Collections::List<Byte>& output, String& error,
                         const char* reason)
        {
            output.Clear();
            error = String(reason);
            return false;
        }
    };
}
