// ASL/Data/SparseVectorOps.h
// 稀疏向量点积与合并工具
#ifndef ASL_DATA_SPARSEVECTOROPS_H
#define ASL_DATA_SPARSEVECTOROPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>稀疏向量点积与合并工具内核。</summary>
    class SparseVectorOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SparseVectorOps() = delete;
        /// <summary>计算两个按下标升序存储的稀疏向量点积。</summary>
        /// <param name="ia">第一组下标。</param>
        /// <param name="va">第一组值。</param>
        /// <param name="na">第一组非零数。</param>
        /// <param name="ib">第二组下标。</param>
        /// <param name="vb">第二组值。</param>
        /// <param name="nb">第二组非零数。</param>
        /// <returns>点积结果。</returns>
        [[nodiscard]] static Int64 DotProduct(const SizeType* ia, const Int32* va, SizeType na, const SizeType* ib, const Int32* vb, SizeType nb) noexcept
        {
            SizeType i = 0, j = 0;
            Int64 total = 0;
            while (i < na && j < nb)
            {
                if (ia[i] == ib[j]) { total += static_cast<Int64>(va[i]) * static_cast<Int64>(vb[j]); ++i; ++j; }
                else if (ia[i] < ib[j]) { ++i; }
                else { ++j; }
            }
            return total;
        }
        /// <summary>合并两个稀疏向量同下标值相加。</summary>
        /// <param name="ia">第一组下标。</param>
        /// <param name="va">第一组值。</param>
        /// <param name="na">第一组长度。</param>
        /// <param name="ib">第二组下标。</param>
        /// <param name="vb">第二组值。</param>
        /// <param name="nb">第二组长度。</param>
        /// <param name="outIdx">输出下标。</param>
        /// <param name="outVal">输出值。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>非零项数，容量不足返回 0。</returns>
        static SizeType Merge(const SizeType* ia, const Int32* va, SizeType na, const SizeType* ib, const Int32* vb, SizeType nb, SizeType* outIdx, Int32* outVal, SizeType capacity)
        {
            SizeType i = 0, j = 0, written = 0;
            while (i < na || j < nb)
            {
                SizeType key = 0; Int32 value = 0;
                if (j >= nb || (i < na && ia[i] < ib[j])) { key = ia[i]; value = va[i]; ++i; }
                else if (i >= na || ib[j] < ia[i]) { key = ib[j]; value = vb[j]; ++j; }
                else { key = ia[i]; value = va[i] + vb[j]; ++i; ++j; }
                if (value == 0) { continue; }
                if (written >= capacity) { return 0; }
                outIdx[written] = key; outVal[written] = value; ++written;
            }
            return written;
        }
        /// <summary>计算非零值平方和。</summary>
        /// <param name="values">值数组。</param>
        /// <param name="count">长度。</param>
        /// <returns>平方和。</returns>
        [[nodiscard]] static Int64 SquaredNorm(const Int32* values, SizeType count) noexcept
        {
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i) { total += static_cast<Int64>(values[i]) * values[i]; }
            return total;
        }
    };
}
#endif  // ASL_DATA_SPARSEVECTOROPS_H
