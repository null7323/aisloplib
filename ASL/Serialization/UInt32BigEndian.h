// ASL/Serialization/UInt32BigEndian.h
// 32 位大端读写
#ifndef ASL_SERIALIZATION_UINT32BIGENDIAN_H
#define ASL_SERIALIZATION_UINT32BIGENDIAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>32 位大端读写工具。</summary>
    class UInt32BigEndian final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UInt32BigEndian() = delete;
        /// <summary>从大端字节序读取 32 位无符号整数。</summary>
        /// <param name="data">至少 4 字节的输入缓冲区。</param>
        /// <returns>读取到的整数。</returns>
        [[nodiscard]] static UInt32 Read(const UInt8* data)
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }
        /// <summary>把 32 位无符号整数按大端字节序写出。</summary>
        /// <param name="value">待写出的值。</param>
        /// <param name="data">至少 4 字节的输出缓冲区。</param>
        /// <returns>写出的字节数，固定为 4。</returns>
        static SizeType Write(UInt32 value, UInt8* data)
        {
            data[0] = static_cast<UInt8>((value >> 24) & 0xFFu);
            data[1] = static_cast<UInt8>((value >> 16) & 0xFFu);
            data[2] = static_cast<UInt8>((value >> 8) & 0xFFu);
            data[3] = static_cast<UInt8>(value & 0xFFu);
            return 4;
        }
    };
}
#endif  // ASL_SERIALIZATION_UINT32BIGENDIAN_H
