// ASL/Formats/SgiImage.h
// SGI RGB 图像头（512 字节）
#ifndef ASL_FORMATS_SGIIMAGE_H
#define ASL_FORMATS_SGIIMAGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SGI RGB 文件头字段。</summary>
    struct SgiImageInfo
    {
        /// <summary>存储格式：0 未压缩，1 RLE。</summary>
        UInt8 Storage = 0;
        /// <summary>每通道字节数（1 或 2）。</summary>
        UInt8 BytesPerChannel = 1;
        /// <summary>维度（2 或 3）。</summary>
        UInt16 Dimension = 0;
        /// <summary>图像宽度。</summary>
        UInt16 Width = 0;
        /// <summary>图像高度。</summary>
        UInt16 Height = 0;
        /// <summary>通道数（1 灰度，3 RGB，4 RGBA）。</summary>
        UInt16 ChannelCount = 0;
    };

    /// <summary>SGI RGB 文件头解析器。</summary>
    /// <remarks>
    /// 头部固定 512 字节，多字节字段全部为大端：0-1 字节是魔数 0x01DA，
    /// 2 字节是存储格式，3 字节是每通道字节数，4-5 字节是维度，
    /// 6-7、8-9、10-11 字节分别是宽、高、通道数。解析只读取前 12 字节，
    /// 颜色表与图像名不参与。
    /// </remarks>
    class SgiImageParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SgiImageParser() = delete;
        /// <summary>判断是否为 SGI RGB 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            return data != nullptr && length >= 12 && data[0] == 0x01 && data[1] == 0xDA;
        }
        /// <summary>解析 SGI 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, SgiImageInfo& info)
        {
            if (!IsValid(data, length)) { return false; }
            SgiImageInfo result;
            result.Storage = data[2];
            result.BytesPerChannel = data[3];
            result.Dimension = ReadBig16(data + 4);
            result.Width = ReadBig16(data + 6);
            result.Height = ReadBig16(data + 8);
            result.ChannelCount = ReadBig16(data + 10);
            info = std::move(result);
            return true;
        }
        /// <summary>判断是否使用 RLE 压缩。</summary>
        /// <param name="info">头字段。</param>
        /// <returns>存储格式为 1 返回 true。</returns>
        [[nodiscard]] static bool IsRunLengthEncoded(const SgiImageInfo& info) noexcept
        {
            return info.Storage == 1;
        }
        /// <summary>求像素个数。</summary>
        /// <param name="info">头字段。</param>
        /// <returns>宽乘高的结果。</returns>
        [[nodiscard]] static SizeType PixelCount(const SgiImageInfo& info) noexcept
        {
            return static_cast<SizeType>(info.Width) * static_cast<SizeType>(info.Height);
        }
    private:
        /// <summary>读取 16 位大端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt16 ReadBig16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(static_cast<UInt16>(data[0]) << 8) |
                                       static_cast<UInt16>(data[1]));
        }
    };
}
#endif  // ASL_FORMATS_SGIIMAGE_H
