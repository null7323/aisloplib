// ASL/Algorithms/LerpBlocks.h
// 批量线性插值
#ifndef ASL_ALGORITHMS_LERPBLOCKS_H
#define ASL_ALGORITHMS_LERPBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>标量与批量线性插值。</summary>
    /// <remarks>
    /// 统一写成 a + (b - a) * t，t 为 0 时精确得到 a、为 1 时精确得到 b，
    /// 避免 a * (1 - t) + b * t 在端点上出现浮点误差；t 不做夹取，可用于外插。
    /// </remarks>
    class LerpBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LerpBlocks() = delete;
        /// <summary>标量线性插值。</summary>
        /// <param name="from">起点值。</param>
        /// <param name="to">终点值。</param>
        /// <param name="t">插值参数。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] static Float32 Lerp(Float32 from, Float32 to, Float32 t) noexcept
        {
            return from + (to - from) * t;
        }
        /// <summary>批量线性插值。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="from">起点数组。</param>
        /// <param name="to">终点数组。</param>
        /// <param name="t">插值参数。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType LerpArray(Float32* destination, const Float32* from, const Float32* to,
                                  Float32 t, SizeType count) noexcept
        {
            if (destination == nullptr || from == nullptr || to == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Lerp(from[index], to[index], t);
            }
            return count;
        }
        /// <summary>就地朝统一目标值插值。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">统一目标值。</param>
        /// <param name="t">插值参数。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType LerpInPlace(Float32* values, SizeType count, Float32 target,
                                    Float32 t) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = Lerp(values[index], target, t);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_LERPBLOCKS_H
