// ASL/CodeDom/UsingDirectiveSort.h
// using 指令排序
#ifndef ASL_CODEDOM_USINGDIRECTIVESORT_H
#define ASL_CODEDOM_USINGDIRECTIVESORT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>using 指令排序工具。</summary>
    class UsingDirectiveSort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UsingDirectiveSort() = delete;
        /// <summary>提取并字典序排序以 using 开头的指令行。</summary>
        /// <param name="text">输入源码文本。</param>
        /// <param name="output">输出排序后的指令行（先清空）。</param>
        /// <returns>排序后的指令行数。</returns>
        static SizeType Sort(StringView text, String& output)
        {
            output.Clear();
            SizeType lines[256] = {};
            SizeType starts[256] = {}, lengths[256] = {}, count = 0;
            SizeType lineStart = 0;
            for (SizeType i = 0; i <= text.Length() && count < 256; ++i)
            {
                if (i == text.Length() || text[i] == '\n')
                {
                    SizeType end = i;
                    if (end > lineStart && text[end - 1] == '\r') { --end; }
                    if (end - lineStart >= 5)
                    {
                        bool isUsing = true;
                        const char prefix[5] = {'u','s','i','n','g'};
                        for (SizeType k = 0; k < 5; ++k)
                        {
                            if (text[lineStart + k] != prefix[k]) { isUsing = false; break; }
                        }
                        if (isUsing && (text[lineStart + 5] == ' ' || text[lineStart + 5] == '\t'))
                        {
                            starts[count] = lineStart;
                            lengths[count] = end - lineStart;
                            lines[count] = count;
                            ++count;
                        }
                    }
                    lineStart = i + 1;
                }
            }
            for (SizeType i = 1; i < count; ++i)
            {
                const SizeType cur = lines[i];
                SizeType j = i;
                while (j > 0 && CompareLine(text, starts[lines[j - 1]], lengths[lines[j - 1]],
                                            starts[cur], lengths[cur]) > 0)
                {
                    lines[j] = lines[j - 1];
                    --j;
                }
                lines[j] = cur;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType k = 0; k < lengths[lines[i]]; ++k) { output.PushBack(text[starts[lines[i]] + k]); }
                if (i + 1 < count) { output.PushBack('\n'); }
            }
            return count;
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
