// ASL/Algorithms/SortedDedupFast.h
// 有序数组就地去重
#ifndef ASL_ALGORITHMS_SORTEDDEDUPFAST_H
#define ASL_ALGORITHMS_SORTEDDEDUPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>在已升序排列的数组上就地去掉重复元素。</summary>
    /// <remarks>
    /// 写指针最多追到读指针的位置，所以不需要额外缓冲；返回的新长度
    /// 之后的元素已是残留值，调用方只应访问前新长度个元素。
    /// 前提是输入有序：无序输入不会崩溃，但结果只是"相邻去重"。
    /// </remarks>
    class SortedDedupFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedDedupFast() = delete;
        /// <summary>就地去除相邻重复元素。</summary>
        /// <param name="values">已升序排列的数组，会被就地压缩。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的元素个数。</returns>
        static SizeType Dedup(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType write = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] != values[write - 1])
                {
                    values[write] = values[index];
                    ++write;
                }
            }
            return write;
        }
        /// <summary>统计不重复元素的个数，不改写数组。</summary>
        /// <param name="values">已升序排列的数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>不同取值的个数。</returns>
        [[nodiscard]] static SizeType CountUnique(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType unique = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] != values[index - 1]) { ++unique; }
            }
            return unique;
        }
        /// <summary>从尾部扫描找出某个值最后一次出现的位置。</summary>
        /// <param name="values">已升序排列的数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">待查找的值。</param>
        /// <returns>下标；未找到或参数为空时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType LastIndex(const Int32* values, SizeType count,
                                                Int32 value) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType index = count;
            while (index > 0)
            {
                --index;
                if (values[index] == value) { return index; }
                if (values[index] < value) { return InvalidIndex; }
            }
            return InvalidIndex;
        }
    };
}
#endif  // ASL_ALGORITHMS_SORTEDDEDUPFAST_H
