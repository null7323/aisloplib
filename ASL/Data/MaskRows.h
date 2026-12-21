// ASL/Data/MaskRows.h
// 按布尔掩码筛选字符串行
#ifndef ASL_DATA_MASKROWS_H
#define ASL_DATA_MASKROWS_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>行掩码筛选工具。</summary>
    class MaskRows final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MaskRows() = delete;
        /// <summary>按掩码保留行。</summary>
        /// <param name="rows">行视图数组。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="keep">掩码数组（非零保留）。</param>
        /// <param name="keepCount">掩码长度（不足视为不保留）。</param>
        /// <param name="output">输出行列表（先清空）。</param>
        /// <returns>保留行数。</returns>
        static SizeType Select(const StringView* rows, SizeType rowCount,
                               const UInt8* keep, SizeType keepCount,
                               Collections::List<StringView>& output)
        {
            output.Clear();
            if (rows == nullptr || keep == nullptr || rowCount == 0 || keepCount == 0)
            {
                return 0;
            }
            for (SizeType i = 0; i < rowCount && i < keepCount; ++i)
            {
                if (keep[i] != 0) { output.PushBack(rows[i]); }
            }
            return output.Count();
        }
    };
}
#endif  // ASL_DATA_MASKROWS_H
