// ASL/Collections/BlockBitsetKernels.h
// 64 位分块位集批量运算内核
#ifndef ASL_COLLECTIONS_BLOCKBITSETKERNELS_H
#define ASL_COLLECTIONS_BLOCKBITSETKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>64 位分块位集批量运算内核内核。</summary>
    class BlockBitsetKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BlockBitsetKernels() = delete;
        /// <summary>设置单个位。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="bits">总位数。</param>
        /// <param name="index">位下标。</param>
        /// <param name="value">目标值。</param>
        /// <returns>无返回值。</returns>
        static void Set(UInt64* words, SizeType bits, SizeType index, bool value) noexcept
        {
            if (index >= bits) { return; }
            const SizeType w = index / 64;
            const UInt64 mask = 1ull << (index % 64);
            if (value) { words[w] |= mask; } else { words[w] &= ~mask; }
        }
        /// <summary>读取单个位。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="bits">总位数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>置位返回 true，越界返回 false。</returns>
        [[nodiscard]] static bool Test(const UInt64* words, SizeType bits, SizeType index) noexcept
        {
            if (index >= bits) { return false; }
            return (words[index / 64] & (1ull << (index % 64))) != 0ull;
        }
        /// <summary>统计置位数量。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="wordCount">字数量。</param>
        /// <returns>置位数。</returns>
        [[nodiscard]] static SizeType Count(const UInt64* words, SizeType wordCount) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < wordCount; ++i)
            {
                UInt64 v = words[i];
                while (v != 0) { v &= v - 1; ++total; }
            }
            return total;
        }
        /// <summary>按字执行与运算。</summary>
        /// <param name="target">目标位集。</param>
        /// <param name="source">源位集。</param>
        /// <param name="wordCount">字数量。</param>
        /// <returns>无返回值。</returns>
        static void AndInto(UInt64* target, const UInt64* source, SizeType wordCount) noexcept
        {
            for (SizeType i = 0; i < wordCount; ++i) { target[i] &= source[i]; }
        }
        /// <summary>按字执行或运算。</summary>
        /// <param name="target">目标位集。</param>
        /// <param name="source">源位集。</param>
        /// <param name="wordCount">字数量。</param>
        /// <returns>无返回值。</returns>
        static void OrInto(UInt64* target, const UInt64* source, SizeType wordCount) noexcept
        {
            for (SizeType i = 0; i < wordCount; ++i) { target[i] |= source[i]; }
        }
        /// <summary>查找首个置位下标。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="bits">总位数。</param>
        /// <returns>首个置位下标，全零返回 bits。</returns>
        [[nodiscard]] static SizeType FirstSet(const UInt64* words, SizeType bits) noexcept
        {
            const SizeType wordCount = (bits + 63) / 64;
            for (SizeType w = 0; w < wordCount; ++w)
            {
                if (words[w] == 0ull) { continue; }
                for (SizeType b = 0; b < 64; ++b)
                {
                    const SizeType index = w * 64 + b;
                    if (index < bits && (words[w] & (1ull << b)) != 0ull) { return index; }
                }
            }
            return bits;
        }

        public:
        /// <summary>Murmur3 64 位雪崩混合（无分支、无随机访问）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value) noexcept
        {
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDull;
            value ^= value >> 33;
            value *= 0xC4CEB9FE1A85EC53ull;
            return value ^ (value >> 33);
        }

        /// <summary>32 位整数扩位混合（低位分辨率友好）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix32(UInt32 value) noexcept
        {
            UInt64 v = static_cast<UInt64>(value) * 0x9E3779B97F4A7C15ull;
            v = (v ^ (v >> 30)) * 0xBF58476D1CE4E5B9ull;
            return v ^ (v >> 27);
        }

        /// <summary>顺序敏感哈希组合（黄金比例混合）。</summary>
        /// <param name="seed">已有哈希。</param>
        /// <param name="value">待混入的值。</param>
        /// <returns>组合后的哈希。</returns>
        [[nodiscard]] static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
        {
            return Mix64(seed ^ (value + 0x9E3779B97F4A7C15ull + (seed << 6) + (seed >> 2)));
        }

        /// <summary>短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">可选种子。</param>
        /// <returns>64 位指纹；空输入返回种子混合值。</returns>
        [[nodiscard]] static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
        {
            UInt64 hash = seed == 0 ? 0xCBF29CE484222325ull : seed;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    hash = (hash ^ static_cast<UInt64>(data[i])) * 0x100000001B3ull;
                }
            }
            return Mix64(hash);
        }

        /// <summary>以空字符结尾字符串的快速指纹。</summary>
        /// <param name="text">输入 C 字符串，可为 nullptr。</param>
        /// <returns>64 位指纹。</returns>
        [[nodiscard]] static UInt64 HashStringLite(const char* text) noexcept
        {
            if (text == nullptr) { return Mix64(0xCBF29CE484222325ull); }
            UInt64 hash = 0xCBF29CE484222325ull;
            for (const char* cursor = text; *cursor != '\0'; ++cursor)
            {
                hash = (hash ^ static_cast<UInt64>(static_cast<unsigned char>(*cursor))) * 0x100000001B3ull;
            }
            return Mix64(hash);
        }

    };
}
#endif  // ASL_COLLECTIONS_BLOCKBITSETKERNELS_H
