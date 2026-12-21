// ASL/Data/TableDedup.h
// 去除重复行并保留首次出现下标
#ifndef ASL_DATA_TABLEDEDUP_H
#define ASL_DATA_TABLEDEDUP_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>表格行去重工具。</summary>
    class TableDedup final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TableDedup() = delete;
        /// <summary>输出各唯一行的首次出现行号。</summary>
        /// <param name="cells">行优先单元格数组。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="keptRows">输出保留行下标列表（先清空）。</param>
        /// <returns>唯一行数量。</returns>
        static SizeType UniqueRows(const StringView* cells, SizeType rows, SizeType columns,
                                   Collections::List<SizeType>& keptRows)
        {
            keptRows.Clear();
            if (cells == nullptr || rows == 0 || columns == 0) { return 0; }
            for (SizeType row = 0; row < rows; ++row)
            {
                bool duplicate = false;
                for (SizeType prevIndex = 0; prevIndex < keptRows.Count(); ++prevIndex)
                {
                    const SizeType prev = keptRows[prevIndex];
                    bool equal = true;
                    for (SizeType c = 0; c < columns; ++c)
                    {
                        if (cells[row * columns + c] != cells[prev * columns + c])
                        {
                            equal = false;
                            break;
                        }
                    }
                    if (equal) { duplicate = true; break; }
                }
                if (!duplicate) { keptRows.PushBack(row); }
            }
            return keptRows.Count();
        }
    };
}
#endif  // ASL_DATA_TABLEDEDUP_H
