// ASL/Cryptography/XorFoldKernels.h
// 异或折叠与流式异或内核
#ifndef ASL_CRYPTOGRAPHY_XORFOLDKERNELS_H
#define ASL_CRYPTOGRAPHY_XORFOLDKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>异或折叠与流式异或内核内核。</summary>
    class XorFoldKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorFoldKernels() = delete;
        /// <summary>按 4 字节异或折叠成 32 位值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">初始值。</param>
        /// <returns>折叠结果。</returns>
        [[nodiscard]] static UInt32 Fold32(const UInt8* data, SizeType length, UInt32 seed = 0u) noexcept
        {
            UInt32 acc = seed;
            for (SizeType i = 0; i < length; ++i)
            {
                acc ^= static_cast<UInt32>(data[i]) << ((i % 4) * 8);
            }
            return acc;
        }
        /// <summary>原地按循环密钥异或缓冲区。</summary>
        /// <param name="target">目标缓冲区。</param>
        /// <param name="length">字节数。</param>
        /// <param name="key">密钥字节。</param>
        /// <param name="keyLength">密钥长度。</param>
        /// <returns>无返回值。</returns>
        static void XorBuffer(UInt8* target, SizeType length, const UInt8* key, SizeType keyLength) noexcept
        {
            if (key == nullptr || keyLength == 0) { return; }
            for (SizeType i = 0; i < length; ++i)
            {
                target[i] ^= key[i % keyLength];
            }
        }
        /// <summary>逐字节滚动异或。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">初始字节。</param>
        /// <returns>滚动异或结果。</returns>
        [[nodiscard]] static UInt8 RollingXor(const UInt8* data, SizeType length, UInt8 seed) noexcept
        {
            UInt8 acc = seed;
            for (SizeType i = 0; i < length; ++i) { acc ^= data[i]; }
            return acc;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_XORFOLDKERNELS_H
