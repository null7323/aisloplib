// ASL/Algorithms/SentinelLinearSearch.h
// 哨兵线性查找
#ifndef ASL_ALGORITHMS_SENTINELLINEARSEARCH_H
#define ASL_ALGORITHMS_SENTINELLINEARSEARCH_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>带哨兵的线性查找。</summary>
    /// <remarks>
    /// 每轮循环都要判断"是否越界"会拖慢短数组的线性扫描；
    /// 把目标值临时写进末尾的哨兵槽，循环体内就只剩一次比较，
    /// 命中哨兵即表示未找到。代价是要求缓冲区多出一个可写槽位，函数结束会复原。
    /// </remarks>
    class SentinelLinearSearch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SentinelLinearSearch() = delete;
        /// <summary>用哨兵槽查找目标值（会临时改写 values[count]）。</summary>
        /// <param name="values">数组，末尾需留出一个可写槽位。</param>
        /// <param name="count">有效元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <param name="index">输出命中下标。</param>
        /// <returns>命中返回 true。</returns>
        static bool FindWithSentinel(Int32* values, SizeType count, Int32 target,
                                     SizeType& index) noexcept
        {
            index = InvalidIndex;
            if (values == nullptr) { return false; }
            const Int32 saved = values[count];
            values[count] = target;
            SizeType cursor = 0;
            while (values[cursor] != target) { ++cursor; }
            values[count] = saved;
            if (cursor == count) { return false; }
            index = cursor;
            return true;
        }
        /// <summary>统计目标值出现次数。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountMatches(const Int32* values, SizeType count,
                                                   Int32 target) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] == target ? 1u : 0u;
            }
            return total;
        }
        /// <summary>求目标值首次出现的下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FirstMatch(const Int32* values, SizeType count,
                                                 Int32 target) noexcept
        {
            if (values == nullptr) { return InvalidIndex; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == target) { return index; }
            }
            return InvalidIndex;
        }
    };
}
#endif  // ASL_ALGORITHMS_SENTINELLINEARSEARCH_H
