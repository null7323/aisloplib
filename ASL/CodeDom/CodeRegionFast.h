// ============================================================================
//  ASL/CodeDom/CodeRegionFast.h
//  #region/#endregion 指令扫描：嵌套深度、失配行与区域计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码折叠、文档大纲与生成模板检查常需要验证 #region/#endregion 是否
//  配对。逐行构造裁剪字符串会增加分配；本文件按行扫描可选空白后的指令
//  词，单遍给出最大嵌套深度、失配行号与区域数量。
// ============================================================================
#ifndef ASL_CODEDOM_CODEREGIONFAST_H
#define ASL_CODEDOM_CODEREGIONFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>#region/#endregion 指令扫描工具。</summary>
    class CodeRegionFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeRegionFast() = delete;

        /// <summary>识别单行是否为 #region 或 #endregion 指令。</summary>
        /// <param name="line">单行文本（不含行尾）。</param>
        /// <param name="isRegion">成功时写入是否为 #region；#endregion 为 false。</param>
        /// <returns>是区域指令返回 true；普通行返回 false。</returns>
        [[nodiscard]] static bool IsDirectiveLine(StringView line,
                                                    bool& isRegion) noexcept
        {
            SizeType pos = 0;
            while (pos < line.Length() &&
                   (line[pos] == ' ' || line[pos] == '\t')) { ++pos; }
            if (pos >= line.Length() || line[pos] != '#') { return false; }
            ++pos;
            if (StartsWith(line, pos, "region") &&
                !IsWordPart(line, pos + 6))
            {
                isRegion = true;
                return true;
            }
            if (StartsWith(line, pos, "endregion") &&
                !IsWordPart(line, pos + 9))
            {
                isRegion = false;
                return true;
            }
            return false;
        }

        /// <summary>扫描区域嵌套深度并检查配对。</summary>
        /// <param name="text">源码文本。</param>
        /// <param name="maxDepth">写入观察到的最大嵌套深度。</param>
        /// <param name="unmatchedLine">失败时写入失配的 1 基行号；成功为 0。</param>
        /// <returns>配对返回 true；多余 #endregion 或末尾未闭合返回 false。</returns>
        [[nodiscard]] static bool Balance(StringView text,
                                            SizeType& maxDepth,
                                            SizeType& unmatchedLine) noexcept
        {
            SizeType depth = 0;
            SizeType peak = 0;
            SizeType lineNumber = 0;
            SizeType pos = 0;
            const SizeType length = text.Length();
            while (pos <= length)
            {
                SizeType lineEnd = pos;
                while (lineEnd < length && text[lineEnd] != '\n' &&
                       text[lineEnd] != '\r')
                {
                    ++lineEnd;
                }
                ++lineNumber;
                bool isRegion = false;
                if (IsDirectiveLine(text.SubView(pos, lineEnd - pos), isRegion))
                {
                    if (isRegion)
                    {
                        ++depth;
                        if (depth > peak) { peak = depth; }
                    }
                    else
                    {
                        if (depth == 0)
                        {
                            maxDepth = peak;
                            unmatchedLine = lineNumber;
                            return false;
                        }
                        --depth;
                    }
                }
                if (lineEnd >= length) { break; }
                pos = lineEnd;
                if (text[pos] == '\r' && pos + 1 < length && text[pos + 1] == '\n')
                {
                    ++pos;
                }
                ++pos;
            }
            maxDepth = peak;
            unmatchedLine = depth > 0 ? lineNumber : 0;
            return depth == 0;
        }

        /// <summary>统计 #region 指令的总个数（含未闭合）。</summary>
        /// <param name="text">源码文本。</param>
        /// <returns>#region 行数。</returns>
        [[nodiscard]] static SizeType CountRegions(StringView text) noexcept
        {
            SizeType regions = 0;
            SizeType pos = 0;
            const SizeType length = text.Length();
            while (pos <= length)
            {
                SizeType lineEnd = pos;
                while (lineEnd < length && text[lineEnd] != '\n' &&
                       text[lineEnd] != '\r')
                {
                    ++lineEnd;
                }
                bool isRegion = false;
                if (IsDirectiveLine(text.SubView(pos, lineEnd - pos), isRegion) &&
                    isRegion)
                {
                    ++regions;
                }
                if (lineEnd >= length) { break; }
                pos = lineEnd;
                if (text[pos] == '\r' && pos + 1 < length && text[pos + 1] == '\n')
                {
                    ++pos;
                }
                ++pos;
            }
            return regions;
        }

    private:
        [[nodiscard]] static bool IsWordPart(StringView text,
                                               SizeType pos) noexcept
        {
            if (pos >= text.Length()) { return false; }
            const char ch = text[pos];
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                   (ch >= '0' && ch <= '9') || ch == '_';
        }

        [[nodiscard]] static bool StartsWith(StringView text, SizeType pos,
                                               const char* word) noexcept
        {
            SizeType i = 0;
            while (word[i] != '\0')
            {
                if (pos + i >= text.Length() || text[pos + i] != word[i])
                {
                    return false;
                }
                ++i;
            }
            return true;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_CODEREGIONFAST_H
