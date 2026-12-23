// ASL/Serialization/VarintKernels.h
// LEB128 变长整数编解码内核
#ifndef ASL_SERIALIZATION_VARINTKERNELS_H
#define ASL_SERIALIZATION_VARINTKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>LEB128 变长整数编解码内核工具。</summary>
    class VarintKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintKernels() = delete;
        /// <summary>计算 32 位无符号整数 LEB128 编码长度。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节数（1-5）。</returns>
        [[nodiscard]] static SizeType EncodedSize32(UInt32 value) noexcept
        {
            SizeType size = 1;
            while (value >= 0x80u) { value >>= 7; ++size; }
            return size;
        }
        /// <summary>编码 32 位无符号整数为 LEB128。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType Encode32(UInt32 value, UInt8* output, SizeType capacity) noexcept
        {
            const SizeType needed = EncodedSize32(value);
            if (output == nullptr || capacity < needed) { return 0; }
            SizeType written = 0;
            do
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7Fu);
                value >>= 7;
                if (value != 0) { byte = static_cast<UInt8>(byte | 0x80u); }
                output[written++] = byte;
            } while (value != 0);
            return written;
        }
        /// <summary>解码 32 位无符号 LEB128。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="value">输出值。</param>
        /// <param name="consumed">输出消耗字节数。</param>
        /// <returns>编码完整合法返回 true。</returns>
        [[nodiscard]] static bool Decode32(const UInt8* data, SizeType length,
                                           UInt32& value, SizeType& consumed) noexcept
        {
            value = 0;
            consumed = 0;
            if (data == nullptr) { return false; }
            for (SizeType i = 0; i < length && i < 5; ++i)
            {
                const UInt8 byte = data[i];
                if (i == 4 && (byte & 0xF0u) != 0) { return false; }
                value |= static_cast<UInt32>(byte & 0x7Fu) << (7u * i);
                consumed = i + 1;
                if ((byte & 0x80u) == 0) { return true; }
            }
            return false;
        }
        /// <summary>计算 64 位无符号整数 LEB128 编码长度。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节数（1-10）。</returns>
        [[nodiscard]] static SizeType EncodedSize64(UInt64 value) noexcept
        {
            SizeType size = 1;
            while (value >= 0x80ull) { value >>= 7; ++size; }
            return size;
        }
        /// <summary>编码 64 位无符号整数为 LEB128。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType Encode64(UInt64 value, UInt8* output, SizeType capacity) noexcept
        {
            const SizeType needed = EncodedSize64(value);
            if (output == nullptr || capacity < needed) { return 0; }
            SizeType written = 0;
            do
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7Full);
                value >>= 7;
                if (value != 0) { byte = static_cast<UInt8>(byte | 0x80u); }
                output[written++] = byte;
            } while (value != 0);
            return written;
        }
        /// <summary>解码 64 位无符号 LEB128。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="value">输出值。</param>
        /// <param name="consumed">输出消耗字节数。</param>
        /// <returns>编码完整合法返回 true。</returns>
        [[nodiscard]] static bool Decode64(const UInt8* data, SizeType length,
                                           UInt64& value, SizeType& consumed) noexcept
        {
            value = 0;
            consumed = 0;
            if (data == nullptr) { return false; }
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                if (i == 9 && byte > 1u) { return false; }
                value |= static_cast<UInt64>(byte & 0x7Fu) << (7u * i);
                consumed = i + 1;
                if ((byte & 0x80u) == 0) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_SERIALIZATION_VARINTKERNELS_H
