// ASL/Formats/PkmHeader.h
// PKM（ETC1/ETC2 纹理）头部
#ifndef ASL_FORMATS_PKMHEADER_H
#define ASL_FORMATS_PKMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PKM 头部字段。</summary>
    struct PkmHeaderInfo
    {
        /// <summary>版本号（1 表示 "PKM 10"，2 表示 "PKM 20"）。</summary>
        UInt32 Version = 0;
        /// <summary>ETC 格式编号（0=ETC1，1=ETC2 RGB，2=ETC2 RGBA，3=ETC2 RGBA8）。</summary>
        UInt16 Format = 0;
        /// <summary>图像宽度（像素）。</summary>
        UInt16 Width = 0;
        /// <summary>图像高度（像素）。</summary>
        UInt16 Height = 0;
    };

    /// <summary>PKM 头部解析器。</summary>
    /// <remarks>
    /// 前 6 字节是魔数 "PKM 10" 或 "PKM 20"，紧接着是大端 16 位的格式号、宽度、
    /// 高度，共 12 字节。ETC1 数据块的解码侧按 4x4 分块，尺寸须为 4 的倍数。
    /// </remarks>
    class PkmHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PkmHeader() = delete;

        /// <summary>解析 PKM 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>魔数匹配且长度不小于 12 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, PkmHeaderInfo& info) noexcept
        {
            info = PkmHeaderInfo();
            if (data == nullptr || length < 12) { return false; }
            if (data[0] != 'P' || data[1] != 'K' || data[2] != 'M' || data[3] != ' ') { return false; }
            if ((data[4] != '1' && data[4] != '2') || data[5] != '0') { return false; }
            info.Version = data[4] == '2' ? 2u : 1u;
            info.Format = Read16(data + 6);
            info.Width = Read16(data + 8);
            info.Height = Read16(data + 10);
            return true;
        }

        /// <summary>判断是否为 ETC1 格式。</summary>
        /// <param name="format">格式编号。</param>
        /// <returns>格式号为 0 返回 true。</returns>
        [[nodiscard]] static bool IsEtc1(UInt16 format) noexcept
        {
            return format == 0;
        }

        /// <summary>判断格式号是否属于 ETC2 家族（1~3）。</summary>
        /// <param name="format">格式编号。</param>
        /// <returns>格式号在 1~3 之间返回 true。</returns>
        [[nodiscard]] static bool IsEtc2(UInt16 format) noexcept
        {
            return format >= 1 && format <= 3;
        }

    private:
        /// <summary>读取大端 16 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt16 Read16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
    };
}
#endif  // ASL_FORMATS_PKMHEADER_H
