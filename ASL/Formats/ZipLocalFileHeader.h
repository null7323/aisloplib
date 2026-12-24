// ASL/Formats/ZipLocalFileHeader.h
// ZIP 本地文件头解析
#ifndef ASL_FORMATS_ZIPLOCALFILEHEADER_H
#define ASL_FORMATS_ZIPLOCALFILEHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ZIP 本地文件头解析内核。</summary>
    class ZipLocalFileHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZipLocalFileHeader() = delete;
        /// <summary>返回本地文件头签名。</summary>
        /// <returns>签名 0x04034B50。</returns>
        [[nodiscard]] static UInt32 Magic() noexcept
        {
            return 0x04034B50u;
        }
        /// <summary>校验签名与最小长度。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 30) { return false; }
            const UInt32 sig = static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                               (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
            return sig == Magic();
        }
        /// <summary>解析标志、压缩方法、大小与文件名。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="flags">输出通用标志。</param>
        /// <param name="method">输出压缩方法。</param>
        /// <param name="compressedSize">输出压缩大小。</param>
        /// <param name="uncompressedSize">输出原始大小。</param>
        /// <param name="name">输出文件名视图。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, UInt16& flags, UInt16& method, UInt32& compressedSize, UInt32& uncompressedSize, StringView& name) noexcept
        {
            if (!IsValid(data, length)) { return false; }
            auto le16 = [data](SizeType p) -> UInt16 {
                return static_cast<UInt16>(data[p] | (static_cast<UInt16>(data[p + 1]) << 8));
            };
            auto le32 = [data](SizeType p) -> UInt32 {
                return static_cast<UInt32>(data[p]) | (static_cast<UInt32>(data[p + 1]) << 8) |
                       (static_cast<UInt32>(data[p + 2]) << 16) | (static_cast<UInt32>(data[p + 3]) << 24);
            };
            flags = le16(6); method = le16(8);
            compressedSize = le32(18); uncompressedSize = le32(22);
            const UInt16 nameLen = le16(26);
            const UInt16 extraLen = le16(28);
            if (30ull + nameLen + extraLen > length) { return false; }
            name = StringView(reinterpret_cast<const char*>(data + 30), nameLen);
            return true;
        }
    };
}
#endif  // ASL_FORMATS_ZIPLOCALFILEHEADER_H
