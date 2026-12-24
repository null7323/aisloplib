// ASL/Formats/CsvRecordCount.h
// CSV 记录数统计
#ifndef ASL_FORMATS_CSVRECORDCOUNT_H
#define ASL_FORMATS_CSVRECORDCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CSV 记录数统计工具。</summary>
    class CsvRecordCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvRecordCount() = delete;
        /// <summary>统计 CSV 文本中的记录数，正确处理引号内换行与双引号转义。</summary>
        /// <param name="text">CSV 文本。</param>
        /// <returns>记录数量；空文本返回 0。</returns>
        [[nodiscard]] static SizeType Count(StringView text)
        {
            if (text.IsEmpty()) { return 0; }
            SizeType records = 0;
            bool inQuotes = false;
            bool hasContent = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (inQuotes)
                {
                    if (ch == '"')
                    {
                        if (i + 1 < text.Length() && text[i + 1] == '"')
                        {
                            ++i;
                            hasContent = true;
                        }
                        else { inQuotes = false; }
                    }
                    else { hasContent = true; }
                    continue;
                }
                if (ch == '"')
                {
                    inQuotes = true;
                    hasContent = true;
                }
                else if (ch == '\r') { continue; }
                else if (ch == '\n')
                {
                    ++records;
                    hasContent = false;
                }
                else { hasContent = true; }
            }
            if (hasContent) { ++records; }
            return records;
        }
    };
}
#endif  // ASL_FORMATS_CSVRECORDCOUNT_H
