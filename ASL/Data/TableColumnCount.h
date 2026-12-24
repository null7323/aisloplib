// ASL/Data/TableColumnCount.h
// 表格最大列数检测
#ifndef ASL_DATA_TABLECOLUMNCOUNT_H
#define ASL_DATA_TABLECOLUMNCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>表格最大列数检测工具。</summary>
    class TableColumnCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TableColumnCount() = delete;
        /// <summary>扫描多行定界文本，返回各行列数的最大值。</summary>
        /// <param name="text">表格文本。</param>
        /// <param name="delimiter">列分隔符。</param>
        /// <returns>最大列数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType Detect(StringView text, char delimiter)
        {
            SizeType best = 0, current = 1;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '\n' || ch == '\r')
                {
                    if (current > best) { best = current; }
                    current = 1;
                    if (ch == '\r' && i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                }
                else if (ch == delimiter) { ++current; }
            }
            if (current > best) { best = current; }
            return text.IsEmpty() ? 0 : best;
        }
    };
}
#endif  // ASL_DATA_TABLECOLUMNCOUNT_H
