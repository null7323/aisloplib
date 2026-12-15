#pragma once

// ============================================================================
//  ASL/Net/QpackStatic.h
//  QPACK（RFC 9204）静态表与字段行编解码（无 Huffman / 无动态表）
//
//  背景
//  --------------------------------------------------------------------------
//  HTTP/3 用 QPACK 压缩头部字段。完整 QPACK 包含静态表、动态表、编码器流与
//  Huffman 字符串；本模块只实现**静态表部分**与四种字段行中的三种：
//    * Indexed Field Line（1 T Index）；
//    * Literal Field Line With Name Reference（01 N T Name Index）；
//    * Literal Field Line With Literal Name（001 N H Name Length）；
//  动态表引用（T=0）与 Huffman 字符串会被明确拒绝，而不是静默误解析。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 静态表 99 项（索引 0..98，与 RFC 9204 附录 A 一致）；
//  * 前缀整数遵循 RFC 7541 §5.1：N 位前缀 + 连续 7 位组；
//  * 字符串长度前缀 7 位，H 位必须为 0；literal name 的 H 位也必须为 0；
//  * DecodeField 只消费一个字段行，返回 consumed；DecodeFields 要求全部消耗；
//  * 字段名大小写敏感（QPACK 要求小写），本模块不做规范化；
//  * 编码时优先选「精确索引」，其次「名字引用」，最后「字面名字」。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>一个头部字段。</summary>
    struct QpackField final
    {
        /// <summary>字段名。</summary>
        std::string Name;
        /// <summary>字段值。</summary>
        std::string Value;
    };

    /// <summary>QPACK 静态表编解码。</summary>
    class QpackCodec final
    {
    public:
        /// <summary>构造 <c>QpackCodec</c>：按参数初始化实例。</summary>
        QpackCodec() = delete;

        /// <summary>静态表。</summary>
        [[nodiscard]] static const std::vector<QpackField>& StaticTable()
        {
            static const std::vector<QpackField> table = BuildTable();
            return table;
        }

        /// <summary>按索引取静态表项；越界返回 false。</summary>
        [[nodiscard]] static bool Lookup(SizeType index, QpackField& field)
        {
            const auto& table = StaticTable();
            if (index >= table.size())
            {
                return false;
            }
            field = table[index];
            return true;
        }

        /// <summary>精确匹配 (name, value)；找到返回 0 起索引。</summary>
        [[nodiscard]] static bool Find(const std::string& name,
                                       const std::string& value,
                                       SizeType& index) noexcept
        {
            const auto& table = StaticTable();
            for (SizeType slot = 0; slot < table.size(); ++slot)
            {
                if (table[slot].Name == name && table[slot].Value == value)
                {
                    index = slot;
                    return true;
                }
            }
            return false;
        }

        /// <summary>只按名字匹配，返回第一个索引。</summary>
        [[nodiscard]] static bool FindName(const std::string& name,
                                           SizeType& index) noexcept
        {
            const auto& table = StaticTable();
            for (SizeType slot = 0; slot < table.size(); ++slot)
            {
                if (table[slot].Name == name)
                {
                    index = slot;
                    return true;
                }
            }
            return false;
        }

        /// <summary>编码前缀整数（RFC 7541 §5.1）。</summary>
        static void EncodeInteger(UInt64 value, UInt8 prefixBits,
                                  UInt8 firstByteBase,
                                  std::vector<UInt8>& output)
        {
            const UInt64 maximum =
                (prefixBits == 0) ? 0 : ((1ull << prefixBits) - 1);
            if (value < maximum)
            {
                output.push_back(static_cast<UInt8>(firstByteBase | value));
                return;
            }
            output.push_back(static_cast<UInt8>(firstByteBase | maximum));
            value -= maximum;
            while (value >= 0x80)
            {
                output.push_back(static_cast<UInt8>((value & 0x7F) | 0x80));
                value >>= 7;
            }
            output.push_back(static_cast<UInt8>(value));
        }

        /// <summary>解码前缀整数。</summary>
        [[nodiscard]] static bool DecodeInteger(const UInt8* data, SizeType size,
                                                UInt8 prefixBits, UInt64& value,
                                                SizeType& consumed) noexcept
        {
            value = 0;
            consumed = 0;
            if (data == nullptr || size == 0 || prefixBits == 0 || prefixBits > 8)
            {
                return false;
            }
            const UInt64 maximum =
                (prefixBits == 8) ? 0xFFull : ((1ull << prefixBits) - 1);
            UInt64 result = data[0] & maximum;
            SizeType offset = 1;
            if (result < maximum)
            {
                value = result;
                consumed = 1;
                return true;
            }
            SizeType shift = 0;
            while (offset < size)
            {
                const UInt8 byte = data[offset++];
                if (shift >= 64 || (shift == 63 && (byte & 0xFE) != 0))
                {
                    return false;
                }
                result += static_cast<UInt64>(byte & 0x7F) << shift;
                if ((byte & 0x80) == 0)
                {
                    value = result;
                    consumed = offset;
                    return true;
                }
                shift += 7;
            }
            return false;
        }

        /// <summary>编码字符串字面量（H=0）。</summary>
        static void EncodeString(const std::string& value,
                                 std::vector<UInt8>& output)
        {
            EncodeInteger(value.size(), 7, 0x00, output);
            output.insert(output.end(), value.begin(), value.end());
        }

        /// <summary>解码字符串字面量；H=1 或越界失败。</summary>
        [[nodiscard]] static bool DecodeString(const UInt8* data, SizeType size,
                                               std::string& value,
                                               SizeType& consumed) noexcept
        {
            value.clear();
            consumed = 0;
            if (data == nullptr || size == 0 || (data[0] & 0x80) != 0)
            {
                return false;
            }
            UInt64 length = 0;
            SizeType part = 0;
            if (!DecodeInteger(data, size, 7, length, part))
            {
                return false;
            }
            if (length > size - part)
            {
                return false;
            }
            value.assign(reinterpret_cast<const char*>(data + part),
                         static_cast<SizeType>(length));
            consumed = part + static_cast<SizeType>(length);
            return true;
        }

        /// <summary>编码一个字段行。</summary>
        [[nodiscard]] static bool EncodeField(const QpackField& field,
                                              std::vector<UInt8>& output)
        {
            SizeType index = 0;
            if (Find(field.Name, field.Value, index))
            {
                EncodeInteger(index, 6, 0xC0, output);  // 1 T=1 Index
                return true;
            }
            if (FindName(field.Name, index))
            {
                EncodeInteger(index, 4, 0x50, output);  // 01 N=0 T=1 Index
                EncodeString(field.Value, output);
                return true;
            }
            // 001 N=0 H=0 Name Length(3+)
            EncodeInteger(field.Name.size(), 3, 0x20, output);
            output.insert(output.end(), field.Name.begin(), field.Name.end());
            EncodeString(field.Value, output);
            return true;
        }

        /// <summary>解码一个字段行；失败返回 false。</summary>
        [[nodiscard]] static bool DecodeField(const UInt8* data, SizeType size,
                                              QpackField& field,
                                              SizeType& consumed) noexcept
        {
            field = QpackField{};
            consumed = 0;
            if (data == nullptr || size == 0)
            {
                return false;
            }
            const auto& table = StaticTable();
            const UInt8 first = data[0];
            SizeType offset = 0;
            if ((first & 0x80) != 0)
            {
                // Indexed Field Line：T 必须为 1（静态表）。
                if ((first & 0x40) == 0)
                {
                    return false;
                }
                UInt64 index = 0;
                SizeType part = 0;
                if (!DecodeInteger(data, size, 6, index, part)
                    || index >= table.size())
                {
                    return false;
                }
                field = table[static_cast<SizeType>(index)];
                consumed = part;
                return true;
            }
            if ((first & 0xC0) == 0x40)
            {
                // Literal With Name Reference：T 必须为 1。
                if ((first & 0x10) == 0)
                {
                    return false;
                }
                UInt64 index = 0;
                SizeType part = 0;
                if (!DecodeInteger(data, size, 4, index, part)
                    || index >= table.size())
                {
                    return false;
                }
                field.Name = table[static_cast<SizeType>(index)].Name;
                std::string value;
                SizeType stringPart = 0;
                if (!DecodeString(data + part, size - part, value, stringPart))
                {
                    return false;
                }
                field.Value = std::move(value);
                consumed = part + stringPart;
                return true;
            }
            if ((first & 0xE0) == 0x20)
            {
                // Literal With Literal Name：H 位必须为 0。
                if ((first & 0x08) != 0)
                {
                    return false;
                }
                UInt64 nameLength = 0;
                SizeType part = 0;
                if (!DecodeInteger(data, size, 3, nameLength, part))
                {
                    return false;
                }
                if (nameLength > size - part)
                {
                    return false;
                }
                field.Name.assign(
                    reinterpret_cast<const char*>(data + part),
                    static_cast<SizeType>(nameLength));
                offset = part + static_cast<SizeType>(nameLength);
                std::string value;
                SizeType stringPart = 0;
                if (!DecodeString(data + offset, size - offset, value,
                                  stringPart))
                {
                    return false;
                }
                field.Value = std::move(value);
                consumed = offset + stringPart;
                return true;
            }
            return false;
        }

        /// <summary>编码一组字段行。</summary>
        [[nodiscard]] static bool EncodeFields(
            const std::vector<QpackField>& fields,
            std::vector<UInt8>& output)
        {
            for (const QpackField& field : fields)
            {
                if (!EncodeField(field, output))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>解码一组字段行（要求全部字节消耗完）。</summary>
        [[nodiscard]] static bool DecodeFields(const UInt8* data, SizeType size,
                                               std::vector<QpackField>& fields)
        {
            fields.clear();
            SizeType offset = 0;
            while (offset < size)
            {
                QpackField field;
                SizeType consumed = 0;
                if (!DecodeField(data + offset, size - offset, field, consumed)
                    || consumed == 0)
                {
                    fields.clear();
                    return false;
                }
                fields.push_back(std::move(field));
                offset += consumed;
            }
            return true;
        }

    private:
        /// <summary>构造静态表（RFC 9204 附录 A）。</summary>
        [[nodiscard]] static std::vector<QpackField> BuildTable()
        {
            struct Entry final
            {
                const char* Name;
                const char* Value;
            };
            static const Entry entries[] = {
                {":authority", ""},
                {":path", "/"},
                {"age", "0"},
                {"content-disposition", ""},
                {"content-length", "0"},
                {"cookie", ""},
                {"date", ""},
                {"etag", ""},
                {"if-modified-since", ""},
                {"if-none-match", ""},
                {"last-modified", ""},
                {"link", ""},
                {"location", ""},
                {"referer", ""},
                {"set-cookie", ""},
                {":method", "CONNECT"},
                {":method", "DELETE"},
                {":method", "GET"},
                {":method", "HEAD"},
                {":method", "OPTIONS"},
                {":method", "POST"},
                {":method", "PUT"},
                {":scheme", "http"},
                {":scheme", "https"},
                {":status", "103"},
                {":status", "200"},
                {":status", "304"},
                {":status", "404"},
                {":status", "503"},
                {"accept", "*/*"},
                {"accept", "application/dns-message"},
                {"accept-encoding", "gzip, deflate, br"},
                {"accept-ranges", "bytes"},
                {"access-control-allow-headers", "cache-control"},
                {"access-control-allow-headers", "content-type"},
                {"access-control-allow-origin", "*"},
                {"cache-control", "max-age=0"},
                {"cache-control", "max-age=2592000"},
                {"cache-control", "max-age=604800"},
                {"cache-control", "no-cache"},
                {"cache-control", "no-store"},
                {"cache-control", "public, max-age=31536000"},
                {"content-encoding", "br"},
                {"content-encoding", "gzip"},
                {"content-type", "application/dns-message"},
                {"content-type", "application/javascript"},
                {"content-type", "application/json"},
                {"content-type", "application/x-www-form-urlencoded"},
                {"content-type", "image/gif"},
                {"content-type", "image/jpeg"},
                {"content-type", "image/png"},
                {"content-type", "text/css"},
                {"content-type", "text/html; charset=utf-8"},
                {"content-type", "text/plain"},
                {"content-type", "text/plain;charset=utf-8"},
                {"range", "bytes=0-"},
                {"strict-transport-security", "max-age=31536000"},
                {"strict-transport-security",
                 "max-age=31536000; includesubdomains"},
                {"strict-transport-security",
                 "max-age=31536000; includesubdomains; preload"},
                {"vary", "accept-encoding"},
                {"vary", "origin"},
                {"x-content-type-options", "nosniff"},
                {"x-xss-protection", "1; mode=block"},
                {":status", "100"},
                {":status", "204"},
                {":status", "206"},
                {":status", "302"},
                {":status", "400"},
                {":status", "403"},
                {":status", "421"},
                {":status", "425"},
                {":status", "500"},
                {"accept-language", ""},
                {"access-control-allow-credentials", "FALSE"},
                {"access-control-allow-credentials", "TRUE"},
                {"access-control-allow-headers", "*"},
                {"access-control-allow-methods", "get"},
                {"access-control-allow-methods", "get, post, options"},
                {"access-control-allow-methods", "options"},
                {"access-control-expose-headers", "content-length"},
                {"access-control-request-headers", "content-type"},
                {"access-control-request-method", "get"},
                {"access-control-request-method", "post"},
                {"alt-svc", "clear"},
                {"authorization", ""},
                {"content-security-policy",
                 "script-src 'none'; object-src 'none'; base-uri 'none'"},
                {"early-data", "1"},
                {"expect-ct", ""},
                {"forwarded", ""},
                {"if-range", ""},
                {"origin", ""},
                {"purpose", "prefetch"},
                {"server", ""},
                {"timing-allow-origin", "*"},
                {"upgrade-insecure-requests", "1"},
                {"user-agent", ""},
                {"x-forwarded-for", ""},
                {"x-frame-options", "deny"},
                {"x-frame-options", "sameorigin"}};
            std::vector<QpackField> table;
            table.reserve(sizeof(entries) / sizeof(entries[0]));
            for (const Entry& entry : entries)
            {
                table.push_back(QpackField{entry.Name, entry.Value});
            }
            return table;
        }
    };
}  // namespace ASL::Net
