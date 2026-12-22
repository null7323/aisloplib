// ASL/Formats/Iso9660.h
// ISO 9660 卷描述符
#ifndef ASL_FORMATS_ISO9660_H
#define ASL_FORMATS_ISO9660_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ISO 9660 主卷描述符摘要。</summary>
    struct Iso9660Volume
    {
        /// <summary>描述符类型（1 = 主卷，255 = 终止符）。</summary>
        UInt8 DescriptorType = 0;
        /// <summary>标准标识（CD001）。</summary>
        bool HasStandardId = false;
        /// <summary>卷标识。</summary>
        String VolumeId;
        /// <summary>总扇区数。</summary>
        UInt32 VolumeSpaceSize = 0;
        /// <summary>逻辑块大小（字节）。</summary>
        UInt32 LogicalBlockSize = 0;
        /// <summary>根目录记录所在的逻辑块号。</summary>
        UInt32 RootDirectoryBlock = 0;
        /// <summary>根目录记录长度。</summary>
        UInt32 RootDirectorySize = 0;
        /// <summary>卷集标识。</summary>
        String VolumeSetId;
    };

    /// <summary>ISO 9660 解析器。</summary>
    class Iso9660 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Iso9660() = delete;
        /// <summary>主卷描述符起始偏移（第 16 扇区）。</summary>
        static constexpr SizeType PrimaryVolumeOffset = 16 * 2048;
        /// <summary>解析主卷描述符。</summary>
        /// <param name="data">镜像数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="volume">输出摘要。</param>
        /// <returns>找到主卷描述符返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, Iso9660Volume& volume)
        {
            volume = Iso9660Volume();
            if (data == nullptr || count < PrimaryVolumeOffset + 2048) { return false; }
            const Byte* descriptor = data + PrimaryVolumeOffset;
            if (!(descriptor[1] == 'C' && descriptor[2] == 'D' && descriptor[3] == '0'
                  && descriptor[4] == '0' && descriptor[5] == '1'))
            {
                return false;
            }
            volume.HasStandardId = true;
            volume.DescriptorType = descriptor[0];
            if (volume.DescriptorType != 1 && volume.DescriptorType != 2) { return false; }
            volume.VolumeId = TrimSpaces(descriptor + 40, 32);
            volume.VolumeSpaceSize = ReadBothEndian32(descriptor + 80);
            volume.LogicalBlockSize = ReadBothEndian32(descriptor + 128);
            volume.VolumeSetId = TrimSpaces(descriptor + 190, 128);
            const Byte* root = descriptor + 156;
            volume.RootDirectoryBlock = ReadBothEndian32(root + 2);
            volume.RootDirectorySize = ReadBothEndian32(root + 10);
            return true;
        }
        /// <summary>统计总扇区数对应的字节数。</summary>
        /// <param name="volume">卷摘要。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static UInt64 TotalBytes(const Iso9660Volume& volume) noexcept
        {
            return static_cast<UInt64>(volume.VolumeSpaceSize)
                * static_cast<UInt64>(volume.LogicalBlockSize);
        }
    private:
        /// <summary>读取“双端序”32 位字段的小端部分。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBothEndian32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>去掉尾部空格与 NUL。</summary>
        /// <param name="source">源指针。</param>
        /// <param name="length">字段长度。</param>
        /// <returns>字符串。</returns>
        static String TrimSpaces(const Byte* source, SizeType length)
        {
            SizeType end = length;
            while (end > 0 && (source[end - 1] == ' ' || source[end - 1] == 0)) { --end; }
            String result;
            for (SizeType i = 0; i < end; ++i) { result.PushBack(static_cast<char>(source[i])); }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_ISO9660_H
