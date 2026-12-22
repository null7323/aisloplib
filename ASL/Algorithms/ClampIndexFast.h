// ASL/Algorithms/ClampIndexFast.h
// 钳位下标
#ifndef ASL_ALGORITHMS_CLAMPINDEXFAST_H
#define ASL_ALGORITHMS_CLAMPINDEXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把任意整数下标钳位到合法范围。</summary>
    /// <remarks>
    /// 与环绕不同，越界值被压到最近的端点，因此 -1 映射到 0、超长下标映射到末元素；
    /// 长度为 0 时返回 0，调用方需自行判断该下标是否可用。
    /// </remarks>
    class ClampIndexFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClampIndexFast() = delete;
        /// <summary>钳位到 0..length-1。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>钳位后的下标。</returns>
        [[nodiscard]] static SizeType Index(Int64 index, SizeType length) noexcept
        {
            if (length == 0 || index < 0) { return 0; }
            const Int64 limit = static_cast<Int64>(length) - 1;
            return static_cast<SizeType>(index > limit ? limit : index);
        }
        /// <summary>钳位后转有符号。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>钳位结果的 Int64 视图。</returns>
        [[nodiscard]] static Int64 Signed(Int64 index, SizeType length) noexcept
        {
            return static_cast<Int64>(Index(index, length));
        }
        /// <summary>把一段下标区间钳位到合法范围。</summary>
        /// <param name="first">区间起点。</param>
        /// <param name="last">区间终点。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="begin">输出钳位后的起点。</param>
        /// <param name="end">输出钳位后的终点。</param>
        static void Range(Int64 first, Int64 last, SizeType length, SizeType& begin,
                          SizeType& end) noexcept
        {
            if (length == 0)
            {
                begin = 0;
                end = 0;
                return;
            }
            begin = Index(first, length);
            end = Index(last, length);
            if (begin > end)
            {
                const SizeType temporary = begin;
                begin = end;
                end = temporary;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_CLAMPINDEXFAST_H
