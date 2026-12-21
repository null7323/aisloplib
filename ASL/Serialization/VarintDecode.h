// ASL/Serialization/VarintDecode.h
// 无符号 LEB128 解码
#ifndef ASL_SERIALIZATION_VARINTDECODE_H
#define ASL_SERIALIZATION_VARINTDECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>无符号 LEB128 解码工具。</summary>
    class VarintDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintDecode() = delete;
        /// <summary>从字节缓冲区解码无符号 LEB128 变长整数。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="value">输出解码值。</param>
        /// <param name="consumed">输出消耗字节数。</param>
        /// <returns>完整终止且不超过 10 字节返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType length,
                                         UInt64& value, SizeType& consumed)
        {
            value = 0;
            consumed = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                const UInt64 part = static_cast<UInt64>(byte & 0x7Fu);
                if (i == 9 && part > 1u) { return false; }
                value |= part << (7 * i);
                consumed = i + 1;
                if ((byte & 0x80u) == 0) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_SERIALIZATION_VARINTDECODE_H
