// ASL/Formats/Jffs2Node.h
// JFFS2 节点头解析
#ifndef ASL_FORMATS_JFFS2NODE_H
#define ASL_FORMATS_JFFS2NODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JFFS2 节点头解析工具。</summary>
    class Jffs2Node final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Jffs2Node() = delete;
        /// <summary>JFFS2 节点头信息。</summary>
        struct Info
        {
            /// <summary>魔数（应为 0x1985）。</summary>
            UInt16 Magic = 0;
            /// <summary>节点类型码。</summary>
            UInt16 NodeType = 0;
            /// <summary>节点总长度。</summary>
            UInt32 TotalLength = 0;
            /// <summary>头校验和。</summary>
            UInt32 HeaderCrc = 0;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回魔数常量。</summary>
        /// <returns>魔数 0x1985。</returns>
        [[nodiscard]] static UInt16 Magic() noexcept { return 0x1985u; }
        /// <summary>判断数据是否为 JFFS2 节点头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 12) { return false; }
            return static_cast<UInt16>((data[0] << 8) | data[1]) == Magic();
        }
        /// <summary>解析节点头。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Magic = Magic();
            info.NodeType = Read16BE(data + 2);
            info.TotalLength = Read32BE(data + 4);
            info.HeaderCrc = Read32BE(data + 8);
            info.Valid = true;
            return true;
        }
        /// <summary>返回节点类型名称。</summary>
        /// <param name="nodeType">节点类型码。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView NodeTypeName(UInt16 nodeType) noexcept
        {
            switch (nodeType)
            {
            case 0xE001: return StringView("Dirent");
            case 0xE002: return StringView("Inode");
            case 0xE003: return StringView("CleanMarker");
            default: return StringView("Unknown");
            }
        }
    private:
        /// <summary>读取大端 16 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt16 Read16BE(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((data[0] << 8) | data[1]);
        }
        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32BE(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_JFFS2NODE_H
