// ASL/Algorithms/PrefixSumInPlace.h
// 就地前缀和
#ifndef ASL_ALGORITHMS_PREFIXSUMINPLACE_H
#define ASL_ALGORITHMS_PREFIXSUMINPLACE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>就地求含尾前缀和（扫描）。</summary>
    /// <remarks>
    /// values[i] 写入 values[0..i] 的和，末尾元素因此等于整段总和，
    /// 无符号数用 64 位或 32 位两条路径分别处理；64 位版本即使处理
    /// 大量 Int32 数据也不会溢出，适合先把数据攒成 Int64 再做差分流式查询。
    /// TotalSum 不修改数据，可在扫描之后用来读取总和。
    /// </remarks>
    class PrefixSumInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixSumInPlace() = delete;
        /// <summary>就地求 64 位前缀和。</summary>
        /// <param name="values">数组，会被就地改写为前缀和。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            Int64 running = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                running += values[index];
                values[index] = running;
            }
            return count;
        }
        /// <summary>就地求 32 位无符号前缀和。</summary>
        /// <param name="values">数组，会被就地改写为前缀和。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数；参数为空时返回 0。</returns>
        static SizeType ApplyU32(UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt32 running = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                running += values[index];
                values[index] = running;
            }
            return count;
        }
        /// <summary>求数组总和，不改写数据。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>累加结果；参数为空时返回 0。</returns>
        [[nodiscard]] static Int64 TotalSum(const Int64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            Int64 running = 0;
            for (SizeType index = 0; index < count; ++index) { running += values[index]; }
            return running;
        }
    };
}
#endif  // ASL_ALGORITHMS_PREFIXSUMINPLACE_H
