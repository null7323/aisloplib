// ASL/Compression/VarintBulkEncode.h
// 批量 varint 编解码
#ifndef ASL_COMPRESSION_VARINTBULKENCODE_H
#define ASL_COMPRESSION_VARINTBULKENCODE_H
#include "../Core/Types.h"
namespace ASL::Compression
{
    /// <summary>LEB128 变长整数的整批编解码。</summary>
    /// <remarks>
    /// 单值编码把"是否继续"的判定收进循环条件，常见 1 字节值只需一次写；
    /// 批量接口先按上界检查容量再写入，避免中途失败留下半截数据。
    /// </remarks>
    class VarintBulkEncode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintBulkEncode() = delete;
        /// <summary>编码单个值。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType EncodeOne(UInt64 value, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr) { return 0; }
            SizeType written = 0;
            do
            {
                if (written >= capacity) { return 0; }
                Byte byte = static_cast<Byte>(value & 0x7Fu);
                value >>= 7;
                if (value != 0) { byte = static_cast<Byte>(byte | 0x80u); }
                output[written++] = byte;
            } while (value != 0);
            return written;
        }
        /// <summary>批量编码。</summary>
        /// <param name="values">值数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入的总字节数；容量不足返回 0 且不写。</returns>
        static SizeType Encode(const UInt64* values, SizeType count, Byte* output,
                               SizeType capacity) noexcept
        {
            if (values == nullptr || output == nullptr) { return 0; }
            SizeType needed = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                needed += SizeOf(values[i]);
                if (needed > capacity) { return 0; }
            }
            SizeType written = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                written += EncodeOne(values[i], output + written, capacity - written);
            }
            return written;
        }
        /// <summary>批量解码。</summary>
        /// <param name="input">输入缓冲。</param>
        /// <param name="count">输入字节数。</param>
        /// <param name="values">输出值数组。</param>
        /// <param name="capacity">输出容量（元素个数）。</param>
        /// <returns>解码出的元素个数；数据被截断时返回已解码个数。</returns>
        static SizeType Decode(const Byte* input, SizeType count, UInt64* values,
                               SizeType capacity) noexcept
        {
            if (input == nullptr || values == nullptr) { return 0; }
            SizeType index = 0;
            SizeType total = 0;
            while (index < count && total < capacity)
            {
                UInt64 value = 0;
                SizeType shift = 0;
                bool complete = false;
                while (index < count && shift < 70)
                {
                    const Byte byte = input[index++];
                    value |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                    shift += 7;
                    if ((byte & 0x80u) == 0)
                    {
                        complete = true;
                        break;
                    }
                }
                if (!complete) { break; }
                values[total++] = value;
            }
            return total;
        }
        /// <summary>单值编码所需字节数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>1-10。</returns>
        [[nodiscard]] static SizeType SizeOf(UInt64 value) noexcept
        {
            SizeType size = 1;
            while (value >= 0x80u)
            {
                value >>= 7;
                ++size;
            }
            return size;
        }
    };
}
#endif  // ASL_COMPRESSION_VARINTBULKENCODE_H
