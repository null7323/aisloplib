// ASL/Formats/WimHeader.h
// WIM 文件头解析
#ifndef ASL_FORMATS_WIMHEADER_H
#define ASL_FORMATS_WIMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>WIM 文件头解析工具。</summary>
    class WimHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WimHeader() = delete;
        /// <summary>WIM 头信息。</summary>
        struct Info
        {
            /// <summary>头长度（应为 208）。</summary>
            UInt32 HeaderSize = 0;
            /// <summary>格式版本。</summary>
            UInt32 Version = 0;
            /// <summary>标志位。</summary>
            UInt32 Flags = 0;
            /// <summary>映像数量。</summary>
            UInt32 ImageCount = 0;
            /// <summary>分卷编号。</summary>
            UInt16 PartNumber = 0;
            /// <summary>总分卷数。</summary>
            UInt16 TotalParts = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回 WIM 头固定长度。</summary>
        /// <returns>208 字节。</returns>
        [[nodiscard]] static SizeType HeaderSize() noexcept { return 208; }
        /// <summary>判断数据是否以 WIM 签名开头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 48) { return false; }
            static const UInt8 signature[8] = {'M','S','W','I','M',0,0,0};
            for (SizeType i = 0; i < 8; ++i) { if (data[i] != signature[i]) { return false; } }
            return true;
        }
        /// <summary>解析 WIM 头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.HeaderSize = Read32LE(data + 8);
            info.Version = Read32LE(data + 12);
            info.Flags = Read32LE(data + 16);
            info.PartNumber = static_cast<UInt16>(data[40] | (data[41] << 8));
            info.TotalParts = static_cast<UInt16>(data[42] | (data[43] << 8));
            info.ImageCount = Read32LE(data + 44);
            info.Valid = true;
            return true;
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
#endif  // ASL_FORMATS_WIMHEADER_H
