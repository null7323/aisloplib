// ASL/Collections/WindowRanges.h
// 定长窗口区间划分
#ifndef ASL_COLLECTIONS_WINDOWRANGES_H
#define ASL_COLLECTIONS_WINDOWRANGES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>定长窗口区间划分工具。</summary>
    class WindowRanges final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WindowRanges() = delete;
        /// <summary>按窗口宽度生成覆盖 [0, count) 的半开区间序列。</summary>
        /// <param name="count">元素总数。</param>
        /// <param name="window">窗口宽度，需大于 0。</param>
        /// <param name="starts">输出起点数组。</param>
        /// <param name="ends">输出终点数组。</param>
        /// <returns>区间数量；参数非法返回 0。</returns>
        static SizeType Apply(SizeType count, SizeType window, SizeType* starts, SizeType* ends)
        {
            if (count == 0 || window == 0) { return 0; }
            SizeType used = 0;
            for (SizeType start = 0; start < count; start += window)
            {
                const SizeType end = (start + window < count) ? start + window : count;
                starts[used] = start;
                ends[used] = end;
                ++used;
            }
            return used;
        }
    };
}
#endif  // ASL_COLLECTIONS_WINDOWRANGES_H
