// ASL/Formats/CabHeader.h
// Microsoft CAB 头
#ifndef ASL_FORMATS_CABHEADER_H
#define ASL_FORMATS_CABHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>CAB 头信息。</summary>
    struct CabHeader
    {
        /// <summary>签名是否正确（MSCF）。</summary>
        bool HasSignature = false;
        /// <summary>整个 CAB 的字节数。</summary>
        UInt32 CabinetSize = 0;
        /// <summary>第一个文件块偏移。</summary>
        UInt32 FilesOffset = 0;
        /// <summary>格式次版本。</summary>
        UInt8 MinorVersion = 0;
        /// <summary>格式主版本。</summary>
        UInt8 MajorVersion = 0;
        /// <summary>文件夹（压缩流）数量。</summary>
        UInt16 FolderCount = 0;
        /// <summary>文件数量。</summary>
        UInt16 FileCount = 0;
        /// <summary>标志位。</summary>
        UInt16 Flags = 0;
    };

    /// <summary>CAB 头解析器。</summary>
    class CabHeaderCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CabHeaderCodec() = delete;
        /// <summary>固定头长度（36 字节）。</summary>
        static constexpr SizeType HeaderSize = 36;
        /// <summary>解析 CAB 头。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="header">输出信息。</param>
        /// <returns>签名匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, CabHeader& header) noexcept
        {
            header = CabHeader();
            if (data == nullptr || count < HeaderSize) { return false; }
            if (!(data[0] == 'M' && data[1] == 'S' && data[2] == 'C' && data[3] == 'F')) { return false; }
            header.HasSignature = true;
            header.CabinetSize = Read32(data + 8);
            header.FilesOffset = Read32(data + 16);
            header.MinorVersion = data[24];
            header.MajorVersion = data[25];
            header.FolderCount = Read16(data + 26);
            header.FileCount = Read16(data + 28);
            header.Flags = Read16(data + 30);
            if (header.CabinetSize < HeaderSize) { return false; }
            return true;
        }
        /// <summary>是否带保留字（标志位 0x0004）。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>带保留字返回 true。</returns>
        [[nodiscard]] static bool HasReserve(const CabHeader& header) noexcept
        {
            return (header.Flags & 0x0004u) != 0;
        }
        /// <summary>计算文件夹表起始偏移（含可选保留区）。</summary>
        /// <param name="header">头信息。</param>
        /// <param name="data">头数据（用于读取保留区长度）。</param>
        /// <returns>偏移。</returns>
        [[nodiscard]] static SizeType FolderTableOffset(const CabHeader& header,
                                                        const Byte* data) noexcept
        {
            SizeType offset = HeaderSize;
            if (HasReserve(header) && data != nullptr)
            {
                offset += Read16(data + 32);
                offset += Read16(data + 34);
            }
            return offset;
        }
    private:
        /// <summary>读 16 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt16 Read16(const Byte* source) noexcept
        {
            return static_cast<UInt16>(source[0] | (source[1] << 8));
        }
        /// <summary>读 32 位小端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_CABHEADER_H
