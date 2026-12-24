// ============================================================================
//  ASL/Formats/DnsZone.h
//  DNS zone 文件读写
//
//    * 解析 $ORIGIN/$TTL 指令与 SOA/A/AAAA/CNAME/MX/NS/TXT 资源记录；
//    * 支持 @ 简写、TTL、IN 类与分号注释；
//    * 写出规范空格分隔形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_DNSZONE_H
#define ASL_FORMATS_DNSZONE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>DNS 资源记录。</summary>
    struct DnsRecord final
    {
        /// <summary>记录名（@ 表示 origin）。</summary>
        String Name;
        /// <summary>TTL 秒数；0 表示继承 zone 默认。</summary>
        UInt32 Ttl = 0;
        /// <summary>记录类型（大写）。</summary>
        String Type;
        /// <summary>记录值字段；TXT 为引号内文本。</summary>
        Collections::List<String> Values;
    };

    /// <summary>DNS zone 文件。</summary>
    struct DnsZoneDocument final
    {
        /// <summary>默认 origin；空表示未声明。</summary>
        String Origin;
        /// <summary>默认 TTL 秒数；0 表示未声明。</summary>
        UInt32 DefaultTtl = 0;
        /// <summary>资源记录列表。</summary>
        Collections::List<DnsRecord> Records;
    };

    /// <summary>DNS zone 解析与写出。</summary>
    class DnsZone final
    {
    public:
        /// <summary>解析 zone 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, DnsZoneDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            DnsZoneDocument zone;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() ? AdvanceLine(text, end) : text.Length();
                const SizeType comment = line.IndexOf(';');
                if (comment != InvalidIndex)
                {
                    line = StringView(line.Data(), comment);
                }
                line = line.Trim();
                if (line.IsEmpty()) { continue; }
                const Collections::List<String> tokens = Tokenize(line);
                if (tokens.Count() == 0) { continue; }
                if (tokens[0] == String("$ORIGIN") || tokens[0] == String("$origin"))
                {
                    if (tokens.Count() != 2) { return Fail(error, "invalid $ORIGIN"); }
                    zone.Origin = tokens[1];
                    continue;
                }
                if (tokens[0] == String("$TTL") || tokens[0] == String("$ttl"))
                {
                    UInt32 ttl = 0;
                    if (tokens.Count() != 2 || !ParseUInt32(StringView(tokens[1]), ttl))
                    {
                        return Fail(error, "invalid $TTL");
                    }
                    zone.DefaultTtl = ttl;
                    continue;
                }
                if (tokens[0][0] == '$') { continue; }
                SizeType cursor = 0;
                DnsRecord record;
                record.Name = tokens[cursor++];
                if (cursor < tokens.Count())
                {
                    UInt32 ttl = 0;
                    if (ParseUInt32(StringView(tokens[cursor]), ttl) && ttl > 0)
                    {
                        record.Ttl = ttl;
                        ++cursor;
                    }
                }
                if (cursor < tokens.Count() &&
                    (tokens[cursor] == String("IN") || tokens[cursor] == String("in")))
                {
                    ++cursor;
                }
                if (cursor >= tokens.Count()) { return Fail(error, "missing record type"); }
                record.Type = UpperAscii(StringView(tokens[cursor++]));
                if (!IsSupportedType(record.Type)) { return Fail(error, "unsupported record type"); }
                for (; cursor < tokens.Count(); ++cursor)
                {
                    record.Values.PushBack(tokens[cursor]);
                }
                if (record.Values.Count() == 0) { return Fail(error, "missing record value"); }
                zone.Records.PushBack(std::move(record));
            }
            output = std::move(zone);
            return true;
        }

        /// <summary>写出 zone 文本。</summary>
        /// <param name="zone">zone 文件。</param>
        /// <returns>zone 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const DnsZoneDocument& zone)
        {
            String output;
            if (!zone.Origin.IsEmpty())
            {
                output.Append(String("$ORIGIN "));
                output.Append(zone.Origin);
                output.Append(String("\n"));
            }
            if (zone.DefaultTtl > 0)
            {
                output.Append(String("$TTL "));
                AppendUInt32(output, zone.DefaultTtl);
                output.Append(String("\n"));
            }
            for (const DnsRecord& record : zone.Records)
            {
                if (record.Name.IsEmpty() || record.Type.IsEmpty() || record.Values.Count() == 0)
                {
                    return String();
                }
                output.Append(record.Name);
                if (record.Ttl > 0)
                {
                    output.Append(String(" "));
                    AppendUInt32(output, record.Ttl);
                }
                output.Append(String(" IN "));
                output.Append(record.Type);
                for (const String& value : record.Values)
                {
                    output.Append(String(" "));
                    output.Append(value);
                }
                output.Append(String("\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static SizeType AdvanceLine(StringView text, SizeType end)
        {
            if (text[end] == '\r' && end + 1 < text.Length() && text[end + 1] == '\n')
            {
                return end + 2;
            }
            return end + 1;
        }

        [[nodiscard]] static Collections::List<String> Tokenize(StringView text)
        {
            Collections::List<String> tokens;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                while (i < text.Length() && (text[i] == ' ' || text[i] == '\t')) { ++i; }
                if (i >= text.Length()) { break; }
                const SizeType start = i;
                if (text[i] == '"')
                {
                    ++i;
                    while (i < text.Length() && text[i] != '"') { ++i; }
                    if (i < text.Length()) { ++i; }
                }
                else
                {
                    while (i < text.Length() && text[i] != ' ' && text[i] != '\t') { ++i; }
                }
                tokens.PushBack(String(StringView(text.Data() + start, i - start)));
            }
            return tokens;
        }

        [[nodiscard]] static bool IsSupportedType(StringView type)
        {
            return type == StringView("SOA") || type == StringView("A") ||
                   type == StringView("AAAA") || type == StringView("CNAME") ||
                   type == StringView("MX") || type == StringView("NS") ||
                   type == StringView("TXT");
        }

        [[nodiscard]] static String UpperAscii(StringView text)
        {
            String output;
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                if (ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 'a' + 'A'); }
                output.PushBack(ch);
            }
            return output;
        }

        [[nodiscard]] static bool ParseUInt32(StringView text, UInt32& output)
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10ull + static_cast<UInt64>(ch - '0');
                if (value > 4294967295ull) { return false; }
            }
            output = static_cast<UInt32>(value);
            return true;
        }

        static void AppendUInt32(String& output, UInt32 value)
        {
            char buffer[16];
            int length = 0;
            if (value == 0) { buffer[length++] = '0'; }
            while (value > 0)
            {
                buffer[length++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            }
            while (length > 0) { output.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats
#endif
