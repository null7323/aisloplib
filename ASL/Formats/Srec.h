// ============================================================================
//  ASL/Formats/Srec.h
//  Motorola S-record（S0-S9）读写
//
//    * 记录格式 S<type><count><address><data><checksum>，count 含地址/数据/校验；
//    * 校验和为 count+address+data 之和取反（低 8 位）；
//    * 解析校验类型、十六进制、长度、校检和与地址宽度（S1/S2/S3 等）；
//    * 写出按类型选择地址字节数并拒绝越界地址与超长记录。
// ============================================================================
#ifndef ASL_FORMATS_SREC_H
#define ASL_FORMATS_SREC_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>一条 S-record 记录。</summary>
    struct SrecRecord final
    {
        /// <summary>记录类型数字（0..9）。</summary>
        Byte Type = 0;
        /// <summary>地址字段（S0/S5/S6/S7/S8/S9 语义按类型）。</summary>
        UInt32 Address = 0;
        /// <summary>数据字节。</summary>
        Collections::List<Byte> Data;
    };

    /// <summary>S-record 读写器。</summary>
    class Srec final
    {
    public:
        /// <summary>返回指定类型记录的地址字节数。</summary>
        /// <param name="type">记录类型 0..9。</param>
        /// <returns>地址字节数；未知类型返回 0。</returns>
        [[nodiscard]] static SizeType AddressWidth(Byte type) noexcept
        {
            switch (type)
            {
            case 0: case 1: case 5: case 9: return 2;
            case 2: case 6: case 8: return 3;
            case 3: case 7: return 4;
            default: return 0;
            }
        }

        /// <summary>解析 S-record 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">记录列表（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Collections::List<SrecRecord>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<SrecRecord> records;
            SizeType start = 0;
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
                if (line.IsEmpty()) { continue; }
                if (line.Length() < 4 || line[0] != 'S' || line[1] < '0' || line[1] > '9')
                {
                    return Fail(error, "invalid S-record prefix");
                }
                const Byte type = static_cast<Byte>(line[1] - '0');
                const SizeType width = AddressWidth(type);
                if (width == 0) { return Fail(error, "unknown S-record type"); }
                if ((line.Length() - 2) % 2 != 0) { return Fail(error, "odd hex length"); }
                const SizeType total = (line.Length() - 2) / 2;
                Collections::List<Byte> raw;
                for (SizeType i = 0; i < total; ++i)
                {
                    const int high = Hex(line[2 + i * 2]);
                    const int low = Hex(line[3 + i * 2]);
                    if (high < 0 || low < 0) { return Fail(error, "invalid hex digit"); }
                    raw.PushBack(static_cast<Byte>((high << 4) | low));
                }
                if (raw[0] != total - 1 || total < width + 2)
                {
                    return Fail(error, "record length mismatch");
                }
                unsigned int sum = 0;
                for (SizeType i = 0; i + 1 < total; ++i) { sum += raw[i]; }
                if (static_cast<Byte>((~sum) & 0xFF) != raw[total - 1])
                {
                    return Fail(error, "checksum mismatch");
                }
                SrecRecord record;
                record.Type = type;
                for (SizeType i = 0; i < width; ++i)
                {
                    record.Address = (record.Address << 8) | raw[1 + i];
                }
                for (SizeType i = 1 + width; i + 1 < total; ++i)
                {
                    record.Data.PushBack(raw[i]);
                }
                if ((type == 5 || type == 6) && !record.Data.IsEmpty())
                {
                    return Fail(error, "S5/S6 must not carry data");
                }
                if ((type == 7 || type == 8 || type == 9) && !record.Data.IsEmpty())
                {
                    return Fail(error, "S7/S8/S9 must not carry data");
                }
                records.PushBack(std::move(record));
            }
            if (records.IsEmpty()) { return Fail(error, "no S-record lines"); }
            output = std::move(records);
            return true;
        }

        /// <summary>写出 S-record 文本。</summary>
        /// <param name="records">记录列表。</param>
        /// <returns>S-record 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const Collections::List<SrecRecord>& records)
        {
            if (records.IsEmpty()) { return String(); }
            String out;
            for (const SrecRecord& record : records)
            {
                const SizeType width = AddressWidth(record.Type);
                if (width == 0) { return String(); }
                if (width < 4 && record.Address >= (1u << (width * 8))) { return String(); }
                const SizeType count = width + record.Data.Count() + 1;
                if (count > 255) { return String(); }
                out.PushBack('S');
                out.PushBack(static_cast<char>('0' + record.Type));
                AppendHex(out, static_cast<Byte>(count));
                for (SizeType i = 0; i < width; ++i)
                {
                    AppendHex(out, static_cast<Byte>((record.Address >> (8 * (width - 1 - i))) & 0xFF));
                }
                unsigned int sum = count;
                for (Byte value : record.Data)
                {
                    AppendHex(out, value);
                    sum += value;
                }
                for (SizeType i = 0; i < width; ++i)
                {
                    sum += static_cast<Byte>((record.Address >> (8 * (width - 1 - i))) & 0xFF);
                }
                AppendHex(out, static_cast<Byte>((~sum) & 0xFF));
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

        [[nodiscard]] static int Hex(char ch)
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return 10 + ch - 'a'; }
            if (ch >= 'A' && ch <= 'F') { return 10 + ch - 'A'; }
            return -1;
        }

        static void AppendHex(String& out, Byte value)
        {
            static const char* digits = "0123456789ABCDEF";
            out.PushBack(digits[(value >> 4) & 0xF]);
            out.PushBack(digits[value & 0xF]);
        }
    };
}  // namespace ASL::Formats
#endif
