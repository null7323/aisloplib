// ============================================================================
//  ASL/Cryptography/Pem.h
//  PEM（RFC 7468）、RFC 1421 头部与 PGP ASCII Armor 的解析 / 生成。
//
//    * 一个文本可包含多个块：块之间允许任意前导文本（如 "Bag Attributes"）；
//    * 块 = "-----BEGIN 标签-----" + 可选的 "名称: 值" 头部 + 空行 +
//      Base64 正文 + 可选 "=CRC" 校验行 + "-----END 标签-----"；
//    * 标签必须为可打印 ASCII 且不含 '-'，BEGIN/END 标签需一致；
//    * PGP armor 的 CRC-24（多项式 0x1864CFB，初值 0xB704CE）会校验并记录结果；
//    * 解析失败时不改变调用方的输出列表；生成时标签非法返回空串。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_PEM_H
#define ASL_CRYPTOGRAPHY_PEM_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "Encoding.h"

#include <utility>

namespace ASL::Cryptography
{
    /// <summary>一条 RFC 1421 头部（如 <c>Proc-Type: 4,ENCRYPTED</c>）。</summary>
    struct PemHeader
    {
        /// <summary>头部名（保留原始大小写）。</summary>
        String Name;
        /// <summary>头部值（已去掉首尾空白）。</summary>
        String Value;
    };

    /// <summary>一个 PEM / ASCII armor 块。</summary>
    class PemBlock final
    {
    public:
        /// <summary>块标签，如 <c>CERTIFICATE</c>、<c>PGP MESSAGE</c>。</summary>
        String Label;
        /// <summary>RFC 1421 头部；普通 PEM 通常为空。</summary>
        Collections::List<PemHeader> Headers;
        /// <summary>Base64 解码后的正文。</summary>
        Collections::List<Byte> Data;
        /// <summary>块内是否带有 "=CRC" 校验行。</summary>
        bool HasChecksum = false;
        /// <summary>校验行是否与正文 CRC-24 一致（无校验行时恒为 false）。</summary>
        bool ChecksumValid = false;

        /// <summary>按名称查找头部（ASCII 大小写不敏感）。</summary>
        /// <param name="name">头部名。</param>
        /// <returns>值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const String* FindHeader(StringView name) const
        {
            const SizeType HeadersCount = Headers.Count();
            for (SizeType index = 0; index < HeadersCount; ++index)
            {
                if (EqualsIgnoreCase(StringView(Headers[index].Name), name))
                {
                    return &Headers[index].Value;
                }
            }
            return nullptr;
        }

        /// <summary>取头部值（不存在返回空串）。</summary>
        /// <param name="name">头部名。</param>
        /// <returns>头部值。</returns>
        [[nodiscard]] String HeaderValue(StringView name) const
        {
            const String* value = FindHeader(name);
            return value == nullptr ? String() : *value;
        }

        /// <summary>设置头部（存在则覆盖值，否则追加）。</summary>
        /// <param name="name">头部名。</param>
        /// <param name="value">头部值。</param>
        void SetHeader(StringView name, StringView value)
        {
            for (SizeType index = 0; index < Headers.Count(); ++index)
            {
                if (EqualsIgnoreCase(StringView(Headers[index].Name), name))
                {
                    Headers[index].Value = String(value);
                    return;
                }
            }
            Headers.PushBack(PemHeader{ String(name), String(value) });
        }

        /// <summary>删除指定头部。</summary>
        /// <param name="name">头部名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveHeader(StringView name)
        {
            for (SizeType index = 0; index < Headers.Count(); ++index)
            {
                if (EqualsIgnoreCase(StringView(Headers[index].Name), name))
                {
                    Headers.RemoveAt(static_cast<Int32>(index));
                    return true;
                }
            }
            return false;
        }

        /// <summary>是否为加密块：<c>Proc-Type</c> 含 ENCRYPTED 或存在 <c>DEK-Info</c>。</summary>
        /// <returns>加密返回 true。</returns>
        [[nodiscard]] bool IsEncrypted() const
        {
            const String* procType = FindHeader(StringView("Proc-Type"));
            if (procType != nullptr && ContainsIgnoreCase(StringView(*procType), StringView("ENCRYPTED")))
            {
                return true;
            }
            return FindHeader(StringView("DEK-Info")) != nullptr;
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                if (FoldAscii(left.Data()[index]) != FoldAscii(right.Data()[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>ASCII 大小写不敏感子串查找。</summary>
        /// <param name="text">被查找文本。</param>
        /// <param name="pattern">模式（非空）。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool ContainsIgnoreCase(StringView text, StringView pattern) noexcept
        {
            if (pattern.IsEmpty()) { return true; }
            if (pattern.Length() > text.Length()) { return false; }
            for (SizeType start = 0; start + pattern.Length() <= text.Length(); ++start)
            {
                bool match = true;
                const SizeType patternLength = pattern.Length();
                for (SizeType index = 0; index < patternLength; ++index)
                {
                    if (FoldAscii(text.Data()[start + index]) != FoldAscii(pattern.Data()[index]))
                    {
                        match = false;
                        break;
                    }
                }
                if (match) { return true; }
            }
            return false;
        }

    private:
        /// <summary>把 ASCII 大写字母折叠为小写。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>折叠后的字符。</returns>
        [[nodiscard]] static char FoldAscii(char value) noexcept
        {
            if (value >= 'A' && value <= 'Z') { return static_cast<char>(value - 'A' + 'a'); }
            return value;
        }
    };

    /// <summary>PEM 生成选项。</summary>
    struct PemOptions
    {
        /// <summary>Base64 每行字符数；0 表示不换行，非 0 时钳制到 [4, 76]。</summary>
        SizeType LineWidth = 64;
        /// <summary>使用 CRLF 换行（默认 LF）。</summary>
        bool UseCrlf = false;
        /// <summary>写出 RFC 1421 头部段。</summary>
        bool WriteHeaders = true;
        /// <summary>在正文之后写出 PGP 风格 "=CRC" 校验行。</summary>
        bool IncludeChecksum = false;
        /// <summary>块之间插入的空行数（<c>EncodeAll</c> 使用）。</summary>
        SizeType BlockSpacing = 0;
    };

    /// <summary>PEM / ASCII armor 编解码器。</summary>
    class Pem final
    {
    public:
        /// <summary>解析文本中的全部块。</summary>
        /// <param name="text">输入文本，可含 BEGIN 之前的无关文本。</param>
        /// <param name="blocks">输出列表；解析失败时保持不变。</param>
        /// <returns>至少解析出一个块且所有块合法时返回 true。</returns>
        static bool TryParse(StringView text, Collections::List<PemBlock>& blocks)
        {
            Collections::List<PemBlock> result;
            PemBlock current;
            bool inside = false;
            bool headerPhase = false;
            bool haveChecksum = false;
            UInt32 checksum = 0;
            String label;
            String base64;

            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                StringView line = text.SubString(index, end - index);
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                const StringView trimmed = line.Trim();

                if (!inside)
                {
                    String beginLabel;
                    if (TryParseMarker(trimmed, true, beginLabel))
                    {
                        inside = true;
                        headerPhase = true;
                        haveChecksum = false;
                        checksum = 0;
                        label = beginLabel;
                        base64 = String();
                        current = PemBlock();
                    }
                }
                else
                {
                    String endLabel;
                    if (TryParseMarker(trimmed, false, endLabel))
                    {
                        if (!PemBlock::EqualsIgnoreCase(StringView(endLabel), StringView(label)))
                        {
                            return false;   // BEGIN / END 标签不一致
                        }
                        Collections::List<Byte> data;
                        if (!Base64::Decode(base64.Data(), base64.Length(), data))
                        {
                            return false;
                        }
                        current.Label = label;
                        current.Data = std::move(data);
                        current.HasChecksum = haveChecksum;
                        current.ChecksumValid =
                            haveChecksum && Crc24(current.Data.Data(), current.Data.Count()) == checksum;
                        result.PushBack(std::move(current));
                        current = PemBlock();
                        inside = false;
                    }
                    else if (headerPhase && trimmed.IsEmpty())
                    {
                        headerPhase = false;   // 头部段与正文之间的空行
                    }
                    else if (headerPhase && trimmed.IndexOf(':') != InvalidIndex)
                    {
                        const SizeType colon = trimmed.IndexOf(':');
                        String name(trimmed.Data(), colon);
                        name = name.Trim();
                        String value(trimmed.Data() + colon + 1, trimmed.Length() - colon - 1);
                        value = value.Trim();
                        if (!name.IsEmpty())
                        {
                            current.Headers.PushBack(PemHeader{ name, value });
                        }
                    }
                    else if (!trimmed.IsEmpty())
                    {
                        headerPhase = false;
                        if (TryParseChecksumLine(trimmed, checksum))
                        {
                            haveChecksum = true;
                        }
                        else
                        {
                            base64.Append(trimmed);
                        }
                    }
                }

                if (end >= text.Length()) { break; }
                index = end + 1;
            }

            if (inside) { return false; }          // 缺少 END 行
            if (result.Count() == 0) { return false; }
            blocks = std::move(result);
            return true;
        }

        /// <summary>解析第一个块。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="block">输出块；失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        static bool TryParseFirst(StringView text, PemBlock& block)
        {
            Collections::List<PemBlock> blocks;
            if (!TryParse(text, blocks)) { return false; }
            block = std::move(blocks[0]);
            return true;
        }

        /// <summary>校验标签是否可写回文本：非空、可打印 ASCII、不含 '-'、首尾无空白。</summary>
        /// <param name="label">标签。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidLabel(StringView label) noexcept
        {
            const StringView trimmed = label.Trim();
            if (trimmed.IsEmpty() || trimmed.Length() != label.Length()) { return false; }
            if (trimmed.Length() > 64) { return false; }
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const unsigned char value = static_cast<unsigned char>(trimmed.Data()[index]);
                if (value < 0x20 || value > 0x7E || value == '-') { return false; }
            }
            return true;
        }

        /// <summary>生成单个块的文本（末尾带一个换行）。</summary>
        /// <param name="block">块。</param>
        /// <param name="options">生成选项。</param>
        /// <returns>PEM 文本；标签非法时返回空串。</returns>
        static String Encode(const PemBlock& block, const PemOptions& options = PemOptions())
        {
            if (!IsValidLabel(StringView(block.Label))) { return String(); }
            const String newline = options.UseCrlf ? String("\r\n") : String("\n");
            String output;
            output.Append("-----BEGIN ");
            output.Append(block.Label);
            output.Append("-----");
            output.Append(newline);
            if (options.WriteHeaders)
            {
                for (SizeType index = 0; index < block.Headers.Count(); ++index)
                {
                    output.Append(block.Headers[index].Name);
                    output.Append(": ");
                    output.Append(block.Headers[index].Value);
                    output.Append(newline);
                }
                if (block.Headers.Count() > 0) { output.Append(newline); }
            }
            AppendBase64(output, block.Data, options.LineWidth, newline);
            if (options.IncludeChecksum)
            {
                const UInt32 crc = Crc24(block.Data.Data(), block.Data.Count());
                const Byte bytes[3] = {
                    static_cast<Byte>((crc >> 16) & 0xFF),
                    static_cast<Byte>((crc >> 8) & 0xFF),
                    static_cast<Byte>(crc & 0xFF)};
                output.Append("=");
                output.Append(Base64::Encode(bytes, 3));
                output.Append(newline);
            }
            output.Append("-----END ");
            output.Append(block.Label);
            output.Append("-----");
            output.Append(newline);
            return output;
        }

        /// <summary>生成多个块的文本。</summary>
        /// <param name="blocks">块列表。</param>
        /// <param name="options">生成选项。</param>
        /// <returns>PEM 文本；任一标签非法时返回空串。</returns>
        static String EncodeAll(const Collections::List<PemBlock>& blocks,
                                const PemOptions& options = PemOptions())
        {
            String output;
            for (SizeType index = 0; index < blocks.Count(); ++index)
            {
                const String text = Encode(blocks[index], options);
                if (text.IsEmpty()) { return String(); }
                output.Append(text);
                for (SizeType pad = 0; pad < options.BlockSpacing; ++pad)
                {
                    output.Append(options.UseCrlf ? String("\r\n") : String("\n"));
                }
            }
            return output;
        }

        /// <summary>PGP / OpenSSL ASCII armor 使用的 CRC-24（初值 0xB704CE）。</summary>
        /// <param name="data">数据指针，可为空（此时长度应为 0）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>24 位校验值。</returns>
        [[nodiscard]] static UInt32 Crc24(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt32 crc = 0xB704CEu;
            if (bytes == nullptr) { return crc & 0xFFFFFFu; }
            for (SizeType index = 0; index < length; ++index)
            {
                crc ^= static_cast<UInt32>(bytes[index]) << 16;
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc <<= 1;
                    if ((crc & 0x1000000u) != 0) { crc ^= 0x1864CFBu; }
                }
            }
            return crc & 0xFFFFFFu;
        }

    private:
        /// <summary>识别 "-----BEGIN/END 标签-----" 行。</summary>
        /// <param name="line">已 Trim 的行。</param>
        /// <param name="begin">true 查 BEGIN，false 查 END。</param>
        /// <param name="label">输出标签。</param>
        /// <returns>是标记行且标签合法返回 true。</returns>
        static bool TryParseMarker(StringView line, bool begin, String& label)
        {
            const StringView prefix = begin ? StringView("-----BEGIN ") : StringView("-----END ");
            const StringView suffix("-----");
            if (line.Length() <= prefix.Length() + suffix.Length()) { return false; }
            if (!line.StartsWith(prefix)) { return false; }
            if (!line.EndsWith(suffix)) { return false; }
            const StringView body = line.SubString(
                prefix.Length(), line.Length() - prefix.Length() - suffix.Length());
            const StringView trimmed = body.Trim();
            if (!IsValidLabel(trimmed)) { return false; }
            label = String(trimmed);
            return true;
        }

        /// <summary>识别 "=XXXX" 校验行（4 个 Base64 字符编码 3 字节 CRC）。</summary>
        /// <param name="line">已 Trim 的行。</param>
        /// <param name="checksum">输出校验值。</param>
        /// <returns>是合法校验行返回 true。</returns>
        static bool TryParseChecksumLine(StringView line, UInt32& checksum)
        {
            if (line.Length() != 5 || line.Data()[0] != '=') { return false; }
            Collections::List<Byte> decoded;
            if (!Base64::Decode(line.Data() + 1, 4, decoded)) { return false; }
            if (decoded.Count() != 3) { return false; }
            checksum = (static_cast<UInt32>(decoded[0]) << 16) |
                       (static_cast<UInt32>(decoded[1]) << 8) |
                       static_cast<UInt32>(decoded[2]);
            return true;
        }

        /// <summary>按行宽写出 Base64 正文。</summary>
        /// <param name="output">输出文本。</param>
        /// <param name="data">原始字节。</param>
        /// <param name="lineWidth">行宽，0 表示不换行。</param>
        /// <param name="newline">换行序列。</param>
        static void AppendBase64(String& output, const Collections::List<Byte>& data,
                                 SizeType lineWidth, const String& newline)
        {
            const String encoded = Base64::Encode(data.Data(), data.Count());
            if (encoded.IsEmpty()) { return; }
            SizeType width = lineWidth;
            if (width != 0)
            {
                if (width < 4) { width = 4; }
                if (width > 76) { width = 76; }
            }
            if (width == 0)
            {
                output.Append(encoded);
                output.Append(newline);
                return;
            }
            SizeType start = 0;
            while (start < encoded.Length())
            {
                const SizeType count = encoded.Length() - start < width
                                           ? encoded.Length() - start
                                           : width;
                output.Append(StringView(encoded.Data() + start, count));
                output.Append(newline);
                start += count;
            }
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_PEM_H
