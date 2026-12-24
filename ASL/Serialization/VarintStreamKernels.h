// ASL/Serialization/VarintStreamKernels.h
// LEB128 可变长整数流式内核
#ifndef ASL_SERIALIZATION_VARINTSTREAMKERNELS_H
#define ASL_SERIALIZATION_VARINTSTREAMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>LEB128 可变长整数流式内核内核。</summary>
    class VarintStreamKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintStreamKernels() = delete;
        /// <summary>计算 LEB128 编码字节数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType EncodedSize(UInt64 value) noexcept
        {
            SizeType size = 1;
            while (value >= 0x80ull) { value >>= 7; ++size; }
            return size;
        }
        /// <summary>将无符号整数编码为 LEB128。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出字节数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入字节数，容量不足返回 0。</returns>
        static SizeType Encode(UInt64 value, UInt8* output, SizeType capacity) noexcept
        {
            const SizeType need = EncodedSize(value);
            if (capacity < need) { return 0; }
            SizeType written = 0;
            while (value >= 0x80ull)
            {
                output[written++] = static_cast<UInt8>((value & 0x7Full) | 0x80ull);
                value >>= 7;
            }
            output[written++] = static_cast<UInt8>(value);
            return written;
        }
        /// <summary>解码 LEB128 整数。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>消耗字节数，非法或截断返回 0。</returns>
        static SizeType Decode(const UInt8* data, SizeType length, UInt64& value) noexcept
        {
            value = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                if (i == 9 && (byte & 0xFEu) != 0u) { return 0; }
                value |= static_cast<UInt64>(byte & 0x7Fu) << (7 * i);
                if ((byte & 0x80u) == 0u) { return i + 1; }
            }
            return 0;
        }
    };
}
#endif  // ASL_SERIALIZATION_VARINTSTREAMKERNELS_H
