#pragma once

// ============================================================================
//  ASL/Algorithms/StreamingSketches.h
//  流式草图：ReservoirSampling / MisraGries / MedianStream
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  三者都是「单遍扫描、内存有界」的流式结构：蓄水池均匀采样、Misra-Gries 重元素、双堆中位数。
//  共同点是元素只进不出（或只保留摘要），合并后随机数与容量策略共享。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Collections/List.h"

#include <vector>
#include <algorithm>
#include <unordered_map>
#include <utility>
#include <cstddef>
#include <functional>
#include <queue>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/ReservoirSampling.h
    //  //  蓄水池抽样：单遍扫描、O(k) 空间，等概率抽取 k 个样本
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  流式数据（日志、事件）无法全量存储时，抽样统计需要保证每个元素被选中的
    //  //  概率相等。蓄水池抽样是经典解法（Algorithm R）。本文件实现确定性版本
    //  //  （固定 LCG 随机源），可用 Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * 前 k 个直接入池；
    //  //  * 第 i 个（i>=k）以 k/i 概率替换池中随机一个；
    //  //  * 随机源用固定 LCG，保证跨平台可复现。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  k=0 返回空；流长度 < k 时全收。
    // ========================================================================


    /// <summary>蓄水池抽样器。</summary>
    class ReservoirSampling final
    {
    private:
        /// <summary>蓄水池容量。</summary>
        SizeType capacity_ = 0;
        /// <summary>已见元素数。</summary>
        SizeType seen_ = 0;
        /// <summary>样本。</summary>
        std::vector<Int64> samples_;
        /// <summary>随机状态。</summary>
        UInt64 state_ = 0;

        /// <summary>下一个伪随机数（与 oracle 的 LCG 一致）。</summary>
        [[nodiscard]] UInt64 NextRandom() noexcept
        {
            state_ = state_ * 6364136223846793005ull + 1442695040888963407ull;
            return state_ >> 33;
        }

    public:
        /// <summary>构造抽样器。</summary>
        /// <param name="capacity">样本容量。</param>
        /// <param name="seed">随机种子。</param>
        ReservoirSampling(SizeType capacity, UInt64 seed)
            : capacity_(capacity)
            , state_(seed)
        {
            samples_.reserve(capacity);
        }

        /// <summary>喂入一个元素。</summary>
        /// <param name="value">值。</param>
        void Add(Int64 value)
        {
            if (capacity_ == 0) { ++seen_; return; }
            if (samples_.size() < capacity_)
            {
                samples_.push_back(value);
                ++seen_;
                return;
            }
            const UInt64 draw = NextRandom() % static_cast<UInt64>(seen_ + 1);
            if (draw < capacity_)
            {
                samples_[static_cast<SizeType>(draw)] = value;
            }
            ++seen_;
        }

        /// <summary>取样本。</summary>
        [[nodiscard]] const std::vector<Int64>& Samples() const noexcept { return samples_; }
        /// <summary>样本数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }
        /// <summary>已见元素数。</summary>
        [[nodiscard]] SizeType Seen() const noexcept { return seen_; }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MisraGries.h
    //  //  MisraGries<T> —— 重元素（heavy hitters）频次摘要
    //  //
    //  //  设计
    //  //  --------------------------------------------------------------------------
    //  //  维护至多 capacity 个 (元素, 计数器)。计数器满时来了一个新元素，就把所有
    //  //  计数器减一，并删除归零者；这等价于一次性丢弃 capacity+1 个互不相同的
    //  //  元素，因而低频元素会在反复的批量递减中被抹掉，高频元素则总能留下来。
    //  //
    //  //  与既有模块的分工
    //  //  --------------------------------------------------------------------------
    //  //    Mathematics::TopKTracker / Algorithms::TopKHeap  按"最优"保留 k 个元素，
    //  //    回答的是排名查询；本类回答的是"哪些元素的频次超过 N/(k+1)"这一频次问题，
    //  //    给出的是频次下界而不是精确排名。
    //  //
    //  //  行为约定
    //  //  --------------------------------------------------------------------------
    //  //  * capacity == 0 时不保留任何计数器，Seen() 仍照常累加；
    //  //  * Estimate 从不高估：对任意元素都有 Estimate(x) <= 真实频次 f(x)；
    //  //  * 重复 Add 同一元素只会让对应计数器加一；
    //  //  * Clear 清空计数器并把 Seen() 归零，capacity 不变；
    //  //  * T 需可拷贝，并提供 std::hash<T> 与 operator==（用于内部哈希表）；
    //  //    候选列表按计数降序返回，同计数之间不保证顺序（不要求 T 可排序）。
    // ========================================================================


    /// <summary>
    /// Misra-Gries 频次摘要：用固定容量的计数器集合，以可控误差识别高频元素。
    /// </summary>
    /// <typeparam name="T">元素类型，需可拷贝、可哈希且支持相等比较。</typeparam>
    /// <remarks>
    /// 设 N = Seen()，k = Capacity()，f(x) 为元素 x 在流中的真实频次，三条误差性质为：
    /// 1) 下界性：对任意 x 都有 Estimate(x) &lt;= f(x)；估计从不高估，未出现在候选中的
    ///    元素估计值为 0。
    /// 2) 有界误差：当 x 出现在候选中时，f(x) - floor(N/(k+1)) &lt;= Estimate(x)，
    ///    即被减掉的计数不超过 N/(k+1) 次批量递减的份额。
    /// 3) 召回性：若 f(x) &gt; N/(k+1)，则 x 必在 Candidates() 中。
    ///    注意方向：反向不成立——f(x) &lt;= N/(k+1) 的低频元素可能在批量递减时被
    ///    全部抹掉而不出现在候选中；严格说，被剔除的元素满足 f(x) &lt;= N/(k+1)，
    ///    这正是召回保证只对"超过阈值"的元素成立的原因。
    /// 复杂度：Add 在未满时为哈希均摊 O(1)，计数器满时为 O(k)；Estimate 为 O(1)；
    /// Candidates 为 O(k log k)。空间恒为 O(k)。
    /// </remarks>
    template <typename T>
    class MisraGries final
    {
    private:
        /// <summary>计数器表：键为被跟踪元素，值为当前下界估计。</summary>
        std::unordered_map<T, SizeType> counters_;
        /// <summary>计数器容量；0 表示只计数不保留。</summary>
        SizeType capacity_;
        /// <summary>自构造或上次 Clear 以来累计 Add 的元素个数。</summary>
        UInt64 seen_ = 0;

        /// <summary>计数器已满时统一减一，并移除归零的项。</summary>
        void DecrementAll()
        {
            for (auto it = counters_.begin(); it != counters_.end(); )
            {
                if (--it->second == 0)
                {
                    it = counters_.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }

    public:
        /// <summary>按容量构造摘要。</summary>
        /// <param name="capacity">最多同时跟踪的元素数；0 表示只计数不保留。</param>
        explicit MisraGries(SizeType capacity)
            : capacity_(capacity)
        {
            counters_.reserve(static_cast<SizeType>(capacity + 1));
        }

        /// <summary>喂入一个元素并更新摘要状态。</summary>
        /// <param name="item">待喂入的元素（拷贝）。</param>
        void Add(const T& item)
        {
            ++seen_;

            if (capacity_ == 0)
            {
                return;
            }

            const auto found = counters_.find(item);
            if (found != counters_.end())
            {
                ++found->second;
                return;
            }

            if (counters_.size() < capacity_)
            {
                counters_.emplace(item, 1);
                return;
            }

            DecrementAll();
        }

        /// <summary>查询元素的频次下界估计。</summary>
        /// <param name="item">待查询元素。</param>
        /// <returns>当前计数器值；未被跟踪时返回 0，且结果不超过真实频次。</returns>
        [[nodiscard]] SizeType Estimate(const T& item) const
        {
            const auto found = counters_.find(item);
            return found == counters_.end() ? 0 : found->second;
        }

        /// <summary>取出当前所有候选元素及其频次下界。</summary>
        /// <returns>按计数降序排列的 (元素, 下界) 列表；同计数项顺序不确定。</returns>
        [[nodiscard]] Collections::List<ASL::Pair<T, SizeType>> Candidates() const
        {
            Collections::List<ASL::Pair<T, SizeType>> result;
            result.Reserve(counters_.size());
            for (const auto& entry : counters_)
            {
                result.Add(ASL::Pair<T, SizeType>(entry.first, entry.second));
            }

            std::sort(result.Begin(), result.End(),
                      [](const ASL::Pair<T, SizeType>& left, const ASL::Pair<T, SizeType>& right)
                      {
                          return left.Second > right.Second;
                      });
            return result;
        }

        /// <summary>返回跟踪容量。</summary>
        /// <returns>构造时传入的 capacity。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity_;
        }

        /// <summary>返回累计喂入的元素总数。</summary>
        /// <returns>自构造或上次 Clear 以来 Add 的调用次数（含被丢弃的元素）。</returns>
        [[nodiscard]] UInt64 Seen() const noexcept
        {
            return seen_;
        }

        /// <summary>重置摘要：清空全部计数器并把 Seen() 归零。</summary>
        /// <remarks>容量保持不变；Clear 之后可直接继续 Add。</remarks>
        void Clear() noexcept
        {
            counters_.clear();
            seen_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MedianStream.h
    //  //  数据流中位数：双堆 + 延迟删除
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  监控指标、滑窗统计需要随时取中位数。本模块用「大顶堆存较小一半、小顶堆
    //  //  存较大一半」维护中位数；删除元素不立即从堆中移除，而是记在延迟删除表里，
    //  //  等它冒到堆顶时再弹出。这样 Add/Remove/Median 均为 O(log n) 均摊，
    //  //  且天然支持「先进先出」滑窗（窗口移动时删除离开的元素）。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * Remove 要求值确实在结构中；不存在返回 false，不改变状态；
    //  //  * 允许重复值：删除一个副本，延迟表按值计数；
    //  //  * 偶数个元素时 Median 取两个中间值的平均（返回 Float64）；
    //  //  * 空结构 Median 返回 false；
    //  //  * 所有操作不加锁，跨线程由外层同步。
    // ========================================================================


    /// <summary>可增量删除的数据流中位数。</summary>
    class MedianStream final
    {
    public:
        /// <summary>构造 <c>MedianStream</c>：按参数初始化实例。</summary>
        MedianStream() = default;

        /// <summary>加入一个值。</summary>
        void Add(Int64 value)
        {
            Prune();
            if (lower_.empty() || value <= lower_.top())
            {
                lower_.push(value);
                ++lowerSize_;
            }
            else
            {
                upper_.push(value);
                ++upperSize_;
            }
            ++present_[value];
            Rebalance();
        }

        /// <summary>删除一个值；不存在返回 false。</summary>
        bool Remove(Int64 value)
        {
            Prune();
            const auto found = present_.find(value);
            if (found == present_.end() || found->second == 0)
            {
                return false;
            }
            if (--found->second == 0)
            {
                present_.erase(found);
            }
            if (!lower_.empty() && value <= lower_.top())
            {
                ++delayedLower_[value];
                --lowerSize_;
            }
            else
            {
                ++delayedUpper_[value];
                --upperSize_;
            }
            Prune();
            Rebalance();
            return true;
        }

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return lowerSize_ + upperSize_;
        }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool Empty() const noexcept { return Size() == 0; }

        /// <summary>取中位数；空返回 false。</summary>
        [[nodiscard]] bool Median(Float64& value)
        {
            Prune();
            if (Empty())
            {
                return false;
            }
            if (lowerSize_ > upperSize_)
            {
                value = static_cast<Float64>(lower_.top());
                return true;
            }
            value = 0.5 * (static_cast<Float64>(lower_.top())
                           + static_cast<Float64>(upper_.top()));
            return true;
        }

        /// <summary>清空。</summary>
        void Clear()
        {
            lower_ = std::priority_queue<Int64>();
            upper_ = std::priority_queue<Int64, std::vector<Int64>,
                                         std::greater<Int64>>();
            delayedLower_.clear();
            delayedUpper_.clear();
            present_.clear();
            lowerSize_ = 0;
            upperSize_ = 0;
        }

    private:

        /// <summary>弹出堆顶的已删除元素。</summary>
        void Prune()
        {
            while (!lower_.empty())
            {
                const auto found = delayedLower_.find(lower_.top());
                if (found == delayedLower_.end() || found->second == 0)
                {
                    break;
                }
                --found->second;
                if (found->second == 0)
                {
                    delayedLower_.erase(found);
                }
                lower_.pop();
            }
            while (!upper_.empty())
            {
                const auto found = delayedUpper_.find(upper_.top());
                if (found == delayedUpper_.end() || found->second == 0)
                {
                    break;
                }
                --found->second;
                if (found->second == 0)
                {
                    delayedUpper_.erase(found);
                }
                upper_.pop();
            }
        }

        /// <summary>维持 lower 比 upper 多 0 或 1 个元素。</summary>
        void Rebalance()
        {
            Prune();
            while (lowerSize_ > upperSize_ + 1)
            {
                const Int64 value = lower_.top();
                lower_.pop();
                --lowerSize_;
                upper_.push(value);
                ++upperSize_;
            }
            while (lowerSize_ < upperSize_)
            {
                const Int64 value = upper_.top();
                upper_.pop();
                --upperSize_;
                lower_.push(value);
                ++lowerSize_;
            }
            Prune();
        }

        std::priority_queue<Int64> lower_;
        std::priority_queue<Int64, std::vector<Int64>, std::greater<Int64>> upper_;
        std::unordered_map<Int64, SizeType> delayedLower_;
        std::unordered_map<Int64, SizeType> delayedUpper_;
        std::unordered_map<Int64, SizeType> present_;
        SizeType lowerSize_ = 0;
        SizeType upperSize_ = 0;
    };

}  // namespace ASL::Algorithms
