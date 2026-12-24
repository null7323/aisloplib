// ASL/Data/CrossTabCount.h
// 双类别交叉频数统计工具
#ifndef ASL_DATA_CROSSTABCOUNT_H
#define ASL_DATA_CROSSTABCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>双类别交叉频数统计工具内核。</summary>
    class CrossTabCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CrossTabCount() = delete;
        /// <summary>统计 (a,b) 组合在二维表中的频数。</summary>
        /// <param name="a">第一类数组。</param>
        /// <param name="b">第二类数组。</param>
        /// <param name="length">样本数。</param>
        /// <param name="rows">第一类类别数。</param>
        /// <param name="cols">第二类类别数。</param>
        /// <param name="table">输出行优先计数表（先清零）。</param>
        /// <returns>类别数合法返回 true。</returns>
        static bool Count(const Int32* a, const Int32* b, SizeType length, SizeType rows, SizeType cols, SizeType* table)
        {
            if (rows == 0 || cols == 0) { return false; }
            for (SizeType i = 0; i < rows * cols; ++i) { table[i] = 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (a[i] < 0 || static_cast<SizeType>(a[i]) >= rows ||
                    b[i] < 0 || static_cast<SizeType>(b[i]) >= cols) { continue; }
                ++table[static_cast<SizeType>(a[i]) * cols + static_cast<SizeType>(b[i])];
            }
            return true;
        }
        /// <summary>求交叉表某行合计。</summary>
        /// <param name="table">计数表。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="row">目标行。</param>
        /// <returns>行合计。</returns>
        [[nodiscard]] static SizeType RowTotal(const SizeType* table, SizeType rows, SizeType cols, SizeType row) noexcept
        {
            if (row >= rows) { return 0; }
            SizeType total = 0;
            for (SizeType c = 0; c < cols; ++c) { total += table[row * cols + c]; }
            return total;
        }
        /// <summary>求交叉表某列合计。</summary>
        /// <param name="table">计数表。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="column">目标列。</param>
        /// <returns>列合计。</returns>
        [[nodiscard]] static SizeType ColumnTotal(const SizeType* table, SizeType rows, SizeType cols, SizeType column) noexcept
        {
            if (column >= cols) { return 0; }
            SizeType total = 0;
            for (SizeType r = 0; r < rows; ++r) { total += table[r * cols + column]; }
            return total;
        }
    };
}
#endif  // ASL_DATA_CROSSTABCOUNT_H
