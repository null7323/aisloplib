#pragma once

// ============================================================================
//  ASL/Buffers/Binary/BitStream.h
//  通用位流读写（BitReader / BitWriter）
//
//  内容
//  --------------------------------------------------------------------------
//    BitOrder        —— 位序：MSB 优先（网络/压缩格式常见）或 LSB 优先
//    BitWriter       —— 任意位宽写入、字节对齐、LEB128 变长整数、zigzag 有符号数
//    BitReader       —— 对应的读取端，越界一律返回 false 而不是读脏数据
//    VarInt          —— 变长整数的长度预览与 zigzag 编解码（纯函数）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  许多二进制格式的字段不是字节整数倍：Huffman 码、GIF 的 LZW 前缀宽度、
//  DNS 名压缩指针、EXI/ASN.1 的紧凑标签、WebP 的熵编码片段等。直接用 << 和 |
//  拼装容易在位序、跨字节、尾部补零上出错，而且越界检查会被漏掉。
//
//  设计
//  --------------------------------------------------------------------------
//  * 位序显式声明，不靠平台字节序推断：MSB 优先时"先写最高有效位"；
//  * WriteBits 的 count 取 1..64，超出范围抛 ArgumentOutOfRangeException；
//  * 未凑满一个字节的位保存在内部，仅在 Align() 或 Bytes() 时补零落盘，
//    因此中途多次小段写入不会产生多余字节；
//  * 变长整数按 LEB128（小端 7 位一组）编码，与 protobuf / DWARF / WebAssembly
//    的 u32/u64 编码一致；有符号数先 zigzag 再 LEB128；
//  * 读取端所有"可能失败"的操作都有 Try 形式，便于解析器统一走错误分支。
//
//  用法
//  --------------------------------------------------------------------------
//      Buffers::Binary::BitWriter writer;
//      writer.WriteBits(0b101, 3);       // 3 位
//      writer.WriteVarUInt(300);         // 0xAC 0x02
//      writer.Align();                   // 补齐到字节边界
//      Collections::List<Byte> bytes = std::move(writer).TakeBytes();
//
//      Buffers::Binary::BitReader reader(bytes.Data(), bytes.Count());
//      UInt64 first = 0;
//      if (reader.TryReadBits(3, first) && reader.TryReadVarUInt(second)) { ... }
// ============================================================================

#include "../../Collections/List.h"
#include "../../Collections/Span.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"

#include <cstring>
#include <utility>

namespace ASL::Buffers::Binary
{
    // ========================================================================
    //  BitOrder
    // ========================================================================
    /// <summary>位序：决定一个字节内部各位被写入 / 读取的先后顺序。</summary>
    enum class BitOrder : UInt8
    {
        /// <summary>最高有效位优先（RFC 1951、GIF、DNS、多数网络协议）。</summary>
        MostSignificantFirst = 0,
        /// <summary>最低有效位优先（部分图像与压缩格式的 LSB-first 变体）。</summary>
        LeastSignificantFirst = 1
    };

    // ========================================================================
    //  VarInt —— 变长整数的纯函数辅助
    // ========================================================================
    /// <summary>LEB128 变长整数与 zigzag 映射的纯函数集合。</summary>
    struct VarInt final
    {
        /// <summary>无符号变长整数占用的字节数（1 到 10）。</summary>
        /// <param name="value">待编码的值。</param>
        /// <returns>编码后的字节数。</returns>
        [[nodiscard]] static SizeType SizeOf(UInt64 value) noexcept
        {
            SizeType size = 1;
            while (value >= 0x80)
            {
                value >>= 7;
                ++size;
            }
            return size;
        }

        /// <summary>把有符号整数映射为无符号整数（小数值映射到小码位）。</summary>
        /// <param name="value">有符号输入。</param>
        /// <returns>zigzag 编码结果。</returns>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            const UInt64 bits = static_cast<UInt64>(value);
            const UInt64 sign = static_cast<UInt64>(-static_cast<Int64>(bits >> 63));
            return (bits << 1) ^ sign;
        }

        /// <summary>zigzag 解码，与 <c>ZigZagEncode</c> 互逆。</summary>
        /// <param name="value">zigzag 编码值。</param>
        /// <returns>原始有符号整数。</returns>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (0ull - (value & 1ull)));
        }
    };

    // ========================================================================
    //  BitWriter
    // ========================================================================
    /// <summary>按位写入字节序列。未满一个字节的位暂存到对齐或取结果时补零。</summary>
    class BitWriter final
    {
    private:
        /// <summary>外部目标（为空时使用内部缓冲）。</summary>
        Collections::List<Byte>* destination;
        /// <summary>内部缓冲（仅当未指定外部目标时使用）。</summary>
        Collections::List<Byte> owned;
        /// <summary>位序。</summary>
        BitOrder order;
        /// <summary>尚未落盘的位，按位序靠左或靠右对齐。</summary>
        UInt32 pending;
        /// <summary>pending 中有效的位数（0..7）。</summary>
        Int32 pendingCount;
        /// <summary>目标列表在构造时的长度，用于统计本写入器贡献的字节数。</summary>
        SizeType baseCount;
        /// <summary>累计写入的位数。</summary>
        SizeType totalBits;

        /// <summary>取实际写入目标。</summary>
        /// <returns>字节列表引用。</returns>
        [[nodiscard]] Collections::List<Byte>& Target() noexcept
        {
            return destination != nullptr ? *destination : owned;
        }

        /// <summary>取实际写入目标（只读）。</summary>
        /// <returns>字节列表常量引用。</returns>
        [[nodiscard]] const Collections::List<Byte>& Target() const noexcept
        {
            return destination != nullptr ? *destination : owned;
        }

    public:
        /// <summary>构造一个使用内部缓冲的写入器。</summary>
        /// <param name="bitOrder">位序，默认 MSB 优先。</param>
        explicit BitWriter(BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept
            : destination(nullptr)
            , order(bitOrder)
            , pending(0)
            , pendingCount(0)
            , baseCount(0)
            , totalBits(0)
        {}

        /// <summary>构造一个追加写入外部列表的写入器（列表原有内容不受影响）。</summary>
        /// <param name="target">目标字节列表，必须比写入器存活更久。</param>
        /// <param name="bitOrder">位序，默认 MSB 优先。</param>
        explicit BitWriter(Collections::List<Byte>& target,
                           BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept
            : destination(&target)
            , order(bitOrder)
            , pending(0)
            , pendingCount(0)
            , baseCount(target.Count())
            , totalBits(0)
        {}

        /// <summary>构造 <c>BitWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BitWriter&amp;</c>。</param>
        BitWriter(const BitWriter&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const BitWriter&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BitWriter& operator=(const BitWriter&) = delete;
        /// <summary>构造 <c>BitWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>BitWriter&amp;&amp;</c>。</param>
        BitWriter(BitWriter&&) noexcept = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>BitWriter&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BitWriter& operator=(BitWriter&&) noexcept = default;
        /// <summary>函数 <c>~BitWriter</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~BitWriter() = default;

        /// <summary>位序。</summary>
        /// <returns>构造时指定的位序。</returns>
        [[nodiscard]] BitOrder Order() const noexcept { return order; }

        /// <summary>已落盘的完整字节数（不含暂存位）。</summary>
        /// <returns>本写入器追加的字节数。</returns>
        [[nodiscard]] SizeType BytesWritten() const noexcept
        {
            return Target().Count() - baseCount;
        }

        /// <summary>累计写入的位数，包含尚未落盘的部分。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType BitsWritten() const noexcept { return totalBits; }

        /// <summary>当前是否不在字节边界上。</summary>
        /// <returns>存在暂存位时返回 true。</returns>
        [[nodiscard]] bool IsUnaligned() const noexcept { return pendingCount != 0; }

        /// <summary>写入低 <paramref name="count"/> 位。</summary>
        /// <param name="value">取值来源，只使用最低 count 位。</param>
        /// <param name="count">位宽，取值 1 到 64。</param>
        void WriteBits(UInt64 value, Int32 count)
        {
            if (count < 0 || count > 64)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(String("count"));
            }
            if (count == 0)
            {
                return;
            }

            Collections::List<Byte>& target = Target();
            const bool msbFirst = order == BitOrder::MostSignificantFirst;
            for (Int32 step = 0; step < count; ++step)
            {
                // MSB 优先：从最高位开始取；LSB 优先：从最低位开始取
                const Int32 index = msbFirst ? (count - 1 - step) : step;
                const UInt32 bit = static_cast<UInt32>((value >> index) & 1ull);
                if (msbFirst)
                {
                    pending = (pending << 1) | bit;
                }
                else
                {
                    pending |= bit << pendingCount;
                }
                ++pendingCount;
                if (pendingCount == 8)
                {
                    target.PushBack(static_cast<Byte>(pending & 0xFFu));
                    pending = 0;
                    pendingCount = 0;
                }
            }
            totalBits += static_cast<SizeType>(count);
        }

        /// <summary>写入一个字节（8 位）。</summary>
        /// <param name="value">字节值。</param>
        void WriteByte(UInt8 value)
        {
            WriteBits(static_cast<UInt64>(value), 8);
        }

        /// <summary>逐字节写入一段内存。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="length">字节数。</param>
        void WriteBytes(const void* data, SizeType length)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            for (SizeType index = 0; index < length; ++index)
            {
                WriteByte(bytes[index]);
            }
        }

        /// <summary>写入 LEB128 无符号变长整数。</summary>
        /// <param name="value">待编码值。</param>
        void WriteVarUInt(UInt64 value)
        {
            for (;;)
            {
                const UInt8 low = static_cast<UInt8>(value & 0x7Full);
                value >>= 7;
                if (value == 0)
                {
                    WriteByte(low);
                    return;
                }
                WriteByte(static_cast<UInt8>(low | 0x80u));
            }
        }

        /// <summary>写入 zigzag + LEB128 有符号变长整数。</summary>
        /// <param name="value">有符号整数。</param>
        void WriteVarInt(Int64 value)
        {
            WriteVarUInt(VarInt::ZigZagEncode(value));
        }

        /// <summary>把暂存的位补零并落盘，使位置回到字节边界。</summary>
        void Align() noexcept
        {
            if (pendingCount == 0)
            {
                return;
            }
            // 两种位序下"补零"都只是把剩余低位清零：MSB 优先时剩余位在右侧，
            // LSB 优先时剩余位在 pending 中尚未使用的高位。
            if (order == BitOrder::MostSignificantFirst)
            {
                pending <<= (8 - pendingCount);
            }
            Target().PushBack(static_cast<Byte>(pending & 0xFFu));
            pending = 0;
            pendingCount = 0;
        }

        /// <summary>清空缓冲并复位计数（外部目标中已追加的字节不会被移除）。</summary>
        void Reset() noexcept
        {
            owned.Clear();
            pending = 0;
            pendingCount = 0;
            baseCount = destination != nullptr ? destination->Count() : 0;
            totalBits = 0;
        }

        /// <summary>只读访问已写入的字节（含未对齐时的部分字节补零结果之前的内容）。</summary>
        /// <returns>字节列表引用。</returns>
        [[nodiscard]] const Collections::List<Byte>& Bytes() const noexcept
        {
            return destination != nullptr ? *destination : owned;
        }

        /// <summary>取出内部缓冲（仅适用于自有缓冲的写入器，会先自动对齐）。</summary>
        /// <returns>字节列表。</returns>
        Collections::List<Byte> TakeBytes()
        {
            Align();
            return std::move(owned);
        }
    };

    // ========================================================================
    //  BitReader
    // ========================================================================
    /// <summary>按位读取字节序列，所有读取都有失败返回而不越界。</summary>
    class BitReader final
    {
    private:
        /// <summary>数据起点。</summary>
        const Byte* source;
        /// <summary>数据总字节数。</summary>
        SizeType size;
        /// <summary>下一个待加载字节的下标。</summary>
        SizeType nextByte;
        /// <summary>当前字节。</summary>
        UInt32 current;
        /// <summary>当前字节中尚未消耗的位数。</summary>
        Int32 available;
        /// <summary>位序。</summary>
        BitOrder order;
        /// <summary>累计已消耗的位数。</summary>
        SizeType consumedBits;

        /// <summary>加载下一个字节；无数据时返回 false。</summary>
        /// <returns>加载成功时 true。</returns>
        [[nodiscard]] bool LoadByte() noexcept
        {
            if (nextByte >= size)
            {
                return false;
            }
            current = source[nextByte++];
            available = 8;
            return true;
        }

    public:
        /// <summary>用指针与长度构造读取器。</summary>
        /// <param name="data">数据起点，可为空（此时任何读取都会失败）。</param>
        /// <param name="length">字节数。</param>
        /// <param name="bitOrder">位序，默认 MSB 优先。</param>
        BitReader(const void* data, SizeType length,
                  BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept
            : source(static_cast<const Byte*>(data))
            , size(data == nullptr ? 0 : length)
            , nextByte(0)
            , current(0)
            , available(0)
            , order(bitOrder)
            , consumedBits(0)
        {}

        /// <summary>用 Span 构造读取器。</summary>
        /// <param name="data">数据视图。</param>
        /// <param name="bitOrder">位序，默认 MSB 优先。</param>
        explicit BitReader(Collections::Span<const Byte> data,
                           BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept
            : source(data.Data())
            , size(data.Count())
            , nextByte(0)
            , current(0)
            , available(0)
            , order(bitOrder)
            , consumedBits(0)
        {}

        /// <summary>构造 <c>BitReader</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BitReader&amp;</c>。</param>
        BitReader(const BitReader&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const BitReader&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BitReader& operator=(const BitReader&) = delete;
        /// <summary>构造 <c>BitReader</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>BitReader&amp;&amp;</c>。</param>
        BitReader(BitReader&&) noexcept = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>BitReader&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BitReader& operator=(BitReader&&) noexcept = default;
        /// <summary>函数 <c>~BitReader</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~BitReader() = default;

        /// <summary>位序。</summary>
        /// <returns>构造时指定的位序。</returns>
        [[nodiscard]] BitOrder Order() const noexcept { return order; }

        /// <summary>剩余可读位数（含当前字节中的未消耗位）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType BitsRemaining() const noexcept
        {
            return static_cast<SizeType>(available) + (size - nextByte) * 8u;
        }

        /// <summary>累计已消耗的位数。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType BitPosition() const noexcept { return consumedBits; }

        /// <summary>是否已到达末尾（没有可读位）。</summary>
        /// <returns>无剩余位数时返回 true。</returns>
        [[nodiscard]] bool IsAtEnd() const noexcept { return BitsRemaining() == 0; }

        /// <summary>当前是否不在字节边界上。</summary>
        /// <returns>已消费位数不是 8 的倍数时返回 true。</returns>
        [[nodiscard]] bool IsUnaligned() const noexcept { return (consumedBits % 8u) != 0; }

        /// <summary>尝试读取 <paramref name="count"/> 位。</summary>
        /// <param name="count">位宽，取值 1 到 64。</param>
        /// <param name="value">输出值，只包含读到的位。</param>
        /// <returns>位不足或参数越界时 false，且不消耗任何数据。</returns>
        [[nodiscard]] bool TryReadBits(Int32 count, UInt64& value) noexcept
        {
            if (count < 0 || count > 64 || BitsRemaining() < static_cast<SizeType>(count))
            {
                return false;
            }
            if (count == 0)
            {
                value = 0;
                return true;
            }

            UInt64 result = 0;
            const bool msbFirst = order == BitOrder::MostSignificantFirst;
            for (Int32 index = 0; index < count; ++index)
            {
                if (available == 0 && !LoadByte())
                {
                    return false;
                }
                UInt32 bit = 0;
                if (msbFirst)
                {
                    bit = (current >> (available - 1)) & 1u;
                }
                else
                {
                    bit = current & 1u;
                    current >>= 1;
                }
                --available;
                if (msbFirst)
                {
                    result = (result << 1) | bit;
                }
                else
                {
                    result |= static_cast<UInt64>(bit) << index;
                }
            }
            consumedBits += static_cast<SizeType>(count);
            value = result;
            return true;
        }

        /// <summary>读取指定位宽，位不足时抛出 FormatException。</summary>
        /// <param name="count">位宽，取值 1 到 64。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] UInt64 ReadBits(Int32 count)
        {
            UInt64 value = 0;
            if (!TryReadBits(count, value))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("BitReader: not enough bits"));
            }
            return value;
        }

        /// <summary>尝试读取一个字节。</summary>
        /// <param name="value">输出字节。</param>
        /// <returns>位不足时 false。</returns>
        [[nodiscard]] bool TryReadByte(UInt8& value) noexcept
        {
            UInt64 wide = 0;
            if (!TryReadBits(8, wide))
            {
                return false;
            }
            value = static_cast<UInt8>(wide & 0xFFu);
            return true;
        }

        /// <summary>读取一个字节，位不足时抛出 FormatException。</summary>
        /// <returns>字节值。</returns>
        [[nodiscard]] UInt8 ReadByte()
        {
            UInt64 wide = 0;
            if (!TryReadBits(8, wide))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("BitReader: not enough bytes"));
            }
            return static_cast<UInt8>(wide & 0xFFu);
        }

        /// <summary>尝试读取一段字节到外部缓冲。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>位不足时 false，此时不会写入任何字节。</returns>
        [[nodiscard]] bool TryReadBytes(void* destination, SizeType length) noexcept
        {
            if (BitsRemaining() < length * 8u)
            {
                return false;
            }
            Byte* bytes = static_cast<Byte*>(destination);
            for (SizeType index = 0; index < length; ++index)
            {
                UInt8 value = 0;
                if (!TryReadByte(value))
                {
                    return false;
                }
                bytes[index] = value;
            }
            return true;
        }

        /// <summary>尝试读取 LEB128 无符号变长整数。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>位不足、编码超过 10 字节或高位移出 64 位时 false。</returns>
        [[nodiscard]] bool TryReadVarUInt(UInt64& value) noexcept
        {
            UInt64 result = 0;
            Int32 shift = 0;
            for (;;)
            {
                UInt8 byte = 0;
                if (!TryReadByte(byte))
                {
                    return false;
                }
                const UInt64 payload = static_cast<UInt64>(byte & 0x7Fu);
                if (shift == 63 && payload > 1)
                {
                    return false;  // 超出 64 位可表示范围
                }
                result |= payload << shift;
                if ((byte & 0x80u) == 0)
                {
                    value = result;
                    return true;
                }
                shift += 7;
                if (shift >= 64)
                {
                    return false;  // 编码超过 10 字节
                }
            }
        }

        /// <summary>尝试读取 zigzag + LEB128 有符号变长整数。</summary>
        /// <param name="value">输出值。</param>
        /// <returns>失败条件同 <c>TryReadVarUInt</c>。</returns>
        [[nodiscard]] bool TryReadVarInt(Int64& value) noexcept
        {
            UInt64 raw = 0;
            if (!TryReadVarUInt(raw))
            {
                return false;
            }
            value = VarInt::ZigZagDecode(raw);
            return true;
        }

        /// <summary>丢弃当前字节中剩余的位，回到字节边界。</summary>
        void Align() noexcept
        {
            if (available > 0)
            {
                consumedBits += static_cast<SizeType>(available);
                available = 0;
                current = 0;
            }
        }
    };
}  // namespace ASL::Buffers::Binary
