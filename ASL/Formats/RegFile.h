#pragma once

// ============================================================================
//  ASL/Formats/RegFile.h
//  Windows 注册表导出（.reg，REGEDIT4 / Version 5.00）读写
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>注册表值类型。</summary>
    enum class RegValueType
    {
        /// <summary>REG_SZ 字符串。</summary>
        String,
        /// <summary>REG_DWORD 32 位整数。</summary>
        Dword,
        /// <summary>REG_QWORD 64 位整数。</summary>
        Qword,
        /// <summary>REG_BINARY 十六进制字节序列。</summary>
        Binary
    };

    /// <summary>注册表键值。</summary>
    struct RegValue
    {
        /// <summary>值名称（空串表示默认值 @）。</summary>
        String Name;
        /// <summary>值类型。</summary>
        RegValueType Type = RegValueType::String;
        /// <summary>字符串值。</summary>
        String Text;
        /// <summary>DWORD/QWORD 数值。</summary>
        UInt64 Number = 0;
        /// <summary>逗号分隔的十六进制字节文本。</summary>
        String HexBytes;
    };

    /// <summary>注册表键段。</summary>
    struct RegKey
    {
        /// <summary>完整键路径（例如 HKEY_CURRENT_USER\Software\Demo）。</summary>
        String Path;
        /// <summary>键值列表。</summary>
        Collections::List<RegValue> Values;
    };

    /// <summary>注册表导出文档。</summary>
    struct RegDocument
    {
        /// <summary>文件版本头（REGEDIT4 或 Windows Registry Editor Version 5.00）。</summary>
        String Header = String("Windows Registry Editor Version 5.00");
        /// <summary>键段列表。</summary>
        Collections::List<RegKey> Keys;
    };

    /// <summary>Windows .reg 文件编解码器。</summary>
    class RegFile final
    {
    public:
        /// <summary>解析 .reg 文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, RegDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SizeType start = 0;
            if (input.StartsWith(StringView("\xef\xbb\xbf"))) { start = 3; }
            RegDocument document;
            bool sawHeader = false;
            RegKey* current = nullptr;
            const SizeType inputLength = input.Length();
            while (start < inputLength)
            {
                SizeType end = start;
                while (end < input.Length() && input[end] != '\n') { ++end; }
                StringView line(input.Data() + start, end - start);
                if (!line.IsEmpty() && line[line.Length() - 1] == '\r')
                {
                    line = line.SubView(0, line.Length() - 1);
                }
                start = end < input.Length() ? end + 1 : input.Length();
                line = line.Trim();
                if (line.IsEmpty() || line.StartsWith(StringView(";")))
                {
                    continue;
                }
                if (!sawHeader)
                {
                    if (!line.Equals(StringView("REGEDIT4")) &&
                        !line.Equals(StringView("Windows Registry Editor Version 5.00")))
                    {
                        return Fail(error, "invalid registry header");
                    }
                    document.Header = String(line);
                    sawHeader = true;
                    continue;
                }
                if (line[0] == '[')
                {
                    if (line[line.Length() - 1] != ']')
                    {
                        return Fail(error, "unclosed key section");
                    }
                    StringView path = line.SubView(1, line.Length() - 2).Trim();
                    if (path.IsEmpty() || !ValidKeyPath(path))
                    {
                        return Fail(error, "invalid key path");
                    }
                    RegKey key;
                    key.Path = String(path);
                    document.Keys.PushBack(std::move(key));
                    current = &document.Keys[document.Keys.Count() - 1];
                    continue;
                }
                if (current == nullptr) { return Fail(error, "value outside key"); }
                SizeType cut = 0;
                bool inQuotes = false;
                bool escaped = false;
                while (cut < line.Length())
                {
                    const char ch = line[cut];
                    if (escaped) { escaped = false; }
                    else if (ch == '\\' && inQuotes) { escaped = true; }
                    else if (ch == '"') { inQuotes = !inQuotes; }
                    else if (ch == '=' && !inQuotes) { break; }
                    ++cut;
                }
                if (cut == 0 || cut >= line.Length())
                {
                    return Fail(error, "missing value assignment");
                }
                RegValue value;
                if (!ParseName(line.SubView(0, cut), value.Name))
                {
                    return Fail(error, "invalid value name");
                }
                StringView rhs = line.SubView(cut + 1).Trim();
                String rhsText;
                if (rhs.StartsWith(StringView("hex:")) && rhs.EndsWith(StringView("\\")))
                {
                    rhsText = String(rhs.SubView(0, rhs.Length() - 1));
                    if (!ReadContinuations(input, start, rhsText))
                    {
                        return Fail(error, "truncated continuation");
                    }
                }
                else
                {
                    rhsText = String(rhs);
                }
                if (!ParseValue(StringView(rhsText), value))
                {
                    return Fail(error, "invalid value data");
                }
                current->Values.PushBack(std::move(value));
            }
            if (!sawHeader) { return Fail(error, "missing registry header"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出规范 .reg 文本；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const RegDocument& document)
        {
            if (document.Header != String("REGEDIT4") &&
                document.Header != String("Windows Registry Editor Version 5.00"))
            {
                return String();
            }
            String output = document.Header + String("\r\n\r\n");
            for (SizeType i = 0; i < document.Keys.Count(); ++i)
            {
                const RegKey& key = document.Keys[i];
                if (!ValidKeyPath(StringView(key.Path))) { return String(); }
                output.Append(String("[") + key.Path + String("]\r\n"));
                for (SizeType j = 0; j < key.Values.Count(); ++j)
                {
                    const RegValue& value = key.Values[j];
                    if (value.Name.Contains(StringView("\"")) ||
                        value.Name.Contains(StringView("\r")) ||
                        value.Name.Contains(StringView("\n")))
                    {
                        return String();
                    }
                    if (value.Name.IsEmpty()) { output.Append(String("@=")); }
                    else { output.Append(String("\"") + value.Name + String("\"=")); }
                    switch (value.Type)
                    {
                    case RegValueType::String:
                        output.Append(String("\"") + EscapeString(value.Text) + String("\"\r\n"));
                        break;
                    case RegValueType::Dword:
                        if (value.Number > 0xFFFFFFFFULL) { return String(); }
                        output.Append(String("dword:") + Hex(value.Number, 8) + String("\r\n"));
                        break;
                    case RegValueType::Qword:
                    {
                        String bytes;
                        for (int i = 0; i < 8; ++i)
                        {
                            if (i > 0) { bytes.PushBack(','); }
                            bytes.Append(Hex((value.Number >> (i * 8)) & 0xFFu, 2));
                        }
                        output.Append(String("hex(b):") + bytes + String("\r\n"));
                        break;
                    }
                    case RegValueType::Binary:
                        output.Append(String("hex:") + value.HexBytes + String("\r\n"));
                        break;
                    default:
                        return String();
                    }
                }
                output.Append(String("\r\n"));
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ValidKeyPath(StringView path)
        {
            if (path.Length() < 4 || path[0] != 'H' || path[1] != 'K' ||
                path[2] != 'E' || path[3] != 'Y')
            {
                return false;
            }
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                const char ch = path[i];
                if (ch == '[' || ch == ']' || ch == '\r' || ch == '\n')
                {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] static bool ParseName(StringView text, String& output)
        {
            if (text.Equals(StringView("@"))) { output = String(); return true; }
            if (text.Length() < 2 || text[0] != '"' || text[text.Length() - 1] != '"')
            {
                return false;
            }
            return UnescapeString(text.SubView(1, text.Length() - 2), output);
        }

        [[nodiscard]] static bool ParseValue(StringView text, RegValue& value)
        {
            if (text.StartsWith(StringView("dword:")))
            {
                value.Type = RegValueType::Dword;
                return ParseHexNumber(text.SubView(6), value.Number);
            }
            if (text.StartsWith(StringView("hex(b):")))
            {
                value.Type = RegValueType::Qword;
                return ParseQwordHex(text.SubView(7), value.Number);
            }
            if (text.StartsWith(StringView("hex:")))
            {
                value.Type = RegValueType::Binary;
                return ParseHex(text.SubView(4), value.HexBytes);
            }
            if (text.Length() >= 2 && text[0] == '"' && text[text.Length() - 1] == '"')
            {
                value.Type = RegValueType::String;
                return UnescapeString(text.SubView(1, text.Length() - 2), value.Text);
            }
            return false;
        }

        [[nodiscard]] static bool ParseHexNumber(StringView text, UInt64& output)
        {
            if (text.IsEmpty() || text.Length() > 16) { return false; }
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const int digit = HexDigit(text[i]);
                if (digit < 0) { return false; }
                value = (value << 4) | static_cast<UInt64>(digit);
            }
            output = value;
            return true;
        }

        [[nodiscard]] static bool ParseQwordHex(StringView text, UInt64& output)
        {
            SizeType start = 0;
            UInt64 result = 0;
            SizeType count = 0;
            while (start <= text.Length())
            {
                const SizeType comma = text.IndexOf(',', start);
                StringView token = comma == InvalidIndex
                    ? text.SubView(start) : text.SubView(start, comma - start);
                token = token.Trim();
                if (token.Length() != 2 || HexDigit(token[0]) < 0 ||
                    HexDigit(token[1]) < 0 || count >= 8)
                {
                    return false;
                }
                const UInt64 byte = static_cast<UInt64>(
                    (HexDigit(token[0]) << 4) | HexDigit(token[1]));
                result |= byte << (count * 8);
                ++count;
                if (comma == InvalidIndex) { break; }
                start = comma + 1;
            }
            if (count != 8) { return false; }
            output = result;
            return true;
        }

        [[nodiscard]] static bool ParseHex(StringView text, String& output)
        {
            if (text.IsEmpty()) { return false; }
            SizeType start = 0;
            String normalized;
            while (start <= text.Length())
            {
                const SizeType comma = text.IndexOf(',', start);
                StringView token = comma == InvalidIndex
                    ? text.SubView(start) : text.SubView(start, comma - start);
                token = token.Trim();
                if (token.Length() != 2 || HexDigit(token[0]) < 0 || HexDigit(token[1]) < 0)
                {
                    return false;
                }
                if (!normalized.IsEmpty()) { normalized.PushBack(','); }
                normalized.Append(String(token));
                if (comma == InvalidIndex) { break; }
                start = comma + 1;
            }
            output = std::move(normalized);
            return true;
        }

        [[nodiscard]] static bool ReadContinuations(StringView input, SizeType& offset,
                                                    String& combined)
        {
            const SizeType inputLength = input.Length();
            while (offset < inputLength)
            {
                SizeType end = offset;
                while (end < input.Length() && input[end] != '\n') { ++end; }
                StringView line(input.Data() + offset, end - offset);
                if (!line.IsEmpty() && line[line.Length() - 1] == '\r')
                {
                    line = line.SubView(0, line.Length() - 1);
                }
                offset = end < input.Length() ? end + 1 : input.Length();
                line = line.Trim();
                if (line.IsEmpty()) { break; }
                const bool more = line.EndsWith(StringView("\\"));
                combined.Append(String(more ? line.SubView(0, line.Length() - 1) : line));
                if (!more) { break; }
            }
            return true;
        }

        [[nodiscard]] static int HexDigit(char ch)
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return 10 + (ch - 'a'); }
            if (ch >= 'A' && ch <= 'F') { return 10 + (ch - 'A'); }
            return -1;
        }

        [[nodiscard]] static String Hex(UInt64 value, SizeType digits)
        {
            static const char* chars = "0123456789abcdef";
            String output;
            for (SizeType shift = (digits - 1) * 4; ; shift -= 4)
            {
                output.PushBack(chars[(value >> shift) & 0x0Fu]);
                if (shift == 0) { break; }
            }
            return output;
        }

        [[nodiscard]] static bool UnescapeString(StringView text, String& output)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\\')
                {
                    if (i + 1 >= text.Length()) { return false; }
                    result.PushBack(text[++i]);
                }
                else
                {
                    result.PushBack(text[i]);
                }
            }
            output = std::move(result);
            return true;
        }

        [[nodiscard]] static String EscapeString(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\\' || text[i] == '"') { result.PushBack('\\'); }
                result.PushBack(text[i]);
            }
            return result;
        }
    };
}  // namespace ASL::Formats
