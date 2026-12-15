#pragma once

/// <summary>
/// ASL/Mathematics/CountMinSketch.h
/// FrequencySketch —— Count-Min Sketch 近似频数估计（Cormode &amp; Muthukrishnan, 2005）
/// </summary>
/// <remarks>
/// 为什么需要它
/// 精确统计每个键的出现次数必须为每个键保存一个计数器，内存随不同键的数量线性增长。
/// Count-Min Sketch 只用 width × depth 个计数器就能回答「某键大约出现过几次」，
/// 空间与键基数无关，且满足单向误差保证：估计值只会高估，永远不会低估。
/// </remarks>
/// <remarks>
/// 数学依据
/// 用 depth 个独立的哈希函数把每个键映射到 depth 行中的各一个桶，每次出现把命中的
/// 计数器加一。查询时取这 depth 个计数器的最小值：
///     a_hat = min_i C[i, h_i(key)]
/// 因为任何键的更新一定会命中自己那 depth 个桶，所以每个桶的值都不小于真实频数，
/// 取最小只会更贴近真值，从而保证 a_hat >= a。其余键的碰撞只会把计数器抬得更高。
/// 取 width = ceil(e / epsilon)、depth = ceil(ln(1 / delta)) 时，误差不超过
/// epsilon·N 的概率至少为 1 - delta。
/// </remarks>
/// <remarks>
/// 命名说明
/// 本命名空间已存在模板版 CountMinSketch&lt;T, THash&gt;（见 Sketches.h），
/// 两者算法相同但契约不同（本类固定 StringView / UInt64 键、不抛异常、计数饱和）。
/// 同名类模板与非模板类属于重定义，无法共存，故本类命名为 FrequencySketch。
/// </remarks>
/// <remarks>
/// 确定性
/// 键先折叠成 64 位哈希（字符串走 FNV-1a），第 i 行的种子为
/// splitmix64(h ^ (i * 0x9E3779B97F4A7C15))，桶下标为该种子对 width 取模。
/// 全程无随机数、无进程内状态：同样的插入序列在不同进程中得到同样的草图，
/// 结构参数相同的草图可以按位相加合并。
/// </remarks>
/// <remarks>
/// 线程安全
/// 无内部同步：同一实例的并发 Add / Merge 属于数据竞争，需要调用方加锁。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>Count-Min Sketch：只高估不低估的近似频数统计（StringView / UInt64 键）。</summary>
    /// <remarks>
    /// 溢出策略：所有计数器做饱和加法，累加到 <c>UInt64</c> 上限后保持不变，
    /// 绝不回绕。回绕会让「最热」的计数器突然变成接近 0 的小值，直接破坏
    /// 「只高估」这一核心保证；宁可停在最大值上，让误差保持单向。
    /// </remarks>
    class FrequencySketch final
    {
    private:
        /// <summary>宽度上限：1 &lt;&lt; 20 个计数器 / 行。</summary>
        static constexpr SizeType MaxWidth = static_cast<SizeType>(1) << 20;

        /// <summary>深度上限：最多 32 个哈希函数。</summary>
        static constexpr SizeType MaxDepth = 32;

        /// <summary>字符串键的域标签，用于回避整数 123 与字符串 "123" 这类自然碰撞。</summary>
        /// <remarks>
        /// 注意：XOR 常量与 SplitMix64 都是双射，而整数域覆盖全部 64 位取值，
        /// 所以对任意字符串键的哈希，都存在某个整数键逐行落在同一组槽位。
        /// 域标签只让常见写法不再撞车，不提供密码学或硬隔离保证；调用方若需要
        /// 严格分域，应自行给字符串键加一个固定前缀后再传入。
        /// </remarks>
        static constexpr UInt64 StringDomainTag = 0x535452494E475F31ull;

        /// <summary>整数键的域标签（同上，仅回避自然碰撞，不构成硬隔离）。</summary>
        static constexpr UInt64 NumberDomainTag = 0x4E554D4245525F31ull;

        /// <summary>计数器表：width × depth 个 UInt64，行优先存放。</summary>
        std::vector<UInt64> counters_;

        /// <summary>每行计数器数（构造时已钳制到 [1, MaxWidth]）。</summary>
        SizeType width_ = 1;

        /// <summary>行数 / 哈希函数个数（构造时已钳制到 [1, MaxDepth]）。</summary>
        SizeType depth_ = 1;

        /// <summary>累计加入的计数总量（饱和，不会回绕）。</summary>
        UInt64 total_ = 0;

        /// <summary>把宽度钳制到 [1, MaxWidth]。</summary>
        /// <param name="width">请求的宽度。</param>
        /// <returns>钳制后的宽度。</returns>
        [[nodiscard]] static constexpr SizeType ClampWidth(SizeType width) noexcept
        {
            if (width < 1)
            {
                return 1;
            }
            return width > MaxWidth ? MaxWidth : width;
        }

        /// <summary>把深度钳制到 [1, MaxDepth]。</summary>
        /// <param name="depth">请求的深度。</param>
        /// <returns>钳制后的深度。</returns>
        [[nodiscard]] static constexpr SizeType ClampDepth(SizeType depth) noexcept
        {
            if (depth < 1)
            {
                return 1;
            }
            return depth > MaxDepth ? MaxDepth : depth;
        }

        /// <summary>splitmix64 终态混合：把任意 64 位输入雪崩成均匀分布。</summary>
        /// <param name="value">输入。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt64 SplitMix64(UInt64 value) noexcept
        {
            value += 0x9E3779B97F4A7C15ull;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }

        /// <summary>字符串键 -&gt; 64 位哈希（FNV-1a，再做一次域分离混合）。</summary>
        /// <param name="value">键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 HashBytes(StringView value) noexcept
        {
            UInt64 hash = 0xCBF29CE484222325ull;
            const char* data = value.Data();
            const SizeType length = value.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<UInt64>(static_cast<UInt8>(data[i]));
                hash *= 0x100000001B3ull;
            }
            return SplitMix64(hash ^ StringDomainTag);
        }

        /// <summary>整数键 -&gt; 64 位哈希。</summary>
        /// <param name="value">键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 HashNumber(UInt64 value) noexcept
        {
            return SplitMix64(value ^ NumberDomainTag);
        }

        /// <summary>第 row 行的哈希种子。</summary>
        /// <param name="hash">键的主哈希。</param>
        /// <param name="row">行下标。</param>
        /// <returns>该行的种子。</returns>
        [[nodiscard]] static UInt64 RowSeed(UInt64 hash, SizeType row) noexcept
        {
            return SplitMix64(hash ^ (static_cast<UInt64>(row) * 0x9E3779B97F4A7C15ull));
        }

        /// <summary>键在第 row 行命中的计数器下标（行优先偏移）。</summary>
        /// <param name="hash">键的主哈希。</param>
        /// <param name="row">行下标。</param>
        /// <returns>计数器在 counters_ 中的下标。</returns>
        [[nodiscard]] SizeType Slot(UInt64 hash, SizeType row) const noexcept
        {
            return row * width_ + static_cast<SizeType>(RowSeed(hash, row) % static_cast<UInt64>(width_));
        }

        /// <summary>饱和加法：溢出时停在 UInt64 上限，不回绕。</summary>
        /// <param name="cell">被累加的计数器。</param>
        /// <param name="count">增量。</param>
        static void SaturatingAdd(UInt64& cell, UInt64 count) noexcept
        {
            const UInt64 maximum = std::numeric_limits<UInt64>::max();
            if (maximum - cell < count)
            {
                cell = maximum;
            }
            else
            {
                cell += count;
            }
        }

        /// <summary>按哈希累加 count（饱和）。</summary>
        /// <param name="hash">键的主哈希。</param>
        /// <param name="count">增量。</param>
        void AddHashed(UInt64 hash, UInt64 count) noexcept
        {
            for (SizeType row = 0; row < depth_; ++row)
            {
                SaturatingAdd(counters_[Slot(hash, row)], count);
            }
            SaturatingAdd(total_, count);
        }

        /// <summary>按哈希取各行计数器的下界（最小值）。</summary>
        /// <param name="hash">键的主哈希。</param>
        /// <returns>估计频数。</returns>
        [[nodiscard]] UInt64 EstimateHashed(UInt64 hash) const noexcept
        {
            UInt64 minimum = std::numeric_limits<UInt64>::max();
            for (SizeType row = 0; row < depth_; ++row)
            {
                const UInt64 cell = counters_[Slot(hash, row)];
                if (cell < minimum)
                {
                    minimum = cell;
                }
            }
            return minimum;
        }

    public:
        /// <summary>按结构参数构造（两个参数都会被钳制到合法范围，不抛异常）。</summary>
        /// <param name="width">每行计数器数，钳制到 [1, 1048576]。</param>
        /// <param name="depth">行数（哈希函数个数），钳制到 [1, 32]。</param>
        explicit FrequencySketch(SizeType width = 2048, SizeType depth = 5)
            : counters_(ClampWidth(width) * ClampDepth(depth), 0ull)
            , width_(ClampWidth(width))
            , depth_(ClampDepth(depth))
        {
        }

        /// <summary>增加字符串键的频数。</summary>
        /// <param name="value">键。</param>
        /// <param name="count">增量，默认 1。</param>
        void Add(StringView value, UInt64 count = 1)
        {
            AddHashed(HashBytes(value), count);
        }

        /// <summary>增加整数键的频数。</summary>
        /// <param name="value">键。</param>
        /// <param name="count">增量，默认 1。</param>
        void Add(UInt64 value, UInt64 count = 1)
        {
            AddHashed(HashNumber(value), count);
        }

        /// <summary>估计字符串键的频数（只会高估，不会低估）。</summary>
        /// <param name="value">键。</param>
        /// <returns>估计频数；未插入过的键返回一个非负的小值。</returns>
        [[nodiscard]] UInt64 Estimate(StringView value) const
        {
            return EstimateHashed(HashBytes(value));
        }

        /// <summary>估计整数键的频数（只会高估，不会低估）。</summary>
        /// <param name="value">键。</param>
        /// <returns>估计频数；未插入过的键返回一个非负的小值。</returns>
        [[nodiscard]] UInt64 Estimate(UInt64 value) const
        {
            return EstimateHashed(HashNumber(value));
        }

        /// <summary>合并另一个结构参数相同的草图（逐格饱和相加）。</summary>
        /// <param name="other">另一个草图。</param>
        /// <returns>宽度或深度不一致时返回 false，且不修改自身；否则返回 true。</returns>
        [[nodiscard]] bool Merge(const FrequencySketch& other)
        {
            if (other.width_ != width_ || other.depth_ != depth_)
            {
                return false;
            }

            const SizeType cells = counters_.size();
            for (SizeType i = 0; i < cells; ++i)
            {
                SaturatingAdd(counters_[i], other.counters_[i]);
            }
            SaturatingAdd(total_, other.total_);
            return true;
        }

        /// <summary>每行计数器数。</summary>
        /// <returns>宽度。</returns>
        [[nodiscard]] SizeType Width() const noexcept { return width_; }

        /// <summary>行数（哈希函数个数）。</summary>
        /// <returns>深度。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }

        /// <summary>累计加入的计数总量。</summary>
        /// <returns>总量（饱和到 UInt64 上限）。</returns>
        [[nodiscard]] UInt64 TotalCount() const noexcept { return total_; }

        /// <summary>清空所有计数器与总量，保持宽度 / 深度不变。</summary>
        void Reset() noexcept
        {
            std::fill(counters_.begin(), counters_.end(), 0ull);
            total_ = 0;
        }
    };

}  // namespace ASL::Mathematics
