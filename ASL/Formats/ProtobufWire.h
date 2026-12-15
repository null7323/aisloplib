#pragma once

// ============================================================================
//  ASL/Formats/ProtobufWire.h
//  Protocol Buffers 线格式：varint / zigzag / 定长 / length-delimited
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  库里已有 JSON/MessagePack/CBOR/BSON，但 Protobuf 的 wire format 是另一套
//  生态：字段号 + wire type 的 tag、无符号 varint、zigzag 有符号整数、length-
//  delimited 嵌套消息。实现这一层后，无需 .proto 编译器也能读写任意消息。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * tag = (field << 3) | wireType，field 必须 ≥1；
//  * varint 最多 10 字节，第 10 字节只允许低 1 位；
//  * zigzag：sint32/sint64 用 (n << 1) ^ (n >> 63)；
//  * length-delimited 读取返回子区间指针，调用方可继续用 Reader 解析嵌套消息；
//  * 不支持 group（wire type 3/4），遇到时 SkipField 返回 false。
//
//  边界
//  --------------------------------------------------------------------------
//  * 解码严格校验截断、非法 wire type、长度越界；
//  * 只处理单条消息，不涉及 .proto schema、默认值或未知字段保留策略；
//  * 字符串按 UTF-8 字节原样处理。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>Protobuf wire type。</summary>
    enum class ProtobufWireType : UInt8
    {
        /// <summary>varint。</summary>
        Varint = 0,
        /// <summary>固定 64 位。</summary>
        Fixed64 = 1,
        /// <summary>长度前缀。</summary>
        LengthDelimited = 2,
        /// <summary>组开始（不支持）。</summary>
        StartGroup = 3,
        /// <summary>组结束（不支持）。</summary>
        EndGroup = 4,
        /// <summary>固定 32 位。</summary>
        Fixed32 = 5
    };

    /// <summary>Protobuf 编码器。</summary>
    class ProtobufWriter final
    {
    private:
        std::vector<UInt8> buffer_;

        /// <summary>写无符号 varint。</summary>
        void WriteVarintInternal(UInt64 value)
        {
            do
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7Fu);
                value >>= 7;
                if (value != 0) { byte |= 0x80u; }
                buffer_.push_back(byte);
            } while (value != 0);
        }

        /// <summary>写小端定长。</summary>
        void WriteLittleEndian(UInt64 value, SizeType size)
        {
            for (SizeType i = 0; i < size; ++i)
            {
                buffer_.push_back(static_cast<UInt8>((value >> (8 * i)) & 0xFFu));
            }
        }

    public:
        /// <summary>清空缓冲。</summary>
        void Reset() noexcept { buffer_.clear(); }

        /// <summary>写字段 tag。</summary>
        /// <param name="field">字段号（≥1）。</param>
        /// <param name="type">wire type。</param>
        void WriteTag(UInt32 field, ProtobufWireType type)
        {
            WriteVarintInternal((static_cast<UInt64>(field) << 3)
                                | static_cast<UInt64>(type));
        }

        /// <summary>写无符号 varint 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="value">值。</param>
        void WriteUInt64Field(UInt32 field, UInt64 value)
        {
            WriteTag(field, ProtobufWireType::Varint);
            WriteVarintInternal(value);
        }

        /// <summary>写有符号 zigzag 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="value">值。</param>
        void WriteInt64Field(UInt32 field, Int64 value)
        {
            const UInt64 zigzag = (static_cast<UInt64>(value) << 1)
                ^ (value < 0 ? ~static_cast<UInt64>(0) : static_cast<UInt64>(0));
            WriteUInt64Field(field, zigzag);
        }

        /// <summary>写有符号 32 位 zigzag 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="value">值。</param>
        void WriteInt32Field(UInt32 field, Int32 value)
        {
            WriteInt64Field(field, static_cast<Int64>(value));
        }

        /// <summary>写 bool 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="value">值。</param>
        void WriteBoolField(UInt32 field, bool value)
        {
            WriteUInt64Field(field, value ? 1u : 0u);
        }

        /// <summary>写 fixed32 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="value">值。</param>
        void WriteFixed32Field(UInt32 field, UInt32 value)
        {
            WriteTag(field, ProtobufWireType::Fixed32);
            WriteLittleEndian(value, 4);
        }

        /// <summary>写 fixed64 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="value">值。</param>
        void WriteFixed64Field(UInt32 field, UInt64 value)
        {
            WriteTag(field, ProtobufWireType::Fixed64);
            WriteLittleEndian(value, 8);
        }

        /// <summary>写 float 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="value">值。</param>
        void WriteFloatField(UInt32 field, Float32 value)
        {
            UInt32 bits = 0;
            static_assert(sizeof(bits) == sizeof(value), "float size");
            std::memcpy(&bits, &value, sizeof(bits));
            WriteFixed32Field(field, bits);
        }

        /// <summary>写 bytes/string 字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="data">字节起始。</param>
        /// <param name="size">字节数。</param>
        void WriteBytesField(UInt32 field, const void* data, SizeType size)
        {
            WriteTag(field, ProtobufWireType::LengthDelimited);
            WriteVarintInternal(size);
            if (data != nullptr && size != 0)
            {
                const UInt8* bytes = static_cast<const UInt8*>(data);
                buffer_.insert(buffer_.end(), bytes, bytes + size);
            }
        }

        /// <summary>写字符串字段。</summary>
        /// <param name="field">字段号。</param>
        /// <param name="text">文本。</param>
        void WriteStringField(UInt32 field, StringView text)
        {
            WriteBytesField(field, text.Data(), text.Length());
        }

        /// <summary>编码结果。</summary>
        /// <returns>字节缓冲。</returns>
        [[nodiscard]] const std::vector<UInt8>& Data() const noexcept { return buffer_; }
        /// <summary>编码结果（移动）。</summary>
        /// <returns>字节缓冲。</returns>
        [[nodiscard]] std::vector<UInt8> TakeData() { return std::move(buffer_); }
    };

    /// <summary>Protobuf 解码器。</summary>
    class ProtobufReader final
    {
    private:
        const UInt8* data_ = nullptr;
        SizeType size_ = 0;
        SizeType position_ = 0;

    public:
        /// <summary>绑定输入。</summary>
        /// <param name="data">字节起始。</param>
        /// <param name="size">字节数。</param>
        ProtobufReader(const UInt8* data, SizeType size) noexcept
            : data_(data), size_(size) {}

        /// <summary>是否到末尾。</summary>
        [[nodiscard]] bool AtEnd() const noexcept { return position_ >= size_; }
        /// <summary>当前位置。</summary>
        [[nodiscard]] SizeType Position() const noexcept { return position_; }

        /// <summary>读 tag。</summary>
        /// <param name="field">输出字段号。</param>
        /// <param name="type">输出 wire type。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadTag(UInt32& field, ProtobufWireType& type)
        {
            UInt64 tag = 0;
            if (!ReadVarint(tag)) { return false; }
            const UInt64 wire = tag & 7u;
            const UInt64 number = tag >> 3;
            if (number == 0 || wire > 5) { return false; }
            field = static_cast<UInt32>(number);
            type = static_cast<ProtobufWireType>(wire);
            return true;
        }

        /// <summary>读无符号 varint。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadVarint(UInt64& value)
        {
            value = 0;
            for (SizeType i = 0; i < 10; ++i)
            {
                if (position_ >= size_) { return false; }
                const UInt8 byte = data_[position_++];
                if (i == 9 && (byte & 0xFEu) != 0) { return false; }
                value |= (static_cast<UInt64>(byte & 0x7Fu) << (7 * i));
                if ((byte & 0x80u) == 0) { return true; }
            }
            return false;
        }

        /// <summary>读 zigzag 有符号整数。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadSInt64(Int64& value)
        {
            UInt64 raw = 0;
            if (!ReadVarint(raw)) { return false; }
            value = static_cast<Int64>((raw >> 1) ^ (0ull - (raw & 1u)));
            return true;
        }

        /// <summary>读 int32（按 int64 zigzag 截断）。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadInt32(Int32& value)
        {
            Int64 wide = 0;
            if (!ReadSInt64(wide)) { return false; }
            value = static_cast<Int32>(wide);
            return true;
        }

        /// <summary>读 bool。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadBool(bool& value)
        {
            UInt64 raw = 0;
            if (!ReadVarint(raw)) { return false; }
            value = raw != 0;
            return true;
        }

        /// <summary>读固定 32 位。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadFixed32(UInt32& value)
        {
            if (position_ + 4 > size_) { return false; }
            value = static_cast<UInt32>(data_[position_])
                | (static_cast<UInt32>(data_[position_ + 1]) << 8)
                | (static_cast<UInt32>(data_[position_ + 2]) << 16)
                | (static_cast<UInt32>(data_[position_ + 3]) << 24);
            position_ += 4;
            return true;
        }

        /// <summary>读固定 64 位。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadFixed64(UInt64& value)
        {
            if (position_ + 8 > size_) { return false; }
            value = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                value |= (static_cast<UInt64>(data_[position_ + i]) << (8 * i));
            }
            position_ += 8;
            return true;
        }

        /// <summary>读 float。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadFloat(Float32& value)
        {
            UInt32 bits = 0;
            if (!ReadFixed32(bits)) { return false; }
            std::memcpy(&value, &bits, sizeof(value));
            return true;
        }

        /// <summary>读 length-delimited 子区间。</summary>
        /// <param name="slice">输出指针。</param>
        /// <param name="length">输出长度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ReadLengthDelimited(const UInt8*& slice, SizeType& length)
        {
            UInt64 lengthValue = 0;
            if (!ReadVarint(lengthValue) || lengthValue > size_ - position_)
            {
                return false;
            }
            length = static_cast<SizeType>(lengthValue);
            slice = data_ + position_;
            position_ += length;
            return true;
        }

        /// <summary>跳过当前字段。</summary>
        /// <param name="type">wire type。</param>
        /// <returns>成功返回 true（group 返回 false）。</returns>
        [[nodiscard]] bool SkipField(ProtobufWireType type)
        {
            switch (type)
            {
            case ProtobufWireType::Varint:
            {
                UInt64 ignored = 0;
                return ReadVarint(ignored);
            }
            case ProtobufWireType::Fixed64:
            {
                UInt64 ignored = 0;
                return ReadFixed64(ignored);
            }
            case ProtobufWireType::LengthDelimited:
            {
                const UInt8* slice = nullptr;
                SizeType length = 0;
                return ReadLengthDelimited(slice, length);
            }
            case ProtobufWireType::Fixed32:
            {
                UInt32 ignored = 0;
                return ReadFixed32(ignored);
            }
            default:
                return false;
            }
        }
    };
}  // namespace ASL::Formats
