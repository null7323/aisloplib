// ASL/Algorithms/DbToLinearFast.h
// 分贝转线性幅度
#ifndef ASL_ALGORITHMS_DBTOLINEARFAST_H
#define ASL_ALGORITHMS_DBTOLINEARFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>把分贝值换算成 20 * log10 意义上的线性幅度。</summary>
    /// <remarks>
    /// 与 LinearToDbFast 互为逆运算：0 dB 对应 1.0，+20 dB 对应 10.0，-20 dB 对应 0.1。
    /// 本类不做静音下限钳位，因此负得离谱的输入会直接下溢为 0。
    /// </remarks>
    class DbToLinearFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DbToLinearFast() = delete;
        /// <summary>分贝转线性。</summary>
        /// <param name="decibels">分贝值。</param>
        /// <returns>线性幅度。</returns>
        [[nodiscard]] static Float32 ToLinear(Float32 decibels) noexcept
        {
            return static_cast<Float32>(std::pow(10.0, static_cast<Float64>(decibels) / 20.0));
        }
        /// <summary>批量分贝转线性。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType ToLinearArray(Float32* destination, const Float32* source,
                                      SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = ToLinear(source[index]);
            }
            return count;
        }
        /// <summary>把分贝值钳位到给定区间。</summary>
        /// <param name="decibels">分贝值。</param>
        /// <param name="minimumDb">下界。</param>
        /// <param name="maximumDb">上界，小于下界时按小者返回。</param>
        /// <returns>钳位后的分贝值。</returns>
        [[nodiscard]] static Float32 Clamp(Float32 decibels, Float32 minimumDb,
                                           Float32 maximumDb) noexcept
        {
            const Float32 lower = minimumDb < maximumDb ? minimumDb : maximumDb;
            const Float32 upper = minimumDb < maximumDb ? maximumDb : minimumDb;
            if (!(decibels > lower)) { return lower; }
            return decibels > upper ? upper : decibels;
        }
    };
}
#endif  // ASL_ALGORITHMS_DBTOLINEARFAST_H
