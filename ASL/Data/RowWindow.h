// ============================================================================
//  ASL/Data/RowWindow.h
//  分页窗口计算：页数、起始行与行数（零基页号）
// ============================================================================
#ifndef ASL_DATA_ROWWINDOW_H
#define ASL_DATA_ROWWINDOW_H

#include "../Core/Types.h"

namespace ASL::Data
{
    /// <summary>表格分页窗口计算工具。</summary>
    class RowWindow final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RowWindow() = delete;

        /// <summary>计算总页数。</summary>
        /// <param name="total">总行数。</param>
        /// <param name="pageSize">每页行数；0 返回 0。</param>
        /// <returns>页数。</returns>
        [[nodiscard]] static SizeType PageCount(SizeType total, SizeType pageSize) noexcept
        {
            if (pageSize == 0) { return 0; }
            return (total + pageSize - 1) / pageSize;
        }

        /// <summary>计算指定页的起始行与行数。</summary>
        /// <param name="total">总行数。</param>
        /// <param name="pageIndex">页号（从 0 开始）。</param>
        /// <param name="pageSize">每页行数。</param>
        /// <param name="begin">输出起始行下标。</param>
        /// <param name="count">输出本页行数；越界页为 0。</param>
        static void Window(SizeType total, SizeType pageIndex, SizeType pageSize,
                           SizeType& begin, SizeType& count) noexcept
        {
            begin = 0;
            count = 0;
            if (pageSize == 0) { return; }
            const SizeType offset = pageIndex * pageSize;
            begin = offset < total ? offset : total;
            count = begin < total ? (total - begin < pageSize ? total - begin : pageSize) : 0;
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_ROWWINDOW_H
