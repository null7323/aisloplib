// ============================================================================
//  ASL/Formats/Ldif.h
//  LDIF（LDAP Data Interchange Format）读写
//
//    * 解析空行分隔的条目、dn/changetype 与 attr: value / attr:: base64；
//    * 支持以单个空格开头的续行折叠；
//    * 写出规范化条目；缺 dn/缺冒号/非法续行报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_LDIF_H
#define ASL_FORMATS_LDIF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>LDIF 属性行。</summary>
    struct LdifAttribute final
    {
        /// <summary>属性名（如 dn、cn、changetype）。</summary>
        String Name;
        /// <summary>属性值；Base64 为 true 时保留 Base64 原文。</summary>
        String Value;
        /// <summary>是否为双冒号 Base64 值。</summary>
        bool Base64 = false;
    };

    /// <summary>LDIF 条目。</summary>
    struct LdifRecord final
    {
        /// <summary>属性行列表；首行应为 dn。</summary>
        Collections::List<LdifAttribute> Attributes;
    };

    /// <summary>LDIF 文档。</summary>
    struct LdifDocument final
    {
        /// <summary>条目列表。</summary>
        Collections::List<LdifRecord> Records;
    };

    /// <summary>LDIF 解析与写出。</summary>
    class Ldif final
    {
    public:
        /// <summary>解析 LDIF 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, LdifDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            LdifDocument document;
            SizeType start = 0;
            Int32 lineNumber = 0;
            bool inRecord = false;
            while (start <= text.Length())
            {
                ++lineNumber;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { start = end + 2; }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length() + 1; }
                if (line.Length() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF)
                {
                    line = StringView(line.Data() + 3, line.Length() - 3);
                }
                if (line.IsEmpty())
                {
                    if (inRecord)
                    {
                        if (!FinishRecord(document, lineNumber, error)) { return false; }
                        inRecord = false;
                    }
                    continue;
                }
                if (line[0] == '#') { continue; }
                if (line[0] == ' ')
                {
                    if (!inRecord || document.Records.Count() == 0 ||
                        document.Records[document.Records.Count() - 1].Attributes.Count() == 0)
                    {
                        return Fail(error, lineNumber, "continuation without attribute");
                    }
                    LdifAttribute& last = document.Records[document.Records.Count() - 1]
                                              .Attributes.Back();
                    last.Value.Append(String(StringView(line.Data() + 1, line.Length() - 1)));
                    continue;
                }
                SizeType separator = line.IndexOf("::");
                bool base64 = false;
                if (separator == InvalidIndex)
                {
                    separator = line.IndexOf(':');
                }
                else
                {
                    base64 = true;
                }
                if (separator == InvalidIndex || separator == 0)
                {
                    return Fail(error, lineNumber, "missing colon");
                }
                const StringView name(line.Data(), separator);
                const SizeType valueStart = separator + (base64 ? 2 : 1);
                StringView value = StringView(line.Data() + valueStart,
                                              line.Length() - valueStart);
                if (value.Length() > 0 && value[0] == ' ')
                {
                    value = StringView(value.Data() + 1, value.Length() - 1);
                }
                if (!inRecord)
                {
                    document.Records.PushBack(LdifRecord());
                    inRecord = true;
                }
                LdifAttribute attr;
                attr.Name = String(name);
                attr.Value = String(value);
                attr.Base64 = base64;
                document.Records[document.Records.Count() - 1].Attributes.PushBack(std::move(attr));
            }
            if (inRecord && !FinishRecord(document, lineNumber, error)) { return false; }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 LDIF 文本。</summary>
        /// <param name="document">LDIF 文档。</param>
        /// <returns>LDIF 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const LdifDocument& document)
        {
            String output;
            for (const LdifRecord& record : document.Records)
            {
                if (record.Attributes.Count() == 0 ||
                    !record.Attributes[0].Name.Equals(StringView("dn")) ||
                    record.Attributes[0].Value.IsEmpty() ||
                    record.Attributes[0].Base64)
                {
                    return String();
                }
                for (const LdifAttribute& attr : record.Attributes)
                {
                    if (attr.Name.IsEmpty()) { return String(); }
                    output.Append(attr.Name);
                    output.Append(attr.Base64 ? String(":: ") : String(": "));
                    output.Append(attr.Value);
                    output.PushBack('\n');
                }
                output.PushBack('\n');
            }
            return output;
        }

    private:
        static bool Fail(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return false; }
            String text("line ");
            char buffer[16];
            int n = 0;
            Int32 value = line;
            do { buffer[n++] = static_cast<char>('0' + value % 10); value /= 10; } while (value > 0);
            while (n > 0) { text.PushBack(buffer[--n]); }
            text.Append(String(": "));
            text.Append(String(message));
            *error = std::move(text);
            return false;
        }

        [[nodiscard]] static bool FinishRecord(LdifDocument& document, Int32 line, String* error)
        {
            LdifRecord& record = document.Records[document.Records.Count() - 1];
            if (record.Attributes.Count() == 0 ||
                !record.Attributes[0].Name.Equals(StringView("dn")) ||
                record.Attributes[0].Value.IsEmpty())
            {
                return Fail(error, line, "record missing dn");
            }
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
