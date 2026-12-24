// ============================================================================
//  ASL/Formats/YEnc.h
//  yEnc 1.3 二进制到文本编码：Usenet 二进制附件的常用传输格式。
//
//    * 头部：=ybegin line=<n> size=<总字节> name=<文件名> [part=<p> total=<t>]
//    * 分段：=ypart begin=<起始+1> end=<结束>
//    * 正文：每字节 b → (b + 42) & 0xFF；编码值落在 0x00/0x0A/0x0D/0x3D
//      时写成 '=' + ((v + 64) & 0xFF)，按 line 指定的列宽换行；
//    * 尾部：=yend size=<本段字节> [part=<p>] [pcrc32=<本段>] [crc32=<全文>]
//    * 解码容忍头部之前的邮件头、=yend 之后的无关文本；校验失败返回 false
//      且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_YENC_H
#define ASL_FORMATS_YENC_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Cryptography/Crc.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>解码得到的 yEnc 头部信息。</summary>
    struct YEncFileInfo
    {
        /// <summary>文件名（可能为空）。</summary>
        String Name;
        /// <summary>=ybegin 中的 size（整份文件的字节数）。</summary>
        UInt64 Size = 0;
        /// <summary>=yend 中的 size（本段字节数）；<c>HasEndSize</c> 为 false 时无意义。</summary>
        UInt64 EndSize = 0;
        /// <summary>是否出现 =yend 的 size 字段。</summary>
        bool HasEndSize = false;
        /// <summary>行宽（line）。</summary>
        SizeType LineLength = 128;
        /// <summary>分段号（0 表示未分段）。</summary>
        Int32 Part = 0;
        /// <summary>分段总数（0 表示未分段）。</summary>
        Int32 Total = 0;
        /// <summary>是否出现 =ypart。</summary>
        bool HasPartRange = false;
        /// <summary>本段起始偏移（0 基，含）。</summary>
        UInt64 PartBegin = 0;
        /// <summary>本段结束偏移（0 基，不含）。</summary>
        UInt64 PartEnd = 0;
        /// <summary>是否出现 crc32。</summary>
        bool HasCrc32 = false;
        /// <summary>整份文件的 CRC-32。</summary>
        UInt32 Crc32 = 0;
        /// <summary>是否出现 pcrc32。</summary>
        bool HasPartCrc32 = false;
        /// <summary>本段的 CRC-32。</summary>
        UInt32 PartCrc32 = 0;
    };

    /// <summary>yEnc 解码选项。</summary>
    struct YEncDecodeOptions
    {
        /// <summary>校验 crc32 / pcrc32（默认开启）。</summary>
        bool VerifyChecksums = true;
        /// <summary>缺少 =yend 时仍接受数据（默认关闭）。</summary>
        bool AllowMissingEnd = false;
    };

    /// <summary>yEnc 编码选项。</summary>
    struct YEncEncodeOptions
    {
        /// <summary>正文列宽；非 0 时钳制到 [16, 4096]，0 表示 128。</summary>
        SizeType LineLength = 128;
        /// <summary>文件名；为空时不写 name=。</summary>
        String Name;
        /// <summary>整份文件字节数；0 表示取本次数据的长度。</summary>
        UInt64 Size = 0;
        /// <summary>分段号（0 表示不分段）。</summary>
        Int32 Part = 0;
        /// <summary>分段总数。</summary>
        Int32 Total = 0;
        /// <summary>写出 =ypart 行。</summary>
        bool WritePartRange = false;
        /// <summary>本段起始偏移（0 基）。</summary>
        UInt64 PartBegin = 0;
        /// <summary>本段结束偏移（0 基，不含）。</summary>
        UInt64 PartEnd = 0;
        /// <summary>写出整份文件的 crc32。</summary>
        bool WriteCrc32 = true;
        /// <summary>写出本段的 pcrc32。</summary>
        bool WritePartCrc32 = false;
    };

    /// <summary>yEnc 编解码器。</summary>
    class YEnc final
    {
    public:
        /// <summary>解码 yEnc 文本。</summary>
        /// <param name="text">输入文本（可含 =ybegin 之前的无关行）。</param>
        /// <param name="output">解码结果；失败时保持不变。</param>
        /// <param name="info">可选输出头部信息。</param>
        /// <param name="options">解码选项。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Decode(StringView text, Collections::List<Byte>& output,
                           YEncFileInfo* info = nullptr,
                           const YEncDecodeOptions& options = YEncDecodeOptions(),
                           String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Byte> result;
            YEncFileInfo parsed;
            bool sawBegin = false;
            bool sawEnd = false;
            bool inBody = false;
            UInt64 decodedCount = 0;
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
                if (!inBody && !sawBegin)
                {
                    if (line.StartsWith(StringView("=ybegin")))
                    {
                        if (!ParseBegin(line, parsed, error)) { return false; }
                        sawBegin = true;
                        inBody = true;
                    }
                }
                else if (line.StartsWith(StringView("=ypart")))
                {
                    if (!ParsePart(line, parsed, error)) { return false; }
                }
                else if (line.StartsWith(StringView("=yend")))
                {
                    if (!ParseEnd(line, parsed, error)) { return false; }
                    sawEnd = true;
                    break;
                }
                else if (!DecodeBodyLine(line, result, decodedCount, error))
                {
                    return false;
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }

            if (!sawBegin)
            {
                SetError(error, "缺少 =ybegin 行");
                return false;
            }
            if (!sawEnd && !options.AllowMissingEnd)
            {
                SetError(error, "缺少 =yend 行");
                return false;
            }
            if (sawEnd && parsed.Part == 0 && parsed.HasEndSize &&
                parsed.EndSize != decodedCount)
            {
                SetError(error, "size 与实际字节数不符");
                return false;
            }
            if (sawEnd && options.VerifyChecksums)
            {
                if (parsed.HasPartCrc32 &&
                    Crc32(result.Data(), result.Count()) != parsed.PartCrc32)
                {
                    SetError(error, "pcrc32 校验失败");
                    return false;
                }
                if (parsed.Part == 0 && parsed.HasCrc32 &&
                    Crc32(result.Data(), result.Count()) != parsed.Crc32)
                {
                    SetError(error, "crc32 校验失败");
                    return false;
                }
            }
            output = std::move(result);
            if (info != nullptr) { *info = std::move(parsed); }
            return true;
        }

        /// <summary>编码为 yEnc 文本。</summary>
        /// <param name="data">数据指针，可为空（此时长度应为 0）。</param>
        /// <param name="length">字节数。</param>
        /// <param name="options">编码选项。</param>
        /// <param name="output">输出文本。</param>
        /// <returns>编码成功返回 true。</returns>
        static bool Encode(const void* data, SizeType length,
                           const YEncEncodeOptions& options, String& output)
        {
            if (data == nullptr && length != 0) { return false; }
            const Byte* bytes = static_cast<const Byte*>(data);
            const UInt64 totalSize = options.Size == 0 ? static_cast<UInt64>(length)
                                                       : options.Size;
            SizeType lineWidth = options.LineLength == 0 ? 128 : options.LineLength;
            if (lineWidth < 16) { lineWidth = 16; }
            if (lineWidth > 4096) { lineWidth = 4096; }

            String text("=ybegin line=");
            AppendUnsigned(text, static_cast<UInt64>(lineWidth));
            text.Append(" size=");
            AppendUnsigned(text, totalSize);
            if (!options.Name.IsEmpty())
            {
                text.Append(" name=");
                text.Append(options.Name);
            }
            if (options.Part > 0)
            {
                text.Append(" part=");
                AppendUnsigned(text, static_cast<UInt64>(options.Part));
                text.Append(" total=");
                AppendUnsigned(text, static_cast<UInt64>(options.Total));
            }
            text.PushBack('\n');
            if (options.WritePartRange)
            {
                text.Append("=ypart begin=");
                AppendUnsigned(text, options.PartBegin + 1);
                text.Append(" end=");
                AppendUnsigned(text, options.PartEnd);
                text.PushBack('\n');
            }

            SizeType column = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                const UInt32 value = (static_cast<UInt32>(bytes[index]) + 42u) & 0xFFu;
                char emit = static_cast<char>(value);
                bool escape = false;
                if (value == 0x00u || value == 0x0Au || value == 0x0Du || value == 0x3Du)
                {
                    emit = static_cast<char>((value + 64u) & 0xFFu);
                    escape = true;
                }
                const SizeType needed = escape ? 2u : 1u;
                if (column + needed > lineWidth)
                {
                    text.PushBack('\n');
                    column = 0;
                }
                if (escape) { text.PushBack('='); }
                text.PushBack(emit);
                column += needed;
            }
            if (length > 0) { text.PushBack('\n'); }

            text.Append("=yend size=");
            AppendUnsigned(text, static_cast<UInt64>(length));
            if (options.Part > 0)
            {
                text.Append(" part=");
                AppendUnsigned(text, static_cast<UInt64>(options.Part));
            }
            if (options.WritePartCrc32)
            {
                text.Append(" pcrc32=");
                AppendHex32(text, Crc32(bytes, length));
            }
            if (options.WriteCrc32)
            {
                text.Append(" crc32=");
                AppendHex32(text, Crc32(bytes, length));
            }
            text.PushBack('\n');
            output = std::move(text);
            return true;
        }

        /// <summary>CRC-32/ISO-HDLC（与 yEnc 的 crc32 字段一致）。</summary>
        /// <param name="data">数据指针，可为空。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 Crc32(const void* data, SizeType length)
        {
            return static_cast<UInt32>(Cryptography::Crc::Compute(
                Cryptography::Crc::Crc32IsoHdlc(), data, length));
        }

    private:
        /// <summary>设置错误文本（error 可为空）。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>解析 "=ybegin" 行。</summary>
        /// <param name="line">整行。</param>
        /// <param name="info">输出信息。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseBegin(StringView line, YEncFileInfo& info, String* error)
        {
            UInt64 value = 0;
            if (TryParseField(line, StringView("line"), value))
            {
                info.LineLength = static_cast<SizeType>(value);
            }
            if (TryParseField(line, StringView("size"), value))
            {
                info.Size = value;
            }
            StringView name;
            if (TryParseNameField(line, name))
            {
                info.Name = String(name);
            }
            if (TryParseField(line, StringView("part"), value))
            {
                info.Part = static_cast<Int32>(value);
            }
            if (TryParseField(line, StringView("total"), value))
            {
                info.Total = static_cast<Int32>(value);
            }
            if (info.Part < 0 || info.Total < 0)
            {
                SetError(error, "part/total 非法");
                return false;
            }
            return true;
        }

        /// <summary>解析 "=ypart" 行。</summary>
        /// <param name="line">整行。</param>
        /// <param name="info">输出信息。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParsePart(StringView line, YEncFileInfo& info, String* error)
        {
            UInt64 begin = 0;
            UInt64 end = 0;
            if (!TryParseField(line, StringView("begin"), begin) ||
                !TryParseField(line, StringView("end"), end))
            {
                SetError(error, "=ypart 缺少 begin/end");
                return false;
            }
            if (begin == 0 || end < begin)
            {
                SetError(error, "=ypart 范围非法");
                return false;
            }
            info.HasPartRange = true;
            info.PartBegin = begin - 1;
            info.PartEnd = end;
            return true;
        }

        /// <summary>解析 "=yend" 行。</summary>
        /// <param name="line">整行。</param>
        /// <param name="info">输出信息。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseEnd(StringView line, YEncFileInfo& info, String* error)
        {
            UInt64 value = 0;
            if (TryParseField(line, StringView("size"), value))
            {
                info.EndSize = value;
                info.HasEndSize = true;
            }
            if (TryParseField(line, StringView("part"), value))
            {
                info.Part = static_cast<Int32>(value);
            }
            UInt32 checksum = 0;
            if (TryParseHexField(line, StringView("pcrc32"), checksum))
            {
                info.HasPartCrc32 = true;
                info.PartCrc32 = checksum;
            }
            if (TryParseHexField(line, StringView("crc32"), checksum))
            {
                info.HasCrc32 = true;
                info.Crc32 = checksum;
            }
            (void)error;
            return true;
        }

        /// <summary>解码一行正文追加到输出。</summary>
        /// <param name="line">整行（不裁剪空白，空格也是有效负载）。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="decodedCount">累计解码字节数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool DecodeBodyLine(StringView line, Collections::List<Byte>& output,
                                   UInt64& decodedCount, String* error)
        {
            const SizeType lineLength = line.Length();
            for (SizeType index = 0; index < lineLength; ++index)
            {
                const unsigned char raw = static_cast<unsigned char>(line.Data()[index]);
                UInt32 value = raw;
                if (raw == static_cast<unsigned char>('='))
                {
                    if (index + 1 >= line.Length())
                    {
                        SetError(error, "转义字符后缺少字符");
                        return false;
                    }
                    value = static_cast<unsigned char>(line.Data()[++index]);
                    value = (value - 64u) & 0xFFu;
                }
                output.PushBack(static_cast<Byte>((value - 42u) & 0xFFu));
                ++decodedCount;
            }
            return true;
        }

        /// <summary>按 " key=数字" 解析十进制字段。</summary>
        /// <param name="line">整行。</param>
        /// <param name="key">字段名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>找到且格式合法返回 true。</returns>
        static bool TryParseField(StringView line, StringView key, UInt64& value)
        {
            StringView text;
            if (!FindField(line, key, text)) { return false; }
            return TryParseUnsigned(text, value);
        }

        /// <summary>按 " key=十六进制" 解析字段。</summary>
        /// <param name="line">整行。</param>
        /// <param name="key">字段名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>找到且格式合法返回 true。</returns>
        static bool TryParseHexField(StringView line, StringView key, UInt32& value)
        {
            StringView text;
            if (!FindField(line, key, text)) { return false; }
            return TryParseHex32(text, value);
        }

        /// <summary>定位 "key=" 之后的文本（要求键前为空格或行首）。</summary>
        /// <param name="line">整行。</param>
        /// <param name="key">字段名。</param>
        /// <param name="text">输出值文本（到下一个空格或行尾）。</param>
        /// <returns>找到返回 true。</returns>
        static bool FindField(StringView line, StringView key, StringView& text)
        {
            const SizeType keyLength = key.Length();
            for (SizeType start = 0; start + keyLength + 1 <= line.Length(); ++start)
            {
                if (start != 0 && line.Data()[start - 1] != ' ') { continue; }
                bool match = true;
                for (SizeType index = 0; index < keyLength; ++index)
                {
                    if (line.Data()[start + index] != key.Data()[index])
                    {
                        match = false;
                        break;
                    }
                }
                if (!match || line.Data()[start + keyLength] != '=') { continue; }
                const SizeType valueStart = start + keyLength + 1;
                SizeType valueEnd = valueStart;
                while (valueEnd < line.Length() && line.Data()[valueEnd] != ' ') { ++valueEnd; }
                text = StringView(line.Data() + valueStart, valueEnd - valueStart);
                return true;
            }
            return false;
        }

        /// <summary>取 "name=" 之后的整段剩余文本（允许含空格）。</summary>
        /// <param name="line">整行。</param>
        /// <param name="name">输出文本。</param>
        /// <returns>找到返回 true。</returns>
        static bool TryParseNameField(StringView line, StringView& name)
        {
            const StringView key("name");
            const SizeType keyLength = key.Length();
            for (SizeType start = 0; start + keyLength + 1 <= line.Length(); ++start)
            {
                if (start != 0 && line.Data()[start - 1] != ' ') { continue; }
                bool match = true;
                for (SizeType index = 0; index < keyLength; ++index)
                {
                    if (line.Data()[start + index] != key.Data()[index])
                    {
                        match = false;
                        break;
                    }
                }
                if (!match || line.Data()[start + keyLength] != '=') { continue; }
                const SizeType valueStart = start + keyLength + 1;
                name = StringView(line.Data() + valueStart, line.Length() - valueStart);
                return true;
            }
            return false;
        }

        /// <summary>解析十进制无符号整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParseUnsigned(StringView text, UInt64& value)
        {
            if (text.IsEmpty()) { return false; }
            UInt64 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c < '0' || c > '9') { return false; }
                result = result * 10u + static_cast<UInt64>(c - '0');
            }
            value = result;
            return true;
        }

        /// <summary>解析 1..8 位十六进制数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParseHex32(StringView text, UInt32& value)
        {
            if (text.IsEmpty() || text.Length() > 8) { return false; }
            UInt32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                UInt32 digit = 0;
                if (c >= '0' && c <= '9') { digit = static_cast<UInt32>(c - '0'); }
                else if (c >= 'a' && c <= 'f') { digit = static_cast<UInt32>(c - 'a' + 10); }
                else if (c >= 'A' && c <= 'F') { digit = static_cast<UInt32>(c - 'A' + 10); }
                else { return false; }
                result = (result << 4) | digit;
            }
            value = result;
            return true;
        }

        /// <summary>追加十进制无符号整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendUnsigned(String& text, UInt64 value)
        {
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0 && length < 24);
            while (length > 0)
            {
                text.PushBack(buffer[--length]);
            }
        }

        /// <summary>追加 8 位小写十六进制。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendHex32(String& text, UInt32 value)
        {
            static const char digits[] = "0123456789abcdef";
            for (Int32 shift = 28; shift >= 0; shift -= 4)
            {
                text.PushBack(digits[(value >> shift) & 0xFu]);
            }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_YENC_H
