#pragma once

// ============================================================================
//  ASL/Collections/DaryHeap.h
//  d 叉堆：可配置分支因子的数组堆，支持 Push/Pop/Top/Update/Remove
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  IndexBinaryHeap 是二叉堆（d=2）。更大的 d 能降低堆高、改善缓存局部性，
//  在 Dijkstra 等"Pop 多、Push 更多"的场景里常比二叉堆快。本文件把分支因子
//  做成模板参数，并内建 id -> 下标映射，直接支持 Update/Remove。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 数组下标 i 的父 (i-1)/d、孩子 d·i+1 .. d·i+d；
//  * Push 上滤、Pop 用末元素填补根后下滤（下滤时选 d 个孩子中最小者）；
//  * Update(id, value) 比较新旧值决定上滤或下滤，O(log_d n)；
//  * Remove(id) 与末元素交换后按方向修复，O(log_d n)。
//
//  边界
//  --------------------------------------------------------------------------
//  d>=2；id 唯一（重复 Push 同一 id 覆盖旧值）；不存在 id 的 Update/Remove
//  返回 false；空堆 Top/Pop 返回 false。
// ============================================================================

#include "../Core/Types.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>d 叉数组堆，带 id 索引。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TId">外部 id 类型。</typeparam>
    /// <typeparam name="D">分支因子，至少 2。</typeparam>
    /// <typeparam name="TCompare">严格弱序比较器。</typeparam>
    template <typename T, typename TId, SizeType D = 4, typename TCompare = std::less<T>>
    class DaryHeap final
    {
    private:
        /// <summary>堆中条目。</summary>
        struct Entry
        {
            /// <summary>值。</summary>
            T Value{};
            /// <summary>外部 id。</summary>
            TId Id{};
        };

        /// <summary>元素数组。</summary>
        std::vector<Entry> data_;
        /// <summary>id -> 数组下标的映射（线性查找，规模小时足够）。</summary>
        std::vector<std::pair<TId, SizeType>> index_;
        /// <summary>比较器。</summary>
        TCompare compare_{};

        /// <summary>父节点下标。</summary>
        [[nodiscard]] static SizeType Parent(SizeType i) noexcept
        {
            return (i == 0) ? 0 : (i - 1) / D;
        }

        /// <summary>第一个孩子下标。</summary>
        [[nodiscard]] static SizeType FirstChild(SizeType i) noexcept
        {
            return i * D + 1;
        }

        /// <summary>更新 id 的下标映射。</summary>
        /// <param name="id">外部 id。</param>
        /// <param name="index">新下标。</param>
        void SetIndex(const TId& id, SizeType index)
        {
            for (auto& entry : index_)
            {
                if (entry.first == id)
                {
                    entry.second = index;
                    return;
                }
            }
            index_.push_back(std::make_pair(id, index));
        }

        /// <summary>删除 id 的映射。</summary>
        /// <param name="id">外部 id。</param>
        void EraseIndex(const TId& id)
        {
            for (SizeType i = 0; i < index_.size(); ++i)
            {
                if (index_[i].first == id)
                {
                    index_[i] = index_.back();
                    index_.pop_back();
                    return;
                }
            }
        }

        /// <summary>上滤。</summary>
        /// <param name="i">起始下标。</param>
        void SiftUp(SizeType i)
        {
            while (i > 0)
            {
                const SizeType parent = Parent(i);
                if (!compare_(data_[i].Value, data_[parent].Value))
                {
                    break;
                }
                std::swap(data_[i], data_[parent]);
                SetIndex(data_[i].Id, i);
                SetIndex(data_[parent].Id, parent);
                i = parent;
            }
        }

        /// <summary>下滤。</summary>
        /// <param name="i">起始下标。</param>
        void SiftDown(SizeType i)
        {
            const SizeType n = data_.size();
            while (true)
            {
                const SizeType first = FirstChild(i);
                if (first >= n)
                {
                    break;
                }
                SizeType best = first;
                const SizeType last = first + D < n ? first + D : n;
                for (SizeType c = first + 1; c < last; ++c)
                {
                    if (compare_(data_[c].Value, data_[best].Value))
                    {
                        best = c;
                    }
                }
                if (!compare_(data_[best].Value, data_[i].Value))
                {
                    break;
                }
                std::swap(data_[i], data_[best]);
                SetIndex(data_[i].Id, i);
                SetIndex(data_[best].Id, best);
                i = best;
            }
        }

    public:
        /// <summary>构造空堆。</summary>
        DaryHeap()
        {
            static_assert(D >= 2, "DaryHeap 的分支因子至少为 2");
        }

        /// <summary>压入或覆盖一个 id 的值。</summary>
        /// <param name="id">外部 id。</param>
        /// <param name="value">值。</param>
        void Push(const TId& id, const T& value)
        {
            SizeType existing = static_cast<SizeType>(-1);
            for (const auto& entry : index_)
            {
                if (entry.first == id)
                {
                    existing = entry.second;
                    break;
                }
            }
            if (existing != static_cast<SizeType>(-1))
            {
                Update(id, value);
                return;
            }
            Entry entry;
            entry.Value = value;
            entry.Id = id;
            const SizeType index = data_.size();
            data_.push_back(entry);
            SetIndex(id, index);
            SiftUp(index);
        }

        /// <summary>读取最小值。</summary>
        /// <param name="output">最小值。</param>
        /// <returns>非空返回 true。</returns>
        bool Top(T& output) const
        {
            if (data_.empty())
            {
                return false;
            }
            output = data_[0].Value;
            return true;
        }

        /// <summary>弹出最小值。</summary>
        /// <param name="output">最小值。</param>
        /// <param name="id">输出 id。</param>
        /// <returns>非空返回 true。</returns>
        bool Pop(T& output, TId& id)
        {
            if (data_.empty())
            {
                return false;
            }
            output = data_[0].Value;
            id = data_[0].Id;
            EraseIndex(id);
            data_[0] = data_.back();
            data_.pop_back();
            if (!data_.empty())
            {
                SetIndex(data_[0].Id, 0);
                SiftDown(0);
            }
            return true;
        }

        /// <summary>更新某 id 的值。</summary>
        /// <param name="id">外部 id。</param>
        /// <param name="value">新值。</param>
        /// <returns>id 存在返回 true。</returns>
        bool Update(const TId& id, const T& value)
        {
            SizeType index = static_cast<SizeType>(-1);
            for (const auto& entry : index_)
            {
                if (entry.first == id)
                {
                    index = entry.second;
                    break;
                }
            }
            if (index == static_cast<SizeType>(-1))
            {
                return false;
            }
            const bool decreased = compare_(value, data_[index].Value);
            data_[index].Value = value;
            if (decreased)
            {
                SiftUp(index);
            }
            else
            {
                SiftDown(index);
            }
            return true;
        }

        /// <summary>删除某 id。</summary>
        /// <param name="id">外部 id。</param>
        /// <returns>存在返回 true。</returns>
        bool Remove(const TId& id)
        {
            SizeType index = static_cast<SizeType>(-1);
            for (const auto& entry : index_)
            {
                if (entry.first == id)
                {
                    index = entry.second;
                    break;
                }
            }
            if (index == static_cast<SizeType>(-1))
            {
                return false;
            }
            EraseIndex(id);
            data_[index] = data_.back();
            data_.pop_back();
            if (index < data_.size())
            {
                SetIndex(data_[index].Id, index);
                // 按新值与父的关系决定上滤或下滤
                if (index > 0 && compare_(data_[index].Value, data_[Parent(index)].Value))
                {
                    SiftUp(index);
                }
                else
                {
                    SiftDown(index);
                }
            }
            return true;
        }

        /// <summary>元素个数。</summary>
        /// <returns>堆大小。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return data_.size();
        }

        /// <summary>是否为空。</summary>
        /// <returns>空堆返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return data_.empty();
        }
    };
}  // namespace ASL::Collections
