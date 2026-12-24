// ASL/Data/RowCodecsKernels.h
// 行位图打包与解包内核
#ifndef ASL_DATA_ROWCODECSKERNELS_H
#define ASL_DATA_ROWCODECSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>行位图打包与解包内核内核。</summary>
    class RowCodecsKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RowCodecsKernels() = delete;
        /// <summary>把 0/1 字节行打包为 64 位字。</summary>
        /// <param name="row">输入字节行。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="words">输出字数组（先清零）。</param>
        /// <param name="wordCount">字数量。</param>
        /// <returns>无返回值。</returns>
        static void PackBits(const UInt8* row, SizeType count, UInt64* words, SizeType wordCount) noexcept
        {
            for (SizeType w = 0; w < wordCount; ++w) { words[w] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (row[i] != 0) { words[i / 64] |= (1ull << (i % 64)); }
            }
        }
        /// <summary>把位图还原为 0/1 字节行。</summary>
        /// <param name="words">输入字数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="row">输出字节行。</param>
        /// <returns>无返回值。</returns>
        static void UnpackBits(const UInt64* words, SizeType count, UInt8* row) noexcept
        {
            for (SizeType i = 0; i < count; ++i)
            {
                row[i] = ((words[i / 64] & (1ull << (i % 64))) != 0ull) ? 1u : 0u;
            }
        }
        /// <summary>统计打包位图中置位数量。</summary>
        /// <param name="words">输入字数组。</param>
        /// <param name="count">有效位数。</param>
        /// <returns>置位数。</returns>
        [[nodiscard]] static SizeType CountPacked(const UInt64* words, SizeType count) noexcept
        {
            const SizeType wordCount = (count + 63) / 64;
            SizeType total = 0;
            for (SizeType w = 0; w < wordCount; ++w)
            {
                UInt64 v = words[w];
                if (w + 1 == wordCount && count % 64 != 0) { v &= (1ull << (count % 64)) - 1ull; }
                while (v != 0) { v &= v - 1; ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_DATA_ROWCODECSKERNELS_H
