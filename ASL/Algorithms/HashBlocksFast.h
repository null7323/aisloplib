// ASL/Algorithms/HashBlocksFast.h
// 定长块的混合哈希
#ifndef ASL_ALGORITHMS_HASHBLOCKSFAST_H
#define ASL_ALGORITHMS_HASHBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按 64 位字分块的混合哈希。</summary>
    /// <remarks>
    /// 每块做一次乘法混合再累积，末尾用 splitmix64 的收尾函数打散高位，
    /// 使得仅低几位不同的输入也能分布到整个 64 位空间；
    /// 相比逐字节 FNV，长块的指令数少四倍以上，适合做去重与分桶的键。
    /// </remarks>
    class HashBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HashBlocksFast() = delete;
        /// <summary>对字节块求哈希。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashBytes(const Byte* data, SizeType count,
                                              UInt64 seed = 0) noexcept
        {
            UInt64 hash = 0x9E3779B97F4A7C15ull ^ seed;
            SizeType index = 0;
            for (; index + 8 <= count; index += 8)
            {
                UInt64 word = 0;
                for (SizeType offset = 0; offset < 8; ++offset)
                {
                    word |= static_cast<UInt64>(data[index + offset]) << (offset * 8);
                }
                hash = (hash ^ word) * 0x100000001B3ull;
                hash ^= hash >> 29;
            }
            for (; index < count; ++index)
            {
                hash = (hash ^ static_cast<UInt64>(data[index])) * 0x100000001B3ull;
            }
            return Finalize(hash);
        }
        /// <summary>对 32 位整数数组求哈希。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashInt32(const Int32* values, SizeType count,
                                              UInt64 seed = 0) noexcept
        {
            UInt64 hash = 0x9E3779B97F4A7C15ull ^ seed;
            if (values == nullptr) { return Finalize(hash); }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt64 word = static_cast<UInt64>(static_cast<UInt32>(values[index]));
                hash = (hash ^ word) * 0x100000001B3ull;
                hash ^= hash >> 29;
            }
            return Finalize(hash);
        }
        /// <summary>把一个值混入已有哈希。</summary>
        /// <param name="hash">当前哈希。</param>
        /// <param name="value">待混入的值。</param>
        /// <returns>新的哈希值。</returns>
        [[nodiscard]] static UInt64 Combine(UInt64 hash, UInt64 value) noexcept
        {
            UInt64 mixed = hash ^ (value + 0x9E3779B97F4A7C15ull + (hash << 6) + (hash >> 2));
            mixed ^= mixed >> 30;
            mixed *= 0xBF58476D1CE4E5B9ull;
            mixed ^= mixed >> 27;
            return mixed;
        }
        /// <summary>收尾打散（splitmix64 的 finalizer）。</summary>
        /// <param name="hash">中间哈希。</param>
        /// <returns>打散后的哈希。</returns>
        [[nodiscard]] static UInt64 Finalize(UInt64 hash) noexcept
        {
            hash ^= hash >> 30;
            hash *= 0xBF58476D1CE4E5B9ull;
            hash ^= hash >> 27;
            hash *= 0x94D049BB133111EBull;
            hash ^= hash >> 31;
            return hash;
        }
    };
}
#endif  // ASL_ALGORITHMS_HASHBLOCKSFAST_H
