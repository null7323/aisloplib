// ASL/Formats/LzmaAlone.h
// LZMA 独立格式头
#ifndef ASL_FORMATS_LZMAALONE_H
#define ASL_FORMATS_LZMAALONE_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>LZMA 独立格式头信息。</summary>
    struct LzmaAloneHeader
    {
        /// <summary>字面量上下文位数（lc）。</summary>
        UInt32 LiteralContextBits = 0;
        /// <summary>字面量位置位数（lp）。</summary>
        UInt32 LiteralPositionBits = 0;
        /// <summary>位置位数（pb）。</summary>
        UInt32 PositionBits = 0;
        /// <summary>字典大小（字节）。</summary>
        UInt32 DictionarySize = 0;
        /// <summary>解压后大小（0xFFFFFFFFFFFFFFFF 表示未知）。</summary>
        UInt64 UncompressedSize = 0;
        /// <summary>头长度（固定 13 字节）。</summary>
        SizeType HeaderSize = 13;
    };

    /// <summary>LZMA 独立格式头解析器。</summary>
    class LzmaAlone final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LzmaAlone() = delete;
        /// <summary>解析 13 字节头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="header">输出信息。</param>
        /// <returns>头合法返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, LzmaAloneHeader& header) noexcept
        {
            header = LzmaAloneHeader();
            if (data == nullptr || count < 13) { return false; }
            const Byte properties = data[0];
            if (properties >= 225) { return false; }
            header.LiteralContextBits = properties % 9;
            const UInt32 remainder = properties / 9;
            header.LiteralPositionBits = remainder % 5;
            header.PositionBits = remainder / 5;
            header.DictionarySize = static_cast<UInt32>(data[1]) | (static_cast<UInt32>(data[2]) << 8)
                | (static_cast<UInt32>(data[3]) << 16) | (static_cast<UInt32>(data[4]) << 24);
            UInt64 size = 0;
            for (int i = 12; i >= 5; --i) { size = (size << 8) | data[i]; }
            header.UncompressedSize = size;
            return true;
        }
        /// <summary>解压大小是否已知。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>已知返回 true。</returns>
        [[nodiscard]] static bool HasKnownSize(const LzmaAloneHeader& header) noexcept
        {
            return header.UncompressedSize != ~static_cast<UInt64>(0);
        }
        /// <summary>估算解码器内存需求（字典 + 若干表）。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static UInt64 MemoryRequirement(const LzmaAloneHeader& header) noexcept
        {
            return static_cast<UInt64>(header.DictionarySize) * 11ull / 2ull + (1ull << 20);
        }
    };
}
#endif  // ASL_FORMATS_LZMAALONE_H
