#pragma once

// ============================================================================
//  Extension/Formats/Gorilla.h
//  Gorilla 时间序列压缩（XOR 浮点 + delta-of-delta 时间戳）
//
//    * Compress(points, count, output, error)   —— 编码
//    * Decompress(data, size, points, error)    —— 解码
//
//  格式
//  --------------------------------------------------------------------------
//  头部：点数（32 位）+ 首点时间戳（64 位）+ 首点数值（64 位原始位模式）
//  时间戳：delta-of-delta 变长编码（1 / 2+7 / 3+9 / 4+12 / 4+32 位）
//  数值：与前一值异或；为 0 时写 1 位 `0`，否则写 `1` + 尾部零个数（6 位）
//        + 有效位长度（6 位）+ 有效位
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 没有实现 Gorilla 论文里的「复用前一个窗口」优化：那需要额外的 1 位窗口
//    标记与状态机，收益只在 leading 稳定时才明显；这里直接写 trailing 与
//    significant，实现简单、可逆、无隐藏状态；
//  * 时间戳允许乱序（dod 可以为负），但要求相邻差值的差值落在 Int32 内，
//    超出时直接报错而不是静默截断；
//  * 数值按 IEEE-754 位模式异或，NaN / -0.0 也能无损往返。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <bit>
#include <cstring>
#include <utility>

namespace ASL::Formats
{
    /// <summary>一个时间序列采样点。</summary>
    struct GorillaPoint final
    {
        /// <summary>时间戳（由调用方决定单位，通常为毫秒）。</summary>
        UInt64 Timestamp = 0;
        /// <summary>采样值。</summary>
        Float64 Value = 0.0;
    };

    /// <summary>Gorilla 时间序列编解码。</summary>
    class GorillaCodec final
    {
    private:
        /// <summary>按位写入字节流。</summary>
        class BitWriter final
        {
        public:
            void WriteBit(bool bit)
            {
                if ((bitPosition & 7u) == 0u) { bytes.PushBack(static_cast<UInt8>(0)); }
                if (bit)
                {
                    bytes[bytes.Count() - 1] |=
                        static_cast<UInt8>(0x80u >> (bitPosition & 7u));
                }
                ++bitPosition;
            }

            void WriteBits(UInt64 value, UInt32 count)
            {
                for (UInt32 i = 0; i < count; ++i)
                {
                    const UInt32 shift = count - 1u - i;
                    WriteBit(((value >> shift) & 1u) != 0u);
                }
            }

            [[nodiscard]] Collections::List<UInt8> TakeBytes()
            {
                return std::move(bytes);
            }

        private:
            Collections::List<UInt8> bytes;
            UInt32 bitPosition = 0;
        };

        /// <summary>按位读取字节流。</summary>
        class BitReader final
        {
        public:
            BitReader(const UInt8* data, SizeType size) noexcept
                : data(data), size(size)
            {}

            [[nodiscard]] bool ReadBit(bool& bit)
            {
                if (bitPosition >= static_cast<UInt64>(size) * 8u) { return false; }
                const SizeType index = static_cast<SizeType>(bitPosition >> 3);
                const UInt32 offset = static_cast<UInt32>(bitPosition & 7u);
                bit = ((data[index] >> (7u - offset)) & 1u) != 0u;
                ++bitPosition;
                return true;
            }

            [[nodiscard]] bool ReadBits(UInt32 count, UInt64& value)
            {
                value = 0;
                for (UInt32 i = 0; i < count; ++i)
                {
                    bool bit = false;
                    if (!ReadBit(bit)) { return false; }
                    value = (value << 1u) | (bit ? 1u : 0u);
                }
                return true;
            }

        private:
            const UInt8* data = nullptr;
            SizeType size = 0;
            UInt64 bitPosition = 0;
        };

    public:
        /// <summary>构造编码器：初始化输出缓冲。</summary>
        GorillaCodec() = delete;

        /// <summary>编码。</summary>
        /// <param name="points">采样点数组。</param>
        /// <param name="count">点数。</param>
        /// <param name="output">输出字节流（清空后写入）。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功时 true。</returns>
        static bool Compress(const GorillaPoint* points, SizeType count,
                             Collections::List<UInt8>& output, String& error)
        {
            output.Clear();
            error = String();
            if (count > 0xFFFFFFFFu)
            {
                error = String("too many points");
                return false;
            }

            BitWriter writer;
            writer.WriteBits(static_cast<UInt64>(count), 32);
            if (count == 0)
            {
                output = writer.TakeBytes();
                return true;
            }

            writer.WriteBits(points[0].Timestamp, 64);
            writer.WriteBits(ToBits(points[0].Value), 64);
            UInt64 previousTimestamp = points[0].Timestamp;
            UInt64 previousBits = ToBits(points[0].Value);
            Int64 previousDelta = 0;

            for (SizeType i = 1; i < count; ++i)
            {
                const UInt64 timestamp = points[i].Timestamp;
                const Int64 delta = static_cast<Int64>(timestamp) -
                                    static_cast<Int64>(previousTimestamp);
                const Int64 dod = delta - previousDelta;
                if (dod > 2147483647LL || dod < -2147483648LL)
                {
                    error = String("timestamp delta-of-delta out of range");
                    output.Clear();
                    return false;
                }
                WriteDeltaOfDelta(writer, dod);
                previousDelta = delta;
                previousTimestamp = timestamp;

                const UInt64 bits = ToBits(points[i].Value);
                WriteValue(writer, previousBits, bits);
                previousBits = bits;
            }

            output = writer.TakeBytes();
            return true;
        }

        /// <summary>解码。</summary>
        /// <param name="data">字节流。</param>
        /// <param name="size">字节数。</param>
        /// <param name="points">输出采样点（清空后写入）。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功时 true。</returns>
        static bool Decompress(const UInt8* data, SizeType size,
                               Collections::List<GorillaPoint>& points, String& error)
        {
            points.Clear();
            error = String();
            if (data == nullptr || size == 0)
            {
                error = String("empty input");
                return false;
            }

            BitReader reader(data, size);
            UInt64 count = 0;
            if (!reader.ReadBits(32, count))
            {
                error = String("truncated header");
                return false;
            }
            if (count > 100000000u)
            {
                error = String("point count too large");
                return false;
            }
            if (count == 0) { return true; }

            UInt64 timestamp = 0;
            UInt64 bits = 0;
            if (!reader.ReadBits(64, timestamp) || !reader.ReadBits(64, bits))
            {
                error = String("truncated first point");
                return false;
            }
            GorillaPoint first;
            first.Timestamp = timestamp;
            first.Value = FromBits(bits);
            points.PushBack(first);

            UInt64 previousTimestamp = timestamp;
            UInt64 previousBits = bits;
            Int64 previousDelta = 0;
            for (UInt64 i = 1; i < count; ++i)
            {
                Int64 dod = 0;
                if (!ReadDeltaOfDelta(reader, dod))
                {
                    error = String("truncated timestamp");
                    points.Clear();
                    return false;
                }
                previousDelta += dod;
                const Int64 timestampValue = static_cast<Int64>(previousTimestamp) + previousDelta;
                if (timestampValue < 0)
                {
                    error = String("timestamp underflow");
                    points.Clear();
                    return false;
                }
                previousTimestamp = static_cast<UInt64>(timestampValue);

                UInt64 currentBits = 0;
                if (!ReadValue(reader, previousBits, currentBits))
                {
                    error = String("truncated value");
                    points.Clear();
                    return false;
                }
                previousBits = currentBits;

                GorillaPoint point;
                point.Timestamp = previousTimestamp;
                point.Value = FromBits(currentBits);
                points.PushBack(point);
            }
            return true;
        }

    private:
        /// <summary>把浮点值转成位模式。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>64 位位模式。</returns>
        [[nodiscard]] static UInt64 ToBits(Float64 value) noexcept
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        /// <summary>把位模式还原成浮点值。</summary>
        /// <param name="bits">64 位位模式。</param>
        /// <returns>浮点值。</returns>
        [[nodiscard]] static Float64 FromBits(UInt64 bits) noexcept
        {
            Float64 value = 0.0;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }

        /// <summary>写 delta-of-delta。</summary>
        /// <param name="writer">位写入器。</param>
        /// <param name="dod">差值的差值。</param>
        static void WriteDeltaOfDelta(BitWriter& writer, Int64 dod)
        {
            if (dod == 0)
            {
                writer.WriteBit(false);
                return;
            }
            if (dod >= -63 && dod <= 64)
            {
                writer.WriteBits(0x2u, 2);
                writer.WriteBits(static_cast<UInt64>(dod + 63), 7);
                return;
            }
            if (dod >= -255 && dod <= 256)
            {
                writer.WriteBits(0x6u, 3);
                writer.WriteBits(static_cast<UInt64>(dod + 255), 9);
                return;
            }
            if (dod >= -2047 && dod <= 2048)
            {
                writer.WriteBits(0xEu, 4);
                writer.WriteBits(static_cast<UInt64>(dod + 2047), 12);
                return;
            }
            writer.WriteBits(0xFu, 4);
            writer.WriteBits(static_cast<UInt64>(static_cast<UInt32>(
                                 static_cast<Int32>(dod))), 32);
        }

        /// <summary>读 delta-of-delta。</summary>
        /// <param name="reader">位读取器。</param>
        /// <param name="dod">输出差值。</param>
        /// <returns>成功时 true。</returns>
        static bool ReadDeltaOfDelta(BitReader& reader, Int64& dod)
        {
            bool bit = false;
            if (!reader.ReadBit(bit)) { return false; }
            if (!bit) { dod = 0; return true; }

            UInt64 value = 0;
            if (!reader.ReadBit(bit)) { return false; }
            if (!bit)
            {
                if (!reader.ReadBits(7, value)) { return false; }
                dod = static_cast<Int64>(value) - 63;
                return true;
            }
            if (!reader.ReadBit(bit)) { return false; }
            if (!bit)
            {
                if (!reader.ReadBits(9, value)) { return false; }
                dod = static_cast<Int64>(value) - 255;
                return true;
            }
            if (!reader.ReadBit(bit)) { return false; }
            if (!bit)
            {
                if (!reader.ReadBits(12, value)) { return false; }
                dod = static_cast<Int64>(value) - 2047;
                return true;
            }
            if (!reader.ReadBits(32, value)) { return false; }
            dod = static_cast<Int64>(static_cast<Int32>(static_cast<UInt32>(value)));
            return true;
        }

        /// <summary>写一个异或值。</summary>
        /// <param name="writer">位写入器。</param>
        /// <param name="previous">前一值位模式。</param>
        /// <param name="current">当前值位模式。</param>
        static void WriteValue(BitWriter& writer, UInt64 previous, UInt64 current)
        {
            const UInt64 xorValue = previous ^ current;
            if (xorValue == 0)
            {
                writer.WriteBit(false);
                return;
            }
            writer.WriteBit(true);
            const UInt32 trailing = static_cast<UInt32>(std::countr_zero(xorValue));
            const UInt32 leading = static_cast<UInt32>(std::countl_zero(xorValue));
            const UInt32 significant = 64u - leading - trailing;
            writer.WriteBits(trailing, 6);
            writer.WriteBits(significant - 1u, 6);
            writer.WriteBits(xorValue >> trailing, significant);
        }

        /// <summary>读一个异或值。</summary>
        /// <param name="reader">位读取器。</param>
        /// <param name="previous">前一值位模式。</param>
        /// <param name="current">输出当前值位模式。</param>
        /// <returns>成功时 true。</returns>
        static bool ReadValue(BitReader& reader, UInt64 previous, UInt64& current)
        {
            bool bit = false;
            if (!reader.ReadBit(bit)) { return false; }
            if (!bit)
            {
                current = previous;
                return true;
            }
            UInt64 trailing = 0;
            UInt64 length = 0;
            if (!reader.ReadBits(6, trailing) || !reader.ReadBits(6, length))
            {
                return false;
            }
            const UInt32 significant = static_cast<UInt32>(length) + 1u;
            UInt64 stored = 0;
            if (!reader.ReadBits(significant, stored)) { return false; }
            current = previous ^ (stored << static_cast<UInt32>(trailing));
            return true;
        }

    };
}
