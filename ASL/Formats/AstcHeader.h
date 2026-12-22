// ASL/Formats/AstcHeader.h
// ASTC 纹理文件头部
#ifndef ASL_FORMATS_ASTCHEADER_H
#define ASL_FORMATS_ASTCHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ASTC 头部字段。</summary>
    struct AstcHeaderInfo
    {
        /// <summary>块宽度（像素）。</summary>
        UInt32 BlockX = 0;
        /// <summary>块高度（像素）。</summary>
        UInt32 BlockY = 0;
        /// <summary>块深度（像素）；2D 纹理为 1。</summary>
        UInt32 BlockZ = 1;
        /// <summary>图像宽度。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度。</summary>
        UInt32 Height = 0;
        /// <summary>图像深度；2D 纹理为 1。</summary>
        UInt32 Depth = 1;
    };

    /// <summary>ASTC 头部解析器。</summary>
    /// <remarks>
    /// 头部固定 16 字节：4 字节魔数（小端 0x5CA1AB13，即字节 13 AB A1 5C），随后
    /// 依次是块宽、块高、块深（各 1 字节）与图像宽、高、深（各 3 字节小端）。
    /// </remarks>
    class AstcHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AstcHeader() = delete;

        /// <summary>解析 ASTC 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>魔数匹配且长度不小于 16 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AstcHeaderInfo& info) noexcept
        {
            info = AstcHeaderInfo();
            if (data == nullptr || length < 16) { return false; }
            if (data[0] != 0x13 || data[1] != 0xAB || data[2] != 0xA1 || data[3] != 0x5C) { return false; }
            info.BlockX = data[4];
            info.BlockY = data[5];
            info.BlockZ = data[6];
            info.Width = Read24(data + 7);
            info.Height = Read24(data + 10);
            info.Depth = Read24(data + 13);
            if (info.BlockX == 0 || info.BlockY == 0 || info.BlockZ == 0) { return false; }
            return true;
        }

        /// <summary>计算单个压缩块的字节数（块像素数乘 16）。</summary>
        /// <param name="info">头部字段。</param>
        /// <returns>压缩块字节数。</returns>
        [[nodiscard]] static UInt32 BlockByteCount(const AstcHeaderInfo& info) noexcept
        {
            return info.BlockX * info.BlockY * info.BlockZ * 16u;
        }

        /// <summary>计算覆盖图像所需的压缩块总数。</summary>
        /// <param name="info">头部字段。</param>
        /// <returns>块数量；宽高为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType BlockCount(const AstcHeaderInfo& info) noexcept
        {
            if (info.BlockX == 0 || info.BlockY == 0 || info.BlockZ == 0 || info.Width == 0) { return 0; }
            const SizeType columns = (info.Width + info.BlockX - 1) / info.BlockX;
            const SizeType rows = (info.Height + info.BlockY - 1) / info.BlockY;
            const SizeType slices = (info.Depth + info.BlockZ - 1) / info.BlockZ;
            return columns * rows * slices;
        }

    private:
        /// <summary>读取小端 24 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read24(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8)
                 | (static_cast<UInt32>(data[2]) << 16);
        }
    };
}
#endif  // ASL_FORMATS_ASTCHEADER_H
