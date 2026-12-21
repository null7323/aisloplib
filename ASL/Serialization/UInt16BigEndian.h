// ASL/Serialization/UInt16BigEndian.h
// 16 位大端字节读写
#ifndef ASL_SERIALIZATION_UINT16BIGENDIAN_H
#define ASL_SERIALIZATION_UINT16BIGENDIAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>16 位大端字节读写工具。</summary>
    class UInt16BigEndian final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UInt16BigEndian() = delete;
        /// <summary>从大端字节序读取 16 位无符号整数。</summary>
        /// <param name="data">至少 2 字节的输入缓冲区。</param>
        /// <returns>读取到的整数。</returns>
        [[nodiscard]] static UInt16 Read(const UInt8* data)
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) |
                                       static_cast<UInt16>(data[1]));
        }
        /// <summary>把 16 位无符号整数按大端字节序写出。</summary>
        /// <param name="value">待写出的值。</param>
        /// <param name="data">至少 2 字节的输出缓冲区。</param>
        /// <returns>写出的字节数，固定为 2。</returns>
        static SizeType Write(UInt16 value, UInt8* data)
        {
            data[0] = static_cast<UInt8>((value >> 8) & 0xFFu);
            data[1] = static_cast<UInt8>(value & 0xFFu);
            return 2;
        }
    };
}
#endif  // ASL_SERIALIZATION_UINT16BIGENDIAN_H
