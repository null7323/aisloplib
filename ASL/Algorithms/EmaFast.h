// ASL/Algorithms/EmaFast.h
// 指数移动平均
#ifndef ASL_ALGORITHMS_EMAFAST_H
#define ASL_ALGORITHMS_EMAFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>一阶指数移动平均（EMA）滤波。</summary>
    /// <remarks>
    /// 记忆按下式递推：out[i] = alpha * in[i] + (1 - alpha) * out[i - 1]，
    /// alpha 越大跟随越快、平滑越弱。第一点直接取源值，避免从 0 起步时
    /// 出现明显的收敛尾巴；Seed 给出常用的"前若干点均值"作为起始电平，
    /// SteadyState 则是单步推进，便于在流式处理里逐样本调用。
    /// </remarks>
    class EmaFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EmaFast() = delete;
        /// <summary>对整段数据做指数移动平均。</summary>
        /// <param name="destination">目标数组，可与源相同。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="alpha">平滑系数，取值 0..1。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Float32* destination, const Float32* source, SizeType count,
                              Float32 alpha) noexcept
        {
            if (destination == nullptr || source == nullptr || count == 0) { return 0; }
            Float32 running = source[0];
            destination[0] = running;
            const Float32 keep = 1.0f - alpha;
            for (SizeType index = 1; index < count; ++index)
            {
                running = alpha * source[index] + keep * running;
                destination[index] = running;
            }
            return count;
        }
        /// <summary>用整段数据的平均值作为滤波起始电平。</summary>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平均值；无元素时返回 0。</returns>
        [[nodiscard]] static Float32 Seed(const Float32* source, SizeType count) noexcept
        {
            if (source == nullptr || count == 0) { return 0.0f; }
            Float64 total = 0.0;
            for (SizeType index = 0; index < count; ++index) { total += source[index]; }
            return static_cast<Float32>(total / static_cast<Float64>(count));
        }
        /// <summary>计算一步稳态推进的结果。</summary>
        /// <param name="initial">上一拍的滤波输出。</param>
        /// <param name="sample">本拍的输入样本。</param>
        /// <param name="alpha">平滑系数，取值 0..1。</param>
        /// <returns>本拍的滤波输出。</returns>
        [[nodiscard]] static Float32 SteadyState(Float32 initial, Float32 sample,
                                                 Float32 alpha) noexcept
        {
            return alpha * sample + (1.0f - alpha) * initial;
        }
    };
}
#endif  // ASL_ALGORITHMS_EMAFAST_H
