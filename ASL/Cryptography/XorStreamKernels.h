// ASL/Cryptography/XorStreamKernels.h
// 循环密钥异或流内核
#ifndef ASL_CRYPTOGRAPHY_XORSTREAMKERNELS_H
#define ASL_CRYPTOGRAPHY_XORSTREAMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>循环密钥异或流内核工具。</summary>
    class XorStreamKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorStreamKernels() = delete;
        /// <summary>原地异或字节流与循环密钥。</summary>
        /// <param name="data">目标字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="key">密钥字节。</param>
        /// <param name="keyLength">密钥长度。</param>
        /// <returns>处理字节数；密钥为空返回 0。</returns>
        static SizeType Xor(UInt8* data, SizeType length, const UInt8* key, SizeType keyLength) noexcept
        {
            if (data == nullptr || key == nullptr || keyLength == 0) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                data[i] = static_cast<UInt8>(data[i] ^ key[i % keyLength]);
            }
            return length;
        }
        /// <summary>带起始偏移的原地循环密钥异或。</summary>
        /// <param name="data">目标字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="key">密钥字节。</param>
        /// <param name="keyLength">密钥长度。</param>
        /// <param name="offset">密钥起始偏移。</param>
        /// <returns>处理字节数；密钥为空返回 0。</returns>
        static SizeType XorOffset(UInt8* data, SizeType length, const UInt8* key,
                                  SizeType keyLength, SizeType offset) noexcept
        {
            if (data == nullptr || key == nullptr || keyLength == 0) { return 0; }
            const SizeType start = offset % keyLength;
            for (SizeType i = 0; i < length; ++i)
            {
                data[i] = static_cast<UInt8>(data[i] ^ key[(start + i) % keyLength]);
            }
            return length;
        }
        /// <summary>把密钥循环展开到输出缓冲区。</summary>
        /// <param name="key">密钥字节。</param>
        /// <param name="keyLength">密钥长度。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="length">输出字节数。</param>
        /// <returns>写入字节数；密钥为空返回 0。</returns>
        static SizeType RepeatKey(const UInt8* key, SizeType keyLength, UInt8* output,
                                  SizeType length) noexcept
        {
            if (key == nullptr || output == nullptr || keyLength == 0) { return 0; }
            for (SizeType i = 0; i < length; ++i) { output[i] = key[i % keyLength]; }
            return length;
        }
        /// <summary>把两段等长字节异或写入输出缓冲区。</summary>
        /// <param name="left">左字节。</param>
        /// <param name="right">右字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出字节数。</returns>
        static SizeType XorBuffers(const UInt8* left, const UInt8* right, SizeType length,
                                   UInt8* output) noexcept
        {
            if (left == nullptr || right == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                output[i] = static_cast<UInt8>(left[i] ^ right[i]);
            }
            return length;
        }
        /// <summary>把字节流按块宽折叠为单字节异或值。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="blockSize">块宽（大于 0）。</param>
        /// <returns>折叠结果；参数非法返回 0。</returns>
        [[nodiscard]] static UInt8 Fold(const UInt8* data, SizeType length, SizeType blockSize) noexcept
        {
            if (data == nullptr || blockSize == 0) { return 0; }
            UInt8 result = 0;
            for (SizeType i = 0; i < length; i += blockSize)
            {
                for (SizeType k = 0; k < blockSize && i + k < length; ++k)
                {
                    result = static_cast<UInt8>(result ^ data[i + k]);
                }
            }
            return result;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_XORSTREAMKERNELS_H
