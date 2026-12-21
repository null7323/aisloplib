// ASL/Collections/SmallOrderedSet.h
// 升序唯一整数集合（二分定位，插入/删除保持有序）
#ifndef ASL_COLLECTIONS_SMALLORDEREDSET_H
#define ASL_COLLECTIONS_SMALLORDEREDSET_H

#include "../Core/Types.h"
#include <algorithm>
#include <vector>

namespace ASL::Collections
{
    /// <summary>小型升序唯一整数集合。</summary>
    class SmallOrderedSet final
    {
    public:
        /// <summary>插入元素。</summary>
        /// <param name="value">待插入整数。</param>
        /// <returns>新插入返回 true；已存在返回 false。</returns>
        [[nodiscard]] bool Insert(Int32 value)
        {
            auto it = std::lower_bound(data_.begin(), data_.end(), value);
            if (it != data_.end() && *it == value) { return false; }
            data_.insert(it, value);
            return true;
        }

        /// <summary>删除元素。</summary>
        /// <param name="value">待删除整数。</param>
        /// <returns>存在并删除返回 true。</returns>
        [[nodiscard]] bool Erase(Int32 value)
        {
            auto it = std::lower_bound(data_.begin(), data_.end(), value);
            if (it == data_.end() || *it != value) { return false; }
            data_.erase(it);
            return true;
        }

        /// <summary>判断元素是否存在。</summary>
        /// <param name="value">待查整数。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Int32 value) const noexcept
        {
            return std::binary_search(data_.begin(), data_.end(), value);
        }

        /// <summary>元素数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return data_.size(); }

        /// <summary>按升序获取第 index 个元素。</summary>
        /// <param name="index">下标。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] Int32 At(SizeType index) const noexcept { return data_[index]; }

        /// <summary>清空集合。</summary>
        void Clear() noexcept { data_.clear(); }

    private:
        std::vector<Int32> data_;
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_SMALLORDEREDSET_H
