// ASL/Collections/BitsetKernels.h
// 64 位字位集批处理内核
#ifndef ASL_COLLECTIONS_BITSETKERNELS_H
#define ASL_COLLECTIONS_BITSETKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>64 位字位集批处理内核工具。</summary>
    class BitsetKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitsetKernels() = delete;
        /// <summary>统计位集的置位总数。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static SizeType PopCount(const UInt64* words, SizeType wordCount) noexcept
        {
            SizeType total = 0;
            if (words == nullptr) { return 0; }
            for (SizeType i = 0; i < wordCount; ++i)
            {
                UInt64 value = words[i];
                while (value != 0) { value &= value - 1; ++total; }
            }
            return total;
        }
        /// <summary>按位与写入目标。</summary>
        /// <param name="destination">目标位集。</param>
        /// <param name="source">源位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>处理字数。</returns>
        static SizeType AndInto(UInt64* destination, const UInt64* source, SizeType wordCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType i = 0; i < wordCount; ++i) { destination[i] &= source[i]; }
            return wordCount;
        }
        /// <summary>按位或写入目标。</summary>
        /// <param name="destination">目标位集。</param>
        /// <param name="source">源位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>处理字数。</returns>
        static SizeType OrInto(UInt64* destination, const UInt64* source, SizeType wordCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType i = 0; i < wordCount; ++i) { destination[i] |= source[i]; }
            return wordCount;
        }
        /// <summary>按位异或写入目标。</summary>
        /// <param name="destination">目标位集。</param>
        /// <param name="source">源位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>处理字数。</returns>
        static SizeType XorInto(UInt64* destination, const UInt64* source, SizeType wordCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType i = 0; i < wordCount; ++i) { destination[i] ^= source[i]; }
            return wordCount;
        }
        /// <summary>判断位集是否包含任意置位。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>存在置位返回 true。</returns>
        [[nodiscard]] static bool AnySet(const UInt64* words, SizeType wordCount) noexcept
        {
            if (words == nullptr) { return false; }
            for (SizeType i = 0; i < wordCount; ++i) { if (words[i] != 0) { return true; } }
            return false;
        }
        /// <summary>查找首个置位的全局位下标。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>位下标；不存在返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindFirstSet(const UInt64* words, SizeType wordCount) noexcept
        {
            if (words == nullptr) { return InvalidIndex; }
            for (SizeType i = 0; i < wordCount; ++i)
            {
                UInt64 value = words[i];
                if (value == 0) { continue; }
                SizeType bit = 0;
                while ((value & 1ull) == 0) { value >>= 1; ++bit; }
                return i * 64 + bit;
            }
            return InvalidIndex;
        }
    };
}
#endif  // ASL_COLLECTIONS_BITSETKERNELS_H
