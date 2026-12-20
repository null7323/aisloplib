// ============================================================================
//  ASL/Cryptography/FnvHashFast.h
//  FNV-1a 32/64 位哈希：逐字节异或乘素数，支持分段增量状态
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  哈希表、布隆过滤器与内容指纹常需要极轻量的非加密哈希。FNV-1a 每字节
//  只有一次异或与一次乘法，实现简单且分布对短键良好；本文件提供 32/64
//  位一次性计算与分段 Update，初始 basis 可传入，便于与既有协议兼容。
// ============================================================================
#ifndef ASL_CRYPTOGRAPHY_FNVHASHFAST_H
#define ASL_CRYPTOGRAPHY_FNVHASHFAST_H

#include "../Core/Types.h"

namespace ASL::Cryptography
{
    /// <summary>FNV-1a 32/64 位哈希计算工具。</summary>
    class FnvHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FnvHashFast() = delete;

        /// <summary>FNV-1a 32 位偏移基数。</summary>
        /// <returns>2166136261。</returns>
        [[nodiscard]] static constexpr UInt32 Basis32() noexcept
        {
            return 2166136261u;
        }

        /// <summary>FNV-1a 32 位素数。</summary>
        /// <returns>16777619。</returns>
        [[nodiscard]] static constexpr UInt32 Prime32() noexcept
        {
            return 16777619u;
        }

        /// <summary>FNV-1a 64 位偏移基数。</summary>
        /// <returns>14695981039346656037。</returns>
        [[nodiscard]] static constexpr UInt64 Basis64() noexcept
        {
            return 14695981039346656037ull;
        }

        /// <summary>FNV-1a 64 位素数。</summary>
        /// <returns>1099511628211。</returns>
        [[nodiscard]] static constexpr UInt64 Prime64() noexcept
        {
            return 1099511628211ull;
        }

        /// <summary>在已有 32 位状态上累计字节。</summary>
        /// <param name="state">当前状态，新哈希使用 Basis32()。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的 32 位状态。</returns>
        [[nodiscard]] static UInt32 Update32(UInt32 state, const UInt8* data,
                                               SizeType length) noexcept
        {
            if (data == nullptr) { return state; }
            for (SizeType i = 0; i < length; ++i)
            {
                state ^= static_cast<UInt32>(data[i]);
                state *= Prime32();
            }
            return state;
        }

        /// <summary>计算字节串的 32 位 FNV-1a 哈希。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="basis">初始状态，默认为标准基数。</param>
        /// <returns>32 位哈希值；空输入返回 basis。</returns>
        [[nodiscard]] static UInt32 Hash32(const UInt8* data, SizeType length,
                                            UInt32 basis = Basis32()) noexcept
        {
            return Update32(basis, data, length);
        }

        /// <summary>在已有 64 位状态上累计字节。</summary>
        /// <param name="state">当前状态，新哈希使用 Basis64()。</param>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的 64 位状态。</returns>
        [[nodiscard]] static UInt64 Update64(UInt64 state, const UInt8* data,
                                               SizeType length) noexcept
        {
            if (data == nullptr) { return state; }
            for (SizeType i = 0; i < length; ++i)
            {
                state ^= static_cast<UInt64>(data[i]);
                state *= Prime64();
            }
            return state;
        }

        /// <summary>计算字节串的 64 位 FNV-1a 哈希。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="basis">初始状态，默认为标准基数。</param>
        /// <returns>64 位哈希值；空输入返回 basis。</returns>
        [[nodiscard]] static UInt64 Hash64(const UInt8* data, SizeType length,
                                            UInt64 basis = Basis64()) noexcept
        {
            return Update64(basis, data, length);
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_FNVHASHFAST_H
