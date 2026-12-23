// ASL/Formats/CramfsSuperblock.h
// CramFS 超级块解析
#ifndef ASL_FORMATS_CRAMFSSUPERBLOCK_H
#define ASL_FORMATS_CRAMFSSUPERBLOCK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CramFS 超级块解析工具。</summary>
    class CramfsSuperblock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CramfsSuperblock() = delete;
        /// <summary>CramFS 超级块信息。</summary>
        struct Info
        {
            /// <summary>魔数。</summary>
            UInt32 Magic = 0;
            /// <summary>镜像字节数。</summary>
            UInt32 ImageSize = 0;
            /// <summary>标志位。</summary>
            UInt32 Flags = 0;
            /// <summary>是否含标准签名文本。</summary>
            bool HasSignature = false;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回魔数常量。</summary>
        /// <returns>魔数 0x28CD3D45。</returns>
        [[nodiscard]] static UInt32 Magic() noexcept { return 0x28CD3D45u; }
        /// <summary>判断数据是否为 CramFS 超级块。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 32) { return false; }
            const UInt32 magic = static_cast<UInt32>(data[0]) |
                (static_cast<UInt32>(data[1]) << 8) | (static_cast<UInt32>(data[2]) << 16) |
                (static_cast<UInt32>(data[3]) << 24);
            return magic == Magic();
        }
        /// <summary>解析超级块。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Magic = Magic();
            info.ImageSize = Read32LE(data + 4);
            info.Flags = Read32LE(data + 8);
            info.HasSignature = HasSignature(data, length);
            info.Valid = true;
            return true;
        }
        /// <summary>判断偏移 16 处是否为标准签名字符串。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>签名一致返回 true。</returns>
        [[nodiscard]] static bool HasSignature(const UInt8* data, SizeType length) noexcept
        {
            static const char signature[] = "Compressed ROMFS";
            if (data == nullptr || length < 32) { return false; }
            for (SizeType i = 0; i < 16; ++i)
            {
                if (data[16 + i] != static_cast<UInt8>(signature[i])) { return false; }
            }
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
#endif  // ASL_FORMATS_CRAMFSSUPERBLOCK_H
