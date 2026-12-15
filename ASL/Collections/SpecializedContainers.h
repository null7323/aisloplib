#pragma once

// ============================================================================
//  ASL/Collections/SpecializedContainers.h
//  专用容器与过滤器：LsmMemTable / CuckooFilterLite / IteratorAccess
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  LSM 内存表、布谷鸟过滤器、迭代器访问适配都以「非常规存储布局」换取特定操作更快，共享容量与失效判定约定。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Collections
{
    // ========================================================================
    //  //  ASL/Collections/LsmMemTable.h
    //  //  LSM 内存表：有序键集合 + 范围计数（可刷盘前的驻留结构）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  LSM-Tree（LevelDB/RocksDB）的写入路径是：先写 WAL，再进内存表（MemTable），
    //  //  满了刷盘。内存表常用跳表或有序数组。本文件实现有序数组版（小规模高效），
    //  //  支持范围计数，可用 Python 集合对拍。
    //  //
    //  //  实现要点
    //  //  * 有序 vector 存键，插入二分定位去重；
    //  //  * Contains 二分查找；
    //  //  * RangeCount(key) 返回 <= key 的键数（前缀和语义，便于刷盘分段）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  重复插入幂等；键为 Int64。
    // ========================================================================


    /// <summary>LSM 内存表。</summary>
    class LsmMemTable final
    {
    private:
        /// <summary>有序键。</summary>
        std::vector<Int64> keys_;

    public:
        /// <summary>构造空表。</summary>
        LsmMemTable() = default;

        /// <summary>写入键。</summary>
        /// <param name="key">键。</param>
        void Put(Int64 key)
        {
            const auto position = std::lower_bound(keys_.begin(), keys_.end(), key);
            if (position == keys_.end() || *position != key)
            {
                keys_.insert(position, key);
            }
        }

        /// <summary>查询键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 key) const noexcept
        {
            return std::binary_search(keys_.begin(), keys_.end(), key);
        }

        /// <summary>统计 &lt;= key 的键数。</summary>
        /// <param name="key">上界（含）。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType RangeCount(Int64 key) const noexcept
        {
            const auto upper = std::upper_bound(keys_.begin(), keys_.end(), key);
            return static_cast<SizeType>(upper - keys_.begin());
        }

        /// <summary>键数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return keys_.size(); }
    };

    // ========================================================================
    //  //  ASL/Collections/CuckooFilterLite.h
    //  //  布谷鸟过滤器（简化版）：固定 4 槽桶 + 双哈希，无淘汰踢出
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 有 BloomFilter/CountingBloomFilter，但布谷鸟过滤器支持删除且
    //  //  查询无假阴性（只有假阳性），空间效率更高。完整版需要"踢出重定位"，本文件
    //  //  实现简化版：两个候选桶有空槽就放，都满则插入失败（不踢出），语义确定、
    //  //  可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * h1(v)=v%bucketCount，h2(v)=(v/bucketCount)%bucketCount；
    //  //  * 每桶 4 槽，0 表示空；
    //  //  * 查询：任一候选桶包含该值即"可能存在"。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  插入满返回 false（不覆盖）；删除未实现（简化版）。
    // ========================================================================


    /// <summary>布谷鸟过滤器（简化版）。</summary>
    class CuckooFilterLite final
    {
    private:
        /// <summary>每桶槽数。</summary>
        static constexpr SizeType Slots = 4;
        /// <summary>桶存储（bucketCount * Slots）。</summary>
        std::vector<Int64> slots_;
        /// <summary>桶数量。</summary>
        SizeType bucketCount_ = 1;

        /// <summary>第一候选桶。</summary>
        [[nodiscard]] SizeType FirstBucket(Int64 value) const noexcept
        {
            return static_cast<SizeType>(value % static_cast<Int64>(bucketCount_));
        }

        /// <summary>第二候选桶。</summary>
        [[nodiscard]] SizeType SecondBucket(Int64 value) const noexcept
        {
            return static_cast<SizeType>((value / static_cast<Int64>(bucketCount_))
                % static_cast<Int64>(bucketCount_));
        }

        /// <summary>桶内是否有空槽。</summary>
        [[nodiscard]] bool HasEmpty(SizeType bucket) const noexcept
        {
            for (SizeType i = 0; i < Slots; ++i)
            {
                if (slots_[bucket * Slots + i] == 0) { return true; }
            }
            return false;
        }

        /// <summary>桶内是否含值。</summary>
        [[nodiscard]] bool BucketContains(SizeType bucket, Int64 value) const noexcept
        {
            for (SizeType i = 0; i < Slots; ++i)
            {
                if (slots_[bucket * Slots + i] == value) { return true; }
            }
            return false;
        }

    public:
        /// <summary>构造过滤器。</summary>
        /// <param name="bucketCount">桶数量。</param>
        explicit CuckooFilterLite(SizeType bucketCount)
            : slots_((bucketCount < 1 ? 1 : bucketCount) * Slots, 0)
            , bucketCount_(bucketCount < 1 ? 1 : bucketCount)
        {
        }

        /// <summary>插入。</summary>
        /// <param name="value">非零值。</param>
        /// <returns>成功返回 true；两桶皆满返回 false。</returns>
        bool Insert(Int64 value)
        {
            if (value == 0) { return false; }
            const SizeType first = FirstBucket(value);
            const SizeType second = SecondBucket(value);
            if (BucketContains(first, value) || BucketContains(second, value))
            {
                return true;   // 幂等
            }
            for (const SizeType bucket : {first, second})
            {
                if (HasEmpty(bucket))
                {
                    for (SizeType i = 0; i < Slots; ++i)
                    {
                        if (slots_[bucket * Slots + i] == 0)
                        {
                            slots_[bucket * Slots + i] = value;
                            return true;
                        }
                    }
                }
            }
            return false;
        }

        /// <summary>查询（可能假阳性）。</summary>
        /// <param name="value">值。</param>
        /// <returns>可能存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int64 value) const noexcept
        {
            return BucketContains(FirstBucket(value), value)
                || BucketContains(SecondBucket(value), value);
        }

        /// <summary>桶数量。</summary>
        [[nodiscard]] SizeType BucketCount() const noexcept { return bucketCount_; }
    };

    // ========================================================================
    //  //  ASL/Collections/IteratorAccess.h
    //  //  标准互操作适配层
    //  //
    //  //  ASL 的公共 API 一律 PascalCase（Begin / End / CBegin / CEnd），
    //  //  但 C++ 的 range-for 与 std 算法在查找自由函数时只会找小写名
    //  //  begin / end / cbegin / cend。这里提供一层极薄的 ADL 适配器，
    //  //  让所有 ASL 容器可以直接写：
    //  //
    //  //      for (auto& value : container) { ... }
    //  //      std::sort(ASL::Collections::begin(v), ASL::Collections::end(v));
    //  //
    //  //  注意：这些小写函数仅为语言互操作而存在，不属于库的公共 API，
    //  //  业务代码请始终使用 PascalCase 版本。
    // ========================================================================


    template <typename Container>
    /// <summary>执行 <c>begin</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto begin(Container& container) -> decltype(container.Begin())
    {
        return container.Begin();
    }

    template <typename Container>
    /// <summary>执行 <c>begin</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto begin(const Container& container) -> decltype(container.Begin())
    {
        return container.Begin();
    }

    template <typename Container>
    /// <summary>执行 <c>end</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto end(Container& container) -> decltype(container.End())
    {
        return container.End();
    }

    template <typename Container>
    /// <summary>执行 <c>end</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto end(const Container& container) -> decltype(container.End())
    {
        return container.End();
    }

    template <typename Container>
    /// <summary>执行 <c>cbegin</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto cbegin(const Container& container) -> decltype(container.CBegin())
    {
        return container.CBegin();
    }

    template <typename Container>
    /// <summary>执行 <c>cend</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto cend(const Container& container) -> decltype(container.CEnd())
    {
        return container.CEnd();
    }

    template <typename Container>
    /// <summary>执行 <c>rbegin</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto rbegin(Container& container) -> decltype(container.RBegin())
    {
        return container.RBegin();
    }

    template <typename Container>
    /// <summary>执行 <c>rend</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="container">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] auto rend(Container& container) -> decltype(container.REnd())
    {
        return container.REnd();
    }

}  // namespace ASL::Collections
