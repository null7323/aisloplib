// ASL/Formats/Bzip2Header.h
// bzip2 流头与块头
#ifndef ASL_FORMATS_BZIP2HEADER_H
#define ASL_FORMATS_BZIP2HEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>bzip2 流信息。</summary>
    struct Bzip2Header
    {
        /// <summary>是否合法。</summary>
        bool Valid = false;
        /// <summary>块大小级别（1-9，对应 100KB-900KB）。</summary>
        UInt8 BlockSizeLevel = 0;
        /// <summary>流结束标记是否存在（0x177245385090）。</summary>
        bool HasEndMarker = false;
        /// <summary>块魔数是否匹配（0x314159265359）。</summary>
        bool HasBlockMagic = false;
    };

    /// <summary>bzip2 头解析器。</summary>
    class Bzip2HeaderCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Bzip2HeaderCodec() = delete;
        /// <summary>解析流头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="header">输出信息。</param>
        /// <returns>流头合法返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, Bzip2Header& header) noexcept
        {
            header = Bzip2Header();
            if (data == nullptr || count < 4) { return false; }
            if (!(data[0] == 'B' && data[1] == 'Z' && data[2] == 'h')) { return false; }
            if (data[3] < '1' || data[3] > '9') { return false; }
            header.Valid = true;
            header.BlockSizeLevel = static_cast<UInt8>(data[3] - '0');
            if (count >= 10)
            {
                header.HasBlockMagic = Read48(data + 4) == 0x314159265359ull;
            }
            if (count >= 10)
            {
                const UInt64 tail = Read48(data + 4);
                header.HasEndMarker = tail == 0x177245385090ull;
            }
            return true;
        }
        /// <summary>块大小级别对应的解压缓冲下限（字节）。</summary>
        /// <param name="level">级别 1-9。</param>
        /// <returns>字节数；非法返回 0。</returns>
        [[nodiscard]] static UInt32 BlockSizeBytes(UInt8 level) noexcept
        {
            if (level < 1 || level > 9) { return 0; }
            return static_cast<UInt32>(level) * 100000u;
        }
    private:
        /// <summary>读 48 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt64 Read48(const Byte* source) noexcept
        {
            UInt64 value = 0;
            for (int i = 0; i < 6; ++i) { value = (value << 8) | source[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_BZIP2HEADER_H
