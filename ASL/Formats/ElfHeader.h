// ASL/Formats/ElfHeader.h
// ELF 文件头
#ifndef ASL_FORMATS_ELFHEADER_H
#define ASL_FORMATS_ELFHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ELF 文件头摘要。</summary>
    struct ElfHeader
    {
        /// <summary>是否 64 位（e_ident[4] == 2）。</summary>
        bool Is64Bit = false;
        /// <summary>是否大端（e_ident[5] == 2）。</summary>
        bool BigEndian = false;
        /// <summary>目标操作系统 ABI（e_ident[7]）。</summary>
        UInt8 OsAbi = 0;
        /// <summary>文件类型（ET_REL / ET_EXEC / ET_DYN / ET_CORE）。</summary>
        UInt16 Type = 0;
        /// <summary>目标机器（EM_*）。</summary>
        UInt16 Machine = 0;
        /// <summary>入口地址。</summary>
        UInt64 Entry = 0;
        /// <summary>程序头个数。</summary>
        UInt32 ProgramHeaderCount = 0;
        /// <summary>节头个数。</summary>
        UInt32 SectionHeaderCount = 0;
    };

    /// <summary>ELF 头解析器。</summary>
    /// <remarks>
    /// 头部长 52 字节（32 位）或 64 字节（64 位），各字段偏移不同；
    /// 这里先由 e_ident 判定字长与字节序，再按对应布局读取，
    /// 因此同一个函数就能处理 ELF32 与 ELF64 两种可执行文件。
    /// </remarks>
    class ElfHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ElfHeaderParser() = delete;
        /// <summary>解析 ELF 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, ElfHeader& header)
        {
            if (data == nullptr || length < 52) { return false; }
            if (data[0] != 0x7F || data[1] != 'E' || data[2] != 'L' || data[3] != 'F')
            {
                return false;
            }
            ElfHeader result;
            result.Is64Bit = data[4] == 2;
            result.BigEndian = data[5] == 2;
            result.OsAbi = data[7];
            if (result.Is64Bit && length < 64) { return false; }
            result.Type = ReadUInt16(data + 16, result.BigEndian);
            result.Machine = ReadUInt16(data + 18, result.BigEndian);
            if (result.Is64Bit)
            {
                result.Entry = ReadUInt64(data + 24, result.BigEndian);
                result.ProgramHeaderCount = ReadUInt16(data + 56, result.BigEndian);
                result.SectionHeaderCount = ReadUInt16(data + 60, result.BigEndian);
            }
            else
            {
                result.Entry = ReadUInt32(data + 24, result.BigEndian);
                result.ProgramHeaderCount = ReadUInt16(data + 44, result.BigEndian);
                result.SectionHeaderCount = ReadUInt16(data + 48, result.BigEndian);
            }
            header = std::move(result);
            return true;
        }
        /// <summary>判断是否为可执行文件或共享库。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>ET_EXEC(2) 或 ET_DYN(3) 返回 true。</returns>
        [[nodiscard]] static bool IsExecutable(const ElfHeader& header) noexcept
        {
            return header.Type == 2 || header.Type == 3;
        }
    private:
        /// <summary>读取 16 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="bigEndian">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* data, bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
            }
            return static_cast<UInt16>((static_cast<UInt16>(data[1]) << 8) | data[0]);
        }
        /// <summary>读取 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="bigEndian">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data, bool bigEndian) noexcept
        {
            UInt32 value = 0;
            for (SizeType index = 0; index < 4; ++index)
            {
                const SizeType shift = bigEndian ? (3 - index) * 8 : index * 8;
                value |= static_cast<UInt32>(data[index]) << shift;
            }
            return value;
        }
        /// <summary>读取 64 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="bigEndian">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt64 ReadUInt64(const Byte* data, bool bigEndian) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                const SizeType shift = bigEndian ? (7 - index) * 8 : index * 8;
                value |= static_cast<UInt64>(data[index]) << shift;
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_ELFHEADER_H
