// ASL/Algorithms/CompressSignsFast.h
// 符号位打包
#ifndef ASL_ALGORITHMS_COMPRESSSIGNSFAST_H
#define ASL_ALGORITHMS_COMPRESSSIGNSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把符号压成位图。</summary>
    /// <remarks>
    /// 每个元素只留一位，字节数组就能装 8 个元素，适合"先存符号、后面再展开"的
    /// 两段式处理；位图里 1 表示负数，0 表示非负，与最高位判断一致。
    /// </remarks>
    class CompressSignsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CompressSignsFast() = delete;
        /// <summary>把符号打包成字节位图。</summary>
        /// <param name="bits">输出位图，长度不小于 (count + 7) / 8。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType Pack(Byte* bits, const Int32* values, SizeType count) noexcept
        {
            if (bits == nullptr || values == nullptr) { return 0; }
            const SizeType bytes = (count + 7) / 8;
            for (SizeType index = 0; index < bytes; ++index) { bits[index] = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0)
                {
                    bits[index / 8] = static_cast<Byte>(bits[index / 8] | (1u << (index % 8)));
                }
            }
            return bytes;
        }
        /// <summary>把符号打包成 64 位字位图。</summary>
        /// <param name="words">输出位图，长度不小于 (count + 63) / 64。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的字数。</returns>
        static SizeType PackToWords(UInt64* words, const Int32* values, SizeType count) noexcept
        {
            if (words == nullptr || values == nullptr) { return 0; }
            const SizeType wordCount = (count + 63) / 64;
            for (SizeType index = 0; index < wordCount; ++index) { words[index] = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0)
                {
                    words[index / 64] |= static_cast<UInt64>(1) << (index % 64);
                }
            }
            return wordCount;
        }
        /// <summary>从字节位图还原 -1/0 符号。</summary>
        /// <param name="signs">输出数组。</param>
        /// <param name="bits">位图。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Unpack(Int8* signs, const Byte* bits, SizeType count) noexcept
        {
            if (signs == nullptr || bits == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const bool negative = (bits[index / 8] & (1u << (index % 8))) != 0;
                signs[index] = static_cast<Int8>(negative ? -1 : 0);
            }
            return count;
        }
        /// <summary>求位图所需字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType ByteCount(SizeType count) noexcept
        {
            return (count + 7) / 8;
        }
    };
}
#endif  // ASL_ALGORITHMS_COMPRESSSIGNSFAST_H
