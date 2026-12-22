// ASL/Algorithms/ScatterIndicesFast.h
// 按索引表把元素散播到目标位置
#ifndef ASL_ALGORITHMS_SCATTERINDICESFAST_H
#define ASL_ALGORITHMS_SCATTERINDICESFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按索引表把源元素写到目标数组的指定位置。</summary>
    /// <remarks>
    /// 与收集互逆：源的第 i 个元素落到目标的 indices[i] 位置。
    /// 越界索引被跳过，未触及的目标位置保持原值，调用方可用 FillDefault
    /// 先把目标刷成已知基线。ScatterOr 用按位或累加，适合把多路稀疏贡献
    /// 叠加到同一张目标表上而不互相覆盖。
    /// </remarks>
    class ScatterIndicesFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ScatterIndicesFast() = delete;
        /// <summary>按索引表写入元素，覆盖目标原值。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationCount">目标数组长度，用于越界检查。</param>
        /// <param name="source">源数组。</param>
        /// <param name="indices">索引表。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType Scatter(Int32* destination, SizeType destinationCount,
                                const Int32* source, const SizeType* indices,
                                SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || indices == nullptr) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = indices[index];
                if (position >= destinationCount) { continue; }
                destination[position] = source[index];
                ++written;
            }
            return written;
        }
        /// <summary>按索引表把元素按位或进目标。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationCount">目标数组长度，用于越界检查。</param>
        /// <param name="source">源数组。</param>
        /// <param name="indices">索引表。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>实际写入的元素个数。</returns>
        static SizeType ScatterOr(Int32* destination, SizeType destinationCount,
                                  const Int32* source, const SizeType* indices,
                                  SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || indices == nullptr) { return 0; }
            SizeType written = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType position = indices[index];
                if (position >= destinationCount) { continue; }
                destination[position] = destination[position] | source[index];
                ++written;
            }
            return written;
        }
        /// <summary>把目标数组整体填成给定基线值。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">填充值。</param>
        /// <returns>被填充的元素个数。</returns>
        static SizeType FillDefault(Int32* destination, SizeType count, Int32 value) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { destination[index] = value; }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_SCATTERINDICESFAST_H
