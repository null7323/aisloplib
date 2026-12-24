// ASL/Formats/Iso9660Pvd.h
// ISO 9660 主卷描述符解析
#ifndef ASL_FORMATS_ISO9660PVD_H
#define ASL_FORMATS_ISO9660PVD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ISO 9660 主卷描述符解析工具。</summary>
    class Iso9660Pvd final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Iso9660Pvd() = delete;
        /// <summary>ISO 9660 主卷描述符信息。</summary>
        struct Info
        {
            /// <summary>描述符类型（1 为主卷）。</summary>
            UInt8 Type = 0;
            /// <summary>描述符版本。</summary>
            UInt8 Version = 0;
            /// <summary>卷空间逻辑块数。</summary>
            UInt32 VolumeSpaceSize = 0;
            /// <summary>逻辑块字节数。</summary>
            UInt16 LogicalBlockSize = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回扇区大小。</summary>
        /// <returns>2048 字节。</returns>
        [[nodiscard]] static SizeType SectorSize() noexcept { return 2048; }
        /// <summary>判断数据是否为 ISO 9660 主卷描述符。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 2048) { return false; }
            return data[0] == 1 && data[1] == 'C' && data[2] == 'D' && data[3] == '0' &&
                   data[4] == '0' && data[5] == '1' && data[6] == 1;
        }
        /// <summary>解析主卷描述符关键字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Type = data[0];
            info.Version = data[6];
            info.VolumeSpaceSize = Read32LE(data + 80);
            info.LogicalBlockSize = static_cast<UInt16>(data[128] | (data[129] << 8));
            info.Valid = true;
            return true;
        }
        /// <summary>提取偏移 40 处的 32 字节卷标识（去除尾部空格）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>卷标识长度；数据非法返回 0。</returns>
        static SizeType ExtractVolumeId(const UInt8* data, SizeType length, String& output)
        {
            output.Clear();
            output.Reserve(length);
            if (!IsValid(data, length)) { return 0; }
            SizeType end = 32;
            while (end > 0 && data[40 + end - 1] == ' ') { --end; }
            for (SizeType i = 0; i < end; ++i) { output.PushBack(static_cast<char>(data[40 + i])); }
            return output.Length();
        }
    private:
        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32LE(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_ISO9660PVD_H
