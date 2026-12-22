// ASL/Cryptography/Fnv1a64Fast.h
// FNV-1a 64 位哈希
#ifndef ASL_CRYPTOGRAPHY_FNV1A64FAST_H
#define ASL_CRYPTOGRAPHY_FNV1A64FAST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>FNV-1a 64 位非加密哈希。</summary>
    /// <remarks>
    /// 每字节一次异或 + 一次乘法，实现极短；质数与偏移基为规范常量，
    /// 增量接口允许把多次写入串成一条哈希（例如分块计算）。
    /// </remarks>
    class Fnv1a64Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fnv1a64Fast() = delete;
        /// <summary>FNV 偏移基。</summary>
        static constexpr UInt64 OffsetBasis = 14695981039346656037ull;
        /// <summary>FNV 质数。</summary>
        static constexpr UInt64 Prime = 1099511628211ull;
        /// <summary>计算字节序列哈希。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 Hash(const Byte* data, SizeType count) noexcept
        {
            return Update(OffsetBasis, data, count);
        }
        /// <summary>计算文本哈希。</summary>
        /// <param name="text">文本。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 HashText(StringView text) noexcept
        {
            return Update(OffsetBasis, reinterpret_cast<const Byte*>(text.Data()), text.Length());
        }
        /// <summary>在已有哈希上继续累加。</summary>
        /// <param name="hash">当前哈希值。</param>
        /// <param name="data">追加数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>更新后的哈希。</returns>
        static UInt64 Update(UInt64 hash, const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr) { return hash; }
            UInt64 value = hash;
            for (SizeType i = 0; i < count; ++i)
            {
                value ^= data[i];
                value *= Prime;
            }
            return value;
        }
        /// <summary>把哈希映射到 2 的幂大小的桶。</summary>
        /// <param name="hash">哈希值。</param>
        /// <param name="bucketCount">桶数（2 的幂）。</param>
        /// <returns>桶下标。</returns>
        [[nodiscard]] static SizeType Bucket(UInt64 hash, SizeType bucketCount) noexcept
        {
            if (bucketCount == 0) { return 0; }
            return static_cast<SizeType>(hash & static_cast<UInt64>(bucketCount - 1));
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_FNV1A64FAST_H
