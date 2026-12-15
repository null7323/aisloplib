#pragma once

// ============================================================================
//  ASL/Formats/MessagePack.h
//  MessagePack 编解码（与 Cbor.h 并列的另一种紧凑二进制格式）
//
//  内容
//  --------------------------------------------------------------------------
//    MessagePackType        —— 读取端窥视到的类型
//    MessagePackWriter      —— nil/bool/整数/浮点/字符串/二进制/数组/映射/扩展
//    MessagePackReader      —— 类型窥视、按类型读取、迭代式 SkipValue
//    MessagePackException   —— 格式错误
//
//  与 CBOR 的区别
//  --------------------------------------------------------------------------
//  * 两者的类型系统高度重合，但字节布局不同：MessagePack 的整数字节前缀更短，
//    字符串 / 二进制前缀区分 str8 与 fixstr，扩展类型用 fixext1/2/4/8/16；
//  * CBOR 有标签（tag）语义，MessagePack 用"扩展类型 + 类型号"表达同样的事，
//    本实现内置 TimeStamp 扩展（类型号 -1）；
//  * 这里只做定长容器（fixmap/fixarray/array16/32/map16/32），不实现流式不定长。
//
//  设计
//  --------------------------------------------------------------------------
//  * 写入一律取**最短形式**：正数走 positive fixint / uint8..64，负数优先走
//    negative fixint；容器元素数 <= 15 时用 fixmap/fixarray；
//  * 读取端所有可能失败的入口都是 Try*，返回 false 时不消耗数据；
//  * SkipValue 用显式计数而不是递归，恶意构造的深度嵌套不会耗尽栈；
//  * 字符串按 UTF-8 字节处理，不做码点校验（与 MessagePack 规范一致，规范只
//    要求是合法 UTF-8，不做规范化）。
//
//  用法
//  --------------------------------------------------------------------------
//      Formats::MessagePack::MessagePackWriter writer;
//      writer.WriteMapHeader(2);
//      writer.WriteString(String("name"));
//      writer.WriteString(String("Ada"));
//      writer.WriteString(String("age"));
//      writer.WriteInt64(36);
//      Collections::List<Byte> bytes = writer.Encode();
//
//      Formats::MessagePack::MessagePackReader reader(bytes.Data(), bytes.Count());
//      SizeType fields = 0;
//      if (!reader.TryReadMapHeader(fields)) { /* 格式错误 */ }
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstring>
#include <utility>

namespace ASL::Formats::MessagePack
{
    // ========================================================================
    //  类型
    // ========================================================================
    /// <summary>读取端窥视到的 MessagePack 类型。</summary>
    enum class MessagePackType : UInt8
    {
        /// <summary>0xc0 nil。</summary>
        Nil = 0,
        /// <summary>布尔值。</summary>
        Boolean,
        /// <summary>正整数（fixint / uint8..64）。</summary>
        UnsignedInteger,
        /// <summary>负整数（negative fixint / int8..64）。</summary>
        SignedInteger,
        /// <summary>32 位浮点。</summary>
        Single,
        /// <summary>64 位浮点。</summary>
        Double,
        /// <summary>UTF-8 字符串。</summary>
        String,
        /// <summary>二进制块。</summary>
        Binary,
        /// <summary>数组。</summary>
        Array,
        /// <summary>映射。</summary>
        Map,
        /// <summary>扩展类型（带类型号）。</summary>
        Extension
    };

    /// <summary>MessagePack 格式错误。</summary>
    class MessagePackException : public Runtime::FormatException
    {
    public:
        /// <summary>构造默认错误。</summary>
        MessagePackException() noexcept
            : Runtime::FormatException(String("Invalid MessagePack data"))
        {}

        /// <summary>构造带消息的错误。</summary>
        /// <param name="text">错误描述。</param>
        explicit MessagePackException(String text) noexcept
            : Runtime::FormatException(std::move(text))
        {}
    };

    namespace Implementation
    {
        /// <summary>TimeStamp 扩展的类型号。</summary>
        inline constexpr Int8 TimeStampExtensionType = -1;

        /// <summary>把 64 位值按大端写入 <paramref name="bytes"/> 个字节。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="value">写入值。</param>
        /// <param name="bytes">字节数（1 到 8）。</param>
        inline void WriteBigEndian(Byte* destination, UInt64 value, SizeType bytes) noexcept
        {
            for (SizeType index = 0; index < bytes; ++index)
            {
                destination[index] = static_cast<Byte>((value >> (8 * (bytes - 1 - index))) & 0xFFu);
            }
        }

        /// <summary>半精度以外的浮点位模式转换（保持位模式，不做数值换算）。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>对应的位模式。</returns>
        [[nodiscard]] inline UInt32 SingleToBits(float value) noexcept
        {
            UInt32 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        /// <summary>位模式转单精度浮点。</summary>
        /// <param name="bits">位模式。</param>
        /// <returns>浮点值。</returns>
        [[nodiscard]] inline float BitsToSingle(UInt32 bits) noexcept
        {
            float value = 0.0f;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }

        /// <summary>双精度浮点转位模式。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>对应的位模式。</returns>
        [[nodiscard]] inline UInt64 DoubleToBits(double value) noexcept
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        /// <summary>位模式转双精度浮点。</summary>
        /// <param name="bits">位模式。</param>
        /// <returns>浮点值。</returns>
        [[nodiscard]] inline double BitsToDouble(UInt64 bits) noexcept
        {
            double value = 0.0;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }
    }  // namespace Implementation

    // ========================================================================
    //  MessagePackWriter
    // ========================================================================
    /// <summary>把值编码为 MessagePack 字节序列。</summary>
    class MessagePackWriter final
    {
    private:
        /// <summary>输出缓冲（未指定外部目标时使用）。</summary>
        Collections::List<Byte> owned;
        /// <summary>外部目标（为空时使用内部缓冲）。</summary>
        Collections::List<Byte>* destination;

        /// <summary>取实际输出目标。</summary>
        /// <returns>字节列表引用。</returns>
        [[nodiscard]] Collections::List<Byte>& Target() noexcept
        {
            return destination != nullptr ? *destination : owned;
        }

        /// <summary>压入一个字节。</summary>
        /// <param name="value">字节值。</param>
        void Push(Byte value)
        {
            Target().PushBack(value);
        }

        /// <summary>按大端压入多字节整数。</summary>
        /// <param name="value">值。</param>
        /// <param name="bytes">字节数。</param>
        void PushBigEndian(UInt64 value, SizeType bytes)
        {
            for (SizeType index = 0; index < bytes; ++index)
            {
                Push(static_cast<Byte>((value >> (8 * (bytes - 1 - index))) & 0xFFu));
            }
        }

    public:
        /// <summary>构造使用内部缓冲的写入器。</summary>
        MessagePackWriter() noexcept
            : destination(nullptr)
        {}

        /// <summary>构造追加写入外部列表的写入器。</summary>
        /// <param name="target">目标列表，必须比写入器存活更久。</param>
        explicit MessagePackWriter(Collections::List<Byte>& target) noexcept
            : destination(&target)
        {}

        /// <summary>构造 <c>MessagePackWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const MessagePackWriter&amp;</c>。</param>
        MessagePackWriter(const MessagePackWriter&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const MessagePackWriter&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        MessagePackWriter& operator=(const MessagePackWriter&) = delete;
        /// <summary>构造 <c>MessagePackWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>MessagePackWriter&amp;&amp;</c>。</param>
        MessagePackWriter(MessagePackWriter&&) noexcept = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>MessagePackWriter&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        MessagePackWriter& operator=(MessagePackWriter&&) noexcept = default;
        /// <summary>函数 <c>~MessagePackWriter</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~MessagePackWriter() = default;

        /// <summary>写入 nil。</summary>
        void WriteNil()
        {
            Push(0xC0u);
        }

        /// <summary>写入布尔值（true 编码为 0xc3，false 为 0xc2）。</summary>
        /// <param name="value">布尔值。</param>
        void WriteBoolean(bool value)
        {
            Push(value ? 0xC3u : 0xC2u);
        }

        /// <summary>写入无符号整数，自动选择最短形式。</summary>
        /// <param name="value">待写入值。</param>
        void WriteUInt64(UInt64 value)
        {
            if (value <= 0x7Full)
            {
                Push(static_cast<Byte>(value));
            }
            else if (value <= 0xFFull)
            {
                Push(0xCCu);
                Push(static_cast<Byte>(value));
            }
            else if (value <= 0xFFFFull)
            {
                Push(0xCDu);
                PushBigEndian(value, 2);
            }
            else if (value <= 0xFFFFFFFFull)
            {
                Push(0xCEu);
                PushBigEndian(value, 4);
            }
            else
            {
                Push(0xCFu);
                PushBigEndian(value, 8);
            }
        }

        /// <summary>写入有符号整数，负数优先使用 negative fixint 与最短 int 形式。</summary>
        /// <param name="value">待写入值。</param>
        void WriteInt64(Int64 value)
        {
            if (value >= 0)
            {
                WriteUInt64(static_cast<UInt64>(value));
                return;
            }
            if (value >= -32)
            {
                // negative fixint：0xe0..0xff 直接表示 -32..-1
                Push(static_cast<Byte>(static_cast<UInt64>(value) & 0xFFull));
                return;
            }
            if (value >= -128)
            {
                Push(0xD0u);
                Push(static_cast<Byte>(static_cast<UInt64>(value) & 0xFFull));
                return;
            }
            if (value >= -32768)
            {
                Push(0xD1u);
                PushBigEndian(static_cast<UInt64>(value) & 0xFFFFull, 2);
                return;
            }
            if (value >= -2147483648ll)
            {
                Push(0xD2u);
                PushBigEndian(static_cast<UInt64>(value) & 0xFFFFFFFFull, 4);
                return;
            }
            Push(0xD3u);
            PushBigEndian(static_cast<UInt64>(value), 8);
        }

        /// <summary>写入 64 位浮点（0xcb）。</summary>
        /// <param name="value">浮点值。</param>
        void WriteDouble(double value)
        {
            Push(0xCBu);
            PushBigEndian(Implementation::DoubleToBits(value), 8);
        }

        /// <summary>写入 32 位浮点（0xca）。</summary>
        /// <param name="value">浮点值。</param>
        void WriteSingle(float value)
        {
            Push(0xCAu);
            PushBigEndian(Implementation::SingleToBits(value), 4);
        }

        /// <summary>写入 UTF-8 字符串（fixstr / str8 / str16 / str32）。</summary>
        /// <param name="value">字符串。</param>
        void WriteString(const String& value)
        {
            const SizeType length = value.Length();
            if (length <= 31)
            {
                Push(static_cast<Byte>(0xA0u | static_cast<Byte>(length)));
            }
            else if (length <= 0xFF)
            {
                Push(0xD9u);
                Push(static_cast<Byte>(length));
            }
            else if (length <= 0xFFFF)
            {
                Push(0xDAu);
                PushBigEndian(static_cast<UInt64>(length), 2);
            }
            else
            {
                Push(0xDBu);
                PushBigEndian(static_cast<UInt64>(length), 4);
            }
            const Byte* bytes = reinterpret_cast<const Byte*>(value.Data());
            for (SizeType index = 0; index < length; ++index)
            {
                Push(bytes[index]);
            }
        }

        /// <summary>写入原始二进制块（bin8 / bin16 / bin32）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void WriteBinary(const void* data, SizeType length)
        {
            if (length <= 0xFF)
            {
                Push(0xC4u);
                Push(static_cast<Byte>(length));
            }
            else if (length <= 0xFFFF)
            {
                Push(0xC5u);
                PushBigEndian(static_cast<UInt64>(length), 2);
            }
            else
            {
                Push(0xC6u);
                PushBigEndian(static_cast<UInt64>(length), 4);
            }
            const Byte* bytes = static_cast<const Byte*>(data);
            for (SizeType index = 0; index < length; ++index)
            {
                Push(bytes[index]);
            }
        }

        /// <summary>写入数组头（元素数 &lt;= 15 用 fixarray）。</summary>
        /// <param name="count">元素个数。</param>
        void WriteArrayHeader(SizeType count)
        {
            if (count <= 15)
            {
                Push(static_cast<Byte>(0x90u | static_cast<Byte>(count)));
            }
            else if (count <= 0xFFFF)
            {
                Push(0xDCu);
                PushBigEndian(static_cast<UInt64>(count), 2);
            }
            else
            {
                Push(0xDDu);
                PushBigEndian(static_cast<UInt64>(count), 4);
            }
        }

        /// <summary>写入映射头（条目数 &lt;= 15 用 fixmap）。</summary>
        /// <param name="count">键值对个数。</param>
        void WriteMapHeader(SizeType count)
        {
            if (count <= 15)
            {
                Push(static_cast<Byte>(0x80u | static_cast<Byte>(count)));
            }
            else if (count <= 0xFFFF)
            {
                Push(0xDEu);
                PushBigEndian(static_cast<UInt64>(count), 2);
            }
            else
            {
                Push(0xDFu);
                PushBigEndian(static_cast<UInt64>(count), 4);
            }
        }

        /// <summary>写入扩展类型；长度为 1/2/4/8/16 时用 fixext，其余按 len 分派。</summary>
        /// <param name="type">扩展类型号。</param>
        /// <param name="data">负载起点。</param>
        /// <param name="length">负载字节数，最大 2^32-1。</param>
        void WriteExtension(Int8 type, const void* data, SizeType length)
        {
            const UInt8 typeByte = static_cast<UInt8>(static_cast<UInt64>(type) & 0xFFull);
            switch (length)
            {
                case 1: Push(0xD4u); break;
                case 2: Push(0xD5u); break;
                case 4: Push(0xD6u); break;
                case 8: Push(0xD7u); break;
                case 16: Push(0xD8u); break;
                default:
                    if (length <= 0xFF)
                    {
                        Push(0xC7u);
                        Push(static_cast<Byte>(length));
                    }
                    else if (length <= 0xFFFF)
                    {
                        Push(0xC8u);
                        PushBigEndian(static_cast<UInt64>(length), 2);
                    }
                    else
                    {
                        Push(0xC9u);
                        PushBigEndian(static_cast<UInt64>(length), 4);
                    }
                    break;
            }
            Push(typeByte);
            const Byte* bytes = static_cast<const Byte*>(data);
            for (SizeType index = 0; index < length; ++index)
            {
                Push(bytes[index]);
            }
        }

        /// <summary>写入 TimeStamp 扩展（类型号 -1），自动选择 32 / 64 / 96 位形式。</summary>
        /// <param name="seconds">自 Unix 纪元起的秒数。</param>
        /// <param name="nanoseconds">纳秒部分，取值 0 到 999999999。</param>
        void WriteTimeStamp(Int64 seconds, UInt32 nanoseconds = 0)
        {
            if (nanoseconds == 0 && seconds >= 0 && seconds <= 0xFFFFFFFFll)
            {
                Byte payload[4] = {};
                Implementation::WriteBigEndian(payload, static_cast<UInt64>(seconds), 4);
                WriteExtension(Implementation::TimeStampExtensionType, payload, 4);
                return;
            }
            if (seconds >= 0 && seconds < (1ll << 34) && nanoseconds < (1u << 30))
            {
                const UInt64 packed = (static_cast<UInt64>(seconds) << 30) |
                                      static_cast<UInt64>(nanoseconds);
                Byte payload[8] = {};
                Implementation::WriteBigEndian(payload, packed, 8);
                WriteExtension(Implementation::TimeStampExtensionType, payload, 8);
                return;
            }
            Byte payload[12] = {};
            Implementation::WriteBigEndian(payload, static_cast<UInt64>(nanoseconds), 4);
            Implementation::WriteBigEndian(payload + 4, static_cast<UInt64>(seconds), 8);
            WriteExtension(Implementation::TimeStampExtensionType, payload, 12);
        }

        /// <summary>已写入的字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return destination != nullptr ? destination->Count() : owned.Count();
        }

        /// <summary>取出内部缓冲（仅适用于自有缓冲的写入器）。</summary>
        /// <returns>编码结果。</returns>
        Collections::List<Byte> Encode()
        {
            return std::move(owned);
        }
    };

    // ========================================================================
    //  MessagePackReader
    // ========================================================================
    /// <summary>从字节序列读取 MessagePack 值，所有失败都返回 false。</summary>
    class MessagePackReader final
    {
    private:
        /// <summary>数据起点。</summary>
        const Byte* source;
        /// <summary>数据总长度。</summary>
        SizeType size;
        /// <summary>当前读位置。</summary>
        SizeType position;

        /// <summary>剩余字节数。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept
        {
            return size - position;
        }

        /// <summary>确保后续 <paramref name="count"/> 字节可读。</summary>
        /// <param name="count">需要的字节数。</param>
        /// <returns>足够时 true。</returns>
        [[nodiscard]] bool Ensure(SizeType count) const noexcept
        {
            return count <= Remaining();
        }

        /// <summary>读取一个大端整数。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>字节不足时 false。</returns>
        [[nodiscard]] bool ReadBigEndian(SizeType bytes, UInt64& value) noexcept
        {
            if (!Ensure(bytes))
            {
                return false;
            }
            UInt64 result = 0;
            for (SizeType index = 0; index < bytes; ++index)
            {
                result = (result << 8) | static_cast<UInt64>(source[position + index]);
            }
            position += bytes;
            value = result;
            return true;
        }

        /// <summary>跳过指定字节数。</summary>
        /// <param name="count">字节数。</param>
        /// <returns>字节不足时 false。</returns>
        [[nodiscard]] bool SkipBytes(SizeType count) noexcept
        {
            if (!Ensure(count))
            {
                return false;
            }
            position += count;
            return true;
        }

    public:
        /// <summary>构造读取器。</summary>
        /// <param name="data">数据起点，可为空。</param>
        /// <param name="length">字节数。</param>
        MessagePackReader(const void* data, SizeType length) noexcept
            : source(static_cast<const Byte*>(data))
            , size(data == nullptr ? 0 : length)
            , position(0)
        {}

        /// <summary>当前读位置。</summary>
        /// <returns>字节偏移。</returns>
        [[nodiscard]] SizeType Position() const noexcept { return position; }

        /// <summary>是否已读完。</summary>
        /// <returns>无剩余字节时 true。</returns>
        [[nodiscard]] bool IsAtEnd() const noexcept { return position >= size; }

        /// <summary>窥视下一个值的类型；数据为空或前缀未知时返回 false。</summary>
        /// <param name="type">输出类型。</param>
        /// <returns>可识别时 true。</returns>
        [[nodiscard]] bool TryPeekType(MessagePackType& type) const noexcept
        {
            if (position >= size)
            {
                return false;
            }
            const UInt8 prefix = source[position];
            if (prefix <= 0x7Fu)
            {
                type = MessagePackType::UnsignedInteger;
            }
            else if (prefix <= 0x8Fu)
            {
                type = MessagePackType::Map;
            }
            else if (prefix <= 0x9Fu)
            {
                type = MessagePackType::Array;
            }
            else if (prefix <= 0xBFu)
            {
                type = MessagePackType::String;
            }
            else if (prefix >= 0xE0u)
            {
                type = MessagePackType::SignedInteger;
            }
            else
            {
                switch (prefix)
                {
                    case 0xC0u: type = MessagePackType::Nil; break;
                    case 0xC2u:
                    case 0xC3u: type = MessagePackType::Boolean; break;
                    case 0xC4u:
                    case 0xC5u:
                    case 0xC6u: type = MessagePackType::Binary; break;
                    case 0xC7u:
                    case 0xC8u:
                    case 0xC9u:
                    case 0xD4u:
                    case 0xD5u:
                    case 0xD6u:
                    case 0xD7u:
                    case 0xD8u: type = MessagePackType::Extension; break;
                    case 0xCAu: type = MessagePackType::Single; break;
                    case 0xCBu: type = MessagePackType::Double; break;
                    case 0xCCu:
                    case 0xCDu:
                    case 0xCEu:
                    case 0xCFu: type = MessagePackType::UnsignedInteger; break;
                    case 0xD0u:
                    case 0xD1u:
                    case 0xD2u:
                    case 0xD3u: type = MessagePackType::SignedInteger; break;
                    case 0xD9u:
                    case 0xDAu:
                    case 0xDBu: type = MessagePackType::String; break;
                    case 0xDCu:
                    case 0xDDu: type = MessagePackType::Array; break;
                    case 0xDEu:
                    case 0xDFu: type = MessagePackType::Map; break;
                    default: return false;  // 0xc1 保留
                }
            }
            return true;
        }

        /// <summary>读取 nil（必须是 0xc0）。</summary>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool TryReadNil() noexcept
        {
            if (!Ensure(1) || source[position] != 0xC0u)
            {
                return false;
            }
            ++position;
            return true;
        }

        /// <summary>读取布尔值。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>不是布尔或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadBoolean(bool& value) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const UInt8 prefix = source[position];
            if (prefix == 0xC2u)
            {
                ++position;
                value = false;
                return true;
            }
            if (prefix == 0xC3u)
            {
                ++position;
                value = true;
                return true;
            }
            return false;
        }

        /// <summary>读取无符号整数；值为负时失败。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool TryReadUInt64(UInt64& value) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            UInt64 raw = 0;
            if (prefix <= 0x7Fu)
            {
                ++position;
                value = prefix;
                return true;
            }
            SizeType width = 0;
            switch (prefix)
            {
                case 0xCCu: width = 1; break;
                case 0xCDu: width = 2; break;
                case 0xCEu: width = 4; break;
                case 0xCFu: width = 8; break;
                default:
                    position = start;
                    return false;
            }
            ++position;
            if (!ReadBigEndian(width, raw))
            {
                position = start;
                return false;
            }
            value = raw;
            return true;
        }

        /// <summary>读取有符号整数，覆盖全部整数编码形式。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>不是整数、uint64 超出 Int64 范围或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadInt64(Int64& value) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            if (prefix <= 0x7Fu)
            {
                ++position;
                value = static_cast<Int64>(prefix);
                return true;
            }
            if (prefix >= 0xE0u)
            {
                ++position;
                value = static_cast<Int64>(static_cast<Int8>(prefix));
                return true;
            }
            UInt64 raw = 0;
            SizeType width = 0;
            bool signedValue = true;
            switch (prefix)
            {
                case 0xCCu: width = 1; signedValue = false; break;
                case 0xCDu: width = 2; signedValue = false; break;
                case 0xCEu: width = 4; signedValue = false; break;
                case 0xCFu: width = 8; signedValue = false; break;
                case 0xD0u: width = 1; break;
                case 0xD1u: width = 2; break;
                case 0xD2u: width = 4; break;
                case 0xD3u: width = 8; break;
                default:
                    return false;
            }
            ++position;
            if (!ReadBigEndian(width, raw))
            {
                position = start;
                return false;
            }
            if (signedValue)
            {
                // 按位宽做符号扩展
                switch (width)
                {
                    case 1: value = static_cast<Int64>(static_cast<Int8>(raw & 0xFFull)); break;
                    case 2: value = static_cast<Int64>(static_cast<Int16>(raw & 0xFFFFull)); break;
                    case 4: value = static_cast<Int64>(static_cast<Int32>(raw & 0xFFFFFFFFull)); break;
                    default: value = static_cast<Int64>(raw); break;
                }
                return true;
            }
            if (raw > static_cast<UInt64>(9223372036854775807ll))
            {
                position = start;
                return false;
            }
            value = static_cast<Int64>(raw);
            return true;
        }

        /// <summary>读取 64 位浮点或 32 位浮点（统一提升为 double）。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>不是浮点或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadDouble(double& value) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            UInt64 raw = 0;
            if (prefix == 0xCBu)
            {
                ++position;
                if (!ReadBigEndian(8, raw))
                {
                    position = start;
                    return false;
                }
                value = Implementation::BitsToDouble(raw);
                return true;
            }
            if (prefix == 0xCAu)
            {
                ++position;
                if (!ReadBigEndian(4, raw))
                {
                    position = start;
                    return false;
                }
                value = static_cast<double>(Implementation::BitsToSingle(static_cast<UInt32>(raw)));
                return true;
            }
            return false;
        }

        /// <summary>读取 UTF-8 字符串。</summary>
        /// <param name="value">输出字符串。</param>
        /// <returns>不是字符串或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadString(String& value) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            SizeType length = 0;
            if (prefix >= 0xA0u && prefix <= 0xBFu)
            {
                length = prefix & 0x1Fu;
                ++position;
            }
            else if (prefix >= 0xD9u && prefix <= 0xDBu)
            {
                ++position;
                UInt64 raw = 0;
                const SizeType width = prefix == 0xD9u ? 1 : (prefix == 0xDAu ? 2 : 4);
                if (!ReadBigEndian(width, raw))
                {
                    position = start;
                    return false;
                }
                length = static_cast<SizeType>(raw);
            }
            else
            {
                return false;
            }
            if (!Ensure(length))
            {
                position = start;
                return false;
            }
            value = String(reinterpret_cast<const char*>(source + position), length);
            position += length;
            return true;
        }

        /// <summary>读取二进制块。</summary>
        /// <param name="value">输出字节列表。</param>
        /// <returns>不是二进制或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadBinary(Collections::List<Byte>& value) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            if (prefix < 0xC4u || prefix > 0xC6u)
            {
                return false;
            }
            ++position;
            UInt64 raw = 0;
            const SizeType width = prefix == 0xC4u ? 1 : (prefix == 0xC5u ? 2 : 4);
            if (!ReadBigEndian(width, raw))
            {
                position = start;
                return false;
            }
            const SizeType length = static_cast<SizeType>(raw);
            if (!Ensure(length))
            {
                position = start;
                return false;
            }
            Collections::List<Byte> result;
            result.Reserve(length);
            for (SizeType index = 0; index < length; ++index)
            {
                result.PushBack(source[position + index]);
            }
            position += length;
            value = std::move(result);
            return true;
        }

        /// <summary>读取数组头。</summary>
        /// <param name="count">输出元素个数。</param>
        /// <returns>不是数组或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadArrayHeader(SizeType& count) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            if (prefix >= 0x90u && prefix <= 0x9Fu)
            {
                ++position;
                count = prefix & 0x0Fu;
                return true;
            }
            if (prefix != 0xDCu && prefix != 0xDDu)
            {
                return false;
            }
            ++position;
            UInt64 raw = 0;
            if (!ReadBigEndian(prefix == 0xDCu ? 2u : 4u, raw))
            {
                position = start;
                return false;
            }
            count = static_cast<SizeType>(raw);
            return true;
        }

        /// <summary>读取映射头。</summary>
        /// <param name="count">输出键值对个数。</param>
        /// <returns>不是映射或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadMapHeader(SizeType& count) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            if (prefix >= 0x80u && prefix <= 0x8Fu)
            {
                ++position;
                count = prefix & 0x0Fu;
                return true;
            }
            if (prefix != 0xDEu && prefix != 0xDFu)
            {
                return false;
            }
            ++position;
            UInt64 raw = 0;
            if (!ReadBigEndian(prefix == 0xDEu ? 2u : 4u, raw))
            {
                position = start;
                return false;
            }
            count = static_cast<SizeType>(raw);
            return true;
        }

        /// <summary>读取扩展类型。</summary>
        /// <param name="type">输出类型号。</param>
        /// <param name="payload">输出负载字节。</param>
        /// <returns>不是扩展或字节不足时 false。</returns>
        [[nodiscard]] bool TryReadExtension(Int8& type, Collections::List<Byte>& payload) noexcept
        {
            if (!Ensure(1))
            {
                return false;
            }
            const SizeType start = position;
            const UInt8 prefix = source[position];
            SizeType length = 0;
            SizeType width = 0;
            switch (prefix)
            {
                case 0xD4u: length = 1; break;
                case 0xD5u: length = 2; break;
                case 0xD6u: length = 4; break;
                case 0xD7u: length = 8; break;
                case 0xD8u: length = 16; break;
                case 0xC7u: width = 1; break;
                case 0xC8u: width = 2; break;
                case 0xC9u: width = 4; break;
                default:
                    return false;
            }
            ++position;
            if (width != 0)
            {
                UInt64 raw = 0;
                if (!ReadBigEndian(width, raw))
                {
                    position = start;
                    return false;
                }
                length = static_cast<SizeType>(raw);
            }
            if (!Ensure(length + 1))
            {
                position = start;
                return false;
            }
            type = static_cast<Int8>(source[position]);
            ++position;
            Collections::List<Byte> result;
            result.Reserve(length);
            for (SizeType index = 0; index < length; ++index)
            {
                result.PushBack(source[position + index]);
            }
            position += length;
            payload = std::move(result);
            return true;
        }

        /// <summary>读取 TimeStamp 扩展（类型号必须是 -1）。</summary>
        /// <param name="seconds">输出秒数。</param>
        /// <param name="nanoseconds">输出纳秒。</param>
        /// <returns>不是合法 TimeStamp 时 false。</returns>
        [[nodiscard]] bool TryReadTimeStamp(Int64& seconds, UInt32& nanoseconds) noexcept
        {
            const SizeType start = position;
            Int8 type = 0;
            Collections::List<Byte> payload;
            if (!TryReadExtension(type, payload) || type != Implementation::TimeStampExtensionType)
            {
                position = start;
                return false;
            }
            if (payload.Count() == 4)
            {
                UInt64 raw = 0;
                for (SizeType index = 0; index < 4; ++index)
                {
                    raw = (raw << 8) | static_cast<UInt64>(payload[index]);
                }
                seconds = static_cast<Int64>(raw);
                nanoseconds = 0;
                return true;
            }
            if (payload.Count() == 8)
            {
                UInt64 raw = 0;
                for (SizeType index = 0; index < 8; ++index)
                {
                    raw = (raw << 8) | static_cast<UInt64>(payload[index]);
                }
                seconds = static_cast<Int64>(raw >> 30);
                nanoseconds = static_cast<UInt32>(raw & 0x3FFFFFFFull);
                return true;
            }
            if (payload.Count() == 12)
            {
                UInt64 nanos = 0;
                UInt64 secs = 0;
                for (SizeType index = 0; index < 4; ++index)
                {
                    nanos = (nanos << 8) | static_cast<UInt64>(payload[index]);
                }
                for (SizeType index = 4; index < 12; ++index)
                {
                    secs = (secs << 8) | static_cast<UInt64>(payload[index]);
                }
                nanoseconds = static_cast<UInt32>(nanos);
                seconds = static_cast<Int64>(secs);
                return true;
            }
            position = start;
            return false;
        }

        /// <summary>跳过一个完整值（含整个子树），用计数迭代而不是递归。</summary>
        /// <returns>格式不完整时 false，此时位置回到调用前。</returns>
        [[nodiscard]] bool SkipValue() noexcept
        {
            const SizeType start = position;
            SizeType pending = 1;
            while (pending > 0)
            {
                if (!Ensure(1))
                {
                    position = start;
                    return false;
                }
                const UInt8 prefix = source[position];
                SizeType children = 0;
                SizeType payload = 0;

                if (prefix <= 0x7Fu)
                {
                    ++position;
                }
                else if (prefix <= 0x8Fu)
                {
                    children = static_cast<SizeType>(prefix & 0x0Fu) * 2u;
                    ++position;
                }
                else if (prefix <= 0x9Fu)
                {
                    children = prefix & 0x0Fu;
                    ++position;
                }
                else if (prefix <= 0xBFu)
                {
                    payload = prefix & 0x1Fu;
                    ++position;
                }
                else if (prefix >= 0xE0u)
                {
                    ++position;
                }
                else
                {
                    SizeType width = 0;
                    switch (prefix)
                    {
                        case 0xC0u:
                        case 0xC2u:
                        case 0xC3u: ++position; break;
                        case 0xC4u: width = 1; break;
                        case 0xC5u: width = 2; break;
                        case 0xC6u: width = 4; break;
                        case 0xC7u: width = 1; break;
                        case 0xC8u: width = 2; break;
                        case 0xC9u: width = 4; break;
                        case 0xCAu: payload = 4; ++position; break;
                        case 0xCBu: payload = 8; ++position; break;
                        case 0xCCu:
                        case 0xD0u: payload = 1; ++position; break;
                        case 0xCDu:
                        case 0xD1u: payload = 2; ++position; break;
                        case 0xCEu:
                        case 0xD2u: payload = 4; ++position; break;
                        case 0xCFu:
                        case 0xD3u: payload = 8; ++position; break;
                        case 0xD4u: payload = 2; ++position; break;   // fixext1 + 类型号
                        case 0xD5u: payload = 3; ++position; break;   // fixext2 + 类型号
                        case 0xD6u: payload = 5; ++position; break;   // fixext4 + 类型号
                        case 0xD7u: payload = 9; ++position; break;   // fixext8 + 类型号
                        case 0xD8u: payload = 17; ++position; break;  // fixext16 + 类型号
                        case 0xD9u: width = 1; break;
                        case 0xDAu: width = 2; break;
                        case 0xDBu: width = 4; break;
                        case 0xDCu: width = 2; break;
                        case 0xDDu: width = 4; break;
                        case 0xDEu: width = 2; break;
                        case 0xDFu: width = 4; break;
                        default:
                            position = start;
                            return false;  // 0xc1 保留
                    }
                    if (width != 0)
                    {
                        ++position;
                        UInt64 raw = 0;
                        if (!ReadBigEndian(width, raw))
                        {
                            position = start;
                            return false;
                        }
                        const SizeType count = static_cast<SizeType>(raw);
                        switch (prefix)
                        {
                            case 0xC4u:
                            case 0xC5u:
                            case 0xC6u:
                            case 0xD9u:
                            case 0xDAu:
                            case 0xDBu:
                                payload = count;
                                break;
                            case 0xC7u:
                            case 0xC8u:
                            case 0xC9u:
                                // 扩展的负载后面还跟着 1 字节类型号
                                payload = count + 1u;
                                break;
                            case 0xDCu:
                            case 0xDDu:
                                children = count;
                                break;
                            default:  // 0xde / 0xdf：每个键值对有两个值
                                if (count > static_cast<SizeType>(-1) / 2u)
                                {
                                    position = start;
                                    return false;
                                }
                                children = count * 2u;
                                break;
                        }
                    }
                }

                if (children != 0)
                {
                    // 每个待跳过的元素至少占 1 字节，可据此提前拒绝退化的超大容器
                    if (children > Remaining())
                    {
                        position = start;
                        return false;
                    }
                    pending += children;
                }
                if (payload != 0 && !SkipBytes(payload))
                {
                    position = start;
                    return false;
                }
                --pending;
            }
            return true;
        }
    };
}  // namespace ASL::Formats::MessagePack
