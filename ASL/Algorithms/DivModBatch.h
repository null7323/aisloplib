// ASL/Algorithms/DivModBatch.h
// 批量整除取余
#ifndef ASL_ALGORITHMS_DIVMODBATCH_H
#define ASL_ALGORITHMS_DIVMODBATCH_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>固定除数的批量商余计算。</summary>
    /// <remarks>
    /// 除数在循环外读取一次，商与余数一并写出，避免调用方为取余再除一次；
    /// 对固定除数的循环，编译器有机会把它优化为乘法移位序列。
    /// </remarks>
    class DivModBatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DivModBatch() = delete;
        /// <summary>对整组数据执行除法与取余。</summary>
        /// <param name="values">被除数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="divisor">除数，为 0 时返回 0 且不写输出。</param>
        /// <param name="quotients">商输出，可为空表示不写。</param>
        /// <param name="remainders">余数输出，可为空表示不写。</param>
        /// <returns>处理成功的元素个数。</returns>
        static SizeType Divide(const UInt32* values, SizeType count, UInt32 divisor,
                               UInt32* quotients, UInt32* remainders)
        {
            if (values == nullptr || divisor == 0) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 value = values[i];
                if (quotients != nullptr) { quotients[i] = value / divisor; }
                if (remainders != nullptr) { remainders[i] = value % divisor; }
            }
            return count;
        }
        /// <summary>判断整组数据是否都能被除数整除。</summary>
        /// <param name="values">被除数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="divisor">除数，为 0 时返回 false。</param>
        /// <returns>全部整除返回 true。</returns>
        [[nodiscard]] static bool AllDivisible(const UInt32* values, SizeType count, UInt32 divisor)
        {
            if (values == nullptr || divisor == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (values[i] % divisor != 0) { return false; }
            }
            return true;
        }
        /// <summary>把数值向上对齐到除数的最小倍数。</summary>
        /// <param name="value">原始值。</param>
        /// <param name="divisor">对齐单位，为 0 时原样返回。</param>
        /// <returns>对齐后的值；溢出时返回原值。</returns>
        [[nodiscard]] static UInt32 AlignUp(UInt32 value, UInt32 divisor) noexcept
        {
            if (divisor == 0) { return value; }
            const UInt32 remainder = value % divisor;
            if (remainder == 0) { return value; }
            const UInt32 delta = divisor - remainder;
            if (value > 0xFFFFFFFFu - delta) { return value; }
            return value + delta;
        }
        /// <summary>把数值向下对齐到除数的最大倍数。</summary>
        /// <param name="value">原始值。</param>
        /// <param name="divisor">对齐单位，为 0 时原样返回。</param>
        /// <returns>对齐后的值。</returns>
        [[nodiscard]] static UInt32 AlignDown(UInt32 value, UInt32 divisor) noexcept
        {
            if (divisor == 0) { return value; }
            return value - (value % divisor);
        }
    };
}
#endif  // ASL_ALGORITHMS_DIVMODBATCH_H
