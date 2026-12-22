// ASL/Serialization/VarintSizeTable.h
// varint 编码长度查表
#ifndef ASL_SERIALIZATION_VARINTSIZETABLE_H
#define ASL_SERIALIZATION_VARINTSIZETABLE_H
#include "../Core/Types.h"
namespace ASL::Serialization
{
    /// <summary>LEB128 变长整数的编码长度判定。</summary>
    /// <remarks>
    /// 常见值都落在 1-3 字节，用区间比较即可 O(1) 得出长度，
    /// 不必真的编码一遍再数字节；批量接口可先累加总长度再一次性分配。
    /// </remarks>
    class VarintSizeTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintSizeTable() = delete;
        /// <summary>单个无符号整数编码后的字节数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>1-10。</returns>
        [[nodiscard]] static SizeType SizeOf(UInt64 value) noexcept
        {
            if (value < (1ull << 7)) { return 1; }
            if (value < (1ull << 14)) { return 2; }
            if (value < (1ull << 21)) { return 3; }
            if (value < (1ull << 28)) { return 4; }
            if (value < (1ull << 35)) { return 5; }
            if (value < (1ull << 42)) { return 6; }
            if (value < (1ull << 49)) { return 7; }
            if (value < (1ull << 56)) { return 8; }
            if (value < (1ull << 63)) { return 9; }
            return 10;
        }
        /// <summary>批量累加编码长度。</summary>
        /// <param name="values">值数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总字节数。</returns>
        [[nodiscard]] static SizeType TotalSize(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += SizeOf(values[i]);
            }
            return total;
        }
        /// <summary>编码一个值到缓冲。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入的字节数；容量不足返回 0。</returns>
        static SizeType Write(UInt64 value, Byte* output, SizeType capacity) noexcept
        {
            const SizeType size = SizeOf(value);
            if (output == nullptr || capacity < size) { return 0; }
            for (SizeType i = 0; i < size; ++i)
            {
                const Byte low = static_cast<Byte>(value & 0x7Fu);
                value >>= 7;
                output[i] = (i + 1 == size) ? low : static_cast<Byte>(low | 0x80u);
            }
            return size;
        }
        /// <summary>解码一个值。</summary>
        /// <param name="input">输入缓冲。</param>
        /// <param name="count">可用字节数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>消耗的字节数；数据非法返回 0。</returns>
        static SizeType Read(const Byte* input, SizeType count, UInt64& value) noexcept
        {
            value = 0;
            if (input == nullptr) { return 0; }
            for (SizeType i = 0; i < count && i < 10; ++i)
            {
                const Byte byte = input[i];
                value |= static_cast<UInt64>(byte & 0x7Fu) << (i * 7);
                if ((byte & 0x80u) == 0) { return i + 1; }
            }
            value = 0;
            return 0;
        }
    };
}
#endif  // ASL_SERIALIZATION_VARINTSIZETABLE_H
