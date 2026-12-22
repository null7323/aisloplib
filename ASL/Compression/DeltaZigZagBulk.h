// ASL/Compression/DeltaZigZagBulk.h
// 差值 + zigzag + varint 批量编码
#ifndef ASL_COMPRESSION_DELTAZIGZAGBULK_H
#define ASL_COMPRESSION_DELTAZIGZAGBULK_H
#include "../Core/Types.h"
namespace ASL::Compression
{
    /// <summary>单调序列的差值 zigzag varint 批量编码。</summary>
    /// <remarks>
    /// 时间戳、递增 ID 这类序列相邻差值很小，先差分再 zigzag，
    /// 绝大多数值压到 1-2 字节；解码端只需累加还原。
    /// </remarks>
    class DeltaZigZagBulk final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DeltaZigZagBulk() = delete;
        /// <summary>编码差值序列。</summary>
        /// <param name="values">已排序的输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数；容量不足返回 0 且不写。</returns>
        static SizeType Encode(const Int64* values, SizeType count, Byte* output,
                               SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr) { return 0; }
            SizeType needed = 0;
            Int64 previous = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 delta = values[i] - previous;
                previous = values[i];
                needed += SizeOfZigZag(delta);
                if (needed > capacity) { return 0; }
            }
            SizeType written = 0;
            previous = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 delta = values[i] - previous;
                previous = values[i];
                written += WriteZigZag(delta, output + written, capacity - written);
            }
            return written;
        }
        /// <summary>解码差值序列。</summary>
        /// <param name="input">输入缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <param name="values">输出数组。</param>
        /// <param name="capacity">输出容量（元素个数）。</param>
        /// <returns>解码出的元素个数。</returns>
        static SizeType Decode(const Byte* input, SizeType count, Int64* values,
                               SizeType capacity) noexcept
        {
            if (input == nullptr || values == nullptr) { return 0; }
            SizeType offset = 0;
            SizeType total = 0;
            Int64 running = 0;
            while (offset < count && total < capacity)
            {
                UInt64 encoded = 0;
                SizeType shift = 0;
                bool complete = false;
                while (offset < count && shift < 70)
                {
                    const Byte byte = input[offset++];
                    encoded |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                    shift += 7;
                    if ((byte & 0x80u) == 0)
                    {
                        complete = true;
                        break;
                    }
                }
                if (!complete) { break; }
                const Int64 delta = static_cast<Int64>((encoded >> 1)
                                                       ^ (~(encoded & 1ull) + 1ull));
                running += delta;
                values[total++] = running;
            }
            return total;
        }
        /// <summary>编码后的字节数上界。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType EncodedSize(const Int64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            Int64 previous = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += SizeOfZigZag(values[i] - previous);
                previous = values[i];
            }
            return total;
        }
    private:
        /// <summary>zigzag 编码后的字节数。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>1-10。</returns>
        [[nodiscard]] static SizeType SizeOfZigZag(Int64 value) noexcept
        {
            UInt64 encoded = (static_cast<UInt64>(value) << 1) ^ static_cast<UInt64>(value >> 63);
            SizeType size = 1;
            while (encoded >= 0x80u)
            {
                encoded >>= 7;
                ++size;
            }
            return size;
        }
        /// <summary>写入 zigzag varint。</summary>
        /// <param name="value">有符号值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数。</returns>
        static SizeType WriteZigZag(Int64 value, Byte* output, SizeType capacity) noexcept
        {
            UInt64 encoded = (static_cast<UInt64>(value) << 1) ^ static_cast<UInt64>(value >> 63);
            SizeType written = 0;
            do
            {
                if (written >= capacity) { return written; }
                Byte byte = static_cast<Byte>(encoded & 0x7Fu);
                encoded >>= 7;
                if (encoded != 0) { byte = static_cast<Byte>(byte | 0x80u); }
                output[written++] = byte;
            } while (encoded != 0);
            return written;
        }
    };
}
#endif  // ASL_COMPRESSION_DELTAZIGZAGBULK_H
