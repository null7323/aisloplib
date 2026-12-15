#pragma once

// ============================================================================
//  ASL/Formats/Bson.h
//  BSON 1.1（Binary JSON）编解码
//
//    * BsonDocument —— JsonValue ↔ BSON 字节流双向转换（静态编解码门面）
//                     （JSON 侧与 ASL::Serialization::JsonValue / JsonNode 互通）
//    * BsonObjectId —— 12 字节 ObjectId（时间戳 + 随机数 + 自增计数）生成与解析
//
//  类型映射（对应 Relaxed Extended JSON 的常用约定）：
//      string            ↔ 0x02
//      bool              ↔ 0x08
//      null              ↔ 0x0A
//      整数（int32 范围）  ↔ 0x10；否则 0x12；超出 int64 落到 double
//      浮点              ↔ 0x01
//      object            ↔ 0x03
//      array             ↔ 0x04
//      {"$oid": 24hex}   ↔ 0x07 ObjectId
//      {"$binary": {"base64": "...", "subType": "xx"}}  ↔ 0x05 Binary
//      {"$date": 毫秒}   ↔ 0x09 UTC datetime
//      {"$timestamp": {"t": u32, "i": u32}}             ↔ 0x11 Timestamp
//
//  测试向量取自 bsonspec.org 的两个规范样例。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Cryptography/Random.h"
#include "../Serialization/Json.h"
#include "../Serialization/Json/JsonNode.h"
#include "../String.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

namespace ASL::Formats::Bson
{
    // ========================================================================
    //  BsonObjectId —— 12 字节 ObjectId
    // ========================================================================
    /// <summary>类型 <c>BsonObjectId</c>：职责与用法见下列公开成员。</summary>
    struct BsonObjectId
    {
        /// <summary>字段 <c>Bytes</c>（4 字节秒 + 5 字节随机 + 3 字节计数）。</summary>
        Byte Bytes[12];

        /// <summary>成员 <c>BsonObjectId</c>（全零）。</summary>
        BsonObjectId()
        {
            std::memset(Bytes, 0, sizeof(Bytes));
        }

        /// <summary>生成新 ObjectId。</summary>
        /// <returns>新的 12 字节标识。</returns>
        [[nodiscard]] static BsonObjectId NewOne()
        {
            static std::atomic<UInt32> counter { 0 };
            BsonObjectId result;
            const time_t now = std::time(nullptr);
            const UInt32 seconds = static_cast<UInt32>(now);
            result.Bytes[0] = static_cast<Byte>((seconds >> 24) & 0xFFu);
            result.Bytes[1] = static_cast<Byte>((seconds >> 16) & 0xFFu);
            result.Bytes[2] = static_cast<Byte>((seconds >> 8) & 0xFFu);
            result.Bytes[3] = static_cast<Byte>(seconds & 0xFFu);
            Byte random[5];
            Cryptography::SystemRandom::FillBytes(random, sizeof(random));
            std::memcpy(result.Bytes + 4, random, 5);
            const UInt32 current = counter.fetch_add(1u) & 0xFFFFFFu;
            result.Bytes[9] = static_cast<Byte>((current >> 16) & 0xFFu);
            result.Bytes[10] = static_cast<Byte>((current >> 8) & 0xFFu);
            result.Bytes[11] = static_cast<Byte>(current & 0xFFu);
            return result;
        }

        /// <summary>从 24 位十六进制文本解析。</summary>
        /// <param name="hex">24 个十六进制字符（大小写均可）。</param>
        /// <param name="output">输出结果。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool TryParse(const StringView& hex, BsonObjectId& output)
        {
            if (hex.Length() != 24)
            {
                return false;
            }
            const auto nibble = [](char c) -> int {
                if (c >= '0' && c <= '9') { return c - '0'; }
                if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
                if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
                return -1;
            };
            for (int index = 0; index < 12; ++index)
            {
                const int high = nibble(hex[index * 2]);
                const int low = nibble(hex[index * 2 + 1]);
                if (high < 0 || low < 0)
                {
                    return false;
                }
                output.Bytes[index] = static_cast<Byte>((high << 4) | low);
            }
            return true;
        }

        /// <summary>导出为 24 位十六进制文本（小写）。</summary>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] String ToHex() const
        {
            static const char* digits = "0123456789abcdef";
            String result;
            for (int index = 0; index < 12; ++index)
            {
                result.Append(digits[(Bytes[index] >> 4) & 0x0F]);
                result.Append(digits[Bytes[index] & 0x0F]);
            }
            return result;
        }
    };

    // ========================================================================
    //  Bson —— JsonValue ↔ BSON
    // ========================================================================
    /// <summary>类型 <c>BsonDocument</c>：职责与用法见下列公开成员。</summary>
    class BsonDocument final
    {
    public:
        /// <summary>最大嵌套深度。</summary>
        static constexpr SizeType MaxDepth = 100;

        /// <summary>构造 <c>BsonDocument</c>：按参数初始化实例。</summary>
        BsonDocument() = delete;

        // ---- 编码 ----------------------------------------------------------

        /// <summary>把 JsonValue 编码为 BSON 字节流。</summary>
        /// <param name="value">JSON 值（根节点建议为 object；array 会编成 BSON 数组文档）。</param>
        /// <param name="output">输出字节；失败时不修改。</param>
        /// <returns>不支持的结构时 false。</returns>
        [[nodiscard]] static bool TryEncode(const Serialization::JsonValue& value,
                                            Collections::List<Byte>& output)
        {
            Collections::List<Byte> result;
            if (!EncodeDocument(value, result, 0))
            {
                return false;
            }
            output = std::move(result);
            return true;
        }

        /// <summary>JsonNode 便捷编码（根节点建议为 object）。</summary>
        /// <param name="node">JSON 节点。</param>
        /// <param name="output">输出字节。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryEncode(const Serialization::JsonNode& node,
                                            Collections::List<Byte>& output)
        {
            return TryEncode(node.ToValue(), output);
        }

        // ---- 解码 ----------------------------------------------------------

        /// <summary>从 BSON 字节流解码为 JsonValue（扩展类型转 $ 前缀对象）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="output">输出 JSON 值；失败时不修改。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool TryDecode(const Byte* data, SizeType length,
                                            Serialization::JsonValue& output)
        {
            Serialization::JsonValue parsed;
            SizeType consumed = 0;
            // 顶层文档按规范永远是 object
            if (!DecodeDocument(data, length, false, parsed, consumed, 0))
            {
                return false;
            }
            if (consumed != length)
            {
                return false;   // 顶层只允许恰好一个文档
            }
            output = std::move(parsed);
            return true;
        }

        /// <summary>从 BSON 字节流解码为 JsonNode。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <returns>节点；失败返回空句柄。</returns>
        [[nodiscard]] static Serialization::JsonNodePtr DecodeToNode(const Byte* data,
                                                                     SizeType length)
        {
            Serialization::JsonValue value;
            if (!TryDecode(data, length, value))
            {
                return Serialization::JsonNodePtr();
            }
            return Serialization::JsonNode::FromValue(value);
        }

        // ---- ObjectId 便捷 ---------------------------------------------------

        /// <summary>生成 {"$oid": ...} 形式的 JsonValue。</summary>
        /// <returns>ObjectId 的 JSON 表示。</returns>
        [[nodiscard]] static Serialization::JsonValue NewObjectIdValue()
        {
            const BsonObjectId id = BsonObjectId::NewOne();
            Serialization::JsonValue object = Serialization::JsonValue::MakeObject();
            object.Set("$oid", Serialization::JsonValue(id.ToHex()));
            return object;
        }

    private:
        // ---- 低层写出 -------------------------------------------------------

        /// <summary>写 4 字节小端整数。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="value">值。</param>
        static void WriteInt32(Collections::List<Byte>& output, Int32 value)
        {
            const UInt32 bits = static_cast<UInt32>(value);
            output.PushBack(static_cast<Byte>(bits & 0xFFu));
            output.PushBack(static_cast<Byte>((bits >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>((bits >> 16) & 0xFFu));
            output.PushBack(static_cast<Byte>((bits >> 24) & 0xFFu));
        }

        /// <summary>写 8 字节小端整数。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="value">值。</param>
        static void WriteInt64(Collections::List<Byte>& output, Int64 value)
        {
            const UInt64 bits = static_cast<UInt64>(value);
            for (int index = 0; index < 8; ++index)
            {
                output.PushBack(static_cast<Byte>((bits >> (8 * index)) & 0xFFu));
            }
        }

        /// <summary>写 8 字节 IEEE-754 双精度（小端）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="value">双精度值。</param>
        static void WriteDouble(Collections::List<Byte>& output, double value)
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, 8);
            WriteInt64(output, static_cast<Int64>(bits));
        }

        /// <summary>写 C 字符串（含结尾 NUL）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="text">不含 NUL 的文本。</param>
        static void WriteCString(Collections::List<Byte>& output, const StringView& text)
        {
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                output.PushBack(static_cast<Byte>(text[index]));
            }
            output.PushBack(0u);
        }

        /// <summary>写 BSON 字符串元素值（int32 长度 + UTF-8 + NUL）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="text">字符串内容。</param>
        static void WriteBsonString(Collections::List<Byte>& output, const StringView& text)
        {
            WriteInt32(output, static_cast<Int32>(text.Length() + 1));
            WriteCString(output, text);
        }

        // ---- 低层读取 -------------------------------------------------------

        /// <summary>读 4 字节小端整数。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">可用总长。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="value">输出值。</param>
        /// <returns>越界时 false。</returns>
        [[nodiscard]] static bool TryReadInt32(const Byte* data, SizeType length,
                                               SizeType& position, Int32& value)
        {
            if (position + 4 > length)
            {
                return false;
            }
            const UInt32 bits = static_cast<UInt32>(data[position]) |
                                (static_cast<UInt32>(data[position + 1]) << 8) |
                                (static_cast<UInt32>(data[position + 2]) << 16) |
                                (static_cast<UInt32>(data[position + 3]) << 24);
            position += 4;
            value = static_cast<Int32>(bits);
            return true;
        }

        /// <summary>读 8 字节小端整数。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">可用总长。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="value">输出值。</param>
        /// <returns>越界时 false。</returns>
        [[nodiscard]] static bool TryReadInt64(const Byte* data, SizeType length,
                                               SizeType& position, Int64& value)
        {
            if (position + 8 > length)
            {
                return false;
            }
            UInt64 bits = 0;
            for (int index = 0; index < 8; ++index)
            {
                bits |= static_cast<UInt64>(data[position + index]) << (8 * index);
            }
            position += 8;
            value = static_cast<Int64>(bits);
            return true;
        }

        /// <summary>读 C 字符串（遇 NUL 结束）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">可用总长。</param>
        /// <param name="position">读写位置（成功后越过 NUL）。</param>
        /// <param name="value">输出文本。</param>
        /// <returns>未找到 NUL 时 false。</returns>
        [[nodiscard]] static bool TryReadCString(const Byte* data, SizeType length,
                                                 SizeType& position, String& value)
        {
            const SizeType start = position;
            while (position < length && data[position] != 0u)
            {
                ++position;
            }
            if (position >= length)
            {
                return false;
            }
            value = String(reinterpret_cast<const char*>(data + start), position - start);
            ++position;   // 越过 NUL
            return true;
        }

        /// <summary>读 BSON 字符串值。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">可用总长。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="value">输出文本。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryReadBsonString(const Byte* data, SizeType length,
                                                    SizeType& position, String& value)
        {
            Int32 textLength = 0;
            if (!TryReadInt32(data, length, position, textLength) || textLength < 1 ||
                static_cast<SizeType>(textLength) > length - position)
            {
                return false;
            }
            const SizeType byteCount = static_cast<SizeType>(textLength);
            if (data[position + byteCount - 1] != 0u)
            {
                return false;   // 必须以 NUL 结尾
            }
            value = String(reinterpret_cast<const char*>(data + position), byteCount - 1);
            position += byteCount;
            return true;
        }

        // ---- 结构编码 -------------------------------------------------------

        /// <summary>编码整个文档（object 或 array）。</summary>
        /// <param name="value">JSON 值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool EncodeDocument(const Serialization::JsonValue& value,
                                                 Collections::List<Byte>& output, SizeType depth)
        {
            if (depth > MaxDepth)
            {
                return false;
            }
            const bool isArray = value.Type() == Serialization::JsonType::Array;
            if (!isArray && value.Type() != Serialization::JsonType::Object)
            {
                return false;   // 文档必须是 object / array
            }
            Collections::List<Byte> body;
            if (isArray)
            {
                const Serialization::JsonValue::ArrayStorage& items = value.Items();
                for (SizeType index = 0; index < items.Count(); ++index)
                {
                    char key[16];
                    const int written = std::snprintf(key, sizeof(key), "%llu",
                                                      static_cast<unsigned long long>(index));
                    if (written <= 0)
                    {
                        return false;
                    }
                    if (!EncodeElement(String(key), items[index], body, depth + 1))
                    {
                        return false;
                    }
                }
            }
            else
            {
                const Serialization::JsonValue::ObjectStorage& members = value.Members();
                for (SizeType index = 0; index < members.Count(); ++index)
                {
                    if (!EncodeElement(members[index].First, members[index].Second,
                                       body, depth + 1))
                    {
                        return false;
                    }
                }
            }
            body.PushBack(0u);   // 文档终止符

            // 总长 = 4（自身）+ body
            const Int32 totalLength = static_cast<Int32>(4 + body.Count());
            WriteInt32(output, totalLength);
            for (SizeType index = 0; index < body.Count(); ++index)
            {
                output.PushBack(body[index]);
            }
            return true;
        }

        /// <summary>编码单个元素（类型字节 + 名字 + 值）。</summary>
        /// <param name="name">元素名。</param>
        /// <param name="value">元素值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool EncodeElement(const String& name,
                                                const Serialization::JsonValue& value,
                                                Collections::List<Byte>& output, SizeType depth)
        {
            using Serialization::JsonType;
            using Serialization::JsonValue;

            // 扩展类型（$ 前缀约定）
            if (value.Type() == JsonType::Object)
            {
                if (value.Contains("$oid"))
                {
                    const String hex = value.Get("$oid").AsString();
                    BsonObjectId id;
                    if (!BsonObjectId::TryParse(hex, id))
                    {
                        return false;
                    }
                    output.PushBack(0x07u);
                    WriteCString(output, name);
                    for (int index = 0; index < 12; ++index)
                    {
                        output.PushBack(id.Bytes[index]);
                    }
                    return true;
                }
                if (value.Contains("$binary"))
                {
                    const JsonValue& binary = value.Get("$binary");
                    const String base64 = binary.Get("base64").AsString();
                    const String subType = binary.Get("subType").AsString(String("00"));
                    Collections::List<Byte> raw;
                    if (!Cryptography::Base64::Decode(base64.Data(), base64.Length(), raw))
                    {
                        return false;
                    }
                    if (subType.Length() != 2)
                    {
                        return false;
                    }
                    output.PushBack(0x05u);
                    WriteCString(output, name);
                    WriteInt32(output, static_cast<Int32>(raw.Count()));
                    output.PushBack(static_cast<Byte>(std::strtoul(subType.Data(), nullptr, 16)));
                    for (SizeType index = 0; index < raw.Count(); ++index)
                    {
                        output.PushBack(raw[index]);
                    }
                    return true;
                }
                if (value.Contains("$date"))
                {
                    output.PushBack(0x09u);
                    WriteCString(output, name);
                    WriteInt64(output, value.Get("$date").AsInteger());
                    return true;
                }
                if (value.Contains("$timestamp"))
                {
                    const JsonValue& stamp = value.Get("$timestamp");
                    const Int64 t = stamp.Get("t").AsInteger();
                    const Int64 i = stamp.Get("i").AsInteger();
                    output.PushBack(0x11u);
                    WriteCString(output, name);
                    WriteInt64(output, (static_cast<UInt64>(static_cast<UInt32>(i)) << 32) |
                                           static_cast<UInt32>(t));
                    return true;
                }
                // 普通子文档
                output.PushBack(0x03u);
                WriteCString(output, name);
                return EncodeDocument(value, output, depth);
            }

            switch (value.Type())
            {
            case JsonType::String:
                output.PushBack(0x02u);
                WriteCString(output, name);
                WriteBsonString(output, value.AsString());
                return true;
            case JsonType::Boolean:
                output.PushBack(0x08u);
                WriteCString(output, name);
                output.PushBack(value.AsBoolean() ? 1u : 0u);
                return true;
            case JsonType::Null:
                output.PushBack(0x0Au);
                WriteCString(output, name);
                return true;
            case JsonType::Number:
            {
                if (value.IsIntegerValue())
                {
                    const Int64 integer = value.AsInteger();
                    if (integer >= -2147483648ll && integer <= 2147483647ll)
                    {
                        output.PushBack(0x10u);
                        WriteCString(output, name);
                        WriteInt32(output, static_cast<Int32>(integer));
                        return true;
                    }
                    output.PushBack(0x12u);
                    WriteCString(output, name);
                    WriteInt64(output, integer);
                    return true;
                }
                output.PushBack(0x01u);
                WriteCString(output, name);
                WriteDouble(output, value.AsNumber());
                return true;
            }
            case JsonType::Object:
                output.PushBack(0x03u);
                WriteCString(output, name);
                return EncodeDocument(value, output, depth);
            case JsonType::Array:
                output.PushBack(0x04u);
                WriteCString(output, name);
                return EncodeDocument(value, output, depth);
            default:
                return false;
            }
        }

        /// <summary>解码整个文档。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">可用总长。</param>
        /// <param name="isArray">当前文档按数组输出（0x04 元素进入时为 true）。</param>
        /// <param name="output">输出 JSON 值。</param>
        /// <param name="consumed">输出消耗的字节数（= 文档总长）。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool DecodeDocument(const Byte* data, SizeType length, bool isArray,
                                                 Serialization::JsonValue& output,
                                                 SizeType& consumed, SizeType depth)
        {
            if (depth > MaxDepth)
            {
                return false;
            }
            SizeType position = 0;
            Int32 declaredLength = 0;
            if (!TryReadInt32(data, length, position, declaredLength) ||
                declaredLength < 5 || static_cast<SizeType>(declaredLength) > length)
            {
                return false;
            }
            const SizeType documentEnd = static_cast<SizeType>(declaredLength);
            output = isArray ? Serialization::JsonValue::MakeArray()
                             : Serialization::JsonValue::MakeObject();

            while (position < documentEnd)
            {
                if (data[position] == 0u)
                {
                    ++position;   // 文档终止符
                    break;
                }
                const Byte elementType = data[position++];
                String name;
                if (!TryReadCString(data, documentEnd, position, name))
                {
                    return false;
                }
                Serialization::JsonValue item;
                if (!DecodeElementValue(data, documentEnd, position, elementType, item, depth))
                {
                    return false;
                }
                if (isArray)
                {
                    output.Add(std::move(item));
                }
                else
                {
                    output.Set(name, std::move(item));
                }
            }
            if (position != documentEnd)
            {
                return false;
            }
            consumed = documentEnd;
            return true;
        }

        /// <summary>解码单个元素的值。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="documentEnd">本文档的结束偏移。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="elementType">元素类型字节。</param>
        /// <param name="output">输出值。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool DecodeElementValue(const Byte* data, SizeType documentEnd,
                                                     SizeType& position, Byte elementType,
                                                     Serialization::JsonValue& output,
                                                     SizeType depth)
        {
            using Serialization::JsonValue;
            const SizeType length = documentEnd;
            switch (elementType)
            {
            case 0x01u:   // double
            {
                Int64 bits = 0;
                if (!TryReadInt64(data, length, position, bits))
                {
                    return false;
                }
                double value = 0.0;
                const UInt64 raw = static_cast<UInt64>(bits);
                std::memcpy(&value, &raw, 8);
                output = JsonValue(value);
                return true;
            }
            case 0x02u:   // string
            {
                String text;
                if (!TryReadBsonString(data, length, position, text))
                {
                    return false;
                }
                output = JsonValue(text);
                return true;
            }
            case 0x03u:   // document
            case 0x04u:   // array
            {
                SizeType used = 0;
                if (!DecodeDocument(data + position, length - position,
                                    elementType == 0x04u, output, used, depth + 1))
                {
                    return false;
                }
                position += used;
                return true;
            }
            case 0x05u:   // binary
            {
                Int32 binaryLength = 0;
                if (!TryReadInt32(data, length, position, binaryLength) || binaryLength < 0 ||
                    position + 1 + static_cast<SizeType>(binaryLength) > length)
                {
                    return false;
                }
                const Byte subType = data[position++];
                const SizeType byteCount = static_cast<SizeType>(binaryLength);
                Collections::List<Byte> raw;
                raw.Resize(byteCount);
                if (byteCount != 0)
                {
                    std::memcpy(raw.Data(), data + position, byteCount);
                }
                position += byteCount;
                static const char* digits = "0123456789abcdef";
                char hex[3];
                hex[0] = digits[(subType >> 4) & 0x0F];
                hex[1] = digits[subType & 0x0F];
                hex[2] = '\0';
                JsonValue binary = JsonValue::MakeObject();
                binary.Set("base64", JsonValue(Cryptography::Base64::Encode(raw.Data(), raw.Count())));
                binary.Set("subType", JsonValue(hex));
                output = JsonValue::MakeObject();
                output.Set("$binary", std::move(binary));
                return true;
            }
            case 0x07u:   // ObjectId
            {
                if (position + 12 > length)
                {
                    return false;
                }
                BsonObjectId id;
                std::memcpy(id.Bytes, data + position, 12);
                position += 12;
                output = JsonValue::MakeObject();
                output.Set("$oid", JsonValue(id.ToHex()));
                return true;
            }
            case 0x08u:   // bool
            {
                if (position + 1 > length)
                {
                    return false;
                }
                output = JsonValue(data[position++] != 0u);
                return true;
            }
            case 0x09u:   // UTC datetime
            {
                Int64 milliseconds = 0;
                if (!TryReadInt64(data, length, position, milliseconds))
                {
                    return false;
                }
                output = JsonValue::MakeObject();
                output.Set("$date", JsonValue(milliseconds));
                return true;
            }
            case 0x0Au:   // null
                output = JsonValue();
                return true;
            case 0x10u:   // int32
            {
                Int32 value = 0;
                if (!TryReadInt32(data, length, position, value))
                {
                    return false;
                }
                output = JsonValue(static_cast<Int64>(value));
                return true;
            }
            case 0x11u:   // timestamp
            {
                Int64 bits = 0;
                if (!TryReadInt64(data, length, position, bits))
                {
                    return false;
                }
                const UInt64 raw = static_cast<UInt64>(bits);
                JsonValue stamp = JsonValue::MakeObject();
                stamp.Set("t", JsonValue(static_cast<Int64>(raw & 0xFFFFFFFFull)));
                stamp.Set("i", JsonValue(static_cast<Int64>((raw >> 32) & 0xFFFFFFFFull)));
                output = JsonValue::MakeObject();
                output.Set("$timestamp", std::move(stamp));
                return true;
            }
            case 0x12u:   // int64
            {
                Int64 value = 0;
                if (!TryReadInt64(data, length, position, value))
                {
                    return false;
                }
                output = JsonValue(value);
                return true;
            }
            default:
                return false;   // 不支持（regex / code / dbpointer / decimal128 等）
            }
        }
    };
}  // namespace ASL::Formats::Bson
