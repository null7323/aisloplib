// ASL/Cryptography/XteaBlock.h
// XTEA 64 位分组加解密
#ifndef ASL_CRYPTOGRAPHY_XTEABLOCK_H
#define ASL_CRYPTOGRAPHY_XTEABLOCK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>XTEA 64 位分组加解密工具。</summary>
    class XteaBlock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XteaBlock() = delete;
        /// <summary>返回分组字节数。</summary>
        /// <returns>固定 8 字节。</returns>
        [[nodiscard]] static SizeType BlockSize() noexcept { return 8; }
        /// <summary>把 16 字节密钥按小端拆为 4 个 32 位字。</summary>
        /// <param name="key">密钥字节。</param>
        /// <param name="words">输出 4 个字。</param>
        /// <returns>写入字数（固定 4）；密钥为空返回 0。</returns>
        static SizeType DeriveKeyWords(const UInt8 key[16], UInt32 words[4]) noexcept
        {
            if (key == nullptr || words == nullptr) { return 0; }
            for (SizeType i = 0; i < 4; ++i)
            {
                words[i] = Read32LE(key + i * 4);
            }
            return 4;
        }
        /// <summary>加密一个 64 位分组（64 轮 XTEA）。</summary>
        /// <param name="v0">左半字引用。</param>
        /// <param name="v1">右半字引用。</param>
        /// <param name="key">16 字节密钥。</param>
        /// <returns>密钥非空返回 true。</returns>
        [[nodiscard]] static bool EncryptBlock(UInt32& v0, UInt32& v1, const UInt8 key[16]) noexcept
        {
            UInt32 words[4] = {};
            if (DeriveKeyWords(key, words) == 0) { return false; }
            const UInt32 delta = 0x9E3779B9u;
            UInt32 sum = 0;
            for (int round = 0; round < 32; ++round)
            {
                v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + words[sum & 3u]);
                sum += delta;
                v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + words[(sum >> 11) & 3u]);
            }
            return true;
        }
        /// <summary>解密一个 64 位分组（64 轮 XTEA）。</summary>
        /// <param name="v0">左半字引用。</param>
        /// <param name="v1">右半字引用。</param>
        /// <param name="key">16 字节密钥。</param>
        /// <returns>密钥非空返回 true。</returns>
        [[nodiscard]] static bool DecryptBlock(UInt32& v0, UInt32& v1, const UInt8 key[16]) noexcept
        {
            UInt32 words[4] = {};
            if (DeriveKeyWords(key, words) == 0) { return false; }
            const UInt32 delta = 0x9E3779B9u;
            UInt32 sum = delta * 32u;
            for (int round = 0; round < 32; ++round)
            {
                v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + words[(sum >> 11) & 3u]);
                sum -= delta;
                v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + words[sum & 3u]);
            }
            return true;
        }
    private:
        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <returns>读取值。</returns>
        [[nodiscard]] static UInt32 Read32LE(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_XTEABLOCK_H
