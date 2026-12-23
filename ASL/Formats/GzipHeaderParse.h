// ASL/Formats/GzipHeaderParse.h
// Gzip 头解析
#ifndef ASL_FORMATS_GZIPHEADERPARSE_H
#define ASL_FORMATS_GZIPHEADERPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Gzip 头解析工具。</summary>
    class GzipHeaderParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GzipHeaderParse() = delete;
        /// <summary>Gzip 头信息。</summary>
        struct Info
        {
            /// <summary>标志字节。</summary>
            UInt8 Flags = 0;
            /// <summary>修改时间（Unix 秒）。</summary>
            UInt32 ModificationTime = 0;
            /// <summary>额外标志。</summary>
            UInt8 ExtraFlags = 0;
            /// <summary>操作系统代码。</summary>
            UInt8 OperatingSystem = 0;
            /// <summary>文本标志。</summary>
            bool IsText = false;
            /// <summary>额外字段标志。</summary>
            bool HasExtra = false;
            /// <summary>文件名标志。</summary>
            bool HasName = false;
            /// <summary>注释标志。</summary>
            bool HasComment = false;
            /// <summary>头校验标志。</summary>
            bool HasHeaderCrc = false;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>判断数据是否为 Gzip 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 10) { return false; }
            return data[0] == 0x1F && data[1] == 0x8B && data[2] == 8 && (data[3] & 0xE0u) == 0;
        }
        /// <summary>解析 Gzip 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Flags = data[3];
            info.ModificationTime = static_cast<UInt32>(data[4]) |
                (static_cast<UInt32>(data[5]) << 8) | (static_cast<UInt32>(data[6]) << 16) |
                (static_cast<UInt32>(data[7]) << 24);
            info.ExtraFlags = data[8];
            info.OperatingSystem = data[9];
            info.IsText = (data[3] & 0x01u) != 0;
            info.HasHeaderCrc = (data[3] & 0x02u) != 0;
            info.HasExtra = (data[3] & 0x04u) != 0;
            info.HasName = (data[3] & 0x08u) != 0;
            info.HasComment = (data[3] & 0x10u) != 0;
            info.Valid = true;
            return true;
        }
        /// <summary>返回操作系统代码名称。</summary>
        /// <param name="os">操作系统代码。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView OperatingSystemName(UInt8 os) noexcept
        {
            switch (os)
            {
            case 0: return StringView("FAT");
            case 3: return StringView("Unix");
            case 7: return StringView("Macintosh");
            case 11: return StringView("NTFS");
            case 255: return StringView("Unknown");
            default: return StringView("Other");
            }
        }
    };
}
#endif  // ASL_FORMATS_GZIPHEADERPARSE_H
