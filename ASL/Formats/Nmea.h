// ============================================================================
//  ASL/Formats/Nmea.h
//  NMEA 0183 语句读写
//
//    * 解析 $TALKERxx,field,...*HH 语句，校验 XOR 校验和；
//    * 保留空字段并拆分字段文本，写出时重新计算校验和；
//    * 支持一次解析多行，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_NMEA_H
#define ASL_FORMATS_NMEA_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>单条 NMEA 0183 语句。</summary>
    struct NmeaSentence final
    {
        /// <summary>-talker 标识（如 GP/GL/GN）。</summary>
        String Talker;
        /// <summary>语句类型（如 GGA/RMC）。</summary>
        String Type;
        /// <summary>逗号分隔字段；不包含 talker 与类型。</summary>
        Collections::List<String> Fields;
        /// <summary>原句校验和（0-255）。</summary>
        UInt8 Checksum = 0;
    };

    /// <summary>NMEA 语句解析与写出。</summary>
    class Nmea final
    {
    public:
        /// <summary>解析单行 NMEA 语句。</summary>
        /// <param name="line">输入行（可含首尾空白）。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseLine(StringView line, NmeaSentence& output,
                                            String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const StringView text = line.Trim();
            if (text.IsEmpty() || text[0] != '$')
            {
                return Fail(error, "missing $ prefix");
            }
            const SizeType star = text.LastIndexOf('*');
            if (star == InvalidIndex || star + 3 != text.Length())
            {
                return Fail(error, "invalid checksum field");
            }
            UInt8 declared = 0;
            if (!ParseHexByte(StringView(text.Data() + star + 1, 2), declared))
            {
                return Fail(error, "invalid checksum hex");
            }
            const StringView body(text.Data() + 1, star - 1);
            if (body.Length() < 5)
            {
                return Fail(error, "sentence too short");
            }
            UInt8 computed = 0;
            for (SizeType i = 0; i < body.Length(); ++i)
            {
                computed ^= static_cast<UInt8>(body[i]);
            }
            const StringView header(body.Data(), 5);
            for (SizeType i = 0; i < 5; ++i)
            {
                const char ch = header[i];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')))
                {
                    return Fail(error, "invalid header");
                }
            }
            if (declared != computed)
            {
                return Fail(error, "checksum mismatch");
            }
            NmeaSentence sentence;
            sentence.Talker = String(header.Data(), 2);
            sentence.Type = String(header.Data() + 2, 3);
            sentence.Checksum = computed;
            SizeType start = 6;
            while (start <= body.Length())
            {
                const SizeType comma = body.IndexOf(',', start);
                if (comma == InvalidIndex)
                {
                    if (start < body.Length())
                    {
                        sentence.Fields.PushBack(String(body.Data() + start, body.Length() - start));
                    }
                    break;
                }
                sentence.Fields.PushBack(String(body.Data() + start, comma - start));
                start = comma + 1;
            }
            if (body.EndsWith(StringView(",")))
            {
                sentence.Fields.PushBack(String());
            }
            output = std::move(sentence);
            return true;
        }

        /// <summary>解析多行 NMEA 文本；空行与非 $ 开头的行忽略。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">语句列表（成功时写入。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Collections::List<NmeaSentence>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<NmeaSentence> sentences;
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                const StringView line(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n')
                {
                    start = end + 2;
                }
                else if (end < text.Length())
                {
                    start = end + 1;
                }
                else
                {
                    start = text.Length() + 1;
                }
                const StringView trimmed = line.Trim();
                if (trimmed.IsEmpty() || trimmed[0] != '$') { continue; }
                NmeaSentence sentence;
                if (!ParseLine(trimmed, sentence, error)) { return false; }
                sentences.PushBack(std::move(sentence));
            }
            output = std::move(sentences);
            return true;
        }

        /// <summary>写出单条 NMEA 语句（不含行尾）。</summary>
        /// <param name="sentence">语句。</param>
        /// <returns>NMEA 文本；头部非法时返回空串。</returns>
        [[nodiscard]] static String Write(const NmeaSentence& sentence)
        {
            if (sentence.Talker.Length() != 2 || sentence.Type.Length() != 3) { return String(); }
            String body;
            body.PushBack('$');
            body.Append(sentence.Talker);
            body.Append(sentence.Type);
            for (const String& field : sentence.Fields)
            {
                body.PushBack(',');
                body.Append(field);
            }
            UInt8 checksum = 0;
            for (SizeType i = 1; i < body.Length(); ++i)
            {
                checksum ^= static_cast<UInt8>(body[i]);
            }
            body.PushBack('*');
            AppendHexByte(body, checksum);
            return body;
        }

        /// <summary>写出多条 NMEA 语句，每行以 CRLF 结束。</summary>
        /// <param name="sentences">语句列表。</param>
        /// <returns>NMEA 文本；任一句非法时返回空串。</returns>
        [[nodiscard]] static String WriteAll(const Collections::List<NmeaSentence>& sentences)
        {
            String output;
            for (const NmeaSentence& sentence : sentences)
            {
                const String line = Write(sentence);
                if (line.IsEmpty()) { return String(); }
                output.Append(line);
                output.Append(String("\r\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static int HexValue(char ch)
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            return -1;
        }

        [[nodiscard]] static bool ParseHexByte(StringView text, UInt8& output)
        {
            if (text.Length() != 2) { return false; }
            const int high = HexValue(text[0]);
            const int low = HexValue(text[1]);
            if (high < 0 || low < 0) { return false; }
            output = static_cast<UInt8>((high << 4) | low);
            return true;
        }

        static void AppendHexByte(String& output, UInt8 value)
        {
            const char digits[] = "0123456789ABCDEF";
            output.PushBack(digits[(value >> 4) & 0x0Fu]);
            output.PushBack(digits[value & 0x0Fu]);
        }
    };
}  // namespace ASL::Formats
#endif
