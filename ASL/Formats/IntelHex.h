// ============================================================================
//  ASL/Formats/IntelHex.h
//  Intel HEX 文件读写
//
//    * 记录格式 :LLAAAATTDD...CC，校验和为所有字节和的二进制补码；
//    * 解析校验十六进制字符、长度、校验和与 EOF 记录（必须为最后一条）；
//    * 写出统一大写并自动计算校验和；失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_INTELHEX_H
#define ASL_FORMATS_INTELHEX_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>一条 Intel HEX 记录。</summary>
    struct IntelHexRecord final
    {
        /// <summary>数据字节数（0..255）。</summary>
        Byte Count = 0;
        /// <summary>16 位偏移地址。</summary>
        UInt16 Address = 0;
        /// <summary>记录类型（0 数据、1 EOF、2/3/4/5 扩展地址）。</summary>
        Byte Type = 0;
        /// <summary>负载字节。</summary>
        Collections::List<Byte> Data;
    };

    /// <summary>Intel HEX 读写器。</summary>
    class IntelHex final
    {
    public:
        /// <summary>计算记录校验和。</summary>
        /// <param name="count">数据字节数。</param>
        /// <param name="address">地址。</param>
        /// <param name="type">记录类型。</param>
        /// <param name="data">数据指针（可为空）。</param>
        /// <returns>校验和字节。</returns>
        [[nodiscard]] static Byte Checksum(Byte count, UInt16 address, Byte type,
                                           const Byte* data)
        {
            unsigned int sum = count + (address >> 8) + (address & 0xFF) + type;
            for (SizeType index = 0; index < count && data != nullptr; ++index)
            {
                sum += data[index];
            }
            return static_cast<Byte>((~sum + 1u) & 0xFF);
        }

        /// <summary>解析 Intel HEX 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">记录列表（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Collections::List<IntelHexRecord>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<IntelHexRecord> records;
            SizeType start = 0;
            bool sawEof = false;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { start = end + 2; }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length(); }
                bool blank = true;
                for (SizeType i = 0; i < line.Length(); ++i)
                {
                    if (line[i] != ' ' && line[i] != '\t') { blank = false; break; }
                }
                if (blank) { continue; }
                if (sawEof) { return Fail(error, "record after EOF"); }
                if (line[0] != ':' || (line.Length() - 1) % 2 != 0)
                {
                    return Fail(error, "invalid record prefix or odd length");
                }
                const SizeType byteCount = (line.Length() - 1) / 2;
                if (byteCount < 5) { return Fail(error, "record too short"); }
                Collections::List<Byte> raw;
                for (SizeType i = 0; i < byteCount; ++i)
                {
                    int high = HexDigit(line[1 + i * 2]);
                    int low = HexDigit(line[2 + i * 2]);
                    if (high < 0 || low < 0) { return Fail(error, "invalid hex digit"); }
                    raw.PushBack(static_cast<Byte>((high << 4) | low));
                }
                if (byteCount != static_cast<SizeType>(raw[0]) + 5u)
                {
                    return Fail(error, "record length mismatch");
                }
                unsigned int sum = 0;
                for (SizeType i = 0; i < raw.Count(); ++i) { sum += raw[i]; }
                if ((sum & 0xFF) != 0) { return Fail(error, "checksum mismatch"); }
                IntelHexRecord record;
                record.Count = raw[0];
                record.Address = static_cast<UInt16>((static_cast<UInt16>(raw[1]) << 8) | raw[2]);
                record.Type = raw[3];
                for (SizeType i = 0; i < record.Count; ++i) { record.Data.PushBack(raw[4 + i]); }
                if (record.Type == 1)
                {
                    if (record.Count != 0 || record.Address != 0)
                    {
                        return Fail(error, "invalid EOF record");
                    }
                    sawEof = true;
                }
                records.PushBack(std::move(record));
            }
            if (!sawEof) { return Fail(error, "missing EOF record"); }
            output = std::move(records);
            return true;
        }

        /// <summary>写出 Intel HEX 文本。</summary>
        /// <param name="records">记录列表。</param>
        /// <returns>HEX 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const Collections::List<IntelHexRecord>& records)
        {
            if (records.IsEmpty()) { return String(); }
            String out;
            for (SizeType index = 0; index < records.Count(); ++index)
            {
                const IntelHexRecord& record = records[index];
                if (record.Data.Count() != record.Count || record.Count != record.Data.Count())
                {
                    return String();
                }
                if (index + 1 == records.Count() && (record.Type != 1 || record.Count != 0 ||
                                                     record.Address != 0))
                {
                    return String();
                }
                if (record.Type == 1 && index + 1 != records.Count()) { return String(); }
                out.PushBack(':');
                AppendHex(out, record.Count);
                AppendHex(out, static_cast<Byte>(record.Address >> 8));
                AppendHex(out, static_cast<Byte>(record.Address & 0xFF));
                AppendHex(out, record.Type);
                for (Byte value : record.Data) { AppendHex(out, value); }
                AppendHex(out, Checksum(record.Count, record.Address, record.Type,
                                        record.Data.Data()));
                out.PushBack('\n');
            }
            return out;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static int HexDigit(char ch)
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return 10 + ch - 'a'; }
            if (ch >= 'A' && ch <= 'F') { return 10 + ch - 'A'; }
            return -1;
        }

        static void AppendHex(String& out, Byte value)
        {
            static const char* digits = "0123456789ABCDEF";
            out.PushBack(digits[(value >> 4) & 0x0F]);
            out.PushBack(digits[value & 0x0F]);
        }
    };
}  // namespace ASL::Formats
#endif
