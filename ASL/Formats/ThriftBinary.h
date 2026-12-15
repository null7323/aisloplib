#pragma once

// ============================================================================
//  ASL/Formats/ThriftBinary.h
//  Apache Thrift 二进制协议：字段头 / 定长大端整数 / 字符串 / 容器 / 跳过
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Thrift 的 binary protocol 是 RPC 生态里最常用、最容易手写的一种线格式：
//  字段头 = 1 字节类型 + 2 字节字段号（大端），整数定长大端，字符串是
//  i32 长度 + 字节。它没有 varint，但有 struct/list/map/set 的递归与 skip
//  语义，适合做 schema-less 检查器、代理或测试桩。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 字段类型与官方 TType 数值一致（STOP=0、BOOL=2、BYTE=3、DOUBLE=4、
//    I16=6、I32=8、I64=10、STRING=11、STRUCT=12、MAP=13、SET=14、LIST=15）；
//  * 所有整数/长度按大端；double 用 IEEE-754 位模式；
//  * Skip 递归处理 struct/容器，深度上限 64，拒绝负长度；
//  * 读取器严格校验截断与容器元素越界。
//
//  边界
//  --------------------------------------------------------------------------
//  * 不包含 message begin/end 的方法名与 seqid 语义，只处理值层；
//  * 字符串按原始字节保存，不校验 UTF-8；
//  * 容器长度上限由剩余字节数与 1<<24 共同约束，防恶意分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <bit>
#include <cstring>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>Thrift 字段类型。</summary>
    enum class ThriftType : UInt8
    {
        /// <summary>停止字段。</summary>
        Stop = 0,
        /// <summary>void（仅用于方法返回）。</summary>
        Void = 1,
        /// <summary>bool。</summary>
        Bool = 2,
        /// <summary>byte。</summary>
        Byte = 3,
        /// <summary>double。</summary>
        Double = 4,
        /// <summary>int16。</summary>
        I16 = 6,
        /// <summary>int32。</summary>
        I32 = 8,
        /// <summary>int64。</summary>
        I64 = 10,
        /// <summary>字符串/二进制。</summary>
        String = 11,
        /// <summary>结构体。</summary>
        Struct = 12,
        /// <summary>映射。</summary>
        Map = 13,
        /// <summary>集合。</summary>
        Set = 14,
        /// <summary>列表。</summary>
        List = 15
    };

    /// <summary>Thrift 二进制写入器。</summary>
    class ThriftWriter final
    {
    private:
        std::vector<UInt8> buffer_;

        /// <summary>写大端无符号。</summary>
        void WriteBigEndian(UInt64 value, SizeType size)
        {
            for (SizeType i = 0; i < size; ++i)
            {
                buffer_.push_back(static_cast<UInt8>(
                    (value >> (8 * (size - 1 - i))) & 0xFFu));
            }
        }

    public:
        /// <summary>清空缓冲。</summary>
        void Reset() noexcept { buffer_.clear(); }

        /// <summary>写 byte。</summary>
        void WriteByte(UInt8 value) { buffer_.push_back(value); }
        /// <summary>写 bool（0/1）。</summary>
        void WriteBool(bool value) { buffer_.push_back(value ? 1u : 0u); }
        /// <summary>写 i16。</summary>
        void WriteI16(Int16 value)
        {
            WriteBigEndian(static_cast<UInt16>(value), 2);
        }
        /// <summary>写 i32。</summary>
        void WriteI32(Int32 value)
        {
            WriteBigEndian(static_cast<UInt32>(value), 4);
        }
        /// <summary>写 i64。</summary>
        void WriteI64(Int64 value)
        {
            WriteBigEndian(static_cast<UInt64>(value), 8);
        }
        /// <summary>写 double。</summary>
        void WriteDouble(Float64 value)
        {
            WriteBigEndian(std::bit_cast<UInt64>(value), 8);
        }

        /// <summary>写字符串（i32 长度 + 字节）。</summary>
        /// <param name="text">文本。</param>
        void WriteString(StringView text)
        {
            WriteI32(static_cast<Int32>(text.Length()));
            const UInt8* data = reinterpret_cast<const UInt8*>(text.Data());
            buffer_.insert(buffer_.end(), data, data + text.Length());
        }

        /// <summary>写字段头。</summary>
        /// <param name="type">字段类型。</param>
        /// <param name="id">字段号。</param>
        void WriteFieldBegin(ThriftType type, Int16 id)
        {
            buffer_.push_back(static_cast<UInt8>(type));
            WriteI16(id);
        }

        /// <summary>写 STOP 字段。</summary>
        void WriteFieldStop() { buffer_.push_back(static_cast<UInt8>(ThriftType::Stop)); }

        /// <summary>写列表/集合头。</summary>
        /// <param name="element">元素类型。</param>
        /// <param name="count">元素数。</param>
        void WriteListBegin(ThriftType element, Int32 count)
        {
            buffer_.push_back(static_cast<UInt8>(element));
            WriteI32(count);
        }

        /// <summary>写映射头。</summary>
        /// <param name="key">键类型。</param>
        /// <param name="value">值类型。</param>
        /// <param name="count">条目数。</param>
        void WriteMapBegin(ThriftType key, ThriftType value, Int32 count)
        {
            buffer_.push_back(static_cast<UInt8>(key));
            buffer_.push_back(static_cast<UInt8>(value));
            WriteI32(count);
        }

        /// <summary>编码结果。</summary>
        [[nodiscard]] const std::vector<UInt8>& Data() const noexcept { return buffer_; }
        /// <summary>移出编码结果。</summary>
        [[nodiscard]] std::vector<UInt8> TakeData() { return std::move(buffer_); }
    };

    /// <summary>Thrift 二进制读取器。</summary>
    class ThriftReader final
    {
    private:
        const UInt8* data_ = nullptr;
        SizeType size_ = 0;
        SizeType position_ = 0;
        /// <summary>深度上限。</summary>
        static constexpr UInt32 MaximumDepth = 64;
        /// <summary>容器长度上限。</summary>
        static constexpr Int32 MaximumContainer = 1 << 24;

        /// <summary>读大端无符号。</summary>
        bool ReadBigEndian(SizeType size, UInt64& value)
        {
            if (position_ + size > size_) { return false; }
            value = 0;
            for (SizeType i = 0; i < size; ++i)
            {
                value = (value << 8) | data_[position_ + i];
            }
            position_ += size;
            return true;
        }

        /// <summary>递归跳过。</summary>
        bool SkipValue(ThriftType type, UInt32 depth)
        {
            if (depth > MaximumDepth) { return false; }
            switch (type)
            {
            case ThriftType::Bool:
            case ThriftType::Byte:
                return SkipBytes(1);
            case ThriftType::I16:
                return SkipBytes(2);
            case ThriftType::I32:
                return SkipBytes(4);
            case ThriftType::I64:
            case ThriftType::Double:
                return SkipBytes(8);
            case ThriftType::String:
            {
                Int32 length = 0;
                return ReadI32(length) && length >= 0 && SkipBytes(
                    static_cast<SizeType>(length));
            }
            case ThriftType::Struct:
            {
                for (;;)
                {
                    ThriftType fieldType = ThriftType::Stop;
                    Int16 fieldId = 0;
                    if (!ReadFieldBegin(fieldType, fieldId)) { return false; }
                    if (fieldType == ThriftType::Stop) { return true; }
                    if (!SkipValue(fieldType, depth + 1)) { return false; }
                }
            }
            case ThriftType::List:
            case ThriftType::Set:
            {
                ThriftType element = ThriftType::Stop;
                Int32 count = 0;
                if (!ReadListBegin(element, count)) { return false; }
                for (Int32 i = 0; i < count; ++i)
                {
                    if (!SkipValue(element, depth + 1)) { return false; }
                }
                return true;
            }
            case ThriftType::Map:
            {
                ThriftType key = ThriftType::Stop;
                ThriftType value = ThriftType::Stop;
                Int32 count = 0;
                if (!ReadMapBegin(key, value, count)) { return false; }
                for (Int32 i = 0; i < count; ++i)
                {
                    if (!SkipValue(key, depth + 1) || !SkipValue(value, depth + 1))
                    {
                        return false;
                    }
                }
                return true;
            }
            default:
                return false;
            }
        }

        /// <summary>跳过字节。</summary>
        bool SkipBytes(SizeType count)
        {
            if (position_ + count > size_) { return false; }
            position_ += count;
            return true;
        }

    public:
        /// <summary>绑定输入。</summary>
        ThriftReader(const UInt8* data, SizeType size) noexcept
            : data_(data), size_(size) {}

        /// <summary>是否到末尾。</summary>
        [[nodiscard]] bool AtEnd() const noexcept { return position_ >= size_; }
        /// <summary>当前位置。</summary>
        [[nodiscard]] SizeType Position() const noexcept { return position_; }

        /// <summary>读 byte。</summary>
        bool ReadByte(UInt8& value)
        {
            if (position_ >= size_) { return false; }
            value = data_[position_++];
            return true;
        }

        /// <summary>读 bool。</summary>
        bool ReadBool(bool& value)
        {
            UInt8 raw = 0;
            if (!ReadByte(raw)) { return false; }
            value = raw != 0;
            return true;
        }

        /// <summary>读 i16。</summary>
        bool ReadI16(Int16& value)
        {
            UInt64 raw = 0;
            if (!ReadBigEndian(2, raw)) { return false; }
            value = static_cast<Int16>(static_cast<UInt16>(raw));
            return true;
        }

        /// <summary>读 i32。</summary>
        bool ReadI32(Int32& value)
        {
            UInt64 raw = 0;
            if (!ReadBigEndian(4, raw)) { return false; }
            value = static_cast<Int32>(static_cast<UInt32>(raw));
            return true;
        }

        /// <summary>读 i64。</summary>
        bool ReadI64(Int64& value)
        {
            UInt64 raw = 0;
            if (!ReadBigEndian(8, raw)) { return false; }
            value = static_cast<Int64>(raw);
            return true;
        }

        /// <summary>读 double。</summary>
        bool ReadDouble(Float64& value)
        {
            UInt64 raw = 0;
            if (!ReadBigEndian(8, raw)) { return false; }
            value = std::bit_cast<Float64>(raw);
            return true;
        }

        /// <summary>读字符串。</summary>
        bool ReadString(String& value)
        {
            Int32 length = 0;
            if (!ReadI32(length) || length < 0
                || static_cast<SizeType>(length) > size_ - position_)
            {
                return false;
            }
            value = String(reinterpret_cast<const char*>(data_ + position_),
                           static_cast<SizeType>(length));
            position_ += static_cast<SizeType>(length);
            return true;
        }

        /// <summary>读字段头。</summary>
        /// <param name="type">输出类型。</param>
        /// <param name="id">输出字段号。</param>
        /// <returns>成功返回 true（STOP 也返回 true，由调用方判断）。</returns>
        bool ReadFieldBegin(ThriftType& type, Int16& id)
        {
            UInt8 raw = 0;
            if (!ReadByte(raw)) { return false; }
            type = static_cast<ThriftType>(raw);
            if (type == ThriftType::Stop) { id = 0; return true; }
            return ReadI16(id);
        }

        /// <summary>读列表/集合头。</summary>
        bool ReadListBegin(ThriftType& element, Int32& count)
        {
            UInt8 raw = 0;
            if (!ReadByte(raw) || !ReadI32(count)) { return false; }
            element = static_cast<ThriftType>(raw);
            return count >= 0 && count <= MaximumContainer;
        }

        /// <summary>读映射头。</summary>
        bool ReadMapBegin(ThriftType& key, ThriftType& value, Int32& count)
        {
            UInt8 keyRaw = 0;
            UInt8 valueRaw = 0;
            if (!ReadByte(keyRaw) || !ReadByte(valueRaw) || !ReadI32(count))
            {
                return false;
            }
            key = static_cast<ThriftType>(keyRaw);
            value = static_cast<ThriftType>(valueRaw);
            return count >= 0 && count <= MaximumContainer;
        }

        /// <summary>按类型跳过当前值。</summary>
        /// <param name="type">值类型。</param>
        /// <returns>成功返回 true。</returns>
        bool Skip(ThriftType type) { return SkipValue(type, 0); }
    };
}  // namespace ASL::Formats
