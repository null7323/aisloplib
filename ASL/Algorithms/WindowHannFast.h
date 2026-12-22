// ASL/Algorithms/WindowHannFast.h
// 汉宁窗
#ifndef ASL_ALGORITHMS_WINDOWHANNFAST_H
#define ASL_ALGORITHMS_WINDOWHANNFAST_H
#include "../Core/Types.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>对称汉宁窗 0.5 - 0.5 cos(2 * pi * i / (N - 1))。</summary>
    /// <remarks>
    /// 采用"对称"定义（除数 N - 1），两端严格为 0、中心为 1，
    /// 与汉明窗相比旁瓣衰减更快但主瓣更宽。相干增益为 0.5。
    /// </remarks>
    class WindowHannFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowHannFast() = delete;
        /// <summary>取第 index 个窗系数。</summary>
        /// <param name="index">位置下标，越界时钳位到末元素。</param>
        /// <param name="count">窗长度。</param>
        /// <returns>窗系数；长度不大于 1 时返回 1。</returns>
        [[nodiscard]] static Float32 Value(SizeType index, SizeType count) noexcept
        {
            if (count <= 1) { return 1.0f; }
            const SizeType position = index < count ? index : count - 1;
            const Float64 ratio = static_cast<Float64>(position) /
                                  static_cast<Float64>(count - 1);
            return static_cast<Float32>(0.5 - 0.5 * std::cos(6.283185307179586 * ratio));
        }
        /// <summary>填充整条窗。</summary>
        /// <param name="destination">目标数组，长度不小于 count。</param>
        /// <param name="count">窗长度。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Fill(Float32* destination, SizeType count) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Value(index, count);
            }
            return count;
        }
        /// <summary>相干增益（直流增益）。</summary>
        /// <returns>系数和除以长度得到的常数。</returns>
        [[nodiscard]] static Float32 CoherentGain() noexcept
        {
            return 0.5f;
        }
    };
}
#endif  // ASL_ALGORITHMS_WINDOWHANNFAST_H
