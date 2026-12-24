// ============================================================================
//  ASL/Formats/Uuencode.h
//  uuencode / xxencode 的经典 6 位编码与 begin-base64 变体。
//
//    * 行首字符 = 本行原始字节数 + 32，随后每 3 字节编码为 4 个字符：
//      6 位值 + 32（因此字符落在 ' '..'`' 区间）；
//    * 文本结构：begin <八进制权限> <文件名> / 数据行 / ` / end；
//    * begin-base64 变体：数据为 Base64 行（60 列），以 "====" 结束；
//    * 解码容忍 begin 之前的无关文本；缺 begin/end、字符越界或截断返回 false
//      且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_UUENCODE_H
#define ASL_FORMATS_UUENCODE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Cryptography/Encoding.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>解码得到的 uuencode 文件信息。</summary>
    struct UuFileInfo
    {
        /// <summary>八进制权限（如 0644 = 420）。</summary>
        UInt32 Mode = 0;
        /// <summary>文件名。</summary>
        String FileName;
        /// <summary>是否 begin-base64 变体。</summary>
        bool Base64 = false;
    };

    /// <summary>uuencode 编码选项。</summary>
    struct UuEncodeOptions
    {
        /// <summary>权限位（默认 0644）。</summary>
        UInt32 Mode = 0x1A4u;
        /// <summary>文件名（默认 data）。</summary>
        String FileName = String("data");
        /// <summary>经典格式每行原始字节数，钳制到 [1, 45]；0 视为 45。</summary>
        SizeType LineBytes = 45;
        /// <summary>输出 begin-base64 变体。</summary>
        bool UseBase64 = false;
    };

    /// <summary>uuencode 编解码器。</summary>
    class Uuencode final
    {
    public:
        /// <summary>编码为 uuencode 文本。</summary>
        /// <param name="data">数据指针，可为空（此时长度应为 0）。</param>
        /// <param name="length">字节数。</param>
        /// <param name="options">编码选项。</param>
        /// <returns>文本；参数非法时返回空串。</returns>
        static String Encode(const void* data, SizeType length,
                             const UuEncodeOptions& options = UuEncodeOptions())
        {
            if (data == nullptr && length != 0) { return String(); }
            const Byte* bytes = static_cast<const Byte*>(data);
            String name = options.FileName.IsEmpty() ? String("data") : options.FileName;
            String text(options.UseBase64 ? "begin-base64 " : "begin ");
            AppendOctal(text, options.Mode & 0x1FFu);
            text.PushBack(' ');
            text.Append(name);
            text.PushBack('\n');

            if (options.UseBase64)
            {
                const String encoded = Cryptography::Base64::Encode(bytes, length);
                SizeType start = 0;
                while (start < encoded.Length())
                {
                    const SizeType count = encoded.Length() - start < 60
                                               ? encoded.Length() - start
                                               : 60;
                    text.Append(StringView(encoded.Data() + start, count));
                    text.PushBack('\n');
                    start += count;
                }
                text.Append("====\nend\n");
                return text;
            }

            SizeType lineBytes = options.LineBytes == 0 ? 45 : options.LineBytes;
            if (lineBytes > 45) { lineBytes = 45; }
            SizeType index = 0;
            while (index < length)
            {
                SizeType count = length - index < lineBytes ? length - index : lineBytes;
                text.PushBack(static_cast<char>(static_cast<UInt32>(count) + 32u));
                SizeType group = 0;
                while (group < count)
                {
                    const SizeType remaining = count - group;
                    const UInt32 b0 = static_cast<UInt32>(bytes[index + group]);
                    const UInt32 b1 = remaining > 1 ? static_cast<UInt32>(bytes[index + group + 1]) : 0u;
                    const UInt32 b2 = remaining > 2 ? static_cast<UInt32>(bytes[index + group + 2]) : 0u;
                    const UInt32 triple = (b0 << 16) | (b1 << 8) | b2;
                    text.PushBack(static_cast<char>(((triple >> 18) & 0x3Fu) + 32u));
                    text.PushBack(static_cast<char>(((triple >> 12) & 0x3Fu) + 32u));
                    text.PushBack(static_cast<char>(((triple >> 6) & 0x3Fu) + 32u));
                    text.PushBack(static_cast<char>((triple & 0x3Fu) + 32u));
                    group += 3;
                }
                text.PushBack('\n');
                index += count;
            }
            text.Append("`\nend\n");
            return text;
        }

        /// <summary>解码 uuencode 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解码结果；失败时保持不变。</param>
        /// <param name="info">可选输出文件信息。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Decode(StringView text, Collections::List<Byte>& output,
                           UuFileInfo* info = nullptr, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            UuFileInfo parsed;
            bool sawBegin = false;
            Collections::List<Byte> result;
            String base64Body;
            bool base64Done = false;
            bool classicDone = false;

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

                if (!sawBegin)
                {
                    if (line.StartsWith(StringView("begin-base64 ")))
                    {
                        if (!ParseHeader(line, 13, true, parsed, error)) { return false; }
                        sawBegin = true;
                    }
                    else if (line.StartsWith(StringView("begin ")))
                    {
                        if (!ParseHeader(line, 6, false, parsed, error)) { return false; }
                        sawBegin = true;
                    }
                }
                else if (parsed.Base64)
                {
                    if (base64Done)
                    {
                        // ===== 之后只认 end
                    }
                    else if (line == StringView("====") ||
                             line.StartsWith(StringView("====")))
                    {
                        base64Done = true;
                    }
                    else
                    {
                        base64Body.Append(line);
                    }
                }
                else
                {
                    if (line == StringView("end")) { break; }
                    if (classicDone) { /* 终止行之后的填充忽略 */ }
                    else if (!line.IsEmpty() &&
                             ((static_cast<UInt32>(static_cast<unsigned char>(line.Data()[0])) -
                               32u) & 0x3Fu) == 0u)
                    {
                        classicDone = true;   // "`" 终止行
                    }
                    else if (!DecodeClassicLine(line, result, error))
                    {
                        return false;
                    }
                }

                if (end >= text.Length()) { break; }
                index = end + 1;
            }

            if (!sawBegin)
            {
                SetError(error, "缺少 begin 行");
                return false;
            }
            if (parsed.Base64)
            {
                if (!base64Done)
                {
                    SetError(error, "缺少 ==== 结束行");
                    return false;
                }
                if (!Cryptography::Base64::Decode(base64Body.Data(), base64Body.Length(),
                                                  result))
                {
                    SetError(error, "Base64 数据非法");
                    return false;
                }
            }
            output = std::move(result);
            if (info != nullptr) { *info = std::move(parsed); }
            return true;
        }

        /// <summary>按八进制解析权限文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="mode">输出权限。</param>
        /// <returns>合法返回 true。</returns>
        static bool TryParseMode(StringView text, UInt32& mode) noexcept
        {
            if (text.IsEmpty() || text.Length() > 8) { return false; }
            UInt32 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c < '0' || c > '7') { return false; }
                value = (value << 3) | static_cast<UInt32>(c - '0');
            }
            mode = value;
            return true;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>解析 begin / begin-base64 行。</summary>
        /// <param name="line">整行。</param>
        /// <param name="prefixLength">前缀长度。</param>
        /// <param name="isBase64">是否 base64 变体。</param>
        /// <param name="info">输出信息。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseHeader(StringView line, SizeType prefixLength, bool isBase64,
                                UuFileInfo& info, String* error)
        {
            const StringView rest = line.SubString(prefixLength);
            SizeType space = rest.IndexOf(' ');
            if (space == InvalidIndex) { space = rest.Length(); }
            const StringView modeText = StringView(rest.Data(), space);
            UInt32 mode = 0;
            if (!TryParseMode(modeText, mode))
            {
                SetError(error, "begin 行的权限非法");
                return false;
            }
            info.Mode = mode;
            info.Base64 = isBase64;
            if (space < rest.Length())
            {
                const StringView nameView = rest.SubString(space + 1).Trim();
                info.FileName = String(nameView);
            }
            return true;
        }

        /// <summary>解码一行经典 uuencode 数据。</summary>
        /// <param name="line">整行。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true（终止行也返回 true）。</returns>
        static bool DecodeClassicLine(StringView line, Collections::List<Byte>& output,
                                      String* error)
        {
            if (line.IsEmpty()) { return true; }
            const UInt32 count = (static_cast<UInt32>(
                                     static_cast<unsigned char>(line.Data()[0])) -
                                  32u) & 0x3Fu;
            if (count == 0) { return true; }   // "`" 终止行
            SizeType emitted = 0;
            SizeType index = 1;
            while (emitted < count)
            {
                if (index + 4 > line.Length())
                {
                    SetError(error, "数据行被截断");
                    return false;
                }
                UInt32 values[4] = {0, 0, 0, 0};
                for (SizeType slot = 0; slot < 4; ++slot)
                {
                    const unsigned char raw =
                        static_cast<unsigned char>(line.Data()[index + slot]);
                    if (raw < 32 || raw > 96)
                    {
                        SetError(error, "数据行含非法字符");
                        return false;
                    }
                    values[slot] = static_cast<UInt32>(raw) - 32u;
                }
                const UInt32 triple = (values[0] << 18) | (values[1] << 12) |
                                      (values[2] << 6) | values[3];
                for (SizeType byte = 0; byte < 3 && emitted < count; ++byte)
                {
                    output.PushBack(static_cast<Byte>((triple >> (16 - byte * 8)) & 0xFFu));
                    ++emitted;
                }
                index += 4;
            }
            return true;
        }

        /// <summary>追加三位八进制权限。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">权限值（低 9 位有效）。</param>
        static void AppendOctal(String& text, UInt32 value)
        {
            const UInt32 digits = value & 0x1FFu;
            text.PushBack(static_cast<char>('0' + ((digits >> 6) & 7u)));
            text.PushBack(static_cast<char>('0' + ((digits >> 3) & 7u)));
            text.PushBack(static_cast<char>('0' + (digits & 7u)));
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_UUENCODE_H
