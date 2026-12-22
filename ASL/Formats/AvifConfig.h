// ASL/Formats/AvifConfig.h
// AVIF 的 av1C 配置记录
#ifndef ASL_FORMATS_AVIFCONFIG_H
#define ASL_FORMATS_AVIFCONFIG_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>AVIF 解码配置字段。</summary>
    struct AvifConfigInfo
    {
        /// <summary>序列档次（0=Main，1=High，2=Professional）。</summary>
        UInt8 SeqProfile = 0;
        /// <summary>序列级别下标（如 13 表示 5.1）。</summary>
        UInt8 SeqLevelIndex = 0;
        /// <summary>图像宽度（来自 ispe box）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（来自 ispe box）。</summary>
        UInt32 Height = 0;
        /// <summary>是否高位深（10 或 12 位）。</summary>
        bool HighBitDepth = false;
        /// <summary>是否 12 位样本。</summary>
        bool TwelveBit = false;
        /// <summary>是否单色。</summary>
        bool Monochrome = false;
        /// <summary>色度是否水平子采样。</summary>
        bool ChromaSubsamplingX = false;
        /// <summary>色度是否垂直子采样。</summary>
        bool ChromaSubsamplingY = false;
    };

    /// <summary>AVIF av1C / ispe 配置解析器。</summary>
    /// <remarks>
    /// av1C 负载首字节为 marker(1) 加 version(7)，合法值固定为 0x81；次字节高 3 位
    /// 是 seq_profile、低 5 位是 seq_level_idx_0；第三字节依次为 tier、high_bitdepth、
    /// twelve_bit、monochrome 与两个色度子采样标志。宽高简化处理：由调用方另用
    /// ispe 负载单独读取。
    /// </remarks>
    class AvifConfig final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AvifConfig() = delete;

        /// <summary>解析 av1C 负载（不含 box 头）。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段，宽高保持不变。</param>
        /// <returns>marker/version 为 0x81 且长度足够返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AvifConfigInfo& info)
        {
            const UInt32 width = info.Width;
            const UInt32 height = info.Height;
            info = AvifConfigInfo();
            info.Width = width;
            info.Height = height;
            if (data == nullptr || length < 4 || data[0] != 0x81) { return false; }
            info.SeqProfile = static_cast<UInt8>(data[1] >> 5);
            info.SeqLevelIndex = static_cast<UInt8>(data[1] & 0x1F);
            info.HighBitDepth = (data[2] & 0x40) != 0;
            info.TwelveBit = (data[2] & 0x20) != 0;
            info.Monochrome = (data[2] & 0x10) != 0;
            info.ChromaSubsamplingX = (data[2] & 0x08) != 0;
            info.ChromaSubsamplingY = (data[2] & 0x04) != 0;
            return true;
        }

        /// <summary>解析 ispe 负载并写入宽高。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">同时保留已有配置字段。</param>
        /// <returns>负载不少于 12 字节返回 true。</returns>
        static bool ParseIspe(const Byte* data, SizeType length, AvifConfigInfo& info) noexcept
        {
            if (data == nullptr || length < 12) { return false; }
            info.Width = Read32Big(data + 4);
            info.Height = Read32Big(data + 8);
            return info.Width != 0 && info.Height != 0;
        }

        /// <summary>按配置估算每像素位数。</summary>
        /// <param name="info">配置字段。</param>
        /// <returns>8、10 或 12。</returns>
        [[nodiscard]] static UInt32 BitsPerSample(const AvifConfigInfo& info) noexcept
        {
            if (info.TwelveBit) { return 12; }
            return info.HighBitDepth ? 10u : 8u;
        }

        /// <summary>判断是否为 4:2:0 采样。</summary>
        /// <param name="info">配置字段。</param>
        /// <returns>两个子采样标志同时为真返回 true。</returns>
        [[nodiscard]] static bool IsChroma420(const AvifConfigInfo& info) noexcept
        {
            return info.ChromaSubsamplingX && info.ChromaSubsamplingY;
        }

    private:
        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read32Big(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16)
                 | (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_AVIFCONFIG_H
