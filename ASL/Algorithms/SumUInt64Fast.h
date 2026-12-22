// ASL/Algorithms/SumUInt64Fast.h
// 四路展开的整数求和
#ifndef ASL_ALGORITHMS_SUMUINT64FAST_H
#define ASL_ALGORITHMS_SUMUINT64FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>四路展开的整数求和。</summary>
    /// <remarks>
    /// 串行累加把每次加法串进同一条依赖链，四路累加器把它拆成四条独立链，
    /// 收尾时再两两合并，循环末尾剩余的不足四个元素单独补齐。
    /// 这样即使编译器未做向量化，加法延迟也能被指令级并行掩盖。
    /// </remarks>
    class SumUInt64Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SumUInt64Fast() = delete;
        /// <summary>对 64 位无符号数组求和。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总和；空数组或空指针返回 0。</returns>
        [[nodiscard]] static UInt64 Sum(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 lane0 = 0;
            UInt64 lane1 = 0;
            UInt64 lane2 = 0;
            UInt64 lane3 = 0;
            SizeType index = 0;
            for (; index + 4 <= count; index += 4)
            {
                lane0 += values[index];
                lane1 += values[index + 1];
                lane2 += values[index + 2];
                lane3 += values[index + 3];
            }
            UInt64 total = (lane0 + lane1) + (lane2 + lane3);
            for (; index < count; ++index) { total += values[index]; }
            return total;
        }
        /// <summary>对 32 位有符号数组求和（按 64 位累加，避免溢出）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总和。</returns>
        [[nodiscard]] static Int64 SumInt32(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            Int64 lane0 = 0;
            Int64 lane1 = 0;
            SizeType index = 0;
            for (; index + 2 <= count; index += 2)
            {
                lane0 += static_cast<Int64>(values[index]);
                lane1 += static_cast<Int64>(values[index + 1]);
            }
            Int64 total = lane0 + lane1;
            for (; index < count; ++index) { total += static_cast<Int64>(values[index]); }
            return total;
        }
        /// <summary>按固定步长跨步求和（用于求偶/奇下标之和）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="stride">步长，至少为 1。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>求和结果。</returns>
        [[nodiscard]] static UInt64 SumStrided(const UInt64* values, SizeType count, SizeType stride,
                                               SizeType start = 0) noexcept
        {
            if (values == nullptr || stride == 0) { return 0; }
            UInt64 total = 0;
            for (SizeType index = start; index < count; index += stride) { total += values[index]; }
            return total;
        }
        /// <summary>统计非零元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>非零元素个数。</returns>
        [[nodiscard]] static SizeType CountNonZero(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] != 0 ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_SUMUINT64FAST_H
