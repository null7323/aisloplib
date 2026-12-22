// ASL/Buffers/CopySmallFast.h
// 小尺寸复制分派
#ifndef ASL_BUFFERS_COPYSMALLFAST_H
#define ASL_BUFFERS_COPYSMALLFAST_H
#include "../Core/Types.h"
namespace ASL::Buffers
{
    /// <summary>小尺寸（1/2/4/8 字节）复制的分派。</summary>
    /// <remarks>
    /// 长度已知且较小时，按机器字长分派到定长整型读写，
    /// 比通用 memcpy 的运行时分支更短；非对齐访问按字节回退。
    /// </remarks>
    class CopySmallFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CopySmallFast() = delete;
        /// <summary>复制不超过 8 字节的数据。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        /// <param name="count">字节数（0-8）。</param>
        /// <returns>实际复制的字节数。</returns>
        static SizeType Copy(Byte* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (count > 8) { count = 8; }
            switch (count)
            {
            case 1:
                destination[0] = source[0];
                return 1;
            case 2:
                Write16(destination, Read16(source));
                return 2;
            case 3:
                Write16(destination, Read16(source));
                destination[2] = source[2];
                return 3;
            case 4:
                Write32(destination, Read32(source));
                return 4;
            case 5:
                Write32(destination, Read32(source));
                destination[4] = source[4];
                return 5;
            case 6:
                Write32(destination, Read32(source));
                Write16(destination + 4, Read16(source + 4));
                return 6;
            case 7:
                Write32(destination, Read32(source));
                Write16(destination + 4, Read16(source + 4));
                destination[6] = source[6];
                return 7;
            case 8:
                Write64(destination, Read64(source));
                return 8;
            default:
                return 0;
            }
        }
        /// <summary>判断两个不超过 8 字节的缓冲是否相等。</summary>
        /// <param name="left">左缓冲。</param>
        /// <param name="right">右缓冲。</param>
        /// <param name="count">字节数（0-8）。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool Equals(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            if (count > 8) { count = 8; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (left[i] != right[i]) { return false; }
            }
            return true;
        }
    private:
        /// <summary>读 16 位（字节拼接，避免非对齐访问）。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt16 Read16(const Byte* source) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(source[0])
                                       | (static_cast<UInt16>(source[1]) << 8));
        }
        /// <summary>读 32 位。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read32(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) | (static_cast<UInt32>(source[1]) << 8)
                | (static_cast<UInt32>(source[2]) << 16) | (static_cast<UInt32>(source[3]) << 24);
        }
        /// <summary>读 64 位。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt64 Read64(const Byte* source) noexcept
        {
            return static_cast<UInt64>(Read32(source))
                | (static_cast<UInt64>(Read32(source + 4)) << 32);
        }
        /// <summary>写 16 位。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write16(Byte* destination, UInt16 value) noexcept
        {
            destination[0] = static_cast<Byte>(value & 0xFF);
            destination[1] = static_cast<Byte>((value >> 8) & 0xFF);
        }
        /// <summary>写 32 位。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write32(Byte* destination, UInt32 value) noexcept
        {
            destination[0] = static_cast<Byte>(value & 0xFF);
            destination[1] = static_cast<Byte>((value >> 8) & 0xFF);
            destination[2] = static_cast<Byte>((value >> 16) & 0xFF);
            destination[3] = static_cast<Byte>((value >> 24) & 0xFF);
        }
        /// <summary>写 64 位。</summary>
        /// <param name="destination">目标指针。</param>
        /// <param name="value">写入值。</param>
        static void Write64(Byte* destination, UInt64 value) noexcept
        {
            Write32(destination, static_cast<UInt32>(value & 0xFFFFFFFFu));
            Write32(destination + 4, static_cast<UInt32>(value >> 32));
        }
    };
}
#endif  // ASL_BUFFERS_COPYSMALLFAST_H
