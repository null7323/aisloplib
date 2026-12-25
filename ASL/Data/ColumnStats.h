// ============================================================================
//  ASL/Data/ColumnStats.h
//  整数列基础统计：计数、最小值、最大值、总和与均值
// ============================================================================
#ifndef ASL_DATA_COLUMNSTATS_H
#define ASL_DATA_COLUMNSTATS_H

#include "../Core/Types.h"

namespace ASL::Data
{
    /// <summary>整数列统计摘要。</summary>
    struct ColumnStatsSummary
    {
        /// <summary>有效样本数。</summary>
        SizeType Count = 0;
        /// <summary>最小值。</summary>
        Int64 Min = 0;
        /// <summary>最大值。</summary>
        Int64 Max = 0;
        /// <summary>总和。</summary>
        Int64 Sum = 0;
        /// <summary>算术平均。</summary>
        Float64 Mean = 0.0;
    };

    /// <summary>整数列统计计算工具。</summary>
    class ColumnStats final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnStats() = delete;

        /// <summary>计算整数列统计摘要。</summary>
        /// <param name="data">整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>统计摘要；空输入各字段为 0。</returns>
        [[nodiscard]] static ColumnStatsSummary Compute(const Int64* data,
                                                          SizeType count) noexcept
        {
            ColumnStatsSummary summary;
            if (data == nullptr || count == 0) { return summary; }
            summary.Count = count;
            summary.Min = data[0];
            summary.Max = data[0];
            Int64 sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 value = data[i];
                if (value < summary.Min) { summary.Min = value; }
                if (value > summary.Max) { summary.Max = value; }
                sum += value;
            }
            summary.Sum = sum;
            summary.Mean = static_cast<Float64>(sum) / static_cast<Float64>(count);
            return summary;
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
}  // namespace ASL::Data

#endif  // ASL_DATA_COLUMNSTATS_H
