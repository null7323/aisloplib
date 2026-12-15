#pragma once

/// <summary>
/// ASL/Collections/CountingBloomFilter.h —— 支持删除的计数布隆过滤器。
/// </summary>
/// <remarks>
/// 语义：Contains 返回 false 表示“一定不存在”，返回 true 表示“可能存在”。
/// 与普通布隆过滤器相比，每个槽位从 1 个 bit 变成一个无符号计数器，因此可以
/// 在记录元素贡献的同时把它减掉，从而支持 Remove。默认使用 Byte（8 位）计数器；
/// 也可选择 UInt16 或 UInt32 等无符号整数类型，以更高存储代价换取更高饱和上限。
///
/// 参数推导沿用 Burton H. Bloom 的经典公式：
///   m = ceil(-n * ln(p) / (ln2)^2)，k = round(m / n * ln2)。
/// m 为计数器个数，k 为每个元素的探测次数；存储字节数为 m * sizeof(CounterType)。
///
/// 每个槽位在 CounterType 的最大值处饱和，Remove 在 0 处饱和；默认 Byte 的
/// 上限仍为 255。选择更宽的计数器降低高重复插入时提前归零造成假阴性的风险。
///
/// 哈希：本文件自己实现 FNV-1a 64 与 murmur3 finalizer，用增强双重哈希
///   h1 = FNV-1a(value)，h2 = Mix64(h1 ^ 种子) | 1，
///   第 i 个槽 = (h1 + i * h2) % m。
/// 思路与 BloomFilter.h 相同但代码独立，避免头文件之间的 include 耦合。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>
#include <limits>
#include <type_traits>
#include <vector>

namespace ASL::Collections
{
    namespace CountingBloomDetail
    {
        /// <summary>FNV-1a 64 位的偏移基数。</summary>
        inline constexpr UInt64 FnvOffsetBasis = 0xCBF29CE484222325ull;

        /// <summary>FNV-1a 64 位的质数（2^40 + 2^8 + 0xB3）。</summary>
        inline constexpr UInt64 FnvPrime = 0x00000100000001B3ull;

        /// <summary>从主哈希派生步长时使用的域分离常量。</summary>
        inline constexpr UInt64 StepSeed = 0x9E3779B97F4A7C15ull;

        /// <summary>把字节序列折叠成 64 位 FNV-1a 哈希。</summary>
        /// <remarks>逐字节处理而非按字长分块，保证跨平台、跨字节序结果一致。</remarks>
        /// <param name="data">字节起始位置，length 为 0 时允许为空指针。</param>
        /// <param name="length">参与哈希的字节数。</param>
        /// <returns>64 位主哈希 h1。</returns>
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

        /// <summary>murmur3 的 64 位 finalizer，用作无状态雪崩混合函数。</summary>
        /// <remarks>无分配、无状态、可内联；三个魔数均为该算法的公开常量。</remarks>
        /// <param name="value">待混合的 64 位输入。</param>
        /// <returns>混合后的 64 位输出。</returns>
        [[nodiscard]] inline UInt64 Mix64(UInt64 value) noexcept
        {
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDull;
            value ^= value >> 33;
            value *= 0xC4CEB9FE1A85EC53ull;
            value ^= value >> 33;
            return value;
        }
    }  // namespace CountingBloomDetail

    /// <summary>
    /// 计数布隆过滤器：可增删的近似成员集合。
    /// </summary>
    /// <remarks>
    /// 计数器宽度与饱和策略
    /// ---------------------------------------------------------------------------
    /// 每槽使用 CounterType 存储，存储空间为 m * sizeof(CounterType) 字节；默认
    /// Byte 版本占 m 字节，UInt16 与 UInt32 版本分别占 2m 与 4m 字节。
    /// 相比普通布隆过滤器的 m/8 字节，默认版本约占 8 倍空间；换来的是可以直接
    /// 做“加一 / 减一”，而不需要像位数组那样担心清位抹掉其他元素的贡献。
    ///
    /// 溢出行为
    /// ---------------------------------------------------------------------------
    /// * Add：计数器到达 CounterType 的最大值时保持饱和，不回绕为零。
    /// * Remove：计数器在零处饱和，不下溢；删除判为不存在的键不触碰计数器。
    /// * 饱和后额外的 Add 不被记录，因此足够多次 Remove 后仍可能提前归零；
    ///   使用更宽的 CounterType 可提高上限，但会按类型宽度增加存储代价。
    /// * Remove 先用 Contains 检查，判定不存在时也不修改 AddedCount；假阳性时
    ///   仍可能误减共享槽位，这是计数布隆过滤器的固有代价。
    ///
    /// 其它：m、k 越界（含 NaN 误判率）时静默钳制到合法区间，不抛异常；
    /// 只有 std::vector 分配失败才会抛出。
    /// </remarks>
    template <typename CounterType = Byte>
    class CountingBloomFilter final
    {
    private:
        /// <summary>计数器个数下限，保证极小参数下仍是可用的过滤器。</summary>
        static constexpr SizeType MinCounterCount = 64;

        /// <summary>计数器存储上限（64 MiB），使槽位上限随计数器宽度变化。</summary>
        static constexpr SizeType MaxStorageBytes = static_cast<SizeType>(1) << 26;

        /// <summary>计数器个数上限，不让不同计数器类型突破同一存储预算。</summary>
        static constexpr SizeType MaxCounterCount = MaxStorageBytes / sizeof(CounterType);

        /// <summary>探测次数上限，再多对误判率的边际收益已可忽略。</summary>
        static constexpr UInt32 MaxHashCount = 16;

        static_assert(std::is_integral_v<CounterType> && std::is_unsigned_v<CounterType> &&
                      !std::is_same_v<CounterType, bool>,
                      "CountingBloomFilter counters must use an unsigned integer type");

        /// <summary>每个槽位一个无符号计数器，扁平存放。</summary>
        std::vector<CounterType> counters_;

        /// <summary>计数器个数 m。</summary>
        SizeType counterCount_ = MinCounterCount;

        /// <summary>每个元素的探测次数 k。</summary>
        UInt32 hashCount_ = 1;

        /// <summary>估计的当前元素数（Add 增、Remove 减、下限 0）。</summary>
        SizeType addedCount_ = 0;

        /// <summary>计算某个主哈希对应的首个槽位。</summary>
        /// <param name="h1">主哈希。</param>
        /// <returns>[0, counterCount_) 区间内的槽位下标。</returns>
        [[nodiscard]] SizeType ProbeStart(UInt64 h1) const noexcept
        {
            return static_cast<SizeType>(h1 % counterCount_);
        }

        /// <summary>计算增强双重哈希的探测步长，并保证非零。</summary>
        /// <remarks>奇/非零步长避免所有探测落在同一槽位，改善槽位分布。</remarks>
        /// <param name="h1">主哈希。</param>
        /// <returns>[1, counterCount_) 区间内的步长。</returns>
        [[nodiscard]] SizeType ProbeStep(UInt64 h1) const noexcept
        {
            SizeType step = static_cast<SizeType>(
                CountingBloomDetail::Mix64(h1 ^ CountingBloomDetail::StepSeed) % counterCount_);
            return step == 0 ? 1 : step;
        }

        /// <summary>把主哈希对应的 k 个计数器各加一，在 CounterType 最大值处饱和。</summary>
        /// <param name="h1">主哈希。</param>
        void IncrementHash(UInt64 h1) noexcept
        {
            SizeType position = ProbeStart(h1);
            const SizeType step = ProbeStep(h1);
            for (UInt32 i = 0; i < hashCount_; ++i)
            {
                if (counters_[position] != MaxCounterValue)
                {
                    ++counters_[position];
                }
                position += step;
                if (position >= counterCount_)
                {
                    position -= counterCount_;
                }
            }
        }

        /// <summary>把主哈希对应的 k 个计数器各减一，在 0 处饱和（不下溢）。</summary>
        /// <param name="h1">主哈希。</param>
        void DecrementHash(UInt64 h1) noexcept
        {
            SizeType position = ProbeStart(h1);
            const SizeType step = ProbeStep(h1);
            for (UInt32 i = 0; i < hashCount_; ++i)
            {
                if (counters_[position] != 0u)
                {
                    --counters_[position];
                }
                position += step;
                if (position >= counterCount_)
                {
                    position -= counterCount_;
                }
            }
        }

        /// <summary>检查主哈希对应的 k 个计数器是否全部非零。</summary>
        /// <param name="h1">主哈希。</param>
        /// <returns>全部非零返回 true（可能存在），否则 false（一定不存在）。</returns>
        [[nodiscard]] bool TestHash(UInt64 h1) const noexcept
        {
            SizeType position = ProbeStart(h1);
            const SizeType step = ProbeStep(h1);
            for (UInt32 i = 0; i < hashCount_; ++i)
            {
                if (counters_[position] == 0u)
                {
                    return false;
                }
                position += step;
                if (position >= counterCount_)
                {
                    position -= counterCount_;
                }
            }
            return true;
        }

        /// <summary>把文本视图折叠成主哈希。</summary>
        /// <param name="value">待哈希的文本视图，内容按字节处理，不做字符编码转换。</param>
        /// <returns>64 位主哈希。</returns>
        [[nodiscard]] static UInt64 Hash(StringView value) noexcept
        {
            return CountingBloomDetail::Fnv1a64(value.Data(), value.Length());
        }

    public:
        /// <summary>计数器可表示的最大值；Add 在此值处饱和。</summary>
        static constexpr CounterType MaxCounterValue = std::numeric_limits<CounterType>::max();

        /// <summary>按期望插入量与目标误判率构造过滤器。</summary>
        /// <remarks>
        /// 先由公式算出理论 m，再由理论 m 推导 k；最后分别钳制到
        /// [64, MaxCounterCount] 与 [1, 16]。expectedItems 为 0 时按 1 处理；
        /// 误判率不在 (0,1) 内（含 NaN）时钳制到最近的有效端值。
        /// </remarks>
        /// <param name="expectedItems">预期插入的元素个数。</param>
        /// <param name="falsePositiveRate">目标误判率，理想取值范围为 0 &lt; rate &lt; 1。</param>
        explicit CountingBloomFilter(SizeType expectedItems, double falsePositiveRate = 0.01)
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
            const Float64 theoreticalCounters = std::ceil(-items * std::log(rate) / (ln2 * ln2));

            Float64 clamped = theoreticalCounters;
            if (!(clamped >= static_cast<Float64>(MinCounterCount)))
            {
                clamped = static_cast<Float64>(MinCounterCount);
            }
            if (clamped > static_cast<Float64>(MaxCounterCount))
            {
                clamped = static_cast<Float64>(MaxCounterCount);
            }
            counterCount_ = static_cast<SizeType>(clamped);

            Float64 exactHashes = std::round(theoreticalCounters / items * ln2);
            if (!(exactHashes >= 1.0))
            {
                exactHashes = 1.0;
            }
            if (exactHashes > static_cast<Float64>(MaxHashCount))
            {
                exactHashes = static_cast<Float64>(MaxHashCount);
            }
            hashCount_ = static_cast<UInt32>(exactHashes);

            counters_.assign(counterCount_, 0u);
        }

        /// <summary>插入一个键：对应计数器各加一，并递增估计元素数。</summary>
        /// <remarks>
        /// 重复插入同一个键会被如实累计，因此插入两次后删除一次，该键仍应命中。
        /// 计数器到达 CounterType 最大值后不再增长，饱和的影响见类级备注。
        /// </remarks>
        /// <param name="value">待插入的文本视图，内容不被拷贝。</param>
        void Add(StringView value)
        {
            IncrementHash(Hash(value));
            ++addedCount_;
        }

        /// <summary>删除一个键：对应计数器各减一，并递减估计元素数。</summary>
        /// <remarks>
        /// 先用 Contains 过滤：确认不存在的键直接返回，不修改任何计数器，
        /// 因此重复删除、删除从未插入的键都不会让计数器下溢（0 处饱和）。
        /// 若因假阳性而误判为存在，仍可能误减共享槽位，这是计数布隆的固有代价。
        /// </remarks>
        /// <param name="value">待删除的文本视图，内容不被拷贝。</param>
        void Remove(StringView value)
        {
            const UInt64 h1 = Hash(value);
            if (!TestHash(h1))
            {
                return;
            }
            DecrementHash(h1);
            if (addedCount_ != 0)
            {
                --addedCount_;
            }
        }

        /// <summary>查询键是否可能存在。</summary>
        /// <param name="value">待查询的文本视图。</param>
        /// <returns>false 表示一定不存在；true 表示可能存在。</returns>
        [[nodiscard]] bool Contains(StringView value) const
        {
            return TestHash(Hash(value));
        }

        /// <summary>清空所有计数器与估计元素数，回到刚构造的状态。</summary>
        /// <remarks>计数器逐槽归零，不重新计算 m 与 k。</remarks>
        void Clear() noexcept
        {
            for (CounterType& counter : counters_)
            {
                counter = 0;
            }
            addedCount_ = 0;
        }

        /// <summary>返回估计的当前元素数：Add 增、Remove 减，下限为 0。</summary>
        /// <remarks>
        /// 这是逻辑计数而非去重计数；删除判定为不存在的键不会改变它。
        /// 饱和或哈希碰撞导致的误判可能使它偏离真实值。
        /// </remarks>
        /// <returns>[0, +∞) 区间内的估计值；Clear 后为 0。</returns>
        [[nodiscard]] SizeType AddedCount() const noexcept
        {
            return addedCount_;
        }

        /// <summary>计数器个数 m。</summary>
        /// <remarks>命名沿用 BloomFilter 的 BitCount；每个计数器占 sizeof(CounterType) 字节。</remarks>
        /// <returns>[64, MaxStorageBytes / sizeof(CounterType)] 区间内的计数器个数。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept
        {
            return counterCount_;
        }

        /// <summary>返回计数器数组的存储字节数。</summary>
        /// <returns>BitCount() * sizeof(CounterType) 字节。</returns>
        [[nodiscard]] SizeType MemoryUsageBytes() const noexcept
        {
            return counterCount_ * sizeof(CounterType);
        }

        /// <summary>每个元素的探测次数 k。</summary>
        /// <returns>[1, 16] 区间内的哈希次数。</returns>
        [[nodiscard]] UInt32 HashCount() const noexcept
        {
            return hashCount_;
        }
    };
}  // namespace ASL::Collections
