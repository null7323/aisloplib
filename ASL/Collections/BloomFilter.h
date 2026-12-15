#pragma once

/// <summary>
/// ASL/Collections/BloomFilter.h —— 只增不删的近似成员集合（布隆过滤器）。
/// </summary>
/// <remarks>
/// 语义：Contains 返回 false 表示“一定不存在”，返回 true 只表示“可能存在”。
/// 因此本结构没有任何假阴性（已插入的元素一定查得到），代价是存在假阳性
/// （未插入的元素有很小概率被误判为存在）。
///
/// 参数推导（Burton H. Bloom, “Space/Time Trade-offs in Hash Coding with
/// Allowable Errors”, CACM 1970；标准最优解）：
///   * 位数            m = ceil(-n * ln(p) / (ln2)^2)
///   * 哈希函数个数    k = round(m / n * ln2)
/// 其中 n 为预期元素数、p 为目标误判率。此时理论误判率约为 p。
///
/// 与同目录 CuckooFilter 的取舍：布谷鸟过滤器支持删除、查询只需两次访存，
/// 但装载率一高就难以插入；布隆过滤器插入恒为 O(k) 且永不失败，却无法删除
/// （清位会连带抹掉其他元素的贡献）。只读、超大集合的“存在性预筛”用本结构。
///
/// 双哈希（Kirsch &amp; Mitzenmacher 的增强双重哈希，立方变体）：
///   h1 = FNV-1a 64（字符串）或元素本身（UInt64 重载）
///   h2 = splitmix64(h1 ^ 常量) | 1
/// 第 i 个探测位为 (h1 + i*h2 + i^3) % m。立方项是关键：若只用线性组合
/// (h1 + i*h2) % m，当 h2 % m == 0 时（m 为奇数时完全可能，例如 m=959），
/// k 次探测会坍缩到同一个 bit；加上 i^3 后即便步长退化，前 k 个位置仍分散，
/// 且实测误判率比平方变体更贴近理论值。h1、h2 都先对 m 归约，i*h2 与 i^3
/// 再以 UInt64 计算（k &lt;= 16，不溢出）。
/// 已有实验（Kirsch &amp; Mitzenmacher 2006）表明，这种取两个哈希线性组合
/// 的做法与用 k 个独立哈希函数的误判率几乎无差别。
///
/// 实现约束：位数组按 64 位字打包；除构造时 std::vector 分配失败外不抛异常。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>
#include <vector>

namespace ASL::Collections
{
    namespace BloomDetail
    {
        /// <summary>FNV-1a 64 位的标准偏移基数。</summary>
        inline constexpr UInt64 FnvOffsetBasis = 0xCBF29CE484222325ull;

        /// <summary>FNV-1a 64 位的标准质数（2^40 + 2^8 + 0xB3）。</summary>
        inline constexpr UInt64 FnvPrime = 0x00000100000001B3ull;

        /// <summary>由 h1 派生 h2 时用于域分离的常量（splitmix64 黄金比例增量）。</summary>
        inline constexpr UInt64 SecondarySeed = 0x9E3779B97F4A7C15ull;

        /// <summary>
        /// 把字节缓冲折叠成 64 位 FNV-1a 哈希。
        /// </summary>
        /// <remarks>
        /// 逐字节处理（不做 8 字节分块），保证任意平台、任意字节序下结果一致，
        /// 便于快照比对与跨进程复现。空缓冲返回偏移基数本身，仍是确定值。
        /// </remarks>
        /// <param name="data">字节起始位置，length 为 0 时允许为空指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>折叠后的 64 位哈希。</returns>
        [[nodiscard]] inline UInt64 Fnv1a64(const char* data, SizeType length) noexcept
        {
            UInt64 hash = FnvOffsetBasis;
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<UInt64>(static_cast<unsigned char>(data[i]));
                hash *= FnvPrime;
            }
            return hash;
        }

        /// <summary>
        /// splitmix64 的无状态混合函数（Steele et al. 的 finalizer）。
        /// </summary>
        /// <remarks>
        /// 选它而非 std::mt19937_64：无状态、无分配、可内联，且雪崩性质良好。
        /// 三个常量均为 splitmix64 的标准取值，改动会破坏“确定性”这一前提。
        /// </remarks>
        /// <param name="value">待混合的 64 位输入。</param>
        /// <returns>混合后的 64 位输出。</returns>
        [[nodiscard]] inline UInt64 SplitMix64(UInt64 value) noexcept
        {
            value += 0x9E3779B97F4A7C15ull;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }
    }  // namespace BloomDetail

    /// <summary>
    /// 布隆过滤器：只增不删的近似成员集合。
    /// </summary>
    /// <remarks>
    /// 位数组用扁平的 std::vector&lt;UInt64&gt; 表示，第 pos 位对应
    /// words_[pos / 64] 的第 (pos % 64) 位。位总数不必是 64 的倍数：
    /// 尾部多出的位永远不会被置位，因此无需在取模时特判。
    ///
    /// 为什么用 % m 而不是位掩码：m 由公式算出、一般不是 2 的幂。取模只发生在
    /// 每次探测上，k &lt;= 16，开销相对内存访问可以忽略，换来的是不浪费位空间。
    /// </remarks>
    class BloomFilter final
    {
    private:
        /// <summary>位总数上限：2^28 位 = 32 MiB，足以容纳千万级元素。</summary>
        static constexpr SizeType MaxBitCount = static_cast<SizeType>(1) << 28;

        /// <summary>位总数下限：保证极小参数下仍是一个可用的过滤器。</summary>
        static constexpr SizeType MinBitCount = 64;

        /// <summary>哈希函数个数上限：再多对误判率的边际收益已可忽略。</summary>
        static constexpr UInt32 MaxHashCount = 16;

        /// <summary>位数组：每 64 位一个字，尾部多余位恒为 0。</summary>
        std::vector<UInt64> words_;

        /// <summary>位总数 m。</summary>
        SizeType bitCount_ = MinBitCount;

        /// <summary>哈希函数个数 k。</summary>
        UInt32 hashCount_ = 1;

        /// <summary>逻辑插入次数（含重复插入），仅供 AddedCount() 使用。</summary>
        SizeType addedCount_ = 0;

        /// <summary>实际已置为 1 的位数（去重后的占用量），供误判率估计使用。</summary>
        SizeType setBitCount_ = 0;

        /// <summary>把指定位置 1；只有从 0 变 1 时才增加已置位计数。</summary>
        /// <param name="bit">位下标，调用方保证小于 bitCount_。</param>
        void SetBit(SizeType bit) noexcept
        {
            const UInt64 mask = static_cast<UInt64>(1) << (bit & 63u);
            UInt64& word = words_[bit >> 6];
            if ((word & mask) == 0ull)
            {
                word |= mask;
                ++setBitCount_;
            }
        }

        /// <summary>读取指定位。</summary>
        /// <param name="bit">位下标，调用方保证小于 bitCount_。</param>
        /// <returns>该位是否为 1。</returns>
        [[nodiscard]] bool TestBit(SizeType bit) const noexcept
        {
            return (words_[bit >> 6] & (static_cast<UInt64>(1) << (bit & 63u))) != 0;
        }

        /// <summary>由主哈希 h1 派生辅助步长 h2。</summary>
        /// <remarks>
        /// 保留旧约定的“| 1 强制奇数”，但奇数性不再是防退化的依据：真正保证
        /// 探测位分散的是 ProbePosition() 中的立方项，它对 h2 % m == 0 也有效。
        /// </remarks>
        /// <param name="h1">主哈希。</param>
        /// <returns>非零奇数步长。</returns>
        [[nodiscard]] static UInt64 DeriveStep(UInt64 h1) noexcept
        {
            return BloomDetail::SplitMix64(h1 ^ BloomDetail::SecondarySeed) | 1ull;
        }

        /// <summary>计算第 index 个探测位：增强双重哈希 (h1 + i*h2 + i^3) % m。</summary>
        /// <remarks>
        /// base 与 step 都已对 m 归约，i &lt;= 15，故 i*step + i^3 远小于 2^64，
        /// UInt64 计算不会溢出；InsertHash 与 TestHash 共用本函数，确保插入与
        /// 查询的探测序列完全一致，不会产生假阴性。
        /// </remarks>
        /// <param name="base">h1 % m。</param>
        /// <param name="step">h2 % m。</param>
        /// <param name="index">探测序号 i。</param>
        /// <returns>位下标，小于 bitCount_。</returns>
        [[nodiscard]] SizeType ProbePosition(UInt64 base, UInt64 step, UInt32 index) const noexcept
        {
            const UInt64 bits = static_cast<UInt64>(bitCount_);
            const UInt64 i = static_cast<UInt64>(index);
            const UInt64 offset = i * step + i * i * i;
            return static_cast<SizeType>((base + offset) % bits);
        }

        /// <summary>按 h1 置位全部 k 个探测位。</summary>
        /// <param name="h1">主哈希。</param>
        void InsertHash(UInt64 h1) noexcept
        {
            const UInt64 bits = static_cast<UInt64>(bitCount_);
            const UInt64 base = h1 % bits;
            const UInt64 step = DeriveStep(h1) % bits;
            for (UInt32 i = 0; i < hashCount_; ++i)
            {
                SetBit(ProbePosition(base, step, i));
            }
        }

        /// <summary>按 h1 检查全部 k 个探测位是否都为 1。</summary>
        /// <param name="h1">主哈希。</param>
        /// <returns>全部置位返回 true（可能存在），否则 false（一定不存在）。</returns>
        [[nodiscard]] bool TestHash(UInt64 h1) const noexcept
        {
            const UInt64 bits = static_cast<UInt64>(bitCount_);
            const UInt64 base = h1 % bits;
            const UInt64 step = DeriveStep(h1) % bits;
            for (UInt32 i = 0; i < hashCount_; ++i)
            {
                if (!TestBit(ProbePosition(base, step, i)))
                {
                    return false;
                }
            }
            return true;
        }

    public:
        /// <summary>按期望插入量与目标误判率构造过滤器。</summary>
        /// <remarks>
        /// 参数越界不做抛异常处理，而是静默钳制：expectedItems 为 0 时按 1 处理，
        /// falsePositiveRate 不在 (0,1) 内（含 NaN）时回退到最近的有效端值。
        /// 这样构造在数学上永远有解，只有 std::vector 分配失败才会抛出。
        /// </remarks>
        /// <param name="expectedItems">预期插入的元素个数。</param>
        /// <param name="falsePositiveRate">目标误判率，取值应满足 0 &lt; rate &lt; 1。</param>
        explicit BloomFilter(SizeType expectedItems, double falsePositiveRate = 0.01)
        {
            Float64 rate = falsePositiveRate;
            if (!(rate > 0.0))
            {
                rate = 1e-12;
            }
            if (!(rate < 1.0))
            {
                rate = 0.999999;
            }

            const Float64 items = static_cast<Float64>(expectedItems == 0 ? 1 : expectedItems);
            const Float64 ln2 = std::log(2.0);

            // 先按公式算出无约束的 m，再用它推导 k——这样 k 始终是“理论最优值”，
            // 不会被极端参数下的钳制放大或缩小；最后两者各自钳制到可用区间。
            const Float64 theoreticalBits = std::ceil(-items * std::log(rate) / (ln2 * ln2));

            Float64 clampedBits = theoreticalBits;
            if (!(clampedBits >= static_cast<Float64>(MinBitCount)))
            {
                clampedBits = static_cast<Float64>(MinBitCount);
            }
            if (clampedBits > static_cast<Float64>(MaxBitCount))
            {
                clampedBits = static_cast<Float64>(MaxBitCount);
            }
            bitCount_ = static_cast<SizeType>(clampedBits);

            Float64 exactHashes = std::round(theoreticalBits / items * ln2);
            if (!(exactHashes >= 1.0))
            {
                exactHashes = 1.0;
            }
            if (exactHashes > static_cast<Float64>(MaxHashCount))
            {
                exactHashes = static_cast<Float64>(MaxHashCount);
            }
            hashCount_ = static_cast<UInt32>(exactHashes);

            words_.assign((bitCount_ + 63u) / 64u, 0ull);
        }

        /// <summary>插入一个字符串（按 UTF-8/字节序列做 FNV-1a）。</summary>
        /// <param name="value">待插入的文本视图，不拷贝其内容。</param>
        void Add(StringView value)
        {
            InsertHash(BloomDetail::Fnv1a64(value.Data(), value.Length()));
            ++addedCount_;
        }

        /// <summary>插入一个 64 位整数，直接把该值当作主哈希 h1。</summary>
        /// <remarks>
        /// 与 Add(StringView) 的区别只在于 h1 的来源：若调用方先自行做 FNV-1a
        /// 再调用本重载，两者完全等价，便于交叉验证。
        /// </remarks>
        /// <param name="value">待插入的数值。</param>
        void Add(UInt64 value)
        {
            InsertHash(value);
            ++addedCount_;
        }

        /// <summary>查询字符串是否可能存在。</summary>
        /// <param name="value">待查询的文本视图。</param>
        /// <returns>false 表示一定不存在；true 表示可能存在。</returns>
        [[nodiscard]] bool Contains(StringView value) const
        {
            return TestHash(BloomDetail::Fnv1a64(value.Data(), value.Length()));
        }

        /// <summary>查询 64 位整数是否可能存在。</summary>
        /// <param name="value">待查询的数值。</param>
        /// <returns>false 表示一定不存在；true 表示可能存在。</returns>
        [[nodiscard]] bool Contains(UInt64 value) const
        {
            return TestHash(value);
        }

        /// <summary>位总数 m。</summary>
        /// <returns>位数组长度。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept
        {
            return bitCount_;
        }

        /// <summary>哈希函数个数 k。</summary>
        /// <returns>[1, 16] 区间内的哈希次数。</returns>
        [[nodiscard]] UInt32 HashCount() const noexcept
        {
            return hashCount_;
        }

        /// <summary>
        /// 按当前实际置位比例估计误判率，公式为 (setBitCount / m)^k。
        /// </summary>
        /// <remarks>
        /// 任一 bit 被置 1 的比例为 setBitCount/m，k 次探测全部命中的概率即为其
        /// k 次方。这里必须用实际置位数而非逻辑插入次数：重复插入只重设同一组
        /// bit，不会增加置位数，自然也不应抬高误判率。AddedCount() 仍保留
        /// “累计 Add 次数”的语义，与本估计相互独立。
        /// </remarks>
        /// <returns>[0,1] 区间内的估计值；尚未插入时返回 0。</returns>
        [[nodiscard]] double EstimatedFalsePositiveRate() const noexcept
        {
            if (setBitCount_ == 0)
            {
                return 0.0;
            }
            const Float64 bits = static_cast<Float64>(bitCount_);
            const Float64 filled = static_cast<Float64>(setBitCount_);
            const Float64 hashes = static_cast<Float64>(hashCount_);
            return std::pow(filled / bits, hashes);
        }

        /// <summary>逻辑插入次数（含重复插入）。</summary>
        /// <returns>累计调用 Add 的次数。</returns>
        [[nodiscard]] SizeType AddedCount() const noexcept
        {
            return addedCount_;
        }

        /// <summary>清空全部位与计数，使过滤器回到刚构造的状态。</summary>
        void Clear() noexcept
        {
            for (UInt64& word : words_)
            {
                word = 0ull;
            }
            addedCount_ = 0;
            setBitCount_ = 0;
        }
    };
}  // namespace ASL::Collections
