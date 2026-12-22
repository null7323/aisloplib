// ASL/Mathematics/ClampArrayFast.h
// 批量夹紧到区间
#ifndef ASL_MATHEMATICS_CLAMPARRAYFAST_H
#define ASL_MATHEMATICS_CLAMPARRAYFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>把数组元素夹紧到 [low, high]。</summary>
    /// <remarks>
    /// 单遍读写，改变与否用返回值报告，便于调用方决定是否重算依赖量
    /// （例如图像处理中判断是否需要重新归一化）。
    /// </remarks>
    class ClampArrayFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClampArrayFast() = delete;
        /// <summary>就地夹紧 32 位整数数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType Clamp(Int32* data, SizeType count, Int32 low, Int32 high) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 value = data[i];
                if (value < low)
                {
                    data[i] = low;
                    ++changed;
                }
                else if (value > high)
                {
                    data[i] = high;
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>就地夹紧双精度数组。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType ClampDouble(double* data, SizeType count, double low, double high) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const double value = data[i];
                if (value < low)
                {
                    data[i] = low;
                    ++changed;
                }
                else if (value > high)
                {
                    data[i] = high;
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>判断数组是否全部落在区间内。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>全部在区间内返回 true。</returns>
        [[nodiscard]] static bool InRange(const Int32* data, SizeType count, Int32 low,
                                          Int32 high) noexcept
        {
            if (data == nullptr) { return true; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] < low || data[i] > high) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_MATHEMATICS_CLAMPARRAYFAST_H
