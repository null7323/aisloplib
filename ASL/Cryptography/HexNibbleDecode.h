// ASL/Cryptography/HexNibbleDecode.h
// 十六进制半字节解码
#ifndef ASL_CRYPTOGRAPHY_HEXNIBBLEDECODE_H
#define ASL_CRYPTOGRAPHY_HEXNIBBLEDECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>十六进制半字节解码工具。</summary>
    class HexNibbleDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexNibbleDecode() = delete;
        /// <summary>把单个十六进制字符解码为 0-15 的半字节值。</summary>
        /// <param name="ch">输入字符。</param>
        /// <param name="value">输出半字节值。</param>
        /// <returns>字符合法返回 true。</returns>
        [[nodiscard]] static bool Decode(char ch, UInt8& value)
        {
            if (ch >= '0' && ch <= '9') { value = static_cast<UInt8>(ch - '0'); return true; }
            if (ch >= 'a' && ch <= 'f') { value = static_cast<UInt8>(ch - 'a' + 10); return true; }
            if (ch >= 'A' && ch <= 'F') { value = static_cast<UInt8>(ch - 'A' + 10); return true; }
            return false;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_HEXNIBBLEDECODE_H
