// ASL/Algorithms/IntervalMergeInPlace.h
// 就地把有序区间数组合并成互不重叠的规范形式
#ifndef ASL_ALGORITHMS_INTERVALMERGEINPLACE_H
#define ASL_ALGORITHMS_INTERVALMERGEINPLACE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>就地合并已按起点升序排列的区间数组。</summary>
    /// <remarks>
    /// 合并只往后写、不回退，写指针永不越过读指针，因此零分配即可完成；
    /// 起点相同的相邻区间与首尾相接的区间（前者 End 等于后者 Begin）都会并成一段。
    /// Canonicalize 还会把反向区间掰正、丢掉空区间并用插入排序补齐顺序，
    /// 适合处理来源不可信的区间列表。
    /// </remarks>
    class IntervalMergeInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IntervalMergeInPlace() = delete;
        /// <summary>半开区间 [Begin, End)。</summary>
        struct Span
        {
            /// <summary>区间起点（含）。</summary>
            SizeType Begin = 0;
            /// <summary>区间终点（不含）。</summary>
            SizeType End = 0;
        };
        /// <summary>就地合并已按起点升序排列的区间。</summary>
        /// <param name="spans">区间数组，会被就地压缩。</param>
        /// <param name="count">输入区间个数。</param>
        /// <returns>合并后的区间个数。</returns>
        static SizeType Merge(Span* spans, SizeType count) noexcept
        {
            if (spans == nullptr || count == 0) { return 0; }
            SizeType write = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (spans[index].Begin > spans[write].End)
                {
                    ++write;
                    spans[write] = spans[index];
                    continue;
                }
                if (spans[index].End > spans[write].End) { spans[write].End = spans[index].End; }
            }
            return write + 1;
        }
        /// <summary>累加各区间覆盖的总长度。</summary>
        /// <param name="spans">区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <returns>各区间长度之和；反向或空区间按 0 计。</returns>
        [[nodiscard]] static SizeType TotalLength(const Span* spans, SizeType count) noexcept
        {
            if (spans == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Span& span = spans[index];
                if (span.End > span.Begin) { total += span.End - span.Begin; }
            }
            return total;
        }
        /// <summary>把任意区间数组就地规范成按起点有序且互不重叠的形式。</summary>
        /// <param name="spans">区间数组，会被就地改写。</param>
        /// <param name="count">输入区间个数。</param>
        /// <returns>规范形式的区间个数。</returns>
        static SizeType Canonicalize(Span* spans, SizeType count) noexcept
        {
            if (spans == nullptr || count == 0) { return 0; }
            SizeType kept = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                SizeType begin = spans[index].Begin;
                SizeType end = spans[index].End;
                if (end < begin) { const SizeType temp = begin; begin = end; end = temp; }
                if (end == begin) { continue; }
                SizeType position = kept;
                while (position > 0 && spans[position - 1].Begin > begin)
                {
                    spans[position] = spans[position - 1];
                    --position;
                }
                spans[position].Begin = begin;
                spans[position].End = end;
                ++kept;
            }
            return Merge(spans, kept);
        }
    };
}
#endif  // ASL_ALGORITHMS_INTERVALMERGEINPLACE_H
