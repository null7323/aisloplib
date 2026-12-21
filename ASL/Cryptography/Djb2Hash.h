// ASL/Cryptography/Djb2Hash.h
// DJB2 哈希（5381 种子，hash*33 + byte）
#ifndef ASL_CRYPTOGRAPHY_DJB2HASH_H
#define ASL_CRYPTOGRAPHY_DJB2HASH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>DJB2 哈希工具。</summary>
    class Djb2Hash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Djb2Hash() = delete;
        /// <summary>在已有哈希上继续更新。</summary>
        /// <param name="hash">当前哈希。</param>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的哈希。</returns>
        [[nodiscard]] static UInt64 Update(UInt64 hash, const void* data, SizeType length) noexcept
        {
            const UInt8* bytes = static_cast<const UInt8*>(data);
            if (bytes == nullptr) { return hash; }
            for (SizeType i = 0; i < length; ++i) { hash = hash * 33ull + bytes[i]; }
            return hash;
        }
        /// <summary>计算字节缓冲 DJB2 哈希（种子 5381）。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 Hash(const void* data, SizeType length) noexcept
        {
            return Update(5381ull, data, length);
        }
        /// <summary>计算字符串 DJB2 哈希。</summary>
        /// <param name="text">文本。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 HashString(StringView text) noexcept
        {
            return Hash(text.Data(), text.Length());
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_DJB2HASH_H
