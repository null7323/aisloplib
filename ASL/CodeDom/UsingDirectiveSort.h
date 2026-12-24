// ASL/CodeDom/UsingDirectiveSort.h
// using 指令排序
#ifndef ASL_CODEDOM_USINGDIRECTIVESORT_H
#define ASL_CODEDOM_USINGDIRECTIVESORT_H
#include "../Core/Types.h"
#include "../String.h"
#include <algorithm>
#include <vector>
namespace ASL::CodeDom
{
    /// <summary>using 指令排序工具。</summary>
    class UsingDirectiveSort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UsingDirectiveSort() = delete;
        /// <summary>提取并字典序排序以 using 开头的指令行。</summary>
        /// <param name="text">输入源码文本，行数不设上限。</param>
        /// <param name="output">输出排序后的指令行（先清空）。</param>
        /// <returns>排序后的指令行数。</returns>
        static SizeType Sort(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            struct LineSpan
            {
                SizeType Start;
                SizeType Length;
            };
            std::vector<LineSpan> lines;
            SizeType lineStart = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == '\n')
                {
                    SizeType end = i;
                    if (end > lineStart && text[end - 1] == '\r') { --end; }
                    if (end - lineStart >= 6)
                    {
                        const char prefix[5] = {'u','s','i','n','g'};
                        bool isUsing = true;
                        for (SizeType k = 0; k < 5; ++k)
                        {
                            if (text[lineStart + k] != prefix[k]) { isUsing = false; break; }
                        }
                        if (isUsing && (text[lineStart + 5] == ' ' || text[lineStart + 5] == '\t'))
                        {
                            lines.push_back({lineStart, end - lineStart});
                        }
                    }
                    lineStart = i + 1;
                }
            }
            std::sort(lines.begin(), lines.end(),
                      [&text](const LineSpan& left, const LineSpan& right)
            {
                const int order = CompareLine(text, left.Start, left.Length,
                                              right.Start, right.Length);
                if (order != 0) { return order < 0; }
                return left.Start < right.Start;
            });
            for (SizeType i = 0; i < lines.size(); ++i)
            {
                for (SizeType k = 0; k < lines[i].Length; ++k)
                {
                    output.PushBack(text[lines[i].Start + k]);
                }
                if (i + 1 < lines.size()) { output.PushBack('\n'); }
            }
            return lines.size();
        }
    private:
        /// <summary>按字节字典序比较两行文本。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="aStart">第一行起点。</param>
        /// <param name="aLen">第一行长度。</param>
        /// <param name="bStart">第二行起点。</param>
        /// <param name="bLen">第二行长度。</param>
        /// <returns>负数、零或正数表示小于、等于或大于。</returns>
        [[nodiscard]] static int CompareLine(StringView text, SizeType aStart, SizeType aLen,
                                             SizeType bStart, SizeType bLen)
        {
            const SizeType n = aLen < bLen ? aLen : bLen;
            for (SizeType i = 0; i < n; ++i)
            {
                const int d = static_cast<int>(static_cast<unsigned char>(text[aStart + i])) -
                              static_cast<int>(static_cast<unsigned char>(text[bStart + i]));
                if (d != 0) { return d; }
            }
            return aLen < bLen ? -1 : (aLen > bLen ? 1 : 0);
        }
    };
}
#endif  // ASL_CODEDOM_USINGDIRECTIVESORT_H
