// ASL/Algorithms/Rgb565ToRgb888.h
// RGB565 转 RGB888
#ifndef ASL_ALGORITHMS_RGB565TORGB888_H
#define ASL_ALGORITHMS_RGB565TORGB888_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把 16 位 RGB565 像素展开成 24 位 RGB888。</summary>
    /// <remarks>
    /// 展开时把高位复制到低位补足精度，例如 5 位的 11111 变成 11111111，
    /// 这样白仍然是纯白，而简单左移会在 0x1F 时得到 0xF8 造成偏暗；
    /// 输出按 R、G、B 顺序逐字节存放。
    /// </remarks>
    class Rgb565ToRgb888 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Rgb565ToRgb888() = delete;
        /// <summary>批量转换成 3 字节一像素的 RGB888。</summary>
        /// <param name="destination">目标缓冲，长度不小于 count * 3。</param>
        /// <param name="source">RGB565 源像素。</param>
        /// <param name="count">像素个数。</param>
        /// <returns>转换的像素个数；指针为空时返回 0。</returns>
        static SizeType Convert(Byte* destination, const UInt16* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt16 pixel = source[index];
                destination[index * 3] = static_cast<Byte>(Expand5((pixel >> 11) & 0x1Fu));
                destination[index * 3 + 1] = static_cast<Byte>(Expand6((pixel >> 5) & 0x3Fu));
                destination[index * 3 + 2] = static_cast<Byte>(Expand5(pixel & 0x1Fu));
            }
            return count;
        }
        /// <summary>批量转换成 0x00RRGGBB 形式的 32 位像素。</summary>
        /// <param name="destination">目标缓冲，长度不小于 count。</param>
        /// <param name="source">RGB565 源像素。</param>
        /// <param name="count">像素个数。</param>
        /// <returns>转换的像素个数；指针为空时返回 0。</returns>
        static SizeType ToRgb32(UInt32* destination, const UInt16* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt16 pixel = source[index];
                destination[index] = (Expand5((pixel >> 11) & 0x1Fu) << 16) |
                                     (Expand6((pixel >> 5) & 0x3Fu) << 8) |
                                     Expand5(pixel & 0x1Fu);
            }
            return count;
        }
    private:
        static UInt32 Expand5(UInt32 value) noexcept
        {
            return (value << 3) | (value >> 2);
        }
        static UInt32 Expand6(UInt32 value) noexcept
        {
            return (value << 2) | (value >> 4);
        }
    };
}
#endif  // ASL_ALGORITHMS_RGB565TORGB888_H
