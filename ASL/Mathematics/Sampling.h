#pragma once

// ============================================================================
//  ASL/Mathematics/Sampling.h
//  流式抽样与加权选择（Algorithm R / Efraimidis-Spirakis / Vose alias）
//
//  内容
//  --------------------------------------------------------------------------
//    ReservoirSampler<T>        —— 等概率蓄水池，O(k) 内存、一次遍历
//    WeightedReservoirSampler<T>—— 按权重的无放回 A-ES 抽样（key = u^(1/w)）
//    TopKTracker<T>             —— 数据流中保留分数最高的 k 个（最小堆）
//    WeightedPicker<T>          —— Vose alias 法，O(1) 加权有放回抽样
//
//  约定
//  --------------------------------------------------------------------------
//    * 所有随机过程由显式 seed 决定，同输入同 seed 结果可复现；
//    * 非正权重在加权蓄水池里被忽略，在 WeightedPicker 里视为非法参数；
//    * 抽样结果按「重要度」（权重 key / 分数）降序给出，便于直接展示。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <random>
#include <vector>

//  类型约定：被抽样的元素类型由模板参数 T 决定；权重与随机数用 Float64
//  （A-ES 与 alias 表依赖 1/w 的浮点语义）。权重为精确整数时请自行归一化。

namespace ASL::Mathematics
{
    /// <summary>等概率蓄水池抽样（Algorithm R）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class ReservoirSampler final
    {
    private:
        /// <summary>当前样本。</summary>
        std::vector<T> sample_;
        /// <summary>容量。</summary>
        SizeType capacity_ = 0;
        /// <summary>已见元素数。</summary>
        UInt64 seen_ = 0;
        /// <summary>随机数发生器。</summary>
        std::mt19937 generator_;

    public:
        /// <summary>按容量与种子构造。</summary>
        /// <param name="capacity">样本容量，至少 1。</param>
        /// <param name="seed">随机种子。</param>
        explicit ReservoirSampler(SizeType capacity, UInt32 seed = 42)
            : capacity_(capacity), generator_(seed)
        {
            if (capacity == 0)
            {
                ASL::Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
            sample_.reserve(capacity);
        }

        /// <summary>容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>已见元素数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] UInt64 Count() const noexcept { return seen_; }

        /// <summary>当前样本数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType SampleCount() const noexcept { return sample_.size(); }

        /// <summary>是否已装满。</summary>
        /// <returns>装满时 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept { return sample_.size() == capacity_; }

        /// <summary>加入一个元素。</summary>
        /// <param name="item">元素。</param>
        void Add(const T& item)
        {
            ++seen_;
            if (sample_.size() < capacity_)
            {
                sample_.push_back(item);
                return;
            }
            std::uniform_int_distribution<UInt64> pick(0, seen_ - 1);
            const UInt64 slot = pick(generator_);
            if (slot < capacity_) { sample_[static_cast<SizeType>(slot)] = item; }
        }

        /// <summary>取出当前样本副本。</summary>
        /// <returns>样本列表。</returns>
        [[nodiscard]] Collections::List<T> Sample() const
        {
            Collections::List<T> result;
            for (const T& item : sample_) { result.Add(item); }
            return result;
        }

        /// <summary>清空样本与计数。</summary>
        void Clear() noexcept
        {
            sample_.clear();
            seen_ = 0;
        }
    };

    /// <summary>按权重的无放回蓄水池抽样（A-ES / Efraimidis-Spirakis）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class WeightedReservoirSampler final
    {
    private:
        /// <summary>带 key 的样本项。</summary>
        struct Entry
        {
            /// <summary>抽样键，越大越优先。</summary>
            Float64 Key = 0.0;
            /// <summary>元素值。</summary>
            T Item;
        };

        /// <summary>按 key 升序保存的样本。</summary>
        std::vector<Entry> sample_;
        /// <summary>容量。</summary>
        SizeType capacity_ = 0;
        /// <summary>已见元素数。</summary>
        UInt64 seen_ = 0;
        /// <summary>随机数发生器。</summary>
        std::mt19937 generator_;
        /// <summary>(0,1) 均匀随机数。</summary>
        std::uniform_real_distribution<Float64> uniform_;

    public:
        /// <summary>按容量与种子构造。</summary>
        /// <param name="capacity">样本容量，至少 1。</param>
        /// <param name="seed">随机种子。</param>
        explicit WeightedReservoirSampler(SizeType capacity, UInt32 seed = 42)
            : capacity_(capacity), generator_(seed), uniform_(0.0, 1.0)
        {
            if (capacity == 0)
            {
                ASL::Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
            sample_.reserve(capacity);
        }

        /// <summary>容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>已见元素数（含被忽略的非正权重）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] UInt64 Count() const noexcept { return seen_; }

        /// <summary>当前样本数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType SampleCount() const noexcept { return sample_.size(); }

        /// <summary>加入带权重的元素；权重非正时忽略。</summary>
        /// <param name="item">元素。</param>
        /// <param name="weight">正权重。</param>
        void Add(const T& item, Float64 weight)
        {
            ++seen_;
            if (!(weight > 0.0)) { return; }
            Float64 unit = uniform_(generator_);
            if (unit <= 0.0) { unit = 1e-12; }
            const Float64 key = std::pow(unit, 1.0 / weight);
            Entry entry;
            entry.Key = key;
            entry.Item = item;
            if (sample_.size() < capacity_)
            {
                sample_.push_back(entry);
                std::sort(sample_.begin(), sample_.end(),
                          [](const Entry& a, const Entry& b) { return a.Key < b.Key; });
            }
            else if (key > sample_.front().Key)
            {
                sample_.front() = entry;
                std::sort(sample_.begin(), sample_.end(),
                          [](const Entry& a, const Entry& b) { return a.Key < b.Key; });
            }
        }

        /// <summary>按权重优先级降序取出样本。</summary>
        /// <returns>样本列表。</returns>
        [[nodiscard]] Collections::List<T> Sample() const
        {
            std::vector<Entry> ordered = sample_;
            std::stable_sort(ordered.begin(), ordered.end(),
                             [](const Entry& a, const Entry& b) { return a.Key > b.Key; });
            Collections::List<T> result;
            for (const Entry& entry : ordered) { result.Add(entry.Item); }
            return result;
        }

        /// <summary>清空样本与计数。</summary>
        void Clear() noexcept
        {
            sample_.clear();
            seen_ = 0;
        }
    };

    /// <summary>数据流 Top-K（按分数保留最大的 k 个）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class TopKTracker final
    {
    private:
        /// <summary>堆项。</summary>
        struct Entry
        {
            /// <summary>分数。</summary>
            Float64 Score = 0.0;
            /// <summary>元素。</summary>
            T Item;
        };

        /// <summary>按分数构造最小堆。</summary>
        struct GreaterScore
        {
            /// <summary>比较分数。</summary>
            /// <param name="left">项 A。</param>
            /// <param name="right">项 B。</param>
            /// <returns>left 分数更大时 true。</returns>
            bool operator()(const Entry& left, const Entry& right) const noexcept
            {
                return left.Score > right.Score;
            }
        };

        /// <summary>最小堆。</summary>
        std::priority_queue<Entry, std::vector<Entry>, GreaterScore> heap_;
        /// <summary>容量。</summary>
        SizeType capacity_ = 0;

    public:
        /// <summary>按容量构造。</summary>
        /// <param name="capacity">保留个数，至少 1。</param>
        explicit TopKTracker(SizeType capacity) : capacity_(capacity)
        {
            if (capacity == 0)
            {
                ASL::Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
        }

        /// <summary>容量。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>当前保留个数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return heap_.size(); }

        /// <summary>加入一个带分数的元素。</summary>
        /// <param name="item">元素。</param>
        /// <param name="score">分数。</param>
        void Add(const T& item, Float64 score)
        {
            Entry entry;
            entry.Score = score;
            entry.Item = item;
            if (heap_.size() < capacity_) { heap_.push(entry); }
            else if (score > heap_.top().Score)
            {
                heap_.pop();
                heap_.push(entry);
            }
        }

        /// <summary>按分数降序取出元素。</summary>
        /// <returns>元素列表。</returns>
        [[nodiscard]] Collections::List<T> Items() const
        {
            std::vector<Entry> ordered;
            std::priority_queue<Entry, std::vector<Entry>, GreaterScore> copy = heap_;
            while (!copy.empty())
            {
                ordered.push_back(copy.top());
                copy.pop();
            }
            std::stable_sort(ordered.begin(), ordered.end(),
                             [](const Entry& a, const Entry& b)
                             { return a.Score > b.Score; });
            Collections::List<T> result;
            for (const Entry& entry : ordered) { result.Add(entry.Item); }
            return result;
        }

        /// <summary>按分数降序取出分数。</summary>
        /// <returns>分数列表。</returns>
        [[nodiscard]] Collections::List<Float64> Scores() const
        {
            std::vector<Float64> values;
            std::priority_queue<Entry, std::vector<Entry>, GreaterScore> copy = heap_;
            while (!copy.empty())
            {
                values.push_back(copy.top().Score);
                copy.pop();
            }
            std::sort(values.begin(), values.end(), std::greater<Float64>());
            Collections::List<Float64> result;
            for (Float64 value : values) { result.Add(value); }
            return result;
        }

        /// <summary>清空。</summary>
        void Clear() noexcept
        {
            std::priority_queue<Entry, std::vector<Entry>, GreaterScore> empty;
            heap_.swap(empty);
        }
    };

    /// <summary>Vose alias 法加权有放回抽样（O(1) 每次取样）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class WeightedPicker final
    {
    private:
        /// <summary>候选元素。</summary>
        std::vector<T> items_;
        /// <summary>别名表。</summary>
        std::vector<SizeType> alias_;
        /// <summary>概率表。</summary>
        std::vector<Float64> probability_;
        /// <summary>随机数发生器。</summary>
        std::mt19937 generator_;
        /// <summary>(0,1) 均匀随机数。</summary>
        std::uniform_real_distribution<Float64> uniform_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>按种子构造。</summary>
        /// <param name="seed">随机种子。</param>
        explicit WeightedPicker(UInt32 seed = 42)
            : generator_(seed), uniform_(0.0, 1.0)
        {}

        /// <summary>由元素与权重构造别名表。</summary>
        /// <param name="items">候选元素。</param>
        /// <param name="weights">对应正权重。</param>
        void Fit(const Collections::List<T>& items,
                 const Collections::List<Float64>& weights)
        {
            const SizeType n = items.Count();
            if (n == 0 || weights.Count() != n)
            {
                ASL::Runtime::ThrowHelpers::ThrowArgumentOutOfRange("items/weights");
            }
            std::vector<Float64> scaled(n, 0.0);
            Float64 total = 0.0;
            for (SizeType i = 0; i < n; ++i)
            {
                if (!(weights[i] > 0.0) || !std::isfinite(weights[i]))
                {
                    ASL::Runtime::ThrowHelpers::ThrowArgumentOutOfRange("weights");
                }
                total += weights[i];
            }
            for (SizeType i = 0; i < n; ++i)
            {
                scaled[i] = weights[i] * static_cast<Float64>(n) / total;
            }
            items_.clear();
            alias_.assign(n, 0);
            probability_.assign(n, 1.0);
            for (SizeType i = 0; i < n; ++i) { items_.push_back(items[i]); }
            std::vector<SizeType> small;
            std::vector<SizeType> large;
            for (SizeType i = 0; i < n; ++i)
            {
                if (scaled[i] < 1.0) { small.push_back(i); }
                else { large.push_back(i); }
            }
            while (!small.empty() && !large.empty())
            {
                const SizeType low = small.back();
                small.pop_back();
                const SizeType high = large.back();
                large.pop_back();
                probability_[low] = scaled[low];
                alias_[low] = high;
                scaled[high] = scaled[high] + scaled[low] - 1.0;
                if (scaled[high] < 1.0) { small.push_back(high); }
                else { large.push_back(high); }
            }
            while (!large.empty()) { probability_[large.back()] = 1.0; large.pop_back(); }
            while (!small.empty()) { probability_[small.back()] = 1.0; small.pop_back(); }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>候选元素个数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return items_.size(); }

        /// <summary>抽取一个元素。</summary>
        /// <returns>抽中的元素引用。</returns>
        [[nodiscard]] const T& Next()
        {
            if (!fitted_)
            {
                ASL::Runtime::ThrowHelpers::ThrowInvalidOperation("WeightedPicker is not fitted");
            }
            std::uniform_int_distribution<SizeType> pick(0, items_.size() - 1);
            const SizeType column = pick(generator_);
            const SizeType chosen = uniform_(generator_) < probability_[column]
                                    ? column : alias_[column];
            return items_[chosen];
        }
    };
}
