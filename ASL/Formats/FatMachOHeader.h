// ASL/Formats/FatMachOHeader.h
// Mach-O Universal 胖二进制头解析
#ifndef ASL_FORMATS_FATMACHOHEADER_H
#define ASL_FORMATS_FATMACHOHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Mach-O Universal 胖二进制头解析内核。</summary>
    class FatMachOHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FatMachOHeader() = delete;
        /// <summary>返回 FAT 魔数。</summary>
        /// <returns>魔数 0xCAFEBABE。</returns>
        [[nodiscard]] static UInt32 Magic() noexcept
        {
            return 0xCAFEBABEu;
        }
        /// <summary>检查 FAT 魔数与架构表长度。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            const UInt32 magic = (static_cast<UInt32>(data[0]) << 24) |
                                 (static_cast<UInt32>(data[1]) << 16) |
                                 (static_cast<UInt32>(data[2]) << 8) | data[3];
            if (magic != Magic()) { return false; }
            const UInt32 count = (static_cast<UInt32>(data[4]) << 24) |
                                 (static_cast<UInt32>(data[5]) << 16) |
                                 (static_cast<UInt32>(data[6]) << 8) | data[7];
            return count > 0 && count <= (length - 8) / 20;
        }
        /// <summary>读取指定架构条目。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">条目序号。</param>
        /// <param name="cpuType">输出 CPU 类型。</param>
        /// <param name="offset">输出切片偏移。</param>
        /// <param name="size">输出切片大小。</param>
        /// <returns>条目存在返回 true。</returns>
        [[nodiscard]] static bool ArchAt(const UInt8* data, SizeType length, SizeType index, UInt32& cpuType, UInt32& offset, UInt32& size) noexcept
        {
            if (!IsValid(data, length)) { return false; }
            const UInt32 count = (static_cast<UInt32>(data[4]) << 24) |
                                 (static_cast<UInt32>(data[5]) << 16) |
                                 (static_cast<UInt32>(data[6]) << 8) | data[7];
            if (index >= count) { return false; }
            const SizeType p = 8 + index * 20;
            auto be32 = [data](SizeType q) -> UInt32 {
                return (static_cast<UInt32>(data[q]) << 24) |
                       (static_cast<UInt32>(data[q + 1]) << 16) |
                       (static_cast<UInt32>(data[q + 2]) << 8) | data[q + 3];
            };
            cpuType = be32(p);
            offset = be32(p + 8);
            size = be32(p + 12);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_FATMACHOHEADER_H
