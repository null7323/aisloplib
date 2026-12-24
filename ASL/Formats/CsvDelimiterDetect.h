// ASL/Formats/CsvDelimiterDetect.h
// CSV 分隔符检测：统计数据行引号外候选字符出现次数
#ifndef ASL_FORMATS_CSVDELIMITERDETECT_H
#define ASL_FORMATS_CSVDELIMITERDETECT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CSV 分隔符检测工具。</summary>
    class CsvDelimiterDetect final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CsvDelimiterDetect() = delete;
        /// <summary>从样本文本检测最可能的分隔符。</summary>
        /// <param name="sample">CSV 样本文本。</param>
        /// <param name="delimiter">输出分隔符。</param>
        /// <param name="candidates">候选字符集，默认逗号、分号、制表符、竖线。</param>
        /// <returns>存在出现次数大于 0 的候选返回 true。</returns>
        [[nodiscard]] static bool Detect(StringView sample, char& delimiter,
                                          StringView candidates = StringView(",;\t|"))
        {
            delimiter = 0;
            if (candidates.IsEmpty()) { return false; }
            SizeType counts[8] = {};
            const SizeType candidateCount = candidates.Length() < 8 ? candidates.Length() : 8;
            bool inQuotes = false;
            const SizeType sampleLength = sample.Length();
            for (SizeType i = 0; i < sampleLength; ++i)
            {
                const char ch = sample[i];
                if (ch == '"')
                {
                    if (inQuotes && i + 1 < sample.Length() && sample[i + 1] == '"')
                    {
                        ++i;
                        continue;
                    }
                    inQuotes = !inQuotes;
                    continue;
                }
                if (inQuotes) { continue; }
                for (SizeType c = 0; c < candidateCount; ++c)
                {
                    if (ch == candidates[c]) { ++counts[c]; break; }
                }
            }
            SizeType best = InvalidIndex;
            for (SizeType c = 0; c < candidateCount; ++c)
            {
                if (counts[c] == 0) { continue; }
                if (best == InvalidIndex || counts[c] > counts[best]) { best = c; }
            }
            if (best == InvalidIndex) { return false; }
            delimiter = candidates[best];
            return true;
        }
    };
}
#endif  // ASL_FORMATS_CSVDELIMITERDETECT_H
