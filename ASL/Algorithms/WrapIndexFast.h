// ASL/Algorithms/WrapIndexFast.h
// 环绕（周期延拓）下标
#ifndef ASL_ALGORITHMS_WRAPINDEXFAST_H
#define ASL_ALGORITHMS_WRAPINDEXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按周期把任意整数下标环绕到合法范围。</summary>
    /// <remarks>
    /// 与 C 语言取模不同，负数下标会先加上整周期，因此 -1 映射到末元素；
    /// 有符号视图把落在后半周期的结果改写成负值，便于做"最短位移"计算。
    /// 长度为 0 时一律返回 0，调用方需自行判断是否合法。
    /// </remarks>
    class WrapIndexFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WrapIndexFast() = delete;
        /// <summary>环绕到 0..length-1。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">周期长度。</param>
        /// <returns>环绕后的下标。</returns>
        [[nodiscard]] static SizeType Index(Int64 index, SizeType length) noexcept
        {
            if (length == 0) { return 0; }
            const Int64 period = static_cast<Int64>(length);
            Int64 remainder = index % period;
            if (remainder < 0) { remainder += period; }
            return static_cast<SizeType>(remainder);
        }
        /// <summary>环绕到以 0 为中心的有符号区间。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">周期长度。</param>
        /// <returns>有符号结果，范围 (-length/2, length/2]。</returns>
        [[nodiscard]] static Int64 Signed(Int64 index, SizeType length) noexcept
        {
            if (length == 0) { return 0; }
            const Int64 period = static_cast<Int64>(length);
            Int64 remainder = static_cast<Int64>(Index(index, length));
            if (remainder > period / 2) { remainder -= period; }
            return remainder;
        }
        /// <summary>从 from 到 to 的最短有符号位移。</summary>
        /// <param name="from">起点下标。</param>
        /// <param name="to">终点下标。</param>
        /// <param name="length">周期长度。</param>
        /// <returns>最短位移，负数表示反向。</returns>
        [[nodiscard]] static Int64 Delta(Int64 from, Int64 to, SizeType length) noexcept
        {
            return Signed(to - from, length);
        }
    };
}
#endif  // ASL_ALGORITHMS_WRAPINDEXFAST_H
