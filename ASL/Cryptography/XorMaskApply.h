// ASL/Cryptography/XorMaskApply.h
// 循环密钥异或掩码
#ifndef ASL_CRYPTOGRAPHY_XORMASKAPPLY_H
#define ASL_CRYPTOGRAPHY_XORMASKAPPLY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>循环密钥异或掩码工具。</summary>
    class XorMaskApply final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorMaskApply() = delete;
        /// <summary>使用循环密钥对字节缓冲区原地异或，常用于轻量混淆。</summary>
        /// <param name="data">目标字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="key">密钥字节数组。</param>
        /// <param name="keyLength">密钥长度。</param>
        /// <returns>处理的字节数；密钥为空时返回 0。</returns>
        static SizeType Apply(UInt8* data, SizeType length, const UInt8* key, SizeType keyLength)
        {
            if (keyLength == 0) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                data[i] = static_cast<UInt8>(data[i] ^ key[i % keyLength]);
            }
            return length;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_XORMASKAPPLY_H
