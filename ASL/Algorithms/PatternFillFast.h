// ASL/Algorithms/PatternFillFast.h
// 按周期模式填充数组
#ifndef ASL_ALGORITHMS_PATTERNFILLFAST_H
#define ASL_ALGORITHMS_PATTERNFILLFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用周期模式循环填充数组，并可反向校验。</summary>
    /// <remarks>
    /// 模式长度任意，不要求是 2 的幂；先整段复制再补尾巴的思路在模式很短时
    /// 反而更慢，这里直接用取模推进下标，宽模式与窄模式同一条路径。
    /// Fill 在模式为空时不写任何字节，避免把目标数组刷成无意义的数据。
    /// </remarks>
    class PatternFillFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PatternFillFast() = delete;
        /// <summary>用 32 位模式循环填充数组。</summary>
        /// <param name="values">目标数组。</param>
        /// <param name="count">目标元素个数。</param>
        /// <param name="pattern">模式数组。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Fill(Int32* values, SizeType count, const Int32* pattern,
                             SizeType patternLength) noexcept
        {
            if (values == nullptr || pattern == nullptr || patternLength == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = pattern[index % patternLength];
            }
            return count;
        }
        /// <summary>用 32 位无符号模式循环填充数组。</summary>
        /// <param name="values">目标数组。</param>
        /// <param name="count">目标元素个数。</param>
        /// <param name="pattern">模式数组。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType FillU32(UInt32* values, SizeType count, const UInt32* pattern,
                                SizeType patternLength) noexcept
        {
            if (values == nullptr || pattern == nullptr || patternLength == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = pattern[index % patternLength];
            }
            return count;
        }
        /// <summary>校验数组是否符合周期模式。</summary>
        /// <param name="values">待校验数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pattern">模式数组。</param>
        /// <param name="patternLength">模式长度，必须大于 0。</param>
        /// <returns>完全一致返回 true；模式非法返回 false。</returns>
        static bool Verify(const Int32* values, SizeType count, const Int32* pattern,
                           SizeType patternLength) noexcept
        {
            if (pattern == nullptr || patternLength == 0) { return false; }
            if (count == 0) { return true; }
            if (values == nullptr) { return false; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] != pattern[index % patternLength]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_PATTERNFILLFAST_H
