// ASL/Buffers/ExpandBitsFast.h
// 位展开为字节
#ifndef ASL_BUFFERS_EXPANDBITSFAST_H
#define ASL_BUFFERS_EXPANDBITSFAST_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>把打包位展开为 0/1 字节序列。</summary>
    /// <remarks>
    /// 位图可视化、掩码导出常用"一位一字节"的形式；
    /// 展开时先取整字节再按位移出，避免每次测试单个位。
    /// </remarks>
    class ExpandBitsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExpandBitsFast() = delete;
        /// <summary>展开单个字节的 8 位。</summary>
        /// <param name="value">位字节。</param>
        /// <param name="output">输出 8 个字节。</param>
        /// <returns>写入的字节数（8）。</returns>
        static SizeType Expand8(Byte value, Byte* output) noexcept
        {
            if (output == nullptr) { return 0; }
            for (SizeType bit = 0; bit < 8; ++bit)
            {
                output[bit] = static_cast<Byte>((value >> bit) & 1u);
            }
            return 8;
        }
        /// <summary>展开整段打包位（低位在前）。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="bytes">打包字节数。</param>
        /// <param name="output">输出缓冲，长度不小于 bytes*8。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Expand(const Byte* packed, SizeType bytes, Byte* output) noexcept
        {
            if (packed == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < bytes; ++i)
            {
                Expand8(packed[i], output + i * 8);
            }
            return bytes * 8;
        }
        /// <summary>统计展开后 1 的个数。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="bytes">打包字节数。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType CountSet(const Byte* packed, SizeType bytes) noexcept
        {
            if (packed == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < bytes; ++i)
            {
                Byte value = packed[i];
                while (value != 0)
                {
                    value = static_cast<Byte>(value & static_cast<Byte>(value - 1));
                    ++total;
                }
            }
            return total;
        }
        /// <summary>按位下标取 0/1 字节。</summary>
        /// <param name="packed">打包数据。</param>
        /// <param name="bytes">打包字节数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>0 或 1；越界返回 0。</returns>
        [[nodiscard]] static Byte At(const Byte* packed, SizeType bytes, SizeType index) noexcept
        {
            if (packed == nullptr || index / 8 >= bytes) { return 0; }
            return static_cast<Byte>((packed[index / 8] >> (index % 8)) & 1u);
        }
    };
}
#endif  // ASL_BUFFERS_EXPANDBITSFAST_H
