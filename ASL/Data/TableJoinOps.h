// ASL/Data/TableJoinOps.h
// 有序键表连接比较工具
#ifndef ASL_DATA_TABLEJOINOPS_H
#define ASL_DATA_TABLEJOINOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>有序键表连接比较工具。</summary>
    class TableJoinOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TableJoinOps() = delete;
        /// <summary>统计两有序键数组相等的键对数。</summary>
        /// <param name="left">左键数组。</param>
        /// <param name="nl">左长度。</param>
        /// <param name="right">右键数组。</param>
        /// <param name="nr">右长度。</param>
        /// <returns>匹配对数。</returns>
        [[nodiscard]] static SizeType CountMatches(const Int32* left, SizeType nl, const Int32* right, SizeType nr) noexcept
        {
            SizeType i = 0, j = 0, count = 0;
            while (i < nl && j < nr)
            {
                if (left[i] == right[j]) { ++count; ++i; ++j; }
                else if (left[i] < right[j]) { ++i; }
                else { ++j; }
            }
            return count;
        }
        /// <summary>统计仅在左表出现的键数量。</summary>
        /// <param name="left">左键数组。</param>
        /// <param name="nl">左长度。</param>
        /// <param name="right">右键数组。</param>
        /// <param name="nr">右长度。</param>
        /// <returns>仅左侧键数。</returns>
        [[nodiscard]] static SizeType CountOnlyLeft(const Int32* left, SizeType nl, const Int32* right, SizeType nr) noexcept
        {
            SizeType i = 0, j = 0, count = 0;
            while (i < nl)
            {
                if (j >= nr || left[i] < right[j]) { ++i; ++count; }
                else if (left[i] > right[j]) { ++j; }
                else { ++i; ++j; }
            }
            return count;
        }
        /// <summary>在有序键数组中二分查找。</summary>
        /// <param name="keys">升序键数组。</param>
        /// <param name="count">长度。</param>
        /// <param name="key">目标键。</param>
        /// <param name="index">输出下标。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Lookup(const Int32* keys, SizeType count, Int32 key, SizeType& index) noexcept
        {
            SizeType lo = 0, hi = count;
            while (lo < hi)
            {
                const SizeType mid = lo + (hi - lo) / 2;
                if (keys[mid] == key) { index = mid; return true; }
                if (keys[mid] < key) { lo = mid + 1; } else { hi = mid; }
            }
            return false;
        }
    };
}
#endif  // ASL_DATA_TABLEJOINOPS_H
