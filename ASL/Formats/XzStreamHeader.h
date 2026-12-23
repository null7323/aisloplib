// ASL/Formats/XzStreamHeader.h
// XZ 流头解析
#ifndef ASL_FORMATS_XZSTREAMHEADER_H
#define ASL_FORMATS_XZSTREAMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>XZ 流头解析工具。</summary>
    class XzStreamHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XzStreamHeader() = delete;
        /// <summary>XZ 流头信息。</summary>
        struct Info
        {
            /// <summary>流标志第一个字节。</summary>
            UInt8 FlagByte0 = 0;
            /// <summary>校验类型字节。</summary>
            UInt8 CheckType = 0;
            /// <summary>CRC32 字段值。</summary>
            UInt32 HeaderCrc = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回流头长度。</summary>
        /// <returns>固定 12 字节。</returns>
        [[nodiscard]] static SizeType HeaderSize() noexcept { return 12; }
        /// <summary>判断数据是否为 XZ 流头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 12) { return false; }
            static const UInt8 magic[6] = {0xFD, 0x37, 0x7A, 0x58, 0x5A, 0x00};
            for (SizeType i = 0; i < 6; ++i) { if (data[i] != magic[i]) { return false; } }
            return data[6] == 0 && CheckName(data[7]) != StringView("Unknown");
        }
        /// <summary>解析 XZ 流头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.FlagByte0 = data[6];
            info.CheckType = data[7];
            info.HeaderCrc = static_cast<UInt32>(data[8]) |
                (static_cast<UInt32>(data[9]) << 8) | (static_cast<UInt32>(data[10]) << 16) |
                (static_cast<UInt32>(data[11]) << 24);
            info.Valid = true;
            return true;
        }
        /// <summary>返回校验类型名称。</summary>
        /// <param name="checkType">类型字节。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView CheckName(UInt8 checkType) noexcept
        {
            switch (checkType)
            {
            case 0: return StringView("None");
            case 1: return StringView("CRC32");
            case 4: return StringView("CRC64");
            case 10: return StringView("SHA256");
            default: return StringView("Unknown");
            }
        }
    };
}
#endif  // ASL_FORMATS_XZSTREAMHEADER_H
