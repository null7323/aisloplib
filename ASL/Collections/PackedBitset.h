#pragma once

/// <summary>
/// ASL/Collections/PackedBitset.h —— 固定长度打包位集（UInt64 字数组）。
/// </summary>
/// <remarks>
/// 每个 UInt64 字承载 64 个逻辑位，位序号 index 落在 words[index / 64] 的第 index % 64 位。
/// 不变式：最后一个字中超出 bitCount 的“尾部多余位”恒为 0。构造、SetAll、Xor、
/// Resize 之后都会重新掩掉尾位，因此所有热点路径（Test / Count / 位运算）都不必
/// 再判断边界：Count 直接累加 std::popcount，And/Or/Xor 也只需逐字处理。
/// 若尾位被置 1，Count 会多算，Not（本类未提供）和 Xor 还会把污染扩散，故该不变式
/// 是正确性的前提，而非仅仅节省一次判断。
/// 越界访问沿用项目惯例：调用 ASL::Runtime::ThrowHelpers::ThrowArgumentOutOfRange，
/// 抛出 ASL::Runtime::ArgumentOutOfRangeException（继承自 std::exception）。
/// </remarks>

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <bit>
#include <vector>

namespace ASL::Collections
{
    /// <summary>
    /// 固定长度打包位集：逻辑位数在构造时确定，可 Resize；尾部无效位恒为 0。
    /// </summary>
    class PackedBitset
    {
    private:
        /// <summary>逻辑位数；尾部无效位不属于集合内容。</summary>
        SizeType bitCount;

        /// <summary>按 64 位字打包的位存储，长度为 ceil(bitCount / 64)。</summary>
        std::vector<UInt64> words;

        /// <summary>
        /// 生成低 count 位为 1、其余为 0 的掩码；仅接受 1..63，调用方保证不会移位 64 位。
        /// </summary>
        /// <param name="count">需要保留的低位数，取值范围 [1, 63]。</param>
        /// <returns>低位掩码。</returns>
        static UInt64 LowMask(SizeType count) noexcept
        {
            return (static_cast<UInt64>(1) << count) - static_cast<UInt64>(1);
        }

        /// <summary>
        /// 把最后一个字里超出 bitCount 的尾位清零，维持“无效位恒为 0”的不变式。
        /// </summary>
        void ClearUnusedBits() noexcept
        {
            const SizeType tail = bitCount % 64u;
            if (tail != 0u && !words.empty())
            {
                words.back() &= LowMask(tail);
            }
        }

        /// <summary>
        /// 校验位下标；遍历位集前后的越界判断集中在调用方，这里只处理真正的冷路径。
        /// </summary>
        /// <param name="index">待访问的位下标。</param>
        void CheckIndex(SizeType index) const
        {
            if (index >= bitCount)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
        }

    public:
        /// <summary>位与下标类型别名，与 ASL 其它容器保持一致。</summary>
        using SizeType = ASL::SizeType;

        /// <summary>位字类型别名，固定为 64 位无符号整数。</summary>
        using UInt64 = ASL::UInt64;

        /// <summary>
        /// 构造含 bitCount 个逻辑位的位集，所有位初始化为 0；bitCount 为 0 时无存储开销。
        /// </summary>
        /// <param name="bitCount">逻辑位数。</param>
        explicit PackedBitset(SizeType bitCount)
            : bitCount(bitCount)
            , words((bitCount + 63u) / 64u, static_cast<UInt64>(0))
        {}

        /// <summary>把指定位置为 1；尾位不在逻辑范围内，故不会破坏不变式。</summary>
        /// <param name="index">位下标，必须小于 BitCount()。</param>
        void Set(SizeType index)
        {
            CheckIndex(index);
            words[index >> 6u] |= static_cast<UInt64>(1) << (index & 63u);
        }

        /// <summary>把指定位置为 0。</summary>
        /// <param name="index">位下标，必须小于 BitCount()。</param>
        void Clear(SizeType index)
        {
            CheckIndex(index);
            words[index >> 6u] &= ~(static_cast<UInt64>(1) << (index & 63u));
        }

        /// <summary>翻转指定位；因访问前已校验下标，翻转不会触及尾部无效位。</summary>
        /// <param name="index">位下标，必须小于 BitCount()。</param>
        void Flip(SizeType index)
        {
            CheckIndex(index);
            words[index >> 6u] ^= static_cast<UInt64>(1) << (index & 63u);
        }

        /// <summary>读取指定位是否为 1。</summary>
        /// <param name="index">位下标，必须小于 BitCount()。</param>
        /// <returns>该位为 1 返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Test(SizeType index) const
        {
            CheckIndex(index);
            return (words[index >> 6u] & (static_cast<UInt64>(1) << (index & 63u))) != 0u;
        }

        /// <summary>Test 的 operator[] 形式，语义与 Test 完全一致。</summary>
        /// <param name="index">位下标，必须小于 BitCount()。</param>
        /// <returns>该位为 1 返回 true，否则返回 false。</returns>
        [[nodiscard]] bool operator[](SizeType index) const
        {
            return Test(index);
        }

        /// <summary>把所有逻辑位置为 1；先填满全 1 字，再掩掉尾位以维持不变式。</summary>
        void SetAll()
        {
            std::fill(words.begin(), words.end(), ~static_cast<UInt64>(0));
            ClearUnusedBits();
        }

        /// <summary>把所有逻辑位置为 0。</summary>
        void ClearAll() noexcept
        {
            std::fill(words.begin(), words.end(), static_cast<UInt64>(0));
        }

        /// <summary>按位与；尺寸不等时直接返回 false，自身保持不变。</summary>
        /// <param name="other">另一个位集，必须与自身 BitCount() 相同。</param>
        /// <returns>尺寸一致并完成运算返回 true，否则返回 false。</returns>
        bool And(const PackedBitset& other)
        {
            if (bitCount != other.bitCount)
            {
                return false;
            }
            for (SizeType i = 0; i < words.size(); ++i)
            {
                words[i] &= other.words[i];
            }
            return true;
        }

        /// <summary>按位或；尺寸不等时直接返回 false，自身保持不变。</summary>
        /// <param name="other">另一个位集，必须与自身 BitCount() 相同。</param>
        /// <returns>尺寸一致并完成运算返回 true，否则返回 false。</returns>
        bool Or(const PackedBitset& other)
        {
            if (bitCount != other.bitCount)
            {
                return false;
            }
            for (SizeType i = 0; i < words.size(); ++i)
            {
                words[i] |= other.words[i];
            }
            return true;
        }

        /// <summary>按位异或；尺寸不等时直接返回 false，自身保持不变。</summary>
        /// <param name="other">另一个位集，必须与自身 BitCount() 相同。</param>
        /// <returns>尺寸一致并完成运算返回 true，否则返回 false。</returns>
        bool Xor(const PackedBitset& other)
        {
            if (bitCount != other.bitCount)
            {
                return false;
            }
            for (SizeType i = 0; i < words.size(); ++i)
            {
                words[i] ^= other.words[i];
            }
            return true;
        }

        /// <summary>统计置位数量（popcount）；尾位恒为 0，故无需再做掩码。</summary>
        /// <returns>值为 1 的逻辑位个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            SizeType total = 0;
            for (const UInt64 word : words)
            {
                total += static_cast<SizeType>(std::popcount(word));
            }
            return total;
        }

        /// <summary>是否存在至少一个置位（找到即返回，不扫完整数组）。</summary>
        /// <returns>有任一位置为 1 返回 true。</returns>
        [[nodiscard]] bool Any() const noexcept
        {
            for (const UInt64 word : words)
            {
                if (word != 0u) { return true; }
            }
            return false;
        }

        /// <summary>是否全部为 0（零位位集也算空）。</summary>
        /// <returns>没有任何置位返回 true。</returns>
        [[nodiscard]] bool None() const noexcept { return !Any(); }

        /// <summary>第一个置位的下标。</summary>
        /// <returns>最小置位下标；没有置位返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType FindFirstSet() const noexcept { return FindNextSet(0); }

        /// <summary>从 from（含）开始查找第一个置位。</summary>
        /// <param name="from">起始下标。</param>
        /// <returns>置位下标；from 越界或其后没有置位返回 <see cref="InvalidIndex"/>。</returns>
        [[nodiscard]] SizeType FindNextSet(SizeType from) const noexcept
        {
            if (from >= bitCount) { return InvalidIndex; }
            SizeType wordIndex = from >> 6u;
            UInt64 word = words[wordIndex] &
                          (~static_cast<UInt64>(0) << (from & 63u));
            for (;;)
            {
                if (word != 0u)
                {
                    const SizeType index =
                        wordIndex * 64u + static_cast<SizeType>(std::countr_zero(word));
                    return index < bitCount ? index : InvalidIndex;
                }
                ++wordIndex;
                if (wordIndex >= words.size()) { return InvalidIndex; }
                word = words[wordIndex];
            }
        }

        /// <summary>是否所有置位都包含在 other 中（尺寸必须相同）。</summary>
        /// <param name="other">另一个位集。</param>
        /// <returns>尺寸一致且无多余置位返回 true。</returns>
        [[nodiscard]] bool IsSubsetOf(const PackedBitset& other) const noexcept
        {
            if (bitCount != other.bitCount) { return false; }
            const SizeType wordsSize = words.size();
            for (SizeType i = 0; i < wordsSize; ++i)
            {
                if ((words[i] & ~other.words[i]) != 0u) { return false; }
            }
            return true;
        }

        /// <summary>返回逻辑位数。</summary>
        /// <returns>构造或最近一次 Resize 指定的位数。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept
        {
            return bitCount;
        }

        /// <summary>
        /// 改变逻辑位数，保留原有下标仍有效的位，新增位一律为 0；缩小时被裁掉的位丢失。
        /// 先调整字数组再重算尾掩码：缩小后原本有效的尾位会变成无效位，必须清零。
        /// </summary>
        /// <param name="newBitCount">新的逻辑位数。</param>
        void Resize(SizeType newBitCount)
        {
            words.resize((newBitCount + 63u) / 64u, static_cast<UInt64>(0));
            bitCount = newBitCount;
            ClearUnusedBits();
        }
    };
}  // namespace ASL::Collections
