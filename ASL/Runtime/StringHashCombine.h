// ASL/Runtime/StringHashCombine.h
// 哈希种子组合（Boost 风格）与逐字节混合
#ifndef ASL_RUNTIME_STRINGHASHCOMBINE_H
#define ASL_RUNTIME_STRINGHASHCOMBINE_H
#include "../Core/Types.h"
namespace ASL::Runtime
{
    /// <summary>哈希组合工具。</summary>
    class StringHashCombine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StringHashCombine() = delete;
        /// <summary>把哈希值混入种子。</summary>
        /// <param name="seed">当前种子。</param>
        /// <param name="value">附加哈希。</param>
        /// <returns>新种子。</returns>
        [[nodiscard]] static UInt64 Combine(UInt64 seed, UInt64 value) noexcept
        {
            return seed ^ (value + 0x9E3779B97F4A7C15ull + (seed << 6) + (seed >> 2));
        }
        /// <summary>把字节序列混入种子（FNV 变体）。</summary>
        /// <param name="seed">当前种子。</param>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>新种子。</returns>
        [[nodiscard]] static UInt64 CombineBytes(UInt64 seed, const void* data,
                                                  SizeType length) noexcept
        {
            const UInt8* bytes = static_cast<const UInt8*>(data);
            UInt64 hash = seed;
            if (bytes == nullptr) { return hash; }
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= bytes[i];
                hash *= 0x100000001B3ull;
            }
            return hash;
        }
    };
}
#endif  // ASL_RUNTIME_STRINGHASHCOMBINE_H
