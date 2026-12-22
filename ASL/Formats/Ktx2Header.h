// ASL/Formats/Ktx2Header.h
// KTX2 纹理容器头部
#ifndef ASL_FORMATS_KTX2HEADER_H
#define ASL_FORMATS_KTX2HEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>KTX2 头部字段。</summary>
    struct Ktx2HeaderInfo
    {
        /// <summary>Vulkan 格式枚举；0 表示 Basis 超压缩。</summary>
        UInt32 VkFormat = 0;
        /// <summary>单像素类型字节数。</summary>
        UInt32 TypeSize = 1;
        /// <summary>像素宽度。</summary>
        UInt32 Width = 0;
        /// <summary>像素高度。</summary>
        UInt32 Height = 0;
        /// <summary>像素深度；0 或 1 表示无深度。</summary>
        UInt32 Depth = 0;
        /// <summary>Mip 层级数。</summary>
        UInt32 LevelCount = 1;
    };

    /// <summary>KTX2 头部解析器。</summary>
    /// <remarks>
    /// 12 字节标识为 0xAB 'K' 'T' 'X' ' ' '2' '0' 0xBB CR LF 0x1A LF，随后是小端
    /// 32 位字段：vkFormat(12)、typeSize(16)、宽(20)、高(24)、深(28)、层数(32)、
    /// 面数(36)、层级数(40)。本类只读到层级数，因此要求至少 48 字节。
    /// </remarks>
    class Ktx2Header final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ktx2Header() = delete;

        /// <summary>解析 KTX2 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>标识匹配且长度足够返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, Ktx2HeaderInfo& info) noexcept
        {
            info = Ktx2HeaderInfo();
            if (length < 48 || !HasIdentifier(data, length)) { return false; }
            info.VkFormat = Read32(data + 12);
            info.TypeSize = Read32(data + 16);
            info.Width = Read32(data + 20);
            info.Height = Read32(data + 24);
            info.Depth = Read32(data + 28);
            info.LevelCount = Read32(data + 40);
            return true;
        }

        /// <summary>判断缓冲是否以 KTX2 标识开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>12 字节标识全部匹配返回 true。</returns>
        [[nodiscard]] static bool HasIdentifier(const Byte* data, SizeType length) noexcept
        {
            static constexpr Byte signature[12] = {
                0xAB, 'K', 'T', 'X', ' ', '2', '0', 0xBB, 0x0D, 0x0A, 0x1A, 0x0A
            };
            if (data == nullptr || length < 12) { return false; }
            for (SizeType index = 0; index < 12; ++index)
            {
                if (data[index] != signature[index]) { return false; }
            }
            return true;
        }

        /// <summary>判断是否为超压缩（Basis Universal）纹理。</summary>
        /// <param name="info">头部字段。</param>
        /// <returns>vkFormat 为 0 返回 true。</returns>
        [[nodiscard]] static bool IsSupercompressed(const Ktx2HeaderInfo& info) noexcept
        {
            return info.VkFormat == 0;
        }

    private:
        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8)
                 | (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_KTX2HEADER_H
