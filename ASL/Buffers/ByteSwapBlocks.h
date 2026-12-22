// ASL/Buffers/ByteSwapBlocks.h
// 批量字节序交换
#ifndef ASL_BUFFERS_BYTESWAPBLOCKS_H
#define ASL_BUFFERS_BYTESWAPBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>定宽元素数组的就地字节序交换。</summary>
    /// <remarks>
    /// 逐元素做位拼接翻转，长度按元素而非字节计；
    /// 对从大端文件读入的整型数组，可以一次转换整块数据。
    /// </remarks>
    class ByteSwapBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSwapBlocks() = delete;
        /// <summary>就地交换 16 位数组。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Swap16(UInt16* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                data[i] = static_cast<UInt16>((data[i] >> 8) | (data[i] << 8));
            }
            return count;
        }
        /// <summary>就地交换 32 位数组。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Swap32(UInt32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 value = data[i];
                data[i] = ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8)
                    | ((value & 0x00FF0000u) >> 8) | ((value & 0xFF000000u) >> 24);
            }
            return count;
        }
        /// <summary>就地交换 64 位数组。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Swap64(UInt64* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 value = data[i];
                value = ((value & 0x00FF00FF00FF00FFull) << 8) | ((value & 0xFF00FF00FF00FF00ull) >> 8);
                value = ((value & 0x0000FFFF0000FFFFull) << 16) | ((value & 0xFFFF0000FFFF0000ull) >> 16);
                data[i] = (value << 32) | (value >> 32);
            }
            return count;
        }
        /// <summary>判断主机是否小端（供调用方决定是否需要交换）。</summary>
        /// <returns>小端返回 true。</returns>
        [[nodiscard]] static bool IsLittleEndian() noexcept
        {
            const UInt16 probe = 0x0001;
            return *reinterpret_cast<const Byte*>(&probe) == 1;
        }
    };
}
#endif  // ASL_BUFFERS_BYTESWAPBLOCKS_H
