// ASL/Formats/MatroskaVint.h
// EBML 变长整数
#ifndef ASL_FORMATS_MATROSKAVINT_H
#define ASL_FORMATS_MATROSKAVINT_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>EBML 变长整数（vint）。</summary>
    struct EbmlVint
    {
        /// <summary>解析出的值（已去掉长度标记位）。</summary>
        UInt64 Value = 0;
        /// <summary>编码长度（1-8）。</summary>
        UInt8 Length = 0;
        /// <summary>是否为"未知长度"（全 1）。</summary>
        bool Unknown = false;
    };

    /// <summary>EBML vint 解析器。</summary>
    class MatroskaVint final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatroskaVint() = delete;
        /// <summary>解析 vint。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="vint">输出结果。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, EbmlVint& vint) noexcept
        {
            vint = EbmlVint();
            if (data == nullptr || count == 0) { return false; }
            UInt8 length = 0;
            Byte mask = 0x80u;
            while (length < 8 && (data[0] & mask) == 0)
            {
                mask = static_cast<Byte>(mask >> 1);
                ++length;
            }
            if (length >= 8) { return false; }
            ++length;
            if (length > count) { return false; }
            UInt64 value = static_cast<UInt64>(data[0] & (mask - 1));
            bool allOnes = (data[0] & (mask - 1)) == (mask - 1);
            for (UInt8 index = 1; index < length; ++index)
            {
                value = (value << 8) | data[index];
                if (data[index] != 0xFFu) { allOnes = false; }
            }
            vint.Value = value;
            vint.Length = length;
            vint.Unknown = allOnes;
            return true;
        }
        /// <summary>按 vint 长度写出编码（用于回写）。</summary>
        /// <param name="value">值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数；容量不足或值过大返回 0。</returns>
        static SizeType Write(UInt64 value, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr) { return 0; }
            UInt8 length = 1;
            while (length <= 8 && (value >> (7 * length)) != 0) { ++length; }
            if (length > 8 || capacity < length) { return 0; }
            for (UInt8 index = 0; index < length; ++index)
            {
                const UInt8 shift = static_cast<UInt8>((length - 1 - index) * 8);
                output[index] = static_cast<Byte>((value >> shift) & 0xFFu);
            }
            output[0] = static_cast<Byte>(output[0] | (0x80u >> (length - 1)));
            return length;
        }
    };
}
#endif  // ASL_FORMATS_MATROSKAVINT_H
