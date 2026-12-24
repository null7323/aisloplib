// ASL/Serialization/CsvLineSplit.h
// CSV 单行引号感知分割
#ifndef ASL_SERIALIZATION_CSVLINESPLIT_H
#define ASL_SERIALIZATION_CSVLINESPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>CSV 单行引号感知分割工具。</summary>
    class CsvLineSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvLineSplit() = delete;
        /// <summary>按逗号或指定分隔符拆分单行 CSV，支持双引号转义。</summary>
        /// <param name="line">输入行文本。</param>
        /// <param name="delimiter">分隔符。</param>
        /// <param name="fields">输出字段数组。</param>
        /// <param name="maxFields">字段数组容量。</param>
        /// <param name="count">输出字段数量。</param>
        /// <returns>字段未溢出且引号闭合时返回 true。</returns>
        [[nodiscard]] static bool Split(StringView line, char delimiter, String* fields,
                                        SizeType maxFields, SizeType& count)
        {
            count = 0;
            if (maxFields == 0) { return false; }
            bool inQuotes = false;
            fields[0].Clear();
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                const char ch = line[i];
                if (inQuotes)
                {
                    if (ch == '"')
                    {
                        if (i + 1 < line.Length() && line[i + 1] == '"')
                        {
                            fields[count].PushBack('"');
                            ++i;
                        }
                        else { inQuotes = false; }
                    }
                    else { fields[count].PushBack(ch); }
                }
                else if (ch == '"') { inQuotes = true; }
                else if (ch == delimiter)
                {
                    ++count;
                    if (count >= maxFields) { return false; }
                    fields[count].Clear();
                }
                else { fields[count].PushBack(ch); }
            }
            if (inQuotes)
            {
                count = 0;
                return false;
            }
            ++count;
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_CSVLINESPLIT_H
