// ASL/Formats/MachOHeader.h
// Mach-O 文件头
#ifndef ASL_FORMATS_MACHOHEADER_H
#define ASL_FORMATS_MACHOHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>Mach-O 文件头摘要。</summary>
    struct MachOHeader
    {
        /// <summary>是否 64 位（magic 为 FEEDFACF）。</summary>
        bool Is64Bit = false;
        /// <summary>是否小端（magic 反序）。</summary>
        bool LittleEndian = true;
        /// <summary>CPU 类型（CPU_TYPE_*）。</summary>
        UInt32 CpuType = 0;
        /// <summary>CPU 子类型。</summary>
        UInt32 CpuSubtype = 0;
        /// <summary>文件类型（MH_OBJECT / MH_EXECUTE / MH_DYLIB ...）。</summary>
        UInt32 FileType = 0;
        /// <summary>加载命令个数。</summary>
        UInt32 CommandCount = 0;
        /// <summary>加载命令区总字节数。</summary>
        UInt32 CommandBytes = 0;
        /// <summary>标志位。</summary>
        UInt32 Flags = 0;
    };

    /// <summary>Mach-O 头解析器。</summary>
    /// <remarks>
    /// 四种魔数分别对应 32/64 位与两种字节序：0xFEEDFACE 与 0xFEEDFACF 表示
    /// 文件字节序与读取方一致（小端平台即小端文件），0xCEFAEDFE 与 0xCFFAEDFE
    /// 是反序写法。识别出字长后按对应偏移读取后续字段。
    /// </remarks>
    class MachOHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MachOHeaderParser() = delete;
        /// <summary>解析 Mach-O 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, MachOHeader& header)
        {
            if (data == nullptr || length < 28) { return false; }
            const UInt32 magic = ReadUInt32(data, false);
            MachOHeader result;
            if (magic == 0xFEEDFACEu) { result.Is64Bit = false; result.LittleEndian = true; }
            else if (magic == 0xFEEDFACFu) { result.Is64Bit = true; result.LittleEndian = true; }
            else if (magic == 0xCEFAEDFEu) { result.Is64Bit = false; result.LittleEndian = false; }
            else if (magic == 0xCFFAEDFEu) { result.Is64Bit = true; result.LittleEndian = false; }
            else { return false; }
            const bool bigEndian = !result.LittleEndian;
            result.CpuType = ReadUInt32(data + 4, bigEndian);
            result.CpuSubtype = ReadUInt32(data + 8, bigEndian);
            result.FileType = ReadUInt32(data + 12, bigEndian);
            result.CommandCount = ReadUInt32(data + 16, bigEndian);
            result.CommandBytes = ReadUInt32(data + 20, bigEndian);
            result.Flags = ReadUInt32(data + 24, bigEndian);
            header = std::move(result);
            return true;
        }
        /// <summary>判断是否为可执行文件。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>MH_EXECUTE(2) 返回 true。</returns>
        [[nodiscard]] static bool IsExecutable(const MachOHeader& header) noexcept
        {
            return header.FileType == 2;
        }
    private:
        /// <summary>按位数读取 32 位整数。</summary>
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
    };
}
#endif  // ASL_FORMATS_MACHOHEADER_H
