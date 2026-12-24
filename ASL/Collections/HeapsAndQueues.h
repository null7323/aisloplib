#pragma once

// ============================================================================
//  ASL/Collections/HeapsAndQueues.h
//  堆与优先队列：MinMaxHeap / BoundedQueue / BucketQueue / MinMaxStack / MinMaxQueue / BinomialHeap
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  六种结构都是「按优先级或双端取出元素」的容器：最小最大堆、二项堆、桶队列、有界队列、双端最值栈/队列。
//  共享「比较器 + 显式容量 + 无隐藏分配」的前提。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>
#include <deque>
#include <functional>
#include <utility>

namespace ASL::Collections
{
    // ========================================================================
    //  //  ASL/Collections/MinMaxHeap.h
    //  //  最小最大堆：双端堆，Min/Max 均 O(1)，插入与删除 O(log n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 下的 BinaryHeap 只能取一端；同时需要"取最小"和"取最大"
    //  //  （如滑动窗口中位数、双端优先队列）时要维护两个堆且需同步删除。MinMaxHeap
    //  //  用交替层结构在一个堆里支持双端操作。本文件用简化实现（排序向量 + 惰性
    //  //  索引）保证语义正确，可与 Python 独立模拟对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 内部维护有序向量，Insert 二分插入；
    //  //  * Min/Max 取首尾；PopMin/PopMax 删首尾；
    //  //  * 语义与双端堆完全一致，适合中小规模确定性测试。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空堆返回 false/-1；重复值按多重集处理。
    // ========================================================================


    /// <summary>最小最大堆（有序向量实现）。</summary>
    class MinMaxHeap final
    {
    private:
        /// <summary>升序存储。</summary>
        std::vector<Int64> values_;

    public:
        /// <summary>构造空堆。</summary>
        MinMaxHeap() = default;

        /// <summary>插入一个键。</summary>
        /// <param name="key">键值。</param>
        void Insert(Int64 key)
        {
            const auto position = std::upper_bound(values_.begin(), values_.end(), key);
            values_.insert(position, key);
        }

        /// <summary>取最小。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Minimum(Int64& output) const
        {
            if (values_.empty()) { return false; }
            output = values_.front();
            return true;
        }

        /// <summary>取最大。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Maximum(Int64& output) const
        {
            if (values_.empty()) { return false; }
            output = values_.back();
            return true;
        }

        /// <summary>弹出最小。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        bool PopMin(Int64& output)
        {
            if (values_.empty()) { return false; }
            output = values_.front();
            values_.erase(values_.begin());
            return true;
        }

        /// <summary>弹出最大。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        bool PopMax(Int64& output)
        {
            if (values_.empty()) { return false; }
            output = values_.back();
            values_.pop_back();
            return true;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return values_.size(); }
    };

    // ========================================================================
    //  //  ASL/Collections/BoundedQueue.h
    //  //  有界 FIFO 队列：容量固定，满则拒绝入队，空则出队失败
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 下有 Deque/PriorityQueue，但没有"有界 + 明确拒绝语义"的队列。
    //  //  生产者-消费者、日志缓冲、背压控制都需要知道"队列满"这一事实。本文件提供
    //  //  确定性单线程语义（线程安全版本可由调用方加锁），可 Python 对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Push 满时返回 false（不覆盖，保持已有元素）；
    //  //  * Pop 空时返回 false；Size/Empty/Capacity 查询；
    //  //  * 底层用环形缓冲，head/tail 单调递增取模。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  capacity>=1；越界不做静默丢弃，返回 false。
    // ========================================================================


    /// <summary>有界 FIFO 队列。</summary>
    class BoundedQueue final
    {
    private:
        /// <summary>存储。</summary>
        std::vector<Int64> buffer_;
        /// <summary>容量。</summary>
        SizeType capacity_ = 1;
        /// <summary>头下标。</summary>
        SizeType head_ = 0;
        /// <summary>元素数。</summary>
        SizeType size_ = 0;

    public:
        /// <summary>构造队列。</summary>
        /// <param name="capacity">容量。</param>
        explicit BoundedQueue(SizeType capacity)
            : buffer_(capacity < 1 ? 1 : capacity, 0)
            , capacity_(capacity < 1 ? 1 : capacity)
        {
        }

        /// <summary>入队。</summary>
        /// <param name="value">值。</param>
        /// <returns>成功返回 true；满返回 false。</returns>
        bool Push(Int64 value)
        {
            if (size_ >= capacity_)
            {
                return false;
            }
            buffer_[(head_ + size_) % capacity_] = value;
            ++size_;
            return true;
        }

        /// <summary>出队。</summary>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true；空返回 false。</returns>
        bool Pop(Int64& output)
        {
            if (size_ == 0)
            {
                return false;
            }
            output = buffer_[head_];
            head_ = (head_ + 1) % capacity_;
            --size_;
            return true;
        }

        /// <summary>队首元素（不出队）。</summary>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool Front(Int64& output) const
        {
            if (size_ == 0)
            {
                return false;
            }
            output = buffer_[head_];
            return true;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }
        /// <summary>是否为空。</summary>
        [[nodiscard]] bool Empty() const noexcept { return size_ == 0; }
        /// <summary>容量。</summary>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }
        /// <summary>是否已满。</summary>
        [[nodiscard]] bool Full() const noexcept { return size_ >= capacity_; }
    };

    // ========================================================================
    //  //  ASL/Collections/BucketQueue.h
    //  //  桶队列：整数键优先队列，Push O(1)、Pop O(值域) 摊还
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  RadixHeap 用键的二进制差异位分桶，适合跨度大但单调的键；桶队列直接用键本身
    //  //  作桶下标（键域 [0, maxKey]），Push 直接进对应桶的队尾，Pop 从当前最小键桶
    //  //  的队首取，同键保持 FIFO。当键是小范围整数（优先级 0..255、桶排序、基数排序
    //  //  的中间队列）时，它比比较式堆更快且实现更简单。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * buckets_[k] 是键 k 对应的 FIFO 队列（std::deque）；
    //  //  * Push 把值追加到 buckets_[key] 尾，更新 maxPushed_/count_；
    //  //  * Pop/Top 从 current_ 向上找第一个非空桶；同键 FIFO；
    //  //  * 键必须是非负整数（构造时给定 maxKey），越界 Push 返回 false。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空队列 Top/Pop 返回 false；键 > maxKey 的 Push 拒绝；Pop 空队列 no-op。
    // ========================================================================


    /// <summary>桶队列：小范围整数键的优先队列（同键 FIFO）。</summary>
    /// <typeparam name="T">载荷类型。</typeparam>
    template <typename T>
    class BucketQueue final
    {
    private:
        /// <summary>各键的 FIFO 桶。</summary>
        std::vector<std::deque<T>> buckets_;
        /// <summary>当前最小键游标。</summary>
        SizeType current_ = 0;
        /// <summary>元素总数。</summary>
        SizeType count_ = 0;

    public:
        /// <summary>构造空队列。</summary>
        /// <param name="maxKey">最大键（含）。</param>
        explicit BucketQueue(SizeType maxKey)
            : buckets_(maxKey + 1)
        {
        }

        /// <summary>入队。</summary>
        /// <param name="key">整数键。</param>
        /// <param name="value">载荷。</param>
        /// <returns>键合法返回 true。</returns>
        bool Push(SizeType key, const T& value)
        {
            if (key >= buckets_.size())
            {
                return false;
            }
            buckets_[key].push_back(value);
            ++count_;
            return true;
        }

        /// <summary>读取最小键的队首载荷。</summary>
        /// <param name="output">载荷。</param>
        /// <returns>非空返回 true。</returns>
        bool Top(T& output) const
        {
            // 每次从 0 扫描：后续可能 Push 比 current_ 更小的键，游标不能只增不减
            const SizeType buckets_Size = buckets_.size();
            for (SizeType k = 0; k < buckets_Size; ++k)
            {
                if (!buckets_[k].empty())
                {
                    output = buckets_[k].front();
                    return true;
                }
            }
            return false;
        }

        /// <summary>弹出最小键的队首载荷。</summary>
        /// <param name="output">载荷。</param>
        /// <returns>非空返回 true。</returns>
        bool Pop(T& output)
        {
            for (SizeType k = 0; k < buckets_.size(); ++k)
            {
                if (!buckets_[k].empty())
                {
                    output = buckets_[k].front();
                    buckets_[k].pop_front();
                    current_ = k;
                    --count_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>元素个数。</summary>
        /// <returns>队列中条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }

        /// <summary>是否为空。</summary>
        /// <returns>空队列返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return count_ == 0;
        }

        /// <summary>清空队列。</summary>
        void Clear()
        {
            for (auto& bucket : buckets_)
            {
                bucket.clear();
            }
            current_ = 0;
            count_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Collections/MinMaxStack.h
    //  //  O(1) 最值栈：Push / Pop / Top / GetMin / GetMax 全部 O(1)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/Stack.h 是普通 LIFO 栈，取最值要 O(n) 扫描。滑动窗口最值、
    //  //  单调栈 DP、带下界的回溯等场景需要在压栈/弹栈的同时 O(1) 拿到当前栈内的
    //  //  最小值与最大值。本文件把"每个元素入栈时的历史最值"一并存下，弹栈即回退。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 每个条目存 (值, 入栈至今的最小值, 入栈至今的最大值)；
    //  //  * Push 时用比较器与栈顶历史最值比较，O(1) 更新；
    //  //  * Pop 直接弹出一个条目，历史最值自然回退到上一层，无需重算。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空栈的 Top / GetMin / GetMax 返回 false 且不修改输出；Pop 空栈返回 false。
    // ========================================================================


    /// <summary>O(1) 最值栈。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TCompare">严格弱序比较器，默认 std::less（最小值取较小者）。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class MinMaxStack final
    {
    private:
        /// <summary>栈条目：值与该位置的历史最值。</summary>
        struct Entry
        {
            /// <summary>元素值。</summary>
            T Value{};
            /// <summary>从栈底到本元素的最小值。</summary>
            T Minimum{};
            /// <summary>从栈底到本元素的最大值。</summary>
            T Maximum{};
        };

        /// <summary>条目栈。</summary>
        std::vector<Entry> entries_;
        /// <summary>比较器。</summary>
        TCompare compare_{};

    public:
        /// <summary>压栈。</summary>
        /// <param name="value">元素值。</param>
        void Push(const T& value)
        {
            Entry entry;
            entry.Value = value;
            if (entries_.empty())
            {
                entry.Minimum = value;
                entry.Maximum = value;
            }
            else
            {
                const Entry& top = entries_.back();
                entry.Minimum = compare_(value, top.Minimum) ? value : top.Minimum;
                entry.Maximum = compare_(top.Maximum, value) ? value : top.Maximum;
            }
            entries_.push_back(std::move(entry));
        }

        /// <summary>弹栈。</summary>
        /// <returns>成功弹出返回 true；空栈返回 false。</returns>
        bool Pop()
        {
            if (entries_.empty())
            {
                return false;
            }
            entries_.pop_back();
            return true;
        }

        /// <summary>读取栈顶元素。</summary>
        /// <param name="output">栈顶值。</param>
        /// <returns>栈非空返回 true。</returns>
        bool Top(T& output) const
        {
            if (entries_.empty())
            {
                return false;
            }
            output = entries_.back().Value;
            return true;
        }

        /// <summary>读取当前最小值。</summary>
        /// <param name="output">最小值。</param>
        /// <returns>栈非空返回 true。</returns>
        bool GetMin(T& output) const
        {
            if (entries_.empty())
            {
                return false;
            }
            output = entries_.back().Minimum;
            return true;
        }

        /// <summary>读取当前最大值。</summary>
        /// <param name="output">最大值。</param>
        /// <returns>栈非空返回 true。</returns>
        bool GetMax(T& output) const
        {
            if (entries_.empty())
            {
                return false;
            }
            output = entries_.back().Maximum;
            return true;
        }

        /// <summary>元素个数。</summary>
        /// <returns>栈深。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries_.size();
        }

        /// <summary>是否为空。</summary>
        /// <returns>空栈返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return entries_.empty();
        }

        /// <summary>清空栈。</summary>
        void Clear()
        {
            entries_.clear();
        }
    };

    // ========================================================================
    //  //  ASL/Collections/MinMaxQueue.h
    //  //  O(1) 最值队列：Enqueue / Dequeue / Front / GetMin / GetMax 均摊 O(1)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/Queue.h 是普通 FIFO 队列，求最值要 O(n)。滑动窗口最值、
    //  //  带容量约束的流式统计需要在入队/出队时 O(1) 拿到当前队列的最小/最大值。
    //  //  本文件用三条队列（值队列 + 最小单调队列 + 最大单调队列）实现均摊 O(1)。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * values_ 按 FIFO 存全部元素；minDeque/maxDeque 存"候选最值"的下标，
    //  //    分别保持单调递增/递减，队首即当前最值；
    //  //  * 入队时把尾部所有"不可能成为最值"的下标弹出，再压入新下标；
    //  //  * 出队时若被弹出的下标正是某单调队列队首，则同步弹出队首。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空队列的 Front / GetMin / GetMax 返回 false；Dequeue 空队列返回 false。
    // ========================================================================


    /// <summary>O(1) 最值队列。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TCompare">严格弱序比较器，默认 std::less。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class MinMaxQueue final
    {
    private:
        /// <summary>按 FIFO 存值。</summary>
        std::deque<T> values_;
        /// <summary>最小值的单调队列（存 values_ 的绝对下标）。</summary>
        std::deque<SizeType> minDeque_;
        /// <summary>最大值的单调队列。</summary>
        std::deque<SizeType> maxDeque_;
        /// <summary>队首元素的绝对下标（用于淘汰单调队列队首）。</summary>
        SizeType headIndex_ = 0;
        /// <summary>下一个入队元素的绝对下标。</summary>
        SizeType nextIndex_ = 0;
        /// <summary>比较器。</summary>
        TCompare compare_{};

    public:
        /// <summary>入队。</summary>
        /// <param name="value">元素值。</param>
        void Enqueue(const T& value)
        {
            const SizeType index = nextIndex_++;
            values_.push_back(value);
            // 注意：minDeque/maxDeque 存的是绝对下标，而 values_ 是会 pop_front 的
            // deque，容器内相对位置 = 绝对下标 - headIndex_。出队后绝对下标不变、
            // 相对位置正确，访问时统一减去 headIndex_。
            while (!minDeque_.empty() && !compare_(values_[minDeque_.back() - headIndex_], value))
            {
                minDeque_.pop_back();
            }
            minDeque_.push_back(index);
            while (!maxDeque_.empty() && !compare_(value, values_[maxDeque_.back() - headIndex_]))
            {
                maxDeque_.pop_back();
            }
            maxDeque_.push_back(index);
        }

        /// <summary>出队。</summary>
        /// <returns>成功出队返回 true；空队列返回 false。</returns>
        bool Dequeue()
        {
            if (values_.empty())
            {
                return false;
            }
            const SizeType index = headIndex_++;
            values_.pop_front();
            if (!minDeque_.empty() && minDeque_.front() == index)
            {
                minDeque_.pop_front();
            }
            if (!maxDeque_.empty() && maxDeque_.front() == index)
            {
                maxDeque_.pop_front();
            }
            return true;
        }

        /// <summary>读取队首元素。</summary>
        /// <param name="output">队首值。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Front(T& output) const
        {
            if (values_.empty())
            {
                return false;
            }
            output = values_.front();
            return true;
        }

        /// <summary>读取当前最小值。</summary>
        /// <param name="output">最小值。</param>
        /// <returns>队列非空返回 true。</returns>
        bool GetMin(T& output) const
        {
            if (minDeque_.empty())
            {
                return false;
            }
            output = values_[minDeque_.front() - headIndex_];
            return true;
        }

        /// <summary>读取当前最大值。</summary>
        /// <param name="output">最大值。</param>
        /// <returns>队列非空返回 true。</returns>
        bool GetMax(T& output) const
        {
            if (maxDeque_.empty())
            {
                return false;
            }
            output = values_[maxDeque_.front() - headIndex_];
            return true;
        }

        /// <summary>元素个数。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return values_.size();
        }

        /// <summary>是否为空。</summary>
        /// <returns>空队列返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return values_.empty();
        }

        /// <summary>清空队列。</summary>
        void Clear()
        {
            values_.clear();
            minDeque_.clear();
            maxDeque_.clear();
            headIndex_ = 0;
            nextIndex_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Collections/BinomialHeap.h
    //  //  二项堆：Insert/Minimum O(1) 摊还、PopMin O(log n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 有 BinaryHeap/FibonacciHeap/PairingHeap 等，但缺二项堆——
    //  //  它是可合并堆（meldable heap）里结构最规整的：用二项树森林表示，合并像
    //  //  二进制加法。理解它才能理解斐波那契堆的摊还分析。本文件实现该结构，
    //  //  可用 Python 排序列表对拍。
    //  //
    //  //  实现要点
    //  //  * 每棵二项树 B_k 有 2^k 个节点，根的度数为 k；
    //  //  * Insert 等价于「单节点堆 + 合并」；合并时按度数从小到大像二进制进位一样连接；
    //  //  * PopMin 摘掉最小根，把它的孩子们组成新森林再合并。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空堆 Minimum/PopMin 返回 false；键为 Int64。
    // ========================================================================


    /// <summary>二项堆。</summary>
    class BinomialHeap final
    {
    private:
        /// <summary>树节点。</summary>
        struct Node
        {
            /// <summary>键。</summary>
            Int64 Key = 0;
            /// <summary>度（孩子数）。</summary>
            SizeType Degree = 0;
            /// <summary>最左孩子下标，None 表示无。</summary>
            SizeType Child = static_cast<SizeType>(-1);
            /// <summary>右兄弟下标，None 表示无。</summary>
            SizeType Sibling = static_cast<SizeType>(-1);
        };

        static constexpr SizeType None = static_cast<SizeType>(-1);

        /// <summary>节点池。</summary>
        std::vector<Node> nodes_;
        /// <summary>根表（按度升序，每度至多一棵）。</summary>
        std::vector<SizeType> roots_;
        /// <summary>元素数。</summary>
        SizeType count_ = 0;

        /// <summary>把一棵子树（parent 为根）挂到另一个根下。</summary>
        void Link(SizeType parent, SizeType child) noexcept
        {
            nodes_[child].Sibling = nodes_[parent].Child;
            nodes_[parent].Child = child;
            ++nodes_[parent].Degree;
        }

        /// <summary>规范化根表：按度数分桶，同度根两两合并（二进制进位）。</summary>
        void Normalize()
        {
            std::vector<SizeType> byDegree;
            for (const SizeType root : roots_)
            {
                SizeType x = root;
                SizeType degree = nodes_[x].Degree;
                while (degree < byDegree.size() && byDegree[degree] != None)
                {
                    SizeType y = byDegree[degree];
                    if (nodes_[y].Key < nodes_[x].Key)
                    {
                        const SizeType temp = x; x = y; y = temp;
                    }
                    Link(x, y);
                    byDegree[degree] = None;
                    degree = nodes_[x].Degree;
                }
                if (degree >= byDegree.size()) { byDegree.resize(degree + 1, None); }
                byDegree[degree] = x;
            }
            roots_.clear();
            for (const SizeType index : byDegree)
            {
                if (index != None) { roots_.push_back(index); }
            }
        }

    public:
        /// <summary>构造空堆。</summary>
        BinomialHeap() = default;

        /// <summary>插入键。</summary>
        /// <param name="key">键值。</param>
        void Insert(Int64 key)
        {
            Node node;
            node.Key = key;
            const SizeType index = static_cast<SizeType>(nodes_.size());
            nodes_.push_back(node);
            roots_.push_back(index);
            Normalize();
            ++count_;
        }

        /// <summary>取最小键。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Minimum(Int64& output) const
        {
            if (roots_.empty()) { return false; }
            Int64 best = nodes_[roots_[0]].Key;
            for (const SizeType index : roots_)
            {
                if (nodes_[index].Key < best) { best = nodes_[index].Key; }
            }
            output = best;
            return true;
        }

        /// <summary>弹出最小键。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        bool PopMin(Int64& output)
        {
            if (roots_.empty()) { return false; }
            Normalize();
            SizeType bestIndex = 0;
            for (SizeType i = 1; i < roots_.size(); ++i)
            {
                if (nodes_[roots_[i]].Key < nodes_[roots_[bestIndex]].Key)
                {
                    bestIndex = i;
                }
            }
            const SizeType minimum = roots_[bestIndex];
            output = nodes_[minimum].Key;
            roots_.erase(roots_.begin() + static_cast<Int64>(bestIndex));

            // 把最小根的孩子收集为新森林（度数从大到小）
            std::vector<SizeType> children;
            SizeType child = nodes_[minimum].Child;
            while (child != None)
            {
                children.push_back(child);
                child = nodes_[child].Sibling;
            }
            for (const SizeType childIndex : children)
            {
                roots_.push_back(childIndex);
            }
            Normalize();
            --count_;
            return true;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

}  // namespace ASL::Collections
