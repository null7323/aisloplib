// ============================================================================
//  ASL/CodeDom/SourceLineTableFast.h
//  源码行起始偏移表：单遍建表 + 二分行列定位 + 行长度计算
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  诊断输出、断点映射与代码高亮需要把字节偏移转换为行/列或读取整行。
//  每次遇到错误再线性数换行符在长文件上代价高；本文件预先记录每行起始
//  偏移，之后用二分查找定位行列，且构建函数只写调用方数组并按行数返回
//  总数，允许容量不足时探测所需条目数。
// ============================================================================
#ifndef ASL_CODEDOM_SOURCELINETABLEFAST_H
#define ASL_CODEDOM_SOURCELINETABLEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>源码行起始表构建与偏移定位工具。</summary>
    class SourceLineTableFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SourceLineTableFast() = delete;

        /// <summary>统计源码行数（以 \n 分段）。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>行数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType LineCount(StringView source) noexcept
        {
            if (source.IsEmpty()) { return 0; }
            SizeType lines = 1;
            for (SizeType i = 0; i < source.Length(); ++i)
            {
                if (source[i] == '\n') { ++lines; }
            }
            return lines;
        }

        /// <summary>构建每行起始字节偏移数组。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="starts">输出数组，写入 min(总行数, capacity) 项。</param>
        /// <param name="capacity">输出数组容量。</param>
        /// <returns>源码总行数（可能大于已写入项数）；空文本返回 0。</returns>
        [[nodiscard]] static SizeType BuildLineStarts(StringView source,
                                                        SizeType* starts,
                                                        SizeType capacity) noexcept
        {
            if (source.IsEmpty()) { return 0; }
            SizeType lines = 1;
            if (starts != nullptr && capacity > 0) { starts[0] = 0; }
            for (SizeType i = 0; i < source.Length(); ++i)
            {
                if (source[i] == '\n')
                {
                    if (starts != nullptr && lines < capacity)
                    {
                        starts[lines] = i + 1;
                    }
                    ++lines;
                }
            }
            return lines;
        }

        /// <summary>把字节偏移定位为 0 基行号与列号。</summary>
        /// <param name="starts">行起始偏移数组。</param>
        /// <param name="lineCount">数组中有效行数。</param>
        /// <param name="source">源码文本，用于钳制偏移。</param>
        /// <param name="offset">字节偏移，超过源码长度时按末尾处理。</param>
        /// <param name="line">输出 0 基行号。</param>
        /// <param name="column">输出 0 基列号（字节偏移减行首）。</param>
        /// <returns>定位成功返回 true；starts 为空或 lineCount 为 0 返回 false。</returns>
        [[nodiscard]] static bool Locate(const SizeType* starts, SizeType lineCount,
                                           StringView source, SizeType offset,
                                           SizeType& line,
                                           SizeType& column) noexcept
        {
            if (starts == nullptr || lineCount == 0) { return false; }
            if (offset > source.Length()) { offset = source.Length(); }
            if (offset < starts[0]) { offset = starts[0]; }
            SizeType low = 0;
            SizeType high = lineCount;
            while (low + 1 < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (starts[mid] <= offset) { low = mid; }
                else { high = mid; }
            }
            line = low;
            column = offset - starts[low];
            return true;
        }

        /// <summary>返回从指定行首到行界（不含 \r 与 \n）的字节数。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="lineStart">行起始字节偏移。</param>
        /// <returns>行内容字节数；越界或空行返回 0。</returns>
        [[nodiscard]] static SizeType LineLength(StringView source,
                                                   SizeType lineStart) noexcept
        {
            if (lineStart >= source.Length()) { return 0; }
            SizeType pos = lineStart;
            while (pos < source.Length())
            {
                const char ch = source[pos];
                if (ch == '\r' || ch == '\n') { break; }
                ++pos;
            }
            return pos - lineStart;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_SOURCELINETABLEFAST_H
