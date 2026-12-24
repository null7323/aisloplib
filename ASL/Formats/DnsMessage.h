#pragma once

// ============================================================================
//  ASL/Formats/DnsMessage.h
//  DNS 线格式报文（RFC 1035）读写，含名称压缩指针与常见 RR 类型
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法报文返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>DNS 问题记录。</summary>
    struct DnsWireQuestion
    {
        /// <summary>点分域名。</summary>
        String Name;
        /// <summary>请求类型（1=A，28=AAAA，2=NS，5=CNAME，15=MX，16=TXT）。</summary>
        UInt16 Type = 1;
        /// <summary>请求类别（通常 1=IN）。</summary>
        UInt16 Class = 1;
    };

    /// <summary>DNS 资源记录。</summary>
    struct DnsWireRecord
    {
        /// <summary>点分域名。</summary>
        String Name;
        /// <summary>记录类型。</summary>
        UInt16 Type = 1;
        /// <summary>记录类别。</summary>
        UInt16 Class = 1;
        /// <summary>生存时间（秒）。</summary>
        UInt32 Ttl = 0;
        /// <summary>记录数据的文本表示。</summary>
        String Data;
    };

    /// <summary>DNS 报文。</summary>
    struct DnsMessageDocument
    {
        /// <summary>事务标识。</summary>
        UInt16 Id = 0;
        /// <summary>2 字节标志位。</summary>
        UInt16 Flags = 0x0100;
        /// <summary>问题列表。</summary>
        Collections::List<DnsWireQuestion> Questions;
        /// <summary>答案列表。</summary>
        Collections::List<DnsWireRecord> Answers;
    };

    /// <summary>DNS 线格式编解码器。</summary>
    class DnsWireFormat final
    {
    public:
        /// <summary>解析 DNS 报文；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, DnsMessageDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 12) { return Fail(error, "truncated DNS header"); }
            DnsMessageDocument message;
            message.Id = ReadBE16(input, 0);
            message.Flags = ReadBE16(input, 2);
            const UInt16 qdCount = ReadBE16(input, 4);
            const UInt16 anCount = ReadBE16(input, 6);
            SizeType pos = 12;
            for (UInt16 i = 0; i < qdCount; ++i)
            {
                DnsWireQuestion question;
                if (!ReadName(input, pos, question.Name, error)) { return false; }
                if (pos + 4 > input.Length()) { return Fail(error, "truncated question"); }
                question.Type = ReadBE16(input, pos);
                question.Class = ReadBE16(input, pos + 2);
                pos += 4;
                message.Questions.PushBack(std::move(question));
            }
            for (UInt16 i = 0; i < anCount; ++i)
            {
                DnsWireRecord record;
                if (!ReadName(input, pos, record.Name, error)) { return false; }
                if (pos + 10 > input.Length()) { return Fail(error, "truncated record"); }
                record.Type = ReadBE16(input, pos);
                record.Class = ReadBE16(input, pos + 2);
                record.Ttl = ReadBE32(input, pos + 4);
                const UInt16 rdLength = ReadBE16(input, pos + 8);
                pos += 10;
                if (rdLength > input.Length() - pos)
                {
                    return Fail(error, "truncated RDATA");
                }
                const SizeType rdataOffset = pos;
                const StringView rdata = input.SubView(pos, rdLength);
                pos += rdLength;
                if (!ReadRData(input, rdataOffset, rdata, record.Type, record.Data, error))
                {
                    return false;
                }
                message.Answers.PushBack(std::move(record));
            }
            output = std::move(message);
            return true;
        }

        /// <summary>写出未压缩的 DNS 报文；非法报文返回空串。</summary>
        [[nodiscard]] static String Write(const DnsMessageDocument& message)
        {
            String output;
            AppendBE16(output, message.Id);
            AppendBE16(output, message.Flags);
            AppendBE16(output, static_cast<UInt16>(message.Questions.Count()));
            AppendBE16(output, static_cast<UInt16>(message.Answers.Count()));
            AppendBE16(output, 0);
            AppendBE16(output, 0);
            for (SizeType i = 0; i < message.Questions.Count(); ++i)
            {
                if (!WriteName(message.Questions[i].Name, output)) { return String(); }
                AppendBE16(output, message.Questions[i].Type);
                AppendBE16(output, message.Questions[i].Class);
            }
            for (SizeType i = 0; i < message.Answers.Count(); ++i)
            {
                const DnsWireRecord& record = message.Answers[i];
                if (!WriteName(record.Name, output)) { return String(); }
                AppendBE16(output, record.Type);
                AppendBE16(output, record.Class);
                AppendBE32(output, record.Ttl);
                String rdata;
                if (!WriteRData(record.Type, record.Data, rdata)) { return String(); }
                AppendBE16(output, static_cast<UInt16>(rdata.Length()));
                output.Append(rdata);
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt16 ReadBE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset])) << 8) |
                static_cast<unsigned char>(input[offset + 1]));
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        static void AppendBE16(String& output, UInt16 value)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        static void AppendBE32(String& output, UInt32 value)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }

        [[nodiscard]] static bool ReadName(StringView input, SizeType& pos,
                                           String& output, String* error)
        {
            return ReadNameCore(input, pos, input.Length(), output, error);
        }

        [[nodiscard]] static bool ReadNameCore(StringView input, SizeType& pos,
                                               SizeType end, String& output,
                                               String* error)
        {
            String name;
            SizeType cursor = pos;
            SizeType jumped = 0;
            bool advanced = false;
            for (;;)
            {
                if (cursor >= end) { return Fail(error, "truncated name"); }
                if (++jumped > 128) { return Fail(error, "name pointer loop"); }
                const UInt8 length = static_cast<UInt8>(input[cursor]);
                if (length == 0)
                {
                    if (!advanced) { pos = cursor + 1; }
                    break;
                }
                if ((length & 0xC0u) == 0xC0u)
                {
                    if (cursor + 1 >= input.Length())
                    {
                        return Fail(error, "truncated pointer");
                    }
                    const UInt16 pointer = static_cast<UInt16>(
                        ((length & 0x3Fu) << 8) | static_cast<UInt8>(input[cursor + 1]));
                    if (pointer >= input.Length()) { return Fail(error, "invalid pointer"); }
                    if (!advanced) { pos = cursor + 2; advanced = true; }
                    cursor = pointer;
                    end = input.Length();
                    continue;
                }
                if ((length & 0xC0u) != 0) { return Fail(error, "invalid label length"); }
                if (cursor + 1 + length > end)
                {
                    return Fail(error, "truncated label");
                }
                if (!name.IsEmpty()) { name.PushBack('.'); }
                name.Append(StringView(input.Data() + cursor + 1, length));
                cursor += 1 + length;
                if (!advanced) { pos = cursor; }
            }
            output = std::move(name);
            return true;
        }

        [[nodiscard]] static bool WriteName(StringView name, String& output)
        {
            if (name.IsEmpty() || name.Length() > 253) { return false; }
            SizeType start = 0;
            for (;;)
            {
                const SizeType dot = name.IndexOf('.', start);
                const StringView label = dot == InvalidIndex
                    ? name.SubView(start) : name.SubView(start, dot - start);
                if (label.IsEmpty() || label.Length() > 63) { return false; }
                output.PushBack(static_cast<char>(label.Length()));
                output.Append(String(label));
                if (dot == InvalidIndex) { break; }
                start = dot + 1;
            }
            output.PushBack('\0');
            return true;
        }

        [[nodiscard]] static bool ReadRData(StringView full, SizeType rdataOffset,
                                            StringView rdata, UInt16 type,
                                            String& output, String* error)
        {
            switch (type)
            {
            case 1:
                if (rdata.Length() != 4) { return Fail(error, "invalid A record"); }
                output = String(std::to_string(static_cast<unsigned char>(rdata[0])).c_str()) +
                         String(".") +
                         String(std::to_string(static_cast<unsigned char>(rdata[1])).c_str()) +
                         String(".") +
                         String(std::to_string(static_cast<unsigned char>(rdata[2])).c_str()) +
                         String(".") +
                         String(std::to_string(static_cast<unsigned char>(rdata[3])).c_str());
                return true;
            case 28:
            {
                if (rdata.Length() != 16) { return Fail(error, "invalid AAAA record"); }
                static const char* digits = "0123456789abcdef";
                String text;
                for (SizeType i = 0; i < 16; i += 2)
                {
                    if (i > 0) { text.PushBack(':'); }
                    const unsigned char hi = static_cast<unsigned char>(rdata[i]);
                    const unsigned char lo = static_cast<unsigned char>(rdata[i + 1]);
                    text.PushBack(digits[hi >> 4]);
                    text.PushBack(digits[hi & 0x0Fu]);
                    text.PushBack(digits[lo >> 4]);
                    text.PushBack(digits[lo & 0x0Fu]);
                }
                output = std::move(text);
                return true;
            }
            case 2: case 5: case 12:
            {
                SizeType pos = rdataOffset;
                return ReadNameCore(full, pos, rdataOffset + rdata.Length(),
                                    output, error);
            }
            case 15:
            {
                if (rdata.Length() < 3) { return Fail(error, "invalid MX record"); }
                SizeType pos = rdataOffset + 2;
                String target;
                if (!ReadNameCore(full, pos, rdataOffset + rdata.Length(),
                                  target, error))
                {
                    return false;
                }
                const UInt16 pref = ReadBE16(rdata, 0);
                output = String(std::to_string(pref).c_str()) + String(" ") + target;
                return true;
            }
            case 16:
            {
                SizeType pos = 0;
                String text;
                const SizeType rdataLength = rdata.Length();
                while (pos < rdataLength)
                {
                    const UInt8 len = static_cast<UInt8>(rdata[pos++]);
                    if (len > rdata.Length() - pos) { return Fail(error, "truncated TXT"); }
                    if (!text.IsEmpty()) { text.PushBack(' '); }
                    text.Append(String(rdata.SubView(pos, len)));
                    pos += len;
                }
                output = std::move(text);
                return true;
            }
            default:
                output = String();
                return true;
            }
        }

        [[nodiscard]] static bool WriteRData(UInt16 type, StringView data, String& output)
        {
            switch (type)
            {
            case 1:
            {
                Int32 parts[4];
                SizeType start = 0;
                for (int i = 0; i < 4; ++i)
                {
                    const SizeType dot = data.IndexOf('.', start);
                    const StringView token = dot == InvalidIndex
                        ? data.SubView(start) : data.SubView(start, dot - start);
                    if (!ParseByte(token, parts[i])) { return false; }
                    output.PushBack(static_cast<char>(parts[i]));
                    if (dot == InvalidIndex) { return i == 3; }
                    start = dot + 1;
                }
                return false;
            }
            case 2: case 5: case 12:
                return WriteName(data, output);
            case 15:
            {
                const SizeType space = data.IndexOf(' ');
                if (space == InvalidIndex) { return false; }
                Int32 pref = 0;
                if (!ParseInt(data.SubView(0, space), pref) || pref < 0 || pref > 65535)
                {
                    return false;
                }
                AppendBE16(output, static_cast<UInt16>(pref));
                return WriteName(data.SubView(space + 1), output);
            }
            case 16:
            {
                if (data.IsEmpty() || data.Length() > 255) { return false; }
                output.PushBack(static_cast<char>(data.Length()));
                output.Append(String(data));
                return true;
            }
            case 28:
                return false;
            default:
                return data.IsEmpty();
            }
        }

        [[nodiscard]] static bool ParseByte(StringView token, Int32& value)
        {
            if (!ParseInt(token, value) || value < 0 || value > 255) { return false; }
            return true;
        }

        [[nodiscard]] static bool ParseInt(StringView token, Int32& value)
        {
            if (token.IsEmpty()) { return false; }
            Int32 result = 0;
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                if (token[i] < '0' || token[i] > '9') { return false; }
                result = result * 10 + (token[i] - '0');
                if (result > 100000000) { return false; }
            }
            value = result;
            return true;
        }
    };
}  // namespace ASL::Formats
