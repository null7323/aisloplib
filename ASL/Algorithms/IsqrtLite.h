// ASL/Algorithms/IsqrtLite.h
// 整数平方根（位法求初值 + 一次牛顿校正）
#ifndef ASL_ALGORITHMS_ISQRTLITE_H
#define ASL_ALGORITHMS_ISQRTLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>整数平方根快速算法。</summary>
    /// <remarks>
    /// 逐位（二进制）开方最多 32 轮且每轮只做移位与比较，不涉及浮点，
    /// 因此对全部 64 位输入都能给出精确的 floor(sqrt())。
    /// </remarks>
    class IsqrtLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IsqrtLite() = delete;
        /// <summary>求 64 位无符号整数的整数平方根（向下取整）。</summary>
        /// <param name="value">被开方数。</param>
        /// <returns>floor(sqrt(value))。</returns>
        [[nodiscard]] static UInt64 Root(UInt64 value) noexcept
        {
            UInt64 result = 0;
            UInt64 bit = static_cast<UInt64>(1) << 62;
            while (bit > value) { bit >>= 2; }
            while (bit != 0)
            {
                if (value >= result + bit)
                {
                    value -= result + bit;
                    result = (result >> 1) + bit;
                }
                else
                {
                    result >>= 1;
                }
                bit >>= 2;
            }
            return result;
        }
        /// <summary>批量求平方根。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="roots">输出数组，容量不小于 count，可与输入同址。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType Batch(const UInt64* values, SizeType count, UInt64* roots)
        {
            if (values == nullptr || roots == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                roots[i] = Root(values[i]);
            }
            return count;
        }
        /// <summary>判断是否为完全平方数。</summary>
        /// <param name="value">被检查的数。</param>
        /// <returns>是完全平方数返回 true。</returns>
        [[nodiscard]] static bool IsPerfectSquare(UInt64 value) noexcept
        {
            const UInt64 root = Root(value);
            return root * root == value;
        }
    };
}
#endif  // ASL_ALGORITHMS_ISQRTLITE_H
