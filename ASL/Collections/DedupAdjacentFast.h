// ASL/Collections/DedupAdjacentFast.h
// 相邻元素去重
#ifndef ASL_COLLECTIONS_DEDUPADJACENTFAST_H
#define ASL_COLLECTIONS_DEDUPADJACENTFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>已排序/连续重复序列的相邻去重（就地）。</summary>
    /// <remarks>
    /// 读写下标分离，单遍完成；与"先去重再排序"相比省一次排序，
    /// 适用于已经有序或只关心连续重复的数据（如时间序列快照）。
    /// </remarks>
    class DedupAdjacentFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DedupAdjacentFast() = delete;
        /// <summary>就地去除相邻重复，返回新长度。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的元素个数。</returns>
        static SizeType Compact(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType written = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[written - 1]) { data[written++] = data[i]; }
            }
            return written;
        }
        /// <summary>统计去重后的长度（不修改数组）。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的长度。</returns>
        [[nodiscard]] static SizeType CountUnique(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType unique = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[i - 1]) { ++unique; }
            }
            return unique;
        }
        /// <summary>判断是否已无相邻重复。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>无相邻重复返回 true。</returns>
        [[nodiscard]] static bool IsDeduplicated(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] == data[i - 1]) { return false; }
            }
            return true;
        }
        /// <summary>统计最长重复段长度。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长重复段长度（全不重复返回 1）。</returns>
        [[nodiscard]] static SizeType LongestRepeat(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] == data[i - 1])
                {
                    ++current;
                    if (current > best) { best = current; }
                }
                else
                {
                    current = 1;
                }
            }
            return best;
        }
    };
}
#endif  // ASL_COLLECTIONS_DEDUPADJACENTFAST_H
