// ============================================================================
//  ASL/Collections/SortedArrayOpsFast.h
//  有序数组二分定位与移动插入/删除：无分配原地维护
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  小规模有序集合、排名表与优先级数组在元素较少时比树结构更紧凑，
//  但 std::vector 式插入会反复搬移与扩容。本文件在调用方提供的固定容量
//  数组上实现 O(log n) 定位、单次后移插入、前移删除与相邻去重，配合
//  连续存储获得更好的缓存局部性。
// ============================================================================
#ifndef ASL_COLLECTIONS_SORTEDARRAYOPSFAST_H
#define ASL_COLLECTIONS_SORTEDARRAYOPSFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>升序数组的二分查找与原地维护工具。</summary>
    class SortedArrayOpsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedArrayOpsFast() = delete;

        /// <summary>返回第一个不小于 value 的下标。</summary>
        /// <typeparam name="T">可比较元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">查找值。</param>
        /// <returns>插入位置；全部小于 value 时返回 count。</returns>
        template <typename T>
        [[nodiscard]] static SizeType LowerBound(const T* data, SizeType count,
                                                  const T& value) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (data[mid] < value) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>返回第一个大于 value 的下标。</summary>
        /// <typeparam name="T">可比较元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">查找值。</param>
        /// <returns>上界位置；全部不大于 value 时返回 count。</returns>
        template <typename T>
        [[nodiscard]] static SizeType UpperBound(const T* data, SizeType count,
                                                  const T& value) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (!(value < data[mid])) { low = mid + 1; }
                else { high = mid; }
            }
            return low;
        }

        /// <summary>判断升序数组是否包含 value。</summary>
        /// <typeparam name="T">可比较元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">查找值。</param>
        /// <returns>存在相等元素返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool Contains(const T* data, SizeType count,
                                             const T& value) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            const SizeType pos = LowerBound(data, count, value);
            return pos < count && !(value < data[pos]) && !(data[pos] < value);
        }

        /// <summary>把 value 插入升序数组并保持有序（允许重复值）。</summary>
        /// <typeparam name="T">可拷贝赋值元素类型。</typeparam>
        /// <param name="data">固定容量数组。</param>
        /// <param name="count">当前元素个数，成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">待插入值。</param>
        /// <returns>空间足够并插入成功返回 true；满或空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool Insert(T* data, SizeType& count,
                                           SizeType capacity, const T& value)
        {
            if (data == nullptr || count >= capacity) { return false; }
            const SizeType pos = UpperBound(data, count, value);
            for (SizeType i = count; i > pos; --i) { data[i] = data[i - 1]; }
            data[pos] = value;
            ++count;
            return true;
        }

        /// <summary>删除升序数组中第一个等于 value 的元素。</summary>
        /// <typeparam name="T">可比较且可赋值元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">当前元素个数，成功时减 1。</param>
        /// <param name="value">待删除值。</param>
        /// <returns>找到并删除返回 true；未找到或空指针返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool Erase(T* data, SizeType& count, const T& value)
        {
            if (data == nullptr || count == 0) { return false; }
            const SizeType pos = LowerBound(data, count, value);
            if (pos >= count || value < data[pos] || data[pos] < value)
            {
                return false;
            }
            for (SizeType i = pos; i + 1 < count; ++i) { data[i] = data[i + 1]; }
            --count;
            return true;
        }

        /// <summary>原地去除升序数组中的相邻重复元素。</summary>
        /// <typeparam name="T">可比较且可赋值元素类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的元素个数；空指针返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Unique(T* data, SizeType count)
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType write = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[write - 1] < data[i] || data[i] < data[write - 1])
                {
                    data[write++] = data[i];
                }
            }
            return write;
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_SORTEDARRAYOPSFAST_H
