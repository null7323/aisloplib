// ASL/Cryptography/SdbmHash.h
// SDBM 非加密哈希（64 位，逐字节可增量更新）
#ifndef ASL_CRYPTOGRAPHY_SDBMHASH_H
#define ASL_CRYPTOGRAPHY_SDBMHASH_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>SDBM 哈希计算工具。</summary>
    class SdbmHash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SdbmHash() = delete;

        /// <summary>在已有哈希上继续更新。</summary>
        /// <param name="hash">当前哈希值。</param>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的哈希。</returns>
        [[nodiscard]] static UInt64 Update(UInt64 hash, const void* data,
                                             SizeType length) noexcept
        {
            const UInt8* bytes = static_cast<const UInt8*>(data);
            if (bytes == nullptr) { return hash; }
            for (SizeType i = 0; i < length; ++i)
            {
                hash = static_cast<UInt64>(bytes[i]) + (hash << 6) +
                       (hash << 16) - hash;
            }
            return hash;
        }

        /// <summary>计算字节缓冲的 SDBM 哈希。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>哈希值；空输入返回 0。</returns>
        [[nodiscard]] static UInt64 Hash(const void* data, SizeType length) noexcept
        {
            return Update(0, data, length);
        }

        /// <summary>计算字符串视图的 SDBM 哈希。</summary>
        /// <param name="text">文本。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 HashString(StringView text) noexcept
        {
            return Hash(text.Data(), text.Length());
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_SDBMHASH_H
