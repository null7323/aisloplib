// ASL/Cryptography/HmacXorPad.h
// HMAC 密钥填充与掩码工具
#ifndef ASL_CRYPTOGRAPHY_HMACXORPAD_H
#define ASL_CRYPTOGRAPHY_HMACXORPAD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>HMAC 密钥填充与掩码工具内核。</summary>
    class HmacXorPad final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HmacXorPad() = delete;
        /// <summary>按块大小 64 生成 ipad/opad 密钥块。</summary>
        /// <param name="key">输入密钥。</param>
        /// <param name="length">密钥长度。</param>
        /// <param name="inner">输出 64 字节 ipad 块。</param>
        /// <param name="outer">输出 64 字节 opad 块。</param>
        /// <returns>无返回值。</returns>
        static void MakePads(const UInt8* key, SizeType length, UInt8* inner, UInt8* outer) noexcept
        {
            for (SizeType i = 0; i < 64; ++i) { inner[i] = 0x36; outer[i] = 0x5C; }
            if (length <= 64)
            {
                for (SizeType i = 0; i < length; ++i) { inner[i] ^= key[i]; outer[i] ^= key[i]; }
            }
            else
            {
                UInt8 digest[32] = {};
                for (SizeType i = 0; i < 32; ++i)
                {
                    UInt8 acc = 0;
                    for (SizeType j = i; j < length; j += 32) { acc ^= key[j]; }
                    digest[i] = acc;
                }
                for (SizeType i = 0; i < 32; ++i) { inner[i] ^= digest[i]; outer[i] ^= digest[i]; }
            }
        }
        /// <summary>原地按循环掩码异或数据块。</summary>
        /// <param name="data">目标字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="mask">掩码字节。</param>
        /// <param name="maskLength">掩码长度。</param>
        /// <returns>无返回值。</returns>
        static void XorWithMask(UInt8* data, SizeType length, const UInt8* mask, SizeType maskLength) noexcept
        {
            if (mask == nullptr || maskLength == 0) { return; }
            for (SizeType i = 0; i < length; ++i) { data[i] ^= mask[i % maskLength]; }
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_HMACXORPAD_H
