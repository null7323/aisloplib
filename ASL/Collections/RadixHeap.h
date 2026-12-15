#pragma once

// ============================================================================
//  ASL/Collections/RadixHeap.h
//  基数堆（Radix Heap）：单调非减键的最小堆，摊还 O(1) Push / O(log C) Pop
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  IndexBinaryHeap / LeftistHeap / PairingHeap 都支持任意顺序的键。基数堆牺牲
//  "任意顺序"换取速度：要求插入键不小于上次弹出的键（Dijkstra 的松弛天然满足），
//  用键的二进制最高差异位分桶，Push 摊还 O(1)、Pop 摊还 O(log C)（C 为键域跨度），
//  在大规模最短路里明显快于比较式堆。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 桶 b[0..65]：桶 i 存"与当前最小键的最高差异位为 i"的 (键, 值)；
//  * Pop 取 b[0] 的元素；b[0] 空时找最小的非空桶 i，把 last 更新为桶内最小键，
//    再把整个桶按新的 last 重新分配到各桶；
//  * Push 的新键必须 >= last，放进 b[bit(key XOR last)]。
//
//  边界
//  --------------------------------------------------------------------------
//  键为 64 位无符号整数，值类型 T 需可默认构造；插入键小于 last 返回 false。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>基数堆：单调非减键的最小堆。</summary>
    /// <typeparam name="T">载荷类型。</typeparam>
    template <typename T>
    class RadixHeap final
    {
    private:
        /// <summary>桶内条目。</summary>
        struct Entry
        {
            /// <summary>键。</summary>
            UInt64 Key = 0;
            /// <summary>载荷。</summary>
            T Value{};
        };

        /// <summary>桶数组，下标为键与 last 的最高差异位。</summary>
        std::vector<std::vector<Entry>> buckets_;
        /// <summary>上次弹出的键，也是当前最小键下界。</summary>
        UInt64 last_ = 0;
        /// <summary>元素个数。</summary>
        SizeType count_ = 0;

        /// <summary>计算键相对下界 last 的桶号：桶 0 仅存 key==last，
        /// 桶 i 存 2^(i-1) &lt;= key-last &lt; 2^i。</summary>
        /// <param name="key">键。</param>
        /// <param name="last">当前下界。</param>
        /// <returns>桶号 0..64。</returns>
        [[nodiscard]] static UInt64 BucketOf(UInt64 key, UInt64 last) noexcept
        {
            const UInt64 delta = key - last;   // Push 保证 key >= last
            if (delta == 0)
            {
                return 0;
            }
            UInt64 bit = 1;
            UInt64 probe = delta;
            while (probe > 1)
            {
                probe >>= 1;
                ++bit;
            }
            return bit;
        }

        /// <summary>把 b[0] 之外的某个桶按新 last 重新分配。</summary>
        /// <param name="index">桶下标。</param>
        void Redistribute(SizeType index)
        {
            std::vector<Entry> old = std::move(buckets_[index]);
            buckets_[index].clear();
            UInt64 minimum = old.front().Key;
            for (const Entry& entry : old)
            {
                if (entry.Key < minimum)
                {
                    minimum = entry.Key;
                }
            }
            last_ = minimum;
            for (Entry& entry : old)
            {
                buckets_[static_cast<SizeType>(BucketOf(entry.Key, last_))].push_back(std::move(entry));
            }
        }

    public:
        /// <summary>构造空堆，last 初始化为 0。</summary>
        /// <param name="initialLast">初始键下界。</param>
        explicit RadixHeap(UInt64 initialLast = 0)
            : last_(initialLast)
        {
            buckets_.resize(65);
        }

        /// <summary>插入键与载荷。</summary>
        /// <param name="key">键，必须不小于上次弹出的键。</param>
        /// <param name="value">载荷。</param>
        /// <returns>键合法返回 true。</returns>
        bool Push(UInt64 key, const T& value)
        {
            if (key < last_)
            {
                return false;
            }
            Entry entry;
            entry.Key = key;
            entry.Value = value;
            buckets_[static_cast<SizeType>(BucketOf(key, last_))].push_back(std::move(entry));
            ++count_;
            return true;
        }

        /// <summary>弹出最小键的载荷。</summary>
        /// <param name="key">输出键。</param>
        /// <param name="value">输出载荷。</param>
        /// <returns>堆非空返回 true。</returns>
        bool Pop(UInt64& key, T& value)
        {
            if (count_ == 0)
            {
                return false;
            }
            if (buckets_[0].empty())
            {
                SizeType index = 1;
                while (index < buckets_.size() && buckets_[index].empty())
                {
                    ++index;
                }
                Redistribute(index);
            }
            Entry entry = std::move(buckets_[0].back());
            buckets_[0].pop_back();
            key = entry.Key;
            value = entry.Value;
            last_ = entry.Key;
            --count_;
            return true;
        }

        /// <summary>读取最小键与载荷（不弹出）。</summary>
        /// <param name="key">输出键。</param>
        /// <param name="value">输出载荷。</param>
        /// <returns>堆非空返回 true。</returns>
        bool Top(UInt64& key, T& value) const
        {
            if (count_ == 0)
            {
                return false;
            }
            if (buckets_[0].empty())
            {
                SizeType index = 1;
                while (index < buckets_.size() && buckets_[index].empty())
                {
                    ++index;
                }
                const Entry* best = nullptr;
                for (const Entry& entry : buckets_[index])
                {
                    if (best == nullptr || entry.Key < best->Key)
                    {
                        best = &entry;
                    }
                }
                key = best->Key;
                value = best->Value;
                return true;
            }
            const Entry& entry = buckets_[0].back();
            key = entry.Key;
            value = entry.Value;
            return true;
        }

        /// <summary>元素个数。</summary>
        /// <returns>堆中条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }

        /// <summary>是否为空。</summary>
        /// <returns>空堆返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return count_ == 0;
        }
    };
}  // namespace ASL::Collections
