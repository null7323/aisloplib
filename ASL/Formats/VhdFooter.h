// ASL/Formats/VhdFooter.h
// VHD 页脚解析
#ifndef ASL_FORMATS_VHDFOOTER_H
#define ASL_FORMATS_VHDFOOTER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>VHD 页脚解析工具。</summary>
    class VhdFooter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VhdFooter() = delete;
        /// <summary>VHD 页脚信息。</summary>
        struct Info
        {
            /// <summary>特性位。</summary>
            UInt32 Features = 0;
            /// <summary>格式版本。</summary>
            UInt32 FormatVersion = 0;
            /// <summary>原始磁盘字节数。</summary>
            UInt64 OriginalSize = 0;
            /// <summary>当前磁盘字节数。</summary>
            UInt64 CurrentSize = 0;
            /// <summary>磁盘类型码。</summary>
            UInt32 DiskType = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回页脚固定长度。</summary>
        /// <returns>512 字节。</returns>
        [[nodiscard]] static SizeType FooterSize() noexcept { return 512; }
        /// <summary>判断数据是否为 VHD 页脚。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 64) { return false; }
            static const char cookie[] = "conectix";
            for (SizeType i = 0; i < 8; ++i)
            {
                if (data[i] != static_cast<UInt8>(cookie[i])) { return false; }
            }
            return true;
        }
        /// <summary>解析 VHD 页脚关键字段。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Features = Read32BE(data + 8);
            info.FormatVersion = Read32BE(data + 12);
            info.OriginalSize = Read64BE(data + 40);
            info.CurrentSize = Read64BE(data + 48);
            info.DiskType = Read32BE(data + 60);
            info.Valid = true;
            return true;
        }
        /// <summary>返回磁盘类型名称。</summary>
        /// <param name="diskType">类型码。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView DiskTypeName(UInt32 diskType) noexcept
        {
            switch (diskType)
            {
            case 2: return StringView("Fixed");
            case 3: return StringView("Dynamic");
            case 4: return StringView("Differencing");
            default: return StringView("Unknown");
            }
        }
    private:
        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32BE(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
        /// <summary>读取大端 64 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt64 Read64BE(const UInt8* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType i = 0; i < 8; ++i) { value = (value << 8) | data[i]; }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_VHDFOOTER_H
