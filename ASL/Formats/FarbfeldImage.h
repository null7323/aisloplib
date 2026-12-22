// ASL/Formats/FarbfeldImage.h
// farbfeld 16 字节图像头
#ifndef ASL_FORMATS_FARBFELDIMAGE_H
#define ASL_FORMATS_FARBFELDIMAGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>farbfeld 图像头字段。</summary>
    struct FarbfeldImageInfo
    {
        /// <summary>是否命中 "farbfeld" 魔数。</summary>
        bool HasSignature = false;
        /// <summary>图像宽度（32 位大端）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（32 位大端）。</summary>
        UInt32 Height = 0;
    };

    /// <summary>farbfeld 图像头解析器。</summary>
    /// <remarks>
    /// farbfeld 头部固定 16 字节：8 字节魔数 "farbfeld"、4 字节大端宽度、
    /// 4 字节大端高度。像素紧跟在头部之后，每像素 8 字节（RGBA 各 16 位大端，
    /// 且为线性光值）。本类只解析头部，不做像素转换。
    /// </remarks>
    class FarbfeldImageParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FarbfeldImageParser() = delete;
        /// <summary>头部字节数。</summary>
        static constexpr SizeType HeaderSize = 16;
        /// <summary>判断是否为 farbfeld 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配且长度足够返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize) { return false; }
            const char magic[] = "farbfeld";
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != static_cast<Byte>(magic[index])) { return false; }
            }
            return true;
        }
        /// <summary>解析 farbfeld 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, FarbfeldImageInfo& info)
        {
            if (!IsValid(data, length)) { return false; }
            FarbfeldImageInfo result;
            result.HasSignature = true;
            result.Width = ReadBig32(data + 8);
            result.Height = ReadBig32(data + 12);
            info = std::move(result);
            return true;
        }
        /// <summary>求像素个数。</summary>
        /// <param name="info">头字段。</param>
        /// <returns>宽乘高的结果。</returns>
        [[nodiscard]] static SizeType PixelCount(const FarbfeldImageInfo& info) noexcept
        {
            return static_cast<SizeType>(info.Width) * static_cast<SizeType>(info.Height);
        }
    private:
        /// <summary>读取 32 位大端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_FARBFELDIMAGE_H
