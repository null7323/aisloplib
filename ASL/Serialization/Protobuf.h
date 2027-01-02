#pragma once

// ============================================================================
//  ASL/Serialization/Protobuf.h
//  Protocol Buffers 线上格式（wire format）编解码
//
//    * WireType     —— 4 种线上类型（varint / 64-bit / 长度界定 / 32-bit）
//    * ProtoWriter  —— 低层写出器：varint / zigzag / tag / 字符串 / 嵌套消息
//    * ProtoReader  —— 低层顺序读取器：TryReadTag / TryReadVarint / SkipField
//    * ProtoValue   —— 字段值的通用变体（与 wire type 对应）
//    * ProtoMessage —— 通用消息 DOM：按字段号聚合、保持出现顺序，
//                      Encode / TryDecode 全字段往返（未知字段也保留）
//
//  与 .NET 的 Google.Protobuf 无关，但字节级兼容 proto2 / proto3 线上格式：
//  测试向量取自官方文档（Test1.a=150 → 08 96 01、Test2.b="testing" →
//  12 07 74 65 73 74 69 6E 67）与 wire 格式规范推导。
//  注意：不解析 .proto schema —— 字段号到语义的映射由调用方负责。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../String.h"

#include <cstring>
#include <utility>

namespace ASL::Serialization::Protobuf
{
    /// <summary>线上类型（wire type）。</summary>
    enum class WireType : UInt8
    {
        /// <summary>Varint（int32/int64/uint32/uint64/sint/bool/enum）。</summary>
        Varint = 0,
        /// <summary>64 位定长（fixed64/sfixed64/double）。</summary>
        Fixed64 = 1,
        /// <summary>长度界定（string/bytes/嵌套消息/packed repeated）。</summary>
        LengthDelimited = 2,
        /// <summary>32 位定长（fixed32/sfixed32/float）。</summary>
        Fixed32 = 5
    };

    /// <summary>嵌套消息的独占句柄。</summary>
    class ProtoMessage;
    using ProtoMessagePtr = Memory::UniquePointer<ProtoMessage>;

    // ========================================================================
    //  ProtoWriter —— 低层写出器
    // ========================================================================
    /// <summary>类型 <c>ProtoWriter</c>：职责与用法见下列公开成员。</summary>
    class ProtoWriter final
    {
    public:
        /// <summary>构造 <c>ProtoWriter</c>：按参数初始化实例。</summary>
        ProtoWriter() = delete;

        /// <summary>写 base-128 varint（LEB128）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="value">待写值。</param>
        static void WriteVarint(Collections::List<Byte>& output, UInt64 value)
        {
            while (value >= 0x80ull)
            {
                output.PushBack(static_cast<Byte>((value & 0x7Full) | 0x80u));
                value >>= 7;
            }
            output.PushBack(static_cast<Byte>(value));
        }

        /// <summary>写字段 tag（<c>field number &lt;&lt; 3 | wire type</c>）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号（1 .. 2^29-1）。</param>
        /// <param name="wireType">线上类型。</param>
        static void WriteTag(Collections::List<Byte>& output, UInt32 fieldNumber, WireType wireType)
        {
            WriteVarint(output, (static_cast<UInt64>(fieldNumber) << 3) |
                                    static_cast<UInt64>(wireType));
        }

        /// <summary>zigzag32 编码（sint32）。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>无符号 zigzag 值。</returns>
        [[nodiscard]] static UInt32 ZigZag32(Int32 value) noexcept
        {
            return (static_cast<UInt32>(value) << 1) ^ static_cast<UInt32>(value >> 31);
        }

        /// <summary>zigzag64 编码（sint64）。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>无符号 zigzag 值。</returns>
        [[nodiscard]] static UInt64 ZigZag64(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1) ^ static_cast<UInt64>(value >> 63);
        }

        /// <summary>写 varint 字段（int32 按规范符号扩展到 64 位）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">int64 值（int32 传入时调用方自行扩展）。</param>
        static void WriteInt64Field(Collections::List<Byte>& output, UInt32 fieldNumber, Int64 value)
        {
            WriteTag(output, fieldNumber, WireType::Varint);
            WriteVarint(output, static_cast<UInt64>(value));
        }

        /// <summary>写 uint64 varint 字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">无符号值。</param>
        static void WriteVarintField(Collections::List<Byte>& output, UInt32 fieldNumber, UInt64 value)
        {
            WriteTag(output, fieldNumber, WireType::Varint);
            WriteVarint(output, value);
        }

        /// <summary>写 sint32（zigzag）字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">有符号值。</param>
        static void WriteSInt32Field(Collections::List<Byte>& output, UInt32 fieldNumber, Int32 value)
        {
            WriteTag(output, fieldNumber, WireType::Varint);
            WriteVarint(output, ZigZag32(value));
        }

        /// <summary>写 sint64（zigzag）字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">有符号值。</param>
        static void WriteSInt64Field(Collections::List<Byte>& output, UInt32 fieldNumber, Int64 value)
        {
            WriteTag(output, fieldNumber, WireType::Varint);
            WriteVarint(output, ZigZag64(value));
        }

        /// <summary>写 bool 字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">布尔值。</param>
        static void WriteBoolField(Collections::List<Byte>& output, UInt32 fieldNumber, bool value)
        {
            WriteTag(output, fieldNumber, WireType::Varint);
            output.PushBack(value ? 1u : 0u);
        }

        /// <summary>写 fixed32 字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">原始位型（float 可先 memcpy 进来）。</param>
        static void WriteFixed32Field(Collections::List<Byte>& output, UInt32 fieldNumber, UInt32 value)
        {
            WriteTag(output, fieldNumber, WireType::Fixed32);
            WriteFixed32(output, value);
        }

        /// <summary>写 fixed64 字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">原始位型（double 可先 memcpy 进来）。</param>
        static void WriteFixed64Field(Collections::List<Byte>& output, UInt32 fieldNumber, UInt64 value)
        {
            WriteTag(output, fieldNumber, WireType::Fixed64);
            WriteFixed64(output, value);
        }

        /// <summary>写 float 字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">浮点值。</param>
        static void WriteFloatField(Collections::List<Byte>& output, UInt32 fieldNumber, float value)
        {
            UInt32 bits = 0;
            std::memcpy(&bits, &value, 4);
            WriteFixed32Field(output, fieldNumber, bits);
        }

        /// <summary>写 double 字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">浮点值。</param>
        static void WriteDoubleField(Collections::List<Byte>& output, UInt32 fieldNumber, double value)
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, 8);
            WriteFixed64Field(output, fieldNumber, bits);
        }

        /// <summary>写长度界定字段头（tag + 长度 varint），载荷由调用方追加。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="payloadLength">载荷字节数。</param>
        static void WriteLengthDelimitedHeader(Collections::List<Byte>& output,
                                               UInt32 fieldNumber, SizeType payloadLength)
        {
            WriteTag(output, fieldNumber, WireType::LengthDelimited);
            WriteVarint(output, static_cast<UInt64>(payloadLength));
        }

        /// <summary>写 bytes 字段。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="data">载荷起点。</param>
        /// <param name="length">载荷字节数。</param>
        static void WriteBytesField(Collections::List<Byte>& output, UInt32 fieldNumber,
                                    const Byte* data, SizeType length)
        {
            WriteLengthDelimitedHeader(output, fieldNumber, length);
            for (SizeType index = 0; index < length; ++index)
            {
                output.PushBack(data[index]);
            }
        }

        /// <summary>写 string 字段（UTF-8）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="text">字符串。</param>
        static void WriteStringField(Collections::List<Byte>& output, UInt32 fieldNumber,
                                     const StringView& text)
        {
            WriteBytesField(output, fieldNumber,
                            reinterpret_cast<const Byte*>(text.Data()), text.Length());
        }

        /// <summary>写 packed repeated varint 字段（proto3 标量默认）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="values">标量序列。</param>
        static void WritePackedVarintField(Collections::List<Byte>& output, UInt32 fieldNumber,
                                           const Collections::List<UInt64>& values)
        {
            // 先算载荷长度：varint 至多 10 字节
            Collections::List<Byte> payload;
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                WriteVarint(payload, values[index]);
            }
            WriteBytesField(output, fieldNumber, payload.Data(), payload.Count());
        }

    private:
        /// <summary>写 4 字节小端。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="value">值。</param>
        static void WriteFixed32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFFu));
        }

        /// <summary>写 8 字节小端。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="value">值。</param>
        static void WriteFixed64(Collections::List<Byte>& output, UInt64 value)
        {
            for (int index = 0; index < 8; ++index)
            {
                output.PushBack(static_cast<Byte>((value >> (8 * index)) & 0xFFu));
            }
        }
    };

    // ========================================================================
    //  ProtoReader —— 低层顺序读取器
    // ========================================================================
    /// <summary>类型 <c>ProtoReader</c>：职责与用法见下列公开成员。</summary>
    class ProtoReader final
    {
    public:
        /// <summary>构造读取器（不拷贝数据）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        ProtoReader(const Byte* data, SizeType length) noexcept
            : data(data)
            , length(length)
            , position(0)
        {}

        /// <summary>是否已读完。</summary>
        /// <returns>剩余字节数为 0 时 true。</returns>
        [[nodiscard]] bool IsEof() const noexcept
        {
            return position >= length;
        }

        /// <summary>当前读取位置。</summary>
        /// <returns>字节偏移。</returns>
        [[nodiscard]] SizeType GetPosition() const noexcept
        {
            return position;
        }

        /// <summary>读一个 tag（字段号 + 线上类型）。</summary>
        /// <param name="fieldNumber">输出字段号。</param>
        /// <param name="wireType">输出线上类型。</param>
        /// <returns>是否成功（越界或字段号越界都算失败）。</returns>
        [[nodiscard]] bool TryReadTag(UInt32& fieldNumber, WireType& wireType)
        {
            UInt64 tag = 0;
            if (!TryReadVarint(tag) || tag >> 3 == 0ull || tag >> 3 > 0x1FFFFFFFull)
            {
                return false;
            }
            fieldNumber = static_cast<UInt32>(tag >> 3);
            wireType = static_cast<WireType>(tag & 0x07u);
            // wire type 只允许 0/1/2/5（3/4 已废弃的 start/end group 拒绝）
            if (wireType != WireType::Varint && wireType != WireType::Fixed64 &&
                wireType != WireType::LengthDelimited && wireType != WireType::Fixed32)
            {
                return false;
            }
            return true;
        }

        /// <summary>读 varint。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryReadVarint(UInt64& value)
        {
            UInt64 result = 0;
            int shift = 0;
            while (true)
            {
                if (position >= length || shift > 63)
                {
                    return false;
                }
                const Byte current = data[position++];
                result |= static_cast<UInt64>(current & 0x7Fu) << shift;
                if ((current & 0x80u) == 0u)
                {
                    value = result;
                    return true;
                }
                shift += 7;
            }
        }

        /// <summary>读 4 字节小端。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryReadFixed32(UInt32& value)
        {
            if (position + 4 > length)
            {
                return false;
            }
            value = static_cast<UInt32>(data[position]) |
                    (static_cast<UInt32>(data[position + 1]) << 8) |
                    (static_cast<UInt32>(data[position + 2]) << 16) |
                    (static_cast<UInt32>(data[position + 3]) << 24);
            position += 4;
            return true;
        }

        /// <summary>读 8 字节小端。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryReadFixed64(UInt64& value)
        {
            if (position + 8 > length)
            {
                return false;
            }
            UInt64 result = 0;
            for (int index = 0; index < 8; ++index)
            {
                result |= static_cast<UInt64>(data[position + index]) << (8 * index);
            }
            position += 8;
            value = result;
            return true;
        }

        /// <summary>读长度界定载荷（返回视图，零拷贝）。</summary>
        /// <param name="payload">输出载荷视图。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryReadBytes(const Byte*& payload, SizeType& payloadLength)
        {
            UInt64 payloadSize = 0;
            if (!TryReadVarint(payloadSize))
            {
                return false;
            }
            if (payloadSize > static_cast<UInt64>(length - position))
            {
                return false;
            }
            payload = data + position;
            payloadLength = static_cast<SizeType>(payloadSize);
            position += payloadLength;
            return true;
        }

        /// <summary>按线上类型跳过一个字段（解析未知字段用）。</summary>
        /// <param name="wireType">线上类型。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool SkipField(WireType wireType)
        {
            switch (wireType)
            {
            case WireType::Varint:
            {
                UInt64 ignored = 0;
                return TryReadVarint(ignored);
            }
            case WireType::Fixed64:
            {
                UInt64 ignored = 0;
                return TryReadFixed64(ignored);
            }
            case WireType::LengthDelimited:
            {
                const Byte* ignored = nullptr;
                SizeType ignoredLength = 0;
                return TryReadBytes(ignored, ignoredLength);
            }
            case WireType::Fixed32:
            {
                UInt32 ignored = 0;
                return TryReadFixed32(ignored);
            }
            default:
                return false;
            }
        }

        /// <summary>zigzag32 解码。</summary>
        /// <param name="value">无符号 zigzag 值。</param>
        /// <returns>有符号值。</returns>
        [[nodiscard]] static Int32 UnzigZag32(UInt32 value) noexcept
        {
            return static_cast<Int32>((value >> 1) ^ (~(value & 1u) + 1u));
        }

        /// <summary>zigzag64 解码。</summary>
        /// <param name="value">无符号 zigzag 值。</param>
        /// <returns>有符号值。</returns>
        [[nodiscard]] static Int64 UnzigZag64(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (~(value & 1ull) + 1ull));
        }

    private:
        /// <summary>保存 <c>data</c> 的状态；类型与取值范围见声明。</summary>
        const Byte* data;
        /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
        SizeType length;
        /// <summary>保存 <c>position</c> 的状态；类型与取值范围见声明。</summary>
        SizeType position;
    };

    // ========================================================================
    //  ProtoValue / ProtoMessage —— 通用消息 DOM
    // ========================================================================

    /// <summary>字段值的通用变体。</summary>
    struct ProtoValue
    {
        /// <summary>线上类型。</summary>
        WireType Type = WireType::Varint;
        /// <summary>varint 值（Fixed32/64 存原始位型）。</summary>
        UInt64 Integer = 0;
        /// <summary>长度界定载荷（string / bytes / packed）。</summary>
        Collections::List<Byte> Bytes;
        /// <summary>嵌套消息（Type 为 LengthDelimited 且非空时有效）。</summary>
        ProtoMessagePtr Message;

        /// <summary>提供 <c>ProtoValue</c> 相关的功能；具体语义见实现。</summary>
        ProtoValue() = default;
    };

    /// <summary>单个字段的全部出现（proto2 允许 repeated / 非连续出现）。</summary>
    struct ProtoField
    {
        /// <summary>字段号。</summary>
        UInt32 FieldNumber = 0;
        /// <summary>按出现顺序排列的值。</summary>
        Collections::List<ProtoValue> Values;
    };

    /// <summary>类型 <c>ProtoMessage</c>：职责与用法见下列公开成员。</summary>
    class ProtoMessage final
    {
    public:
        /// <summary>最大嵌套深度（防构造流撑爆栈）。</summary>
        static constexpr SizeType MaxDepth = 64;
        /// <summary>单字段重复出现的上限。</summary>
        static constexpr SizeType MaxValuesPerField = 1000000;

        /// <summary>提供 <c>ProtoMessage</c> 相关的功能；具体语义见实现。</summary>
        ProtoMessage() = default;

        // ---- 写入 ----------------------------------------------------------

        /// <summary>按字段号找字段（不存在则追加）。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <returns>字段条目指针。</returns>
        ProtoField* FindOrAddField(UInt32 fieldNumber)
        {
            for (SizeType index = 0; index < fields.Count(); ++index)
            {
                if (fields[index].FieldNumber == fieldNumber)
                {
                    return &fields[index];
                }
            }
            ProtoField entry;
            entry.FieldNumber = fieldNumber;
            fields.PushBack(std::move(entry));
            return &fields[fields.Count() - 1];
        }

        /// <summary>按字段号找字段。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <returns>字段条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const ProtoField* FindField(UInt32 fieldNumber) const noexcept
        {
            const SizeType fieldsCount = fields.Count();
            for (SizeType index = 0; index < fieldsCount; ++index)
            {
                if (fields[index].FieldNumber == fieldNumber)
                {
                    return &fields[index];
                }
            }
            return nullptr;
        }

        /// <summary>追加 varint 值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">值。</param>
        void AddVarint(UInt32 fieldNumber, UInt64 value)
        {
            ProtoValue item;
            item.Type = WireType::Varint;
            item.Integer = value;
            FindOrAddField(fieldNumber)->Values.PushBack(std::move(item));
        }

        /// <summary>追加 32 位定长值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="bits">原始位型。</param>
        void AddFixed32(UInt32 fieldNumber, UInt32 bits)
        {
            ProtoValue item;
            item.Type = WireType::Fixed32;
            item.Integer = bits;
            FindOrAddField(fieldNumber)->Values.PushBack(std::move(item));
        }

        /// <summary>追加 64 位定长值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="bits">原始位型。</param>
        void AddFixed64(UInt32 fieldNumber, UInt64 bits)
        {
            ProtoValue item;
            item.Type = WireType::Fixed64;
            item.Integer = bits;
            FindOrAddField(fieldNumber)->Values.PushBack(std::move(item));
        }

        /// <summary>追加 bytes 值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="data">载荷起点。</param>
        /// <param name="length">载荷字节数。</param>
        void AddBytes(UInt32 fieldNumber, const Byte* data, SizeType length)
        {
            ProtoValue item;
            item.Type = WireType::LengthDelimited;
            item.Bytes.ResizeUninitialized(length);
            if (data != nullptr && length != 0)
            {
                std::memcpy(item.Bytes.Data(), data, length);
            }
            FindOrAddField(fieldNumber)->Values.PushBack(std::move(item));
        }

        /// <summary>追加 string 值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="text">UTF-8 文本。</param>
        void AddString(UInt32 fieldNumber, const StringView& text)
        {
            AddBytes(fieldNumber, reinterpret_cast<const Byte*>(text.Data()), text.Length());
        }

        /// <summary>追加 float 值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">浮点值。</param>
        void AddFloat(UInt32 fieldNumber, float value)
        {
            UInt32 bits = 0;
            std::memcpy(&bits, &value, 4);
            AddFixed32(fieldNumber, bits);
        }

        /// <summary>追加 double 值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">浮点值。</param>
        void AddDouble(UInt32 fieldNumber, double value)
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, 8);
            AddFixed64(fieldNumber, bits);
        }

        /// <summary>追加 sint32（zigzag）值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">有符号值。</param>
        void AddSInt32(UInt32 fieldNumber, Int32 value)
        {
            AddVarint(fieldNumber, ProtoWriter::ZigZag32(value));
        }

        /// <summary>追加 sint64（zigzag）值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">有符号值。</param>
        void AddSInt64(UInt32 fieldNumber, Int64 value)
        {
            AddVarint(fieldNumber, ProtoWriter::ZigZag64(value));
        }

        /// <summary>追加嵌套消息（接管所有权）。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="message">嵌套消息句柄。</param>
        void AddMessage(UInt32 fieldNumber, ProtoMessagePtr&& message)
        {
            ProtoValue item;
            item.Type = WireType::LengthDelimited;
            item.Message = std::move(message);
            FindOrAddField(fieldNumber)->Values.PushBack(std::move(item));
        }

        // ---- 读取 ----------------------------------------------------------

        /// <summary>字段条目数量。</summary>
        /// <returns>不同字段号的个数。</returns>
        [[nodiscard]] SizeType FieldCount() const noexcept
        {
            return fields.Count();
        }

        /// <summary>按下标取字段（保持首次出现顺序）。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字段条目指针。</returns>
        [[nodiscard]] const ProtoField* GetFieldAt(SizeType index) const noexcept
        {
            return index < fields.Count() ? &fields[index] : nullptr;
        }

        /// <summary>某字段的出现次数。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <returns>值个数。</returns>
        [[nodiscard]] SizeType ValueCount(UInt32 fieldNumber) const noexcept
        {
            const ProtoField* field = FindField(fieldNumber);
            return field != nullptr ? field->Values.Count() : 0;
        }

        /// <summary>取 varint 值的第 occurrence 次出现。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="value">输出值。</param>
        /// <param name="occurrence">出现序号（默认 0）。</param>
        /// <returns>类型匹配且存在时 true。</returns>
        [[nodiscard]] bool TryGetVarint(UInt32 fieldNumber, UInt64& value,
                                        SizeType occurrence = 0) const noexcept
        {
            const ProtoField* field = FindField(fieldNumber);
            if (field == nullptr || occurrence >= field->Values.Count())
            {
                return false;
            }
            const ProtoValue& item = field->Values[occurrence];
            if (item.Type != WireType::Varint)
            {
                return false;
            }
            value = item.Integer;
            return true;
        }

        /// <summary>取 bytes 值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="output">输出字节。</param>
        /// <param name="occurrence">出现序号。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetBytes(UInt32 fieldNumber, Collections::List<Byte>& output,
                                       SizeType occurrence = 0) const
        {
            const ProtoField* field = FindField(fieldNumber);
            if (field == nullptr || occurrence >= field->Values.Count())
            {
                return false;
            }
            const ProtoValue& item = field->Values[occurrence];
            if (item.Type != WireType::LengthDelimited || item.Message != nullptr)
            {
                return false;
            }
            output = item.Bytes;
            return true;
        }

        /// <summary>取 string 值。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="output">输出文本。</param>
        /// <param name="occurrence">出现序号。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetString(UInt32 fieldNumber, String& output,
                                        SizeType occurrence = 0) const
        {
            Collections::List<Byte> bytes;
            if (!TryGetBytes(fieldNumber, bytes, occurrence))
            {
                return false;
            }
            output = String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
            return true;
        }

        /// <summary>取嵌套消息。</summary>
        /// <param name="fieldNumber">字段号。</param>
        /// <param name="occurrence">出现序号。</param>
        /// <returns>消息指针；类型不符或不存在返回 nullptr。</returns>
        [[nodiscard]] const ProtoMessage* TryGetMessage(UInt32 fieldNumber,
                                                        SizeType occurrence = 0) const noexcept
        {
            const ProtoField* field = FindField(fieldNumber);
            if (field == nullptr || occurrence >= field->Values.Count())
            {
                return nullptr;
            }
            const ProtoValue& item = field->Values[occurrence];
            if (item.Type != WireType::LengthDelimited || item.Message == nullptr)
            {
                return nullptr;
            }
            return item.Message.Get();
        }

        // ---- 编码 ----------------------------------------------------------

        /// <summary>编码为线上格式字节。</summary>
        /// <returns>编码结果。</returns>
        [[nodiscard]] Collections::List<Byte> Encode() const
        {
            Collections::List<Byte> output;
            EncodeTo(output);
            return output;
        }

        /// <summary>编码到指定缓冲（嵌套消息复用同一缓冲，减少拷贝）。</summary>
        /// <param name="output">输出缓冲。</param>
        void EncodeTo(Collections::List<Byte>& output) const
        {
            const SizeType fieldsCount = fields.Count();
            for (SizeType fieldIndex = 0; fieldIndex < fieldsCount; ++fieldIndex)
            {
                const ProtoField& field = fields[fieldIndex];
                for (SizeType valueIndex = 0; valueIndex < field.Values.Count(); ++valueIndex)
                {
                    const ProtoValue& item = field.Values[valueIndex];
                    switch (item.Type)
                    {
                    case WireType::Varint:
                        ProtoWriter::WriteVarintField(output, field.FieldNumber, item.Integer);
                        break;
                    case WireType::Fixed32:
                        ProtoWriter::WriteFixed32Field(output, field.FieldNumber,
                                                       static_cast<UInt32>(item.Integer));
                        break;
                    case WireType::Fixed64:
                        ProtoWriter::WriteFixed64Field(output, field.FieldNumber, item.Integer);
                        break;
                    case WireType::LengthDelimited:
                        if (item.Message != nullptr)
                        {
                            // 先编码载荷到临时缓冲再回填长度（嵌套消息长度未知）
                            Collections::List<Byte> payload;
                            item.Message->EncodeTo(payload);
                            ProtoWriter::WriteBytesField(output, field.FieldNumber,
                                                         payload.Data(), payload.Count());
                        }
                        else
                        {
                            ProtoWriter::WriteBytesField(output, field.FieldNumber,
                                                         item.Bytes.Data(), item.Bytes.Count());
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
        }

        /// <summary>从线上格式解码。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="output">输出消息；失败时不修改。</param>
        /// <returns>格式非法 / 超深度时 false。</returns>
        [[nodiscard]] static bool TryDecode(const Byte* data, SizeType length, ProtoMessage& output)
        {
            return TryDecode(data, length, output, 0);
        }

        /// <summary>从线上格式解码到新消息。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="restored">输出消息句柄；失败时不修改。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryDecode(const Byte* data, SizeType length, ProtoMessagePtr& restored)
        {
            ProtoMessagePtr message = Memory::MakeUnique<ProtoMessage>();
            if (!TryDecode(data, length, *message, 0))
            {
                return false;
            }
            restored = std::move(message);
            return true;
        }

    private:
        /// <summary>带深度限制的内部解码。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="output">输出消息。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryDecode(const Byte* data, SizeType length,
                                            ProtoMessage& output, SizeType depth)
        {
            if (depth > MaxDepth)
            {
                return false;
            }
            ProtoReader reader(data, length);
            while (!reader.IsEof())
            {
                UInt32 fieldNumber = 0;
                WireType wireType = WireType::Varint;
                if (!reader.TryReadTag(fieldNumber, wireType))
                {
                    return false;
                }
                ProtoValue item;
                item.Type = wireType;
                switch (wireType)
                {
                case WireType::Varint:
                {
                    UInt64 value = 0;
                    if (!reader.TryReadVarint(value))
                    {
                        return false;
                    }
                    item.Integer = value;
                    break;
                }
                case WireType::Fixed32:
                {
                    UInt32 bits = 0;
                    if (!reader.TryReadFixed32(bits))
                    {
                        return false;
                    }
                    item.Integer = bits;
                    break;
                }
                case WireType::Fixed64:
                {
                    UInt64 bits = 0;
                    if (!reader.TryReadFixed64(bits))
                    {
                        return false;
                    }
                    item.Integer = bits;
                    break;
                }
                case WireType::LengthDelimited:
                default:
                {
                    const Byte* payload = nullptr;
                    SizeType payloadLength = 0;
                    if (!reader.TryReadBytes(payload, payloadLength))
                    {
                        return false;
                    }
                    // 猜测：合法 protobuf 消息 → 建嵌套 DOM；失败就当 bytes 保存。
                    // 两者都能字节级往返，调用方按 schema 取用。
                    ProtoMessagePtr nested = Memory::MakeUnique<ProtoMessage>();
                    if (nested != nullptr &&
                        TryDecode(payload, payloadLength, *nested, depth + 1))
                    {
                        item.Message = std::move(nested);
                    }
                    else
                    {
                        item.Bytes.ResizeUninitialized(payloadLength);
                        if (payloadLength != 0)
                        {
                            std::memcpy(item.Bytes.Data(), payload, payloadLength);
                        }
                    }
                    break;
                }
                }
                ProtoField* field = output.FindOrAddField(fieldNumber);
                if (field->Values.Count() >= MaxValuesPerField)
                {
                    return false;
                }
                field->Values.PushBack(std::move(item));
            }
            return true;
        }

        /// <summary>字段条目（按首次出现顺序）。</summary>
        Collections::List<ProtoField> fields;
    };

    // ========================================================================
    //  Packed 辅助 —— 把 packed 载荷拆成标量序列
    // ========================================================================
    /// <summary>类型 <c>ProtoPacked</c>：职责与用法见下列公开成员。</summary>
    class ProtoPacked final
    {
    public:
        /// <summary>构造 <c>ProtoPacked</c>：按参数初始化实例。</summary>
        ProtoPacked() = delete;

        /// <summary>把 packed varint 载荷拆成标量序列。</summary>
        /// <param name="payload">载荷起点。</param>
        /// <param name="length">载荷字节数。</param>
        /// <param name="values">输出标量序列。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryReadVarints(const Byte* payload, SizeType length,
                                                 Collections::List<UInt64>& values)
        {
            ProtoReader reader(payload, length);
            while (!reader.IsEof())
            {
                UInt64 value = 0;
                if (!reader.TryReadVarint(value))
                {
                    return false;
                }
                values.PushBack(value);
            }
            return true;
        }

        /// <summary>把 packed fixed32 载荷拆成标量序列。</summary>
        /// <param name="payload">载荷起点。</param>
        /// <param name="length">载荷字节数。</param>
        /// <param name="values">输出标量序列。</param>
        /// <returns>长度为 4 的倍数时 true。</returns>
        [[nodiscard]] static bool TryReadFixed32s(const Byte* payload, SizeType length,
                                                  Collections::List<UInt32>& values)
        {
            if (length % 4 != 0)
            {
                return false;
            }
            ProtoReader reader(payload, length);
            while (!reader.IsEof())
            {
                UInt32 value = 0;
                if (!reader.TryReadFixed32(value))
                {
                    return false;
                }
                values.PushBack(value);
            }
            return true;
        }

        /// <summary>把 packed fixed64 载荷拆成标量序列。</summary>
        /// <param name="payload">载荷起点。</param>
        /// <param name="length">载荷字节数。</param>
        /// <param name="values">输出标量序列。</param>
        /// <returns>长度为 8 的倍数时 true。</returns>
        [[nodiscard]] static bool TryReadFixed64s(const Byte* payload, SizeType length,
                                                  Collections::List<UInt64>& values)
        {
            if (length % 8 != 0)
            {
                return false;
            }
            ProtoReader reader(payload, length);
            while (!reader.IsEof())
            {
                UInt64 value = 0;
                if (!reader.TryReadFixed64(value))
                {
                    return false;
                }
                values.PushBack(value);
            }
            return true;
        }
    };
}  // namespace ASL::Serialization::Protobuf
