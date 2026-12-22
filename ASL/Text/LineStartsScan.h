// ASL/Text/LineStartsScan.h
// 行首偏移扫描
#ifndef ASL_TEXT_LINESTARTSSCAN_H
#define ASL_TEXT_LINESTARTSSCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>行首偏移表与偏移→行号定位。</summary>
    /// <remarks>
    /// 行首数组以 0 开始、以换行后的位置递增；CRLF 只记一次，
    /// 因此行号 = 行的上界（二分），偏移到行号的查询是 O(log 行数)。
    /// </remarks>
    class LineStartsScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineStartsScan() = delete;
        /// <summary>构建行首偏移表。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="starts">输出数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>写入的行数（至少 1 行；容量为 0 返回 0）。</returns>
        static SizeType Build(const char* text, SizeType length, SizeType* starts,
                              SizeType capacity) noexcept
        {
            if (starts == nullptr || capacity == 0) { return 0; }
            SizeType lines = 0;
            starts[lines++] = 0;
            if (text == nullptr) { return lines; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (text[i] != '\n' && text[i] != '\r') { continue; }
                SizeType next = i + 1;
                if (text[i] == '\r' && next < length && text[next] == '\n') { ++next; }
                if (next >= length) { break; }
                if (lines >= capacity) { break; }
                starts[lines++] = next;
                i = next - 1;
            }
            return lines;
        }
        /// <summary>把偏移换算为 0 基行号。</summary>
        /// <param name="starts">行首表。</param>
        /// <param name="lines">行数。</param>
        /// <param name="offset">字节偏移。</param>
        /// <returns>行号；空表返回 0。</returns>
        [[nodiscard]] static SizeType LineOf(const SizeType* starts, SizeType lines,
                                             SizeType offset) noexcept
        {
            if (starts == nullptr || lines == 0) { return 0; }
            SizeType low = 0;
            SizeType high = lines;
            while (low + 1 < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (starts[middle] <= offset) { low = middle; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>取指定行的字节范围。</summary>
        /// <param name="starts">行首表。</param>
        /// <param name="lines">行数。</param>
        /// <param name="totalLength">文本总长度。</param>
        /// <param name="line">行号。</param>
        /// <param name="begin">输出行起点。</param>
        /// <param name="end">输出行终点（不含换行符）。</param>
        /// <returns>行存在返回 true。</returns>
        static bool LineRange(const SizeType* starts, SizeType lines, SizeType totalLength,
                              SizeType line, SizeType& begin, SizeType& end) noexcept
        {
            begin = 0;
            end = 0;
            if (starts == nullptr || line >= lines) { return false; }
            begin = starts[line];
            end = line + 1 < lines ? starts[line + 1] : totalLength;
            return true;
        }
    };
}
#endif  // ASL_TEXT_LINESTARTSSCAN_H
