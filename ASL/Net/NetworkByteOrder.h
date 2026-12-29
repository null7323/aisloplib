// ASL/Net/NetworkByteOrder.h
// 网络字节序批量读写工具
#ifndef ASL_NET_NETWORKBYTEORDER_H
#define ASL_NET_NETWORKBYTEORDER_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>网络字节序批量读写工具。</summary>
    class NetworkByteOrder final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        NetworkByteOrder() = delete;

        /// <summary>按大端网络字节序读取 16 位无符号整数。</summary>
        /// <param name="data">2 字节缓冲。</param>
        /// <returns>主机序 16 位值。</returns>
        [[nodiscard]] static UInt16 Read16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | static_cast<UInt16>(data[1]));
        }

        /// <summary>按大端网络字节序读取 32 位无符号整数。</summary>
        /// <param name="data">4 字节缓冲。</param>
        /// <returns>主机序 32 位值。</returns>
        [[nodiscard]] static UInt32 Read32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }

        /// <summary>按大端网络字节序读取 64 位无符号整数。</summary>
        /// <param name="data">8 字节缓冲。</param>
        /// <returns>主机序 64 位值。</returns>
        [[nodiscard]] static UInt64 Read64(const UInt8* data) noexcept
        {
            UInt64 v = 0;
            for (SizeType i = 0; i < 8; ++i) { v = (v << 8) | static_cast<UInt64>(data[i]); }
            return v;
        }

        /// <summary>按大端网络字节序写入 16 位整数。</summary>
        /// <param name="data">输出 2 字节缓冲。</param>
        /// <param name="value">主机序数值。</param>
        /// <returns>无返回值。</returns>
        static void Write16(UInt8* data, UInt16 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 8);
            data[1] = static_cast<UInt8>(value & 0xFFu);
        }

        /// <summary>按大端网络字节序写入 32 位整数。</summary>
        /// <param name="data">输出 4 字节缓冲。</param>
        /// <param name="value">主机序数值。</param>
        /// <returns>无返回值。</returns>
        static void Write32(UInt8* data, UInt32 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 24);
            data[1] = static_cast<UInt8>(value >> 16);
            data[2] = static_cast<UInt8>(value >> 8);
            data[3] = static_cast<UInt8>(value & 0xFFu);
        }

    };
}
#endif  // ASL_NET_NETWORKBYTEORDER_H
