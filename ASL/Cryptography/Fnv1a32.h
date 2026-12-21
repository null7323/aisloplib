// ASL/Cryptography/Fnv1a32.h
// FNV-1a 32 位哈希
#ifndef ASL_CRYPTOGRAPHY_FNV1A32_H
#define ASL_CRYPTOGRAPHY_FNV1A32_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>FNV-1a 32 位哈希工具。</summary>
    class Fnv1a32 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Fnv1a32() = delete;
        /// <summary>计算字节序列的 FNV-1a 32 位非加密哈希。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>32 位哈希值。</returns>
        [[nodiscard]] static UInt32 Compute(const UInt8* data, SizeType length)
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<UInt32>(data[i]);
                hash *= 16777619u;
            }
            return hash;
        }
        /// <summary>计算字符串视图的 FNV-1a 32 位哈希。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>32 位哈希值。</returns>
        [[nodiscard]] static UInt32 Compute(StringView text)
        {
            return Compute(reinterpret_cast<const UInt8*>(text.Data()), text.Length());
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_FNV1A32_H
