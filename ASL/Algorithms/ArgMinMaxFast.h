// ASL/Algorithms/ArgMinMaxFast.h
// 一趟同时求最小值与最大值及其下标
#ifndef ASL_ALGORITHMS_ARGMINMAXFAST_H
#define ASL_ALGORITHMS_ARGMINMAXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>一次遍历同时求最小 / 最大值及其下标。</summary>
    /// <remarks>
    /// 最值与下标在同一次扫描里推进，调用方不必为求最小和求最大各跑一遍；
    /// 相等时保留最先出现的下标，因此结果与"从前往后逐个比较"的语义一致。
    /// 空数组或空指针返回 false，输出结构保持调用前的内容不被改写。
    /// </remarks>
    class ArgMinMaxFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ArgMinMaxFast() = delete;
        /// <summary>最小值、最大值及其下标。</summary>
        struct Result
        {
            /// <summary>最小值首次出现的下标。</summary>
            SizeType MinIndex = 0;
            /// <summary>最大值首次出现的下标。</summary>
            SizeType MaxIndex = 0;
            /// <summary>最小值。</summary>
            Int32 MinValue = 0;
            /// <summary>最大值。</summary>
            Int32 MaxValue = 0;
        };
        /// <summary>同时求最小值与最大值及其下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="result">输出结构，成功时被完全填充。</param>
        /// <returns>至少有一个元素时返回 true。</returns>
        static bool Scan(const Int32* values, SizeType count, Result& result) noexcept
        {
            if (values == nullptr || count == 0) { return false; }
            result.MinIndex = 0;
            result.MaxIndex = 0;
            result.MinValue = values[0];
            result.MaxValue = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                const Int32 value = values[index];
                if (value < result.MinValue)
                {
                    result.MinValue = value;
                    result.MinIndex = index;
                }
                else if (value > result.MaxValue)
                {
                    result.MaxValue = value;
                    result.MaxIndex = index;
                }
            }
            return true;
        }
        /// <summary>求最小值首次出现的下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组或空指针返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MinIndex(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>求最大值首次出现的下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组或空指针返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MaxIndex(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] > values[best]) { best = index; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_ARGMINMAXFAST_H
