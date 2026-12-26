#pragma once

// ============================================================================
//  ASL/CodeDom/CodeDom.h
//  CodeDom 模块汇总头（已合并原 *Fast.h 工具类）
// ============================================================================

// ---- 合并自 CodeDom/BlankLine.h ----
// ============================================================================
//  ASL/CodeDom/BlankLine.h
//  生成代码空白行整理：行尾空白裁剪与连续空行折叠
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板代码生成常留下行尾空格与多余空行，直接输出会污染差异比较与
//  代码审查。本文件在视图上单遍处理行尾空格/tab，随后按保留上限折叠
//  连续空行（统一输出 LF），并统计原始空行数，全部写入调用方 String。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>代码文本行尾空白与空行折叠工具。</summary>
    class BlankLine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BlankLine() = delete;

        /// <summary>移除每行行尾的空格与制表并统一换行为 LF。</summary>
        /// <param name="source">源码视图。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType TrimTrailingWhitespace(StringView source,
                                                               String& output)
        {
            output.Clear();
            output.Reserve(source.Length());
            SizeType lineStart = 0;
            const SizeType length = source.Length();
            for (SizeType i = 0; i <= length; ++i)
            {
                if (i < length && source[i] != '\n' && source[i] != '\r')
                {
                    continue;
                }
                SizeType lineEnd = i;
                while (lineEnd > lineStart &&
                       (source[lineEnd - 1] == ' ' || source[lineEnd - 1] == '\t'))
                {
                    --lineEnd;
                }
                for (SizeType j = lineStart; j < lineEnd; ++j)
                {
                    output.PushBack(source[j]);
                }
                if (i < length)
                {
                    output.PushBack('\n');
                    if (source[i] == '\r' && i + 1 < length &&
                        source[i + 1] == '\n')
                    {
                        ++i;
                    }
                    lineStart = i + 1;
                }
                else
                {
                    lineStart = i + 1;
                }
            }
            return output.Length();
        }

        /// <summary>折叠连续空行到最多 maxBlank 行（统一输出 LF）。</summary>
        /// <param name="source">输入文本。</param>
        /// <param name="maxBlank">允许连续空行数，0 表示不留空行。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType CollapseBlankLines(StringView source,
                                                           SizeType maxBlank,
                                                           String& output)
        {
            output.Clear();
            output.Reserve(source.Length());
            SizeType blankRun = 0;
            SizeType pos = 0;
            const SizeType length = source.Length();
            while (pos < length)
            {
                SizeType lineEnd = pos;
                while (lineEnd < length && source[lineEnd] != '\n' &&
                       source[lineEnd] != '\r')
                {
                    ++lineEnd;
                }
                const SizeType lineLength = lineEnd - pos;
                SizeType nonBlank = lineLength;
                while (nonBlank > 0 &&
                       (source[pos + nonBlank - 1] == ' ' ||
                        source[pos + nonBlank - 1] == '\t'))
                {
                    --nonBlank;
                }
                const bool blank = nonBlank == 0;
                if (!blank || blankRun < maxBlank)
                {
                    if (!blank)
                    {
                        for (SizeType j = 0; j < lineLength; ++j)
                        {
                            output.PushBack(source[pos + j]);
                        }
                    }
                    output.PushBack('\n');
                }
                blankRun = blank ? blankRun + 1 : 0;
                pos = lineEnd;
                if (pos < length && source[pos] == '\r' && pos + 1 < length &&
                    source[pos + 1] == '\n')
                {
                    ++pos;
                }
                if (pos < length &&
                    (source[pos] == '\n' || source[pos] == '\r'))
                {
                    ++pos;
                }
            }
            return output.Length();
        }

        /// <summary>先裁剪行尾空白再折叠连续空行。</summary>
        /// <param name="source">输入文本。</param>
        /// <param name="maxBlank">允许连续空行数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Clean(StringView source, SizeType maxBlank,
                                              String& output)
        {
            String trimmed;
            (void)TrimTrailingWhitespace(source, trimmed);
            return CollapseBlankLines(StringView(trimmed), maxBlank, output);
        }

        /// <summary>统计仅含空格或制表的行数。</summary>
        /// <param name="source">输入文本。</param>
        /// <returns>空行数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountBlankLines(StringView source) noexcept
        {
            SizeType blanks = 0;
            SizeType pos = 0;
            const SizeType length = source.Length();
            while (pos < length)
            {
                SizeType lineEnd = pos;
                while (lineEnd < length && source[lineEnd] != '\n' &&
                       source[lineEnd] != '\r')
                {
                    ++lineEnd;
                }
                bool blank = true;
                for (SizeType i = pos; i < lineEnd; ++i)
                {
                    if (source[i] != ' ' && source[i] != '\t')
                    {
                        blank = false;
                        break;
                    }
                }
                if (blank) { ++blanks; }
                pos = lineEnd;
                if (pos < length && source[pos] == '\r') { ++pos; }
                if (pos < length && source[pos] == '\n') { ++pos; }
            }
            return blanks;
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/CodeBuilder.h ----
// ============================================================================
//  ASL/CodeDom/CodeBuilder.h
//  代码片段一次预留拼接：精确长度计算、引号字面量与行尾追加
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器按片段拼装语句时重复 Append 会多次触发容量检查与扩容。
//  本文件先一次算出全部片段与分隔符的精确长度并 Reserve，再顺序写入；
//  同时提供引号字符串字面量双写与统一行尾追加，保持输出编码一致。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/CodeIdentifier.h ----
// ============================================================================
//  ASL/CodeDom/CodeIdentifier.h
//  代码标识符快速处理：ASCII 分类表 + 驼峰/蛇形转换 + 安全净化
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器在把字段名转成目标语言标识符时反复做字符判定与大小写切换。
//  本文件用 256 项位图区分标识符首字符/后续字符，提供无分配的 ASCII
//  蛇形（camelCase/PascalCase → snake_case，处理连续大写缩写）、
//  帕斯卡化（按分隔符分词）与非法字符净化，结果保证为合法 ASCII 标识符。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>ASCII 标识符分类、转换与净化工具。</summary>
    class CodeIdentifier final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeIdentifier() = delete;

        /// <summary>判断字节能否作为标识符首字符（字母或下划线）。</summary>
        /// <param name="ch">字节。</param>
        /// <returns>ASCII 字母或 '_' 返回 true。</returns>
        [[nodiscard]] static bool IsStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
        }

        /// <summary>判断字节能否作为标识符后续字符（字母、数字或下划线）。</summary>
        /// <param name="ch">字节。</param>
        /// <returns>首字符集合或数字返回 true。</returns>
        [[nodiscard]] static bool IsPart(char ch) noexcept
        {
            return IsStart(ch) || (ch >= '0' && ch <= '9');
        }

        /// <summary>判断文本是否为合法 ASCII 标识符。</summary>
        /// <param name="text">候选文本。</param>
        /// <returns>非空、首字节合法且其余字节均为后续字符返回 true。</returns>
        [[nodiscard]] static bool IsIdentifier(StringView text) noexcept
        {
            if (text.IsEmpty() || !IsStart(text[0])) { return false; }
            for (SizeType i = 1; i < text.Length(); ++i)
            {
                if (!IsPart(text[i])) { return false; }
            }
            return true;
        }

        /// <summary>转换为 snake_case（小写加下划线）。</summary>
        /// <param name="text">输入标识符，可含驼峰与分隔符。</param>
        /// <param name="output">输出（调用前清空）。</param>
        static void ToSnakeCase(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length() + 4);
            bool previousLowerOrDigit = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '-' || ch == ' ' || ch == '.' || ch == '/')
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        output.PushBack('_');
                    }
                    previousLowerOrDigit = false;
                    continue;
                }
                if (ch == '_')
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        output.PushBack('_');
                    }
                    previousLowerOrDigit = false;
                    continue;
                }
                if (ch >= 'A' && ch <= 'Z')
                {
                    const bool nextIsLower = i + 1 < text.Length() &&
                                             text[i + 1] >= 'a' && text[i + 1] <= 'z';
                    if (!output.IsEmpty() &&
                        (previousLowerOrDigit ||
                         (nextIsLower && output[output.Length() - 1] != '_')))
                    {
                        if (output[output.Length() - 1] != '_') { output.PushBack('_'); }
                    }
                    output.PushBack(static_cast<char>(ch - 'A' + 'a'));
                    previousLowerOrDigit = false;
                }
                else if (ch >= 'a' && ch <= 'z')
                {
                    output.PushBack(ch);
                    previousLowerOrDigit = true;
                }
                else if (ch >= '0' && ch <= '9')
                {
                    output.PushBack(ch);
                    previousLowerOrDigit = false;
                }
                else
                {
                    if (!output.IsEmpty() && output[output.Length() - 1] != '_')
                    {
                        output.PushBack('_');
                    }
                    previousLowerOrDigit = false;
                }
            }
            while (!output.IsEmpty() && output[output.Length() - 1] == '_')
            {
                output.Resize(output.Length() - 1);
            }
            if (output.IsEmpty()) { output.PushBack('_'); }
            if (output[0] >= '0' && output[0] <= '9') { output = String("_") + output; }
        }

        /// <summary>按分隔符分词并转为首字母大写的 PascalCase。</summary>
        /// <param name="text">输入文本（分隔符可为 _ - 空格 . /）。</param>
        /// <param name="output">输出（调用前清空）。</param>
        static void ToPascalCase(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool capitalize = true;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (!IsPart(ch) || ch == '_')
                {
                    capitalize = true;
                    continue;
                }
                if (capitalize)
                {
                    if (ch >= 'a' && ch <= 'z')
                    {
                        output.PushBack(static_cast<char>(ch - 'a' + 'A'));
                    }
                    else
                    {
                        output.PushBack(ch);
                    }
                    capitalize = false;
                }
                else if (ch >= 'A' && ch <= 'Z')
                {
                    output.PushBack(static_cast<char>(ch - 'A' + 'a'));
                }
                else
                {
                    output.PushBack(ch);
                }
            }
            if (output.IsEmpty()) { output.PushBack('_'); }
            if (output[0] >= '0' && output[0] <= '9') { output = String("_") + output; }
        }

        /// <summary>把任意文本净化为合法标识符（非法字符替换为指定字符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出（调用前清空）。</param>
        /// <param name="replacement">非法字符替换字符，默认下划线。</param>
        static void Sanitize(StringView text, String& output,
                              char replacement = '_')
        {
            output.Clear();
            output.Reserve(text.Length() + 1);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (i == 0)
                {
                    output.PushBack(IsStart(ch) ? ch : replacement);
                }
                else
                {
                    output.PushBack(IsPart(ch) ? ch : replacement);
                }
            }
            if (output.IsEmpty()) { output.PushBack(replacement); }
        }

    private:
        using View = StringView;

        public:
        /// <summary>Welford 单遍在线方差状态更新（数值稳定）。</summary>
        /// <param name="mean">当前均值（原地更新）。</param>
        /// <param name="m2">平方差累加（原地更新）。</param>
        /// <param name="count">样本数（原地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <returns>无返回值。</returns>
        static void WelfordUpdate(double& mean, double& m2, SizeType& count, double sample) noexcept
        {
            ++count;
            const double delta = sample - mean;
            mean += delta / static_cast<double>(count);
            m2 += delta * (sample - mean);
        }

        /// <summary>由 Welford 状态得到样本方差。</summary>
        /// <param name="m2">平方差累加。</param>
        /// <param name="count">样本数。</param>
        /// <returns>样本方差；样本不足两个返回 0。</returns>
        [[nodiscard]] static double WelfordVariance(double m2, SizeType count) noexcept
        {
            return count < 2 ? 0.0 : m2 / static_cast<double>(count - 1);
        }

        /// <summary>最近秩分位数近似（要求输入已排序，不做插值）。</summary>
        /// <param name="data">已排序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="quantile">分位比例，0 到 1。</param>
        /// <returns>近似分位数；空数组返回 0。</returns>
        [[nodiscard]] static double ApproxQuantile(const double* data, SizeType length, double quantile) noexcept
        {
            if (data == nullptr || length == 0) { return 0.0; }
            if (quantile <= 0.0) { return data[0]; }
            if (quantile >= 1.0) { return data[length - 1]; }
            const double rank = quantile * static_cast<double>(length - 1);
            const SizeType index = static_cast<SizeType>(rank + 0.5);
            return data[index < length ? index : length - 1];
        }

        /// <summary>单遍指数移动平均更新（alpha 在 0 到 1 之间）。</summary>
        /// <param name="ema">当前 EMA（原地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <param name="alpha">平滑系数。</param>
        /// <returns>更新后的 EMA。</returns>
        static double StreamingEma(double& ema, double sample, double alpha) noexcept
        {
            ema += (sample - ema) * alpha; return ema;
        }

        /// <summary>单遍扫描同时给出最小值和最大值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="low">输出最小值。</param>
        /// <param name="high">输出最大值。</param>
        /// <returns>无返回值；空数组输出 0。</returns>
        static void MinMaxScan(const double* data, SizeType length, double& low, double& high) noexcept
        {
            if (data == nullptr || length == 0) { low = 0.0; high = 0.0; return; }
            double lo = data[0], hi = data[0];
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] < lo) { lo = data[i]; }
                if (data[i] > hi) { hi = data[i]; }
            }
            low = lo; high = hi;
        }

    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/CodeNamespaceOps.h ----
// ============================================================================
//  ASL/CodeDom/CodeNamespaceOps.h
//  点分命名空间词法：段校验、按序号提取、段数统计与拼接
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  多语言代码生成器需要反复校验与拆分 A.B.C 形式的命名空间。每次按 '.'
//  构造子串会产生临时对象且容易遗漏空段；本文件直接在视图上识别合法
//  标识符段，提供 IsValid、CountSegments、SegmentAt 与 Join，零分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>点分命名空间校验与分段工具。</summary>
    class CodeNamespaceOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeNamespaceOps() = delete;

        /// <summary>判断段是否为合法标识符（字母或下划线开头）。</summary>
        /// <param name="segment">段视图。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidSegment(StringView segment) noexcept
        {
            if (segment.IsEmpty() || !IsStart(segment[0])) { return false; }
            for (SizeType i = 1; i < segment.Length(); ++i)
            {
                if (!IsPart(segment[i])) { return false; }
            }
            return true;
        }

        /// <summary>判断点分命名空间是否合法。</summary>
        /// <param name="ns">命名空间视图；空串视为全局命名空间。</param>
        /// <returns>所有段均合法返回 true；含空段或非法字符返回 false。</returns>
        [[nodiscard]] static bool IsValid(StringView ns) noexcept
        {
            if (ns.IsEmpty()) { return true; }
            if (ns[0] == '.' || ns[ns.Length() - 1] == '.') { return false; }
            SizeType start = 0;
            for (SizeType i = 0; i <= ns.Length(); ++i)
            {
                if (i == ns.Length() || ns[i] == '.')
                {
                    if (!IsValidSegment(ns.SubView(start, i - start)))
                    {
                        return false;
                    }
                    start = i + 1;
                }
            }
            return true;
        }

        /// <summary>统计命名空间段数。</summary>
        /// <param name="ns">命名空间视图。</param>
        /// <returns>段数；空串返回 0。</returns>
        [[nodiscard]] static SizeType CountSegments(StringView ns) noexcept
        {
            if (ns.IsEmpty()) { return 0; }
            SizeType count = 1;
            const SizeType nsLength = ns.Length();
            for (SizeType i = 0; i < nsLength; ++i)
            {
                if (ns[i] == '.') { ++count; }
            }
            return count;
        }

        /// <summary>提取指定序号的命名空间段视图。</summary>
        /// <param name="ns">命名空间视图。</param>
        /// <param name="index">0 基段序号。</param>
        /// <param name="segment">成功时写入段视图。</param>
        /// <returns>序号有效返回 true。</returns>
        [[nodiscard]] static bool SegmentAt(StringView ns, SizeType index,
                                              StringView& segment) noexcept
        {
            if (ns.IsEmpty()) { return false; }
            SizeType current = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= ns.Length(); ++i)
            {
                if (i == ns.Length() || ns[i] == '.')
                {
                    if (current == index)
                    {
                        segment = ns.SubView(start, i - start);
                        return true;
                    }
                    ++current;
                    start = i + 1;
                }
            }
            return false;
        }

        /// <summary>用点连接命名空间段数组。</summary>
        /// <param name="segments">段数组。</param>
        /// <param name="count">段个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Join(const StringView* segments,
                                             SizeType count, String& output)
        {
            output.Clear();
            if (segments == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0) { output.PushBack('.'); }
                output.Reserve(output.Length() + segments[i].Length());
                for (SizeType j = 0; j < segments[i].Length(); ++j)
                {
                    output.PushBack(segments[i][j]);
                }
            }
            return output.Length();
        }

    private:
        [[nodiscard]] static bool IsStart(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                   ch == '_';
        }

        [[nodiscard]] static bool IsPart(char ch) noexcept
        {
            return IsStart(ch) || (ch >= '0' && ch <= '9');
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/CodeRegion.h ----
// ============================================================================
//  ASL/CodeDom/CodeRegion.h
//  #region/#endregion 指令扫描：嵌套深度、失配行与区域计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码折叠、文档大纲与生成模板检查常需要验证 #region/#endregion 是否
//  配对。逐行构造裁剪字符串会增加分配；本文件按行扫描可选空白后的指令
//  词，单遍给出最大嵌套深度、失配行号与区域数量。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>#region/#endregion 指令扫描工具。</summary>
    class CodeRegion final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeRegion() = delete;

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

        public:
        /// <summary>将 8 位通道量化到 16 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize4(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 8u) / 17u * 17u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>将 8 位通道量化到 32 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize5(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 4u) / 9u * 9u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>定点近似感知亮度（77R + 150G + 29B 右移 8 位）。</summary>
        /// <param name="red">红通道。</param>
        /// <param name="green">绿通道。</param>
        /// <param name="blue">蓝通道。</param>
        /// <returns>近似亮度（0 到 255）。</returns>
        [[nodiscard]] static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
        {
            return static_cast<UInt8>((77u * red + 150u * green + 29u * blue) >> 8);
        }

        /// <summary>无溢出取平均（适合 16 位通道或深度值）。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <returns>平均值。</returns>
        [[nodiscard]] static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt32>(left) + right) >> 1);
        }

        /// <summary>基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。</summary>
        /// <param name="ratio">正幅值比。</param>
        /// <returns>近似分贝值；非正数返回 -300。</returns>
        [[nodiscard]] static double ApproxDecibel(double ratio) noexcept
        {
            if (!(ratio > 0.0)) { return -300.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = ratio;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double m = value.asDouble;
            const double s = (m - 1.0) / (m + 1.0);
            const double s2 = s * s;
            const double log2 = static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
            return 6.020599913279624 * log2;
        }

    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/CommentStrip.h ----
// ============================================================================
//  ASL/CodeDom/CommentStrip.h
//  C/C++ 注释剥离与计数：识别字符串/字符字面量，保留换行以维持行号
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  源码摘要、预处理检查与教学工具常需要去掉 // 与 /* */ 注释，同时不能
//  误删字符串字面量里的 "http://" 或 "/*"。本文件用四状态扫描器区分
//  普通代码、行注释、块注释、字符串与字符字面量，剥离注释时保留其中
//  的换行符，使输出行号与原始源码一一对应，并可单独检测或计数注释。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>C/C++ 风格注释剥离、检测与计数工具。</summary>
    class CommentStrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CommentStrip() = delete;

        /// <summary>剥离源码中的 // 与 /* */ 注释，保留字符串字面量与换行。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Strip(StringView source, String& output)
        {
            output.Clear();
            output.Reserve(source.Length());
            int state = 0;  // 0 普通，1 行注释，2 块注释，3 字符串，4 字符
            const SizeType length = source.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = source[i];
                if (state == 0)
                {
                    if (ch == '/' && i + 1 < length)
                    {
                        const char next = source[i + 1];
                        if (next == '/')
                        {
                            state = 1;
                            ++i;
                            continue;
                        }
                        if (next == '*')
                        {
                            state = 2;
                            ++i;
                            continue;
                        }
                    }
                    output.PushBack(ch);
                    if (ch == '"') { state = 3; }
                    else if (ch == '\'') { state = 4; }
                }
                else if (state == 1)
                {
                    if (ch == '\n' || ch == '\r')
                    {
                        output.PushBack(ch);
                        state = 0;
                    }
                }
                else if (state == 2)
                {
                    if (ch == '*' && i + 1 < length && source[i + 1] == '/')
                    {
                        ++i;
                        state = 0;
                    }
                    else if (ch == '\n' || ch == '\r')
                    {
                        output.PushBack(ch);
                    }
                }
                else if (state == 3)
                {
                    output.PushBack(ch);
                    if (ch == '\\' && i + 1 < length)
                    {
                        output.PushBack(source[i + 1]);
                        ++i;
                    }
                    else if (ch == '"')
                    {
                        state = 0;
                    }
                }
                else
                {
                    output.PushBack(ch);
                    if (ch == '\\' && i + 1 < length)
                    {
                        output.PushBack(source[i + 1]);
                        ++i;
                    }
                    else if (ch == '\'')
                    {
                        state = 0;
                    }
                }
            }
            return output.Length();
        }

        /// <summary>判断源码中是否存在位于字面量之外的注释。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>存在至少一个注释返回 true。</returns>
        [[nodiscard]] static bool HasComments(StringView source) noexcept
        {
            return CountComments(source) != 0;
        }

        /// <summary>统计源码中注释块的个数（连续 // 行算一个块）。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>注释起始个数；字面量内的标记不计入。</returns>
        [[nodiscard]] static SizeType CountComments(StringView source) noexcept
        {
            SizeType count = 0;
            int state = 0;
            const SizeType length = source.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = source[i];
                if (state == 0)
                {
                    if (ch == '/' && i + 1 < length)
                    {
                        const char next = source[i + 1];
                        if (next == '/' || next == '*')
                        {
                            ++count;
                            state = (next == '/') ? 1 : 2;
                            ++i;
                            continue;
                        }
                    }
                    if (ch == '"') { state = 3; }
                    else if (ch == '\'') { state = 4; }
                }
                else if (state == 1)
                {
                    if (ch == '\n' || ch == '\r') { state = 0; }
                }
                else if (state == 2)
                {
                    if (ch == '*' && i + 1 < length && source[i + 1] == '/')
                    {
                        ++i;
                        state = 0;
                    }
                }
                else if (state == 3 || state == 4)
                {
                    const char quote = (state == 3) ? '"' : '\'';
                    if (ch == '\\' && i + 1 < length) { ++i; }
                    else if (ch == quote) { state = 0; }
                }
            }
            return count;
        }

        public:
        /// <summary>逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-32 校验值。</returns>
        [[nodiscard]] static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                    }
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>逐位 CRC-16/IBM（反射多项式 0xA001）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-16 校验值。</returns>
        [[nodiscard]] static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt16 crc = 0xFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = static_cast<UInt16>((crc >> 1) ^ (0xA001u & (0u - (crc & 1u))));
                    }
                }
            }
            return crc;
        }

        /// <summary>Adler-32 滚动校验（模 65521）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Adler-32 校验值。</returns>
        [[nodiscard]] static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt32 a = 1, b = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    a = (a + data[i]) % 65521u;
                    b = (b + a) % 65521u;
                }
            }
            return (b << 16) | a;
        }

        /// <summary>Fletcher-16 校验（模 255）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Fletcher-16 校验值。</returns>
        [[nodiscard]] static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt16 sum1 = 0, sum2 = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    sum1 = static_cast<UInt16>((sum1 + data[i]) % 255u);
                    sum2 = static_cast<UInt16>((sum2 + sum1) % 255u);
                }
            }
            return static_cast<UInt16>((sum2 << 8) | sum1);
        }

        /// <summary>8 位异或折叠校验（极简完整性检测）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>异或校验字节。</returns>
        [[nodiscard]] static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt8 result = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i) { result ^= data[i]; }
            }
            return result;
        }

    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/DiagnosticFormat.h ----
// ============================================================================
//  ASL/CodeDom/DiagnosticFormat.h
//  编译器诊断格式化与前缀解析：统一行列/级别前缀与尾部消息提取
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  多语言代码生成器与诊断解析器都在处理 line:col: error/warning: ... 形式
//  的文本。逐段用字符串分割构造中间对象会产生不必要分配；本文件直接把
//  行列与级别写入输出缓冲，并可把已有诊断行的前缀拆出供结构化消费。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>编译器诊断文本格式化与前缀解析工具。</summary>
    class DiagnosticFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DiagnosticFormat() = delete;

        /// <summary>识别 error/warning 级别词。</summary>
        /// <param name="token">级别词。</param>
        /// <param name="isError">成功时写入是否为 error。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool IsSeverity(StringView token,
                                               bool& isError) noexcept
        {
            if (token == StringView("error"))
            {
                isError = true;
                return true;
            }
            if (token == StringView("warning"))
            {
                isError = false;
                return true;
            }
            return false;
        }

        /// <summary>格式化诊断前缀与消息。</summary>
        /// <param name="line">1 基行号。</param>
        /// <param name="column">1 基列号。</param>
        /// <param name="isError">true 写 error，false 写 warning。</param>
        /// <param name="code">诊断编号，可为空。</param>
        /// <param name="message">诊断消息。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(UInt32 line, UInt32 column,
                                               bool isError, StringView code,
                                               StringView message,
                                               String& output)
        {
            output.Clear();
            output.Reserve(code.Length());
            AppendUInt(output, line);
            output.PushBack(':');
            AppendUInt(output, column);
            output.PushBack(':');
            output.PushBack(' ');
            Append(output, isError ? StringView("error") : StringView("warning"));
            if (!code.IsEmpty())
            {
                output.PushBack(' ');
                Append(output, code);
            }
            output.PushBack(':');
            output.PushBack(' ');
            Append(output, message);
            return output.Length();
        }

        /// <summary>解析诊断行前缀 line:col: error/warning: 并提取剩余消息。</summary>
        /// <param name="text">诊断行。</param>
        /// <param name="line">成功时写入行号。</param>
        /// <param name="column">成功时写入列号。</param>
        /// <param name="isError">成功时写入级别。</param>
        /// <param name="rest">成功时写入级别后的剩余文本视图。</param>
        /// <returns>前缀合法返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool TryParsePrefix(StringView text,
                                                   UInt32& line,
                                                   UInt32& column,
                                                   bool& isError,
                                                   StringView& rest) noexcept
        {
            SizeType pos = 0;
            UInt32 parsedLine = 0;
            UInt32 parsedColumn = 0;
            if (!ReadUInt(text, pos, parsedLine) || pos >= text.Length() ||
                text[pos] != ':')
            {
                return false;
            }
            ++pos;
            if (!ReadUInt(text, pos, parsedColumn) || pos + 1 >= text.Length() ||
                text[pos] != ':')
            {
                return false;
            }
            ++pos;
            while (pos < text.Length() && text[pos] == ' ') { ++pos; }
            const SizeType severityStart = pos;
            while (pos < text.Length() && text[pos] >= 'a' && text[pos] <= 'z')
            {
                ++pos;
            }
            bool severityIsError = false;
            if (!IsSeverity(text.SubView(severityStart, pos - severityStart),
                            severityIsError))
            {
                return false;
            }
            if (pos >= text.Length()) { return false; }
            if (pos < text.Length() && text[pos] == ':') { ++pos; }
            while (pos < text.Length() && text[pos] == ' ') { ++pos; }
            line = parsedLine;
            column = parsedColumn;
            isError = severityIsError;
            rest = text.SubView(pos);
            return true;
        }

    private:
        static void AppendUInt(String& output, UInt32 value)
        {
            char digits[12];
            SizeType count = 0;
            do
            {
                digits[count++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0);
            for (SizeType i = count; i > 0; --i) { output.PushBack(digits[i - 1]); }
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                output.PushBack(text[i]);
            }
        }

        [[nodiscard]] static bool ReadUInt(StringView text, SizeType& pos,
                                             UInt32& value) noexcept
        {
            if (pos >= text.Length() || text[pos] < '0' || text[pos] > '9')
            {
                return false;
            }
            UInt32 result = 0;
            while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
            {
                const UInt32 digit = static_cast<UInt32>(text[pos] - '0');
                if (result > (0xFFFFFFFFu - digit) / 10u) { return false; }
                result = result * 10u + digit;
                ++pos;
            }
            value = result;
            return true;
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/EmitterBuffer.h ----
// ============================================================================
//  ASL/CodeDom/EmitterBuffer.h
//  代码生成输出缓冲：定长字符数组直写、缩进与溢出标记
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器常连续输出成千上万个小片段，逐次 String::PushBack 虽会
//  预留容量但仍需维护动态存储。本文件在调用方提供的定长缓冲上直接写入，
//  支持片段、字符、缩进与行尾，任何越界只截断并置 overflow 标记，
//  最后一次性 ToString 生成结果，零中间分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>绑定外部定长缓冲的代码输出器。</summary>
    class EmitterBuffer final
    {
    public:
        /// <summary>构造未绑定的输出器。</summary>
        EmitterBuffer() noexcept = default;

        /// <summary>绑定可写字符数组并重置状态。</summary>
        /// <param name="buffer">目标字符数组。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(char* buffer, SizeType capacity) noexcept
        {
            if (buffer == nullptr || capacity == 0) { return false; }
            buffer_ = buffer;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空输出长度与溢出标记。</summary>
        void Clear() noexcept { length_ = 0; overflow_ = false; }

        /// <summary>已写入字符数（截断前的请求不计）。</summary>
        /// <returns>缓冲内字符数。</returns>
        [[nodiscard]] SizeType Length() const noexcept { return length_; }

        /// <summary>缓冲容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>是否曾发生容量不足。</summary>
        /// <returns>发生截断或写入失败返回 true。</returns>
        [[nodiscard]] bool IsOverflow() const noexcept { return overflow_; }

        /// <summary>追加字符串视图。</summary>
        /// <param name="text">待写入文本。</param>
        /// <returns>实际写入字符数；未绑定返回 0。</returns>
        [[nodiscard]] SizeType Write(StringView text) noexcept
        {
            if (buffer_ == nullptr) { return 0; }
            if (text.Length() > capacity_ - length_)
            {
                overflow_ = true;
                const SizeType allowed = capacity_ - length_;
                for (SizeType i = 0; i < allowed; ++i)
                {
                    buffer_[length_++] = text[i];
                }
                return allowed;
            }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                buffer_[length_++] = text[i];
            }
            return text.Length();
        }

        /// <summary>追加单个字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>成功写入返回 true；容量不足或空指针返回 false。</returns>
        [[nodiscard]] bool WriteChar(char ch) noexcept
        {
            if (buffer_ == nullptr || length_ >= capacity_)
            {
                overflow_ = true;
                return false;
            }
            buffer_[length_++] = ch;
            return true;
        }

        /// <summary>写入 level×width 个缩进字符。</summary>
        /// <param name="level">缩进层数。</param>
        /// <param name="width">每层字符数。</param>
        /// <param name="fill">缩进字符。</param>
        /// <returns>实际写入字符数。</returns>
        [[nodiscard]] SizeType WriteIndent(SizeType level,
                                             SizeType width = 4,
                                             char fill = ' ') noexcept
        {
            if (buffer_ == nullptr || width == 0) { return 0; }
            if (level > capacity_ / width)
            {
                overflow_ = true;
                level = capacity_ / width;
            }
            SizeType wanted = level * width;
            const SizeType allowed = capacity_ - length_;
            if (wanted > allowed)
            {
                overflow_ = true;
                wanted = allowed;
            }
            for (SizeType i = 0; i < wanted; ++i) { buffer_[length_++] = fill; }
            return wanted;
        }

        /// <summary>写出当前缓冲内容到 String。</summary>
        /// <returns>长度为 Length() 的字符串；未绑定返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (buffer_ == nullptr) { return String(); }
            String result;
            result.Resize(length_);
            char* target = result.MutableData();
            for (SizeType i = 0; i < length_; ++i) { target[i] = buffer_[i]; }
            return result;
        }

    private:
        char* buffer_ = nullptr;
        SizeType capacity_ = 0;
        SizeType length_ = 0;
        bool overflow_ = false;
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/EscapeIdentifier.h ----
// ============================================================================
//  ASL/CodeDom/EscapeIdentifier.h
//  多语言标识符转义：C# 关键字 @ 前缀、SQL 方括号、反引号配对与还原
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器把动态名称写入 C#、SQL 或 MySQL 片段时必须回避关键字与
//  特殊字符。直接拼接会生成非法源码；本文件按目标语言规则写入转义形式
//  （SQL/反引号包裹并双写同名引号），并提供配对引用的还原入口，失败时
//  不改输出。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>多语言代码标识符转义与还原工具。</summary>
    class EscapeIdentifier final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeIdentifier() = delete;

        /// <summary>判断标识符是否为常见 C# 保留关键字。</summary>
        /// <param name="name">标识符。</param>
        /// <returns>命中关键字返回 true。</returns>
        [[nodiscard]] static bool IsCSharpKeyword(StringView name) noexcept
        {
            static const char* keywords[] = {
                "abstract", "as", "base", "bool", "break", "byte", "case",
                "catch", "char", "checked", "class", "const", "continue",
                "decimal", "default", "delegate", "do", "double", "else",
                "enum", "event", "explicit", "extern", "false", "finally",
                "fixed", "float", "for", "foreach", "goto", "if", "implicit",
                "in", "int", "interface", "internal", "is", "lock", "long",
                "namespace", "new", "null", "object", "operator", "out",
                "override", "params", "private", "protected", "public",
                "readonly", "ref", "return", "sbyte", "sealed", "short",
                "sizeof", "stackalloc", "static", "string", "struct", "switch",
                "this", "throw", "true", "try", "typeof", "uint", "ulong",
                "unchecked", "unsafe", "ushort", "using", "virtual", "void",
                "volatile", "while"
            };
            for (const char* word : keywords)
            {
                if (Equals(name, word)) { return true; }
            }
            return false;
        }

        /// <summary>按 C# 规则输出标识符（关键字或数字开头加 @）。</summary>
        /// <param name="name">原始标识符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeCSharp(StringView name, String& output)
        {
            output.Clear();
            output.Reserve(name.Length());
            const bool prefix = IsCSharpKeyword(name) ||
                                (!name.IsEmpty() && name[0] >= '0' && name[0] <= '9');
            if (prefix) { output.PushBack('@'); }
            Append(output, name);
            return output.Length();
        }

        /// <summary>按 SQL Server 规则以 [ ] 包裹并双写 ]。</summary>
        /// <param name="name">原始标识符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeSql(StringView name, String& output)
        {
            output.Clear();
            output.Reserve(name.Length());
            output.PushBack('[');
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                if (name[i] == ']') { output.PushBack(']'); }
                output.PushBack(name[i]);
            }
            output.PushBack(']');
            return output.Length();
        }

        /// <summary>以反引号包裹并双写内部反引号（MySQL/TypeScript 风格）。</summary>
        /// <param name="name">原始标识符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeBacktick(StringView name,
                                                       String& output)
        {
            output.Clear();
            output.Reserve(name.Length());
            output.PushBack('`');
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                if (name[i] == '`') { output.PushBack('`'); }
                output.PushBack(name[i]);
            }
            output.PushBack('`');
            return output.Length();
        }

        /// <summary>还原成对引用并把双写引号合并为单个。</summary>
        /// <param name="quoted">已引用文本。</param>
        /// <param name="openQuote">起始引用字符。</param>
        /// <param name="closeQuote">结束引用字符；内部双写时同样使用该字符。</param>
        /// <param name="output">输出字符串，先清空后写入；未配对时保持不变。</param>
        /// <returns>配对合法返回 true；首尾引号不匹配返回 false。</returns>
        [[nodiscard]] static bool Unquote(StringView quoted, char openQuote,
                                            char closeQuote, String& output)
        {
            if (quoted.Length() < 2 || quoted[0] != openQuote ||
                quoted[quoted.Length() - 1] != closeQuote)
            {
                return false;
            }
            String decoded;
            for (SizeType i = 1; i + 1 < quoted.Length(); ++i)
            {
                if (quoted[i] == closeQuote)
                {
                    if (i + 2 >= quoted.Length() || quoted[i + 1] != closeQuote)
                    {
                        return false;
                    }
                    decoded.PushBack(closeQuote);
                    ++i;
                }
                else
                {
                    decoded.PushBack(quoted[i]);
                }
            }
            output = decoded;
            return true;
        }

    private:
        [[nodiscard]] static bool Equals(StringView text,
                                           const char* literal) noexcept
        {
            SizeType i = 0;
            while (literal[i] != '\0')
            {
                if (i >= text.Length() || text[i] != literal[i]) { return false; }
                ++i;
            }
            return i == text.Length();
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                output.PushBack(text[i]);
            }
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/ExpressionDepth.h ----
// ============================================================================
//  ASL/CodeDom/ExpressionDepth.h
//  表达式括号平衡与深度扫描：跳过字符串/字符字面量，返回失配位置
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  表达式编译器与代码生成器在解析前需要确认 ()、[]、{} 配对，并估算
//  最大嵌套深度以决定栈容量。逐字符递归容易受深嵌套影响；本文件单遍
//  扫描并维护栈上限与最近失配位置，字符串与字符字面量内的括号不计入，
//  零分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>表达式括号平衡、深度与配对定位工具。</summary>
    class ExpressionDepth final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExpressionDepth() = delete;

        /// <summary>扫描括号最大深度并检查配对。</summary>
        /// <param name="text">表达式文本。</param>
        /// <param name="maxDepth">成功或失败时写入已观察到的最大深度。</param>
        /// <param name="mismatchPos">失败时写入失配下标；成功写入 text.Length()。</param>
        /// <returns>全部配对返回 true；多余右括号或结束时仍有未闭合返回 false。</returns>
        [[nodiscard]] static bool MaxDepth(StringView text,
                                             SizeType& maxDepth,
                                             SizeType& mismatchPos) noexcept
        {
            SizeType open[256];
            SizeType top = 0;
            SizeType peak = 0;
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char ch = text[i];
                if (ch == '"' || ch == '\'')
                {
                    const char quote = ch;
                    ++i;
                    while (i < length)
                    {
                        const char c = text[i++];
                        if (c == '\\' && i < length) { ++i; }
                        else if (c == quote) { break; }
                    }
                    continue;
                }
                if (ch == '(' || ch == '[' || ch == '{')
                {
                    if (top < 256)
                    {
                        open[top++] = i;
                        if (top > peak) { peak = top; }
                    }
                }
                else if (ch == ')' || ch == ']' || ch == '}')
                {
                    if (top == 0 || !Matches(text[open[top - 1]], ch))
                    {
                        maxDepth = peak;
                        mismatchPos = i;
                        return false;
                    }
                    --top;
                }
                ++i;
            }
            maxDepth = peak;
            mismatchPos = top > 0 ? open[top - 1] : length;
            return top == 0;
        }

        /// <summary>判断表达式括号是否平衡。</summary>
        /// <param name="text">表达式文本。</param>
        /// <returns>配对返回 true。</returns>
        [[nodiscard]] static bool IsBalanced(StringView text) noexcept
        {
            SizeType maxDepth = 0;
            SizeType mismatch = 0;
            return MaxDepth(text, maxDepth, mismatch);
        }

        /// <summary>统计某种括号的有效配对数量。</summary>
        /// <param name="text">表达式文本。</param>
        /// <param name="open">左括号字符。</param>
        /// <param name="close">右括号字符。</param>
        /// <returns>配对数；字符串字面量内不计入。</returns>
        [[nodiscard]] static SizeType CountPairs(StringView text, char open,
                                                   char close) noexcept
        {
            SizeType depth = 0;
            SizeType pairs = 0;
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char ch = text[i];
                if (ch == '"' || ch == '\'')
                {
                    const char quote = ch;
                    ++i;
                    while (i < length)
                    {
                        const char c = text[i++];
                        if (c == '\\' && i < length) { ++i; }
                        else if (c == quote) { break; }
                    }
                    continue;
                }
                if (ch == open) { ++depth; }
                else if (ch == close && depth > 0) { --depth; ++pairs; }
                ++i;
            }
            return pairs;
        }

        /// <summary>查找与 openPos 处左括号配对的右括号下标。</summary>
        /// <param name="text">表达式文本。</param>
        /// <param name="openPos">左括号下标。</param>
        /// <param name="closePos">成功时写入右括号下标。</param>
        /// <returns>找到匹配右括号返回 true；越界或不是左括号返回 false。</returns>
        [[nodiscard]] static bool FindMatching(StringView text,
                                                 SizeType openPos,
                                                 SizeType& closePos) noexcept
        {
            if (openPos >= text.Length()) { return false; }
            const char start = text[openPos];
            const char target = CloseOf(start);
            if (target == '\0') { return false; }
            SizeType depth = 0;
            for (SizeType i = openPos; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '"' || ch == '\'')
                {
                    const char quote = ch;
                    ++i;
                    const SizeType textLength = text.Length();
                    while (i < textLength)
                    {
                        const char c = text[i++];
                        if (c == '\\' && i < text.Length()) { ++i; }
                        else if (c == quote) { break; }
                    }
                    --i;
                    continue;
                }
                if (ch == start) { ++depth; }
                else if (ch == target)
                {
                    --depth;
                    if (depth == 0)
                    {
                        closePos = i;
                        return true;
                    }
                }
            }
            return false;
        }

    private:
        [[nodiscard]] static char CloseOf(char open) noexcept
        {
            if (open == '(') { return ')'; }
            if (open == '[') { return ']'; }
            if (open == '{') { return '}'; }
            return '\0';
        }

        [[nodiscard]] static bool Matches(char open, char close) noexcept
        {
            return CloseOf(open) == close;
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/GeneratedFileMap.h ----
// ============================================================================
//  ASL/CodeDom/GeneratedFileMap.h
//  增量代码生成文件指纹表：有序路径二分查找、插入与变更统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  增量生成器按输出路径记录源码指纹，以跳过未变化文件。逐文件线性
//  搜索指纹表是 O(n²)；本文件把 Path/Hash 条目按路径升序维护在调用方
//  数组中，提供二分查找、有序插入/更新及与上一轮指纹表的差异计数，
//  全部零分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>单个生成文件的路径与内容指纹。</summary>
    struct GeneratedFileEntry
    {
        /// <summary>输出路径视图。</summary>
        StringView Path;
        /// <summary>内容指纹（如 FNV-1a 64 位）。</summary>
        UInt64 Hash = 0;
    };

    /// <summary>有序生成文件指纹表查询与更新工具。</summary>
    class GeneratedFileMap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GeneratedFileMap() = delete;

        /// <summary>比较两个路径的无符号字节序。</summary>
        /// <param name="left">左路径。</param>
        /// <param name="right">右路径。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 ComparePath(StringView left,
                                                 StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }

        /// <summary>判断指纹表是否按路径升序。</summary>
        /// <param name="entries">指纹表。</param>
        /// <param name="count">条目数。</param>
        /// <returns>升序或空表返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const GeneratedFileEntry* entries,
                                             SizeType count) noexcept
        {
            if (entries == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (ComparePath(entries[i - 1].Path, entries[i].Path) > 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>按路径二分查找指纹。</summary>
        /// <param name="entries">升序指纹表。</param>
        /// <param name="count">条目数。</param>
        /// <param name="path">目标路径。</param>
        /// <param name="hash">成功时写入指纹。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Find(const GeneratedFileEntry* entries,
                                         SizeType count, StringView path,
                                         UInt64& hash) noexcept
        {
            if (entries == nullptr || count == 0) { return false; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                const Int32 cmp = ComparePath(entries[mid].Path, path);
                if (cmp < 0) { low = mid + 1; }
                else { high = mid; }
            }
            if (low < count && ComparePath(entries[low].Path, path) == 0)
            {
                hash = entries[low].Hash;
                return true;
            }
            return false;
        }

        /// <summary>更新已有路径指纹或按序插入新路径。</summary>
        /// <param name="entries">升序指纹表数组。</param>
        /// <param name="count">当前条目数，插入成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="path">文件路径。</param>
        /// <param name="hash">新指纹。</param>
        /// <returns>写入下标；表满或参数非法时返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Upsert(GeneratedFileEntry* entries,
                                               SizeType& count,
                                               SizeType capacity,
                                               StringView path,
                                               UInt64 hash) noexcept
        {
            if (entries == nullptr || count >= capacity) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                const Int32 cmp = ComparePath(entries[mid].Path, path);
                if (cmp < 0) { low = mid + 1; }
                else { high = mid; }
            }
            if (low < count && ComparePath(entries[low].Path, path) == 0)
            {
                entries[low].Hash = hash;
                return low;
            }
            for (SizeType i = count; i > low; --i) { entries[i] = entries[i - 1]; }
            entries[low].Path = path;
            entries[low].Hash = hash;
            ++count;
            return low;
        }

        /// <summary>统计新指纹表中新增或指纹变化的文件数。</summary>
        /// <param name="oldEntries">上一轮升序指纹表。</param>
        /// <param name="oldCount">上一轮条目数。</param>
        /// <param name="newEntries">本轮升序指纹表。</param>
        /// <param name="newCount">本轮条目数。</param>
        /// <returns>需要重新生成的文件数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType ChangedCount(
            const GeneratedFileEntry* oldEntries, SizeType oldCount,
            const GeneratedFileEntry* newEntries, SizeType newCount) noexcept
        {
            if (newEntries == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < newCount; ++i)
            {
                UInt64 previous = 0;
                if (oldCount == 0 ||
                    !Find(oldEntries, oldCount, newEntries[i].Path, previous) ||
                    previous != newEntries[i].Hash)
                {
                    ++changed;
                }
            }
            return changed;
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/IncludeGuard.h ----
// ============================================================================
//  ASL/CodeDom/IncludeGuard.h
//  头文件保护宏生成与识别：#ifndef/#define 配对检测
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>include guard 生成与识别工具。</summary>
    class IncludeGuard final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IncludeGuard() = delete;

        /// <summary>按路径生成保护宏名（大写、非字母数字折成单下划线并追加 _H）。</summary>
        /// <param name="path">文件路径（/ 或 \ 均可）。</param>
        /// <returns>保护宏名；空路径返回 "HEADER_H"。</returns>
        [[nodiscard]] static String BuildGuard(StringView path)
        {
            SizeType effectiveLength = path.Length();
            SizeType lastSeparator = InvalidIndex;
            SizeType lastDot = InvalidIndex;
            const SizeType pathLength = path.Length();
            for (SizeType index = 0; index < pathLength; ++index)
            {
                const char ch = path[index];
                if (ch == '/' || ch == '\\')
                {
                    lastSeparator = index;
                    lastDot = InvalidIndex;
                }
                else if (ch == '.')
                {
                    lastDot = index;
                }
            }
            if (lastDot != InvalidIndex && lastDot > lastSeparator + 1)
            {
                effectiveLength = lastDot;
            }
            String raw;
            bool previousUnderscore = false;
            for (SizeType index = 0; index < effectiveLength; ++index)
            {
                unsigned char ch = static_cast<unsigned char>(path[index]);
                char mapped = '_';
                if (ch >= 'a' && ch <= 'z')
                {
                    mapped = static_cast<char>(ch - 'a' + 'A');
                }
                else if (ch >= 'A' && ch <= 'Z')
                {
                    mapped = static_cast<char>(ch);
                }
                else if (ch >= '0' && ch <= '9')
                {
                    mapped = static_cast<char>(ch);
                }
                if (mapped == '_')
                {
                    if (raw.IsEmpty() || previousUnderscore) { continue; }
                    previousUnderscore = true;
                }
                else
                {
                    previousUnderscore = false;
                }
                raw.PushBack(mapped);
            }
            while (!raw.IsEmpty() && raw[raw.Length() - 1] == '_')
            {
                raw = raw.SubString(0, raw.Length() - 1);
            }
            if (raw.IsEmpty()) { raw = String("HEADER"); }
            String guard;
            if (raw[0] >= '0' && raw[0] <= '9') { guard = String("H_"); }
            guard += raw;
            guard += String("_H");
            return guard;
        }

        /// <summary>从源码中检测配对的 #ifndef / #define 保护宏。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="guard">输出保护宏名；未找到时为空。</param>
        /// <returns>找到并配对成功返回 true。</returns>
        [[nodiscard]] static bool Detect(StringView source, String& guard)
        {
            guard.Clear();
            SizeType position = 0;
            if (source.Length() >= 3 &&
                static_cast<unsigned char>(source[0]) == 0xEF &&
                static_cast<unsigned char>(source[1]) == 0xBB &&
                static_cast<unsigned char>(source[2]) == 0xBF)
            {
                position = 3;
            }
            StringView pending;
            bool hasPending = false;
            const SizeType sourceLength = source.Length();
            while (position < sourceLength)
            {
                StringView line = NextLine(source, position);
                const StringView trimmed = TrimAscii(line);
                if (trimmed.IsEmpty()) { continue; }
                if (hasPending)
                {
                    StringView rest;
                    if (SkipDirective(trimmed, "#define", rest))
                    {
                        rest = TrimAscii(rest);
                        if (rest == pending)
                        {
                            guard = String(pending);
                            return true;
                        }
                    }
                    hasPending = false;
                }
                StringView rest;
                if (SkipDirective(trimmed, "#ifndef", rest))
                {
                    rest = TrimAscii(rest);
                    if (IsIdentifier(rest))
                    {
                        pending = rest;
                        hasPending = true;
                    }
                }
            }
            return false;
        }

    private:
        /// <summary>读取下一行（不含换行符与行尾 \r）。</summary>
        /// <param name="source">源码。</param>
        /// <param name="position">游标，推进到下一行开头。</param>
        /// <returns>行视图。</returns>
        [[nodiscard]] static StringView NextLine(StringView source,
                                                  SizeType& position) noexcept
        {
            const SizeType start = position;
            SizeType end = start;
            while (end < source.Length() && source[end] != '\n' && source[end] != '\r')
            {
                ++end;
            }
            const SizeType lineLength = end - start;
            if (end < source.Length() && source[end] == '\r') { ++end; }
            if (end < source.Length() && source[end] == '\n') { ++end; }
            position = end;
            return source.SubString(start, lineLength);
        }

        /// <summary>去掉行首尾 ASCII 空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView TrimAscii(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>匹配以指令开头且后接空白的行。</summary>
        /// <param name="line">已裁剪的行。</param>
        /// <param name="directive">指令文本，如 "#ifndef"。</param>
        /// <param name="rest">输出指令后的剩余文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool SkipDirective(StringView line, StringView directive,
                                                 StringView& rest) noexcept
        {
            if (line.Length() <= directive.Length()) { return false; }
            if (line.SubString(0, directive.Length()) != directive) { return false; }
            const char next = line[directive.Length()];
            if (next != ' ' && next != '\t') { return false; }
            rest = line.SubString(directive.Length() + 1);
            return true;
        }

        /// <summary>判断是否为 C 标识符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法标识符返回 true。</returns>
        [[nodiscard]] static bool IsIdentifier(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const char first = text[0];
            if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z') ||
                  first == '_'))
            {
                return false;
            }
            for (SizeType index = 1; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                      (ch >= '0' && ch <= '9') || ch == '_'))
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/IndentStack.h ----
// ============================================================================
//  ASL/CodeDom/IndentStack.h
//  生成代码缩进作用域栈：外部数组存每层增量，O(1) 层级与总缩进查询
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  多语言代码发射器在类/函数/块嵌套时反复增加与回退缩进。直接用字符串
//  前缀追加会在深层嵌套时复制大量空格；本文件把每层缩进增量压入调用方
//  数组，总缩进宽度按整数求和后在写行前一次性输出，栈深溢出显式失败。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::CodeDom
{
    /// <summary>绑定外部数组的缩进作用域栈。</summary>
    class IndentStack final
    {
    public:
        /// <summary>构造未绑定的缩进栈。</summary>
        IndentStack() noexcept = default;

        /// <summary>绑定作用域数组并清空栈。</summary>
        /// <param name="steps">每层缩进增量数组。</param>
        /// <param name="capacity">最大嵌套层数。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* steps, SizeType capacity) noexcept
        {
            if (steps == nullptr || capacity == 0) { return false; }
            steps_ = steps;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空所有缩进层。</summary>
        void Clear() noexcept { depth_ = 0; total_ = 0; }

        /// <summary>当前嵌套层数。</summary>
        /// <returns>活动作用域数。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }

        /// <summary>当前总缩进增量。</summary>
        /// <returns>各层增量之和。</returns>
        [[nodiscard]] UInt32 TotalSteps() const noexcept { return total_; }

        /// <summary>按每层字符宽度计算当前缩进空格数。</summary>
        /// <param name="width">每层宽度。</param>
        /// <returns>total_ × width。</returns>
        [[nodiscard]] SizeType IndentColumns(UInt32 width) const noexcept
        {
            return static_cast<SizeType>(total_) * width;
        }

        /// <summary>压入一层缩进增量。</summary>
        /// <param name="step">该层增量，0 表示不增加缩进。</param>
        /// <returns>未绑定或栈满返回 false。</returns>
        [[nodiscard]] bool Push(UInt32 step = 1) noexcept
        {
            if (steps_ == nullptr || depth_ >= capacity_) { return false; }
            steps_[depth_++] = step;
            total_ += step;
            return true;
        }

        /// <summary>弹出栈顶缩进层。</summary>
        /// <param name="step">成功时写入弹出层的增量。</param>
        /// <returns>栈非空返回 true。</returns>
        [[nodiscard]] bool Pop(UInt32& step) noexcept
        {
            if (depth_ == 0) { return false; }
            --depth_;
            step = steps_[depth_];
            total_ -= step;
            return true;
        }

        /// <summary>读取栈顶缩进增量。</summary>
        /// <param name="step">成功时写入增量。</param>
        /// <returns>栈非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt32& step) const noexcept
        {
            if (depth_ == 0) { return false; }
            step = steps_[depth_ - 1];
            return true;
        }

    private:
        UInt32* steps_ = nullptr;
        SizeType capacity_ = 0;
        SizeType depth_ = 0;
        UInt32 total_ = 0;
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/IndentWriter.h ----
// ============================================================================
//  ASL/CodeDom/IndentWriter.h
//  缩进感知代码写出器：层级栈 + 预计算缩进前缀 + 预留缓冲
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器反复手写 "生成 indent*level 个空格再拼内容" 容易出错且每次
//  重复拷贝缩进单元。本文件维护缩进层级与按层级缓存的缩进字符串，Push/Pop
//  调整块层级，AppendLine 写出 "当前缩进 + 文本 + 换行"，空文本只写换行；
//  Raw 直接追加不缩进行，整体缓冲一次预留，适合输出 C/Go/Rust 等块结构代码。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>带缩进层级的文本构建器。</summary>
    class IndentWriter final
    {
    public:
        /// <summary>构造写入器并设置每级缩进单元。</summary>
        /// <param name="indentUnit">每级缩进内容，默认 4 个空格。</param>
        explicit IndentWriter(StringView indentUnit = StringView("    "))
            : unit_(indentUnit)
        {
            output_.Reserve(256);
        }

        /// <summary>进入更深的缩进层级。</summary>
        void Push() noexcept { ++level_; }

        /// <summary>退回上一级缩进（层级不会小于 0）。</summary>
        void Pop() noexcept
        {
            if (level_ > 0) { --level_; }
        }

        /// <summary>当前缩进层级。</summary>
        /// <returns>非负层级值。</returns>
        [[nodiscard]] UInt32 Level() const noexcept { return level_; }

        /// <summary>直接设置缩进层级。</summary>
        /// <param name="level">新的层级值。</param>
        void SetLevel(UInt32 level) noexcept { level_ = level; }

        /// <summary>按当前层级写出一行（空文本仅输出换行）。</summary>
        /// <param name="text">行内容（不含换行）。</param>
        void Line(StringView text)
        {
            if (!text.IsEmpty())
            {
                AppendIndent();
                output_.Append(text);
            }
            output_.PushBack('\n');
        }

        /// <summary>不缩进地追加原始片段（用于已有排版的片段或多行文本）。</summary>
        /// <param name="text">原始文本。</param>
        void Raw(StringView text)
        {
            output_.Append(text);
        }

        /// <summary>追加空白行（一个换行）。</summary>
        void Blank() { output_.PushBack('\n'); }

        /// <summary>清空内容与缩进层级（保留缩进单元设置）。</summary>
        void Clear() noexcept
        {
            output_.Clear();
            level_ = 0;
        }

        /// <summary>当前输出内容只读引用。</summary>
        /// <returns>已写文本。</returns>
        [[nodiscard]] const String& Text() const noexcept { return output_; }

        /// <summary>当前输出字节长度。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return output_.Length(); }

    private:
        void AppendIndent()
        {
            for (UInt32 i = 0; i < level_; ++i)
            {
                output_.Append(unit_);
            }
        }

        StringView unit_;
        String output_;
        UInt32 level_ = 0;
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/Keyword.h ----
// ============================================================================
//  ASL/CodeDom/Keyword.h
//  C / C++ 保留字识别：C11 关键字、C++20 关键字与已移除候选词
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>C 与 C++ 关键字识别工具。</summary>
    class Keyword final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Keyword() = delete;

        /// <summary>判断是否为 C11 关键字。</summary>
        /// <param name="word">候选标识符。</param>
        /// <returns>是 C 关键字返回 true。</returns>
        [[nodiscard]] static bool IsCKeyword(StringView word) noexcept
        {
            static const char* const words[] = {
                "auto", "break", "case", "char", "const", "continue", "default", "do",
                "double", "else", "enum", "extern", "float", "for", "goto", "if",
                "inline", "int", "long", "register", "restrict", "return", "short",
                "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
                "unsigned", "void", "volatile", "while", "_Alignas", "_Alignof",
                "_Atomic", "_Bool", "_Complex", "_Generic", "_Imaginary", "_Noreturn",
                "_Static_assert", "_Thread_local"
            };
            return Contains(words, sizeof(words) / sizeof(words[0]), word);
        }

        /// <summary>判断是否为 C++20 关键字（含替代记号）。</summary>
        /// <param name="word">候选标识符。</param>
        /// <returns>是 C++ 关键字返回 true。</returns>
        [[nodiscard]] static bool IsCPlusPlusKeyword(StringView word) noexcept
        {
            static const char* const words[] = {
                "alignas", "alignof", "and", "and_eq", "asm", "atomic_cancel",
                "atomic_commit", "atomic_noexcept", "auto", "bitand", "bitor", "bool",
                "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t",
                "class", "compl", "concept", "const", "consteval", "constexpr",
                "constinit", "const_cast", "continue", "co_await", "co_return",
                "co_yield", "decltype", "default", "delete", "do", "double",
                "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false",
                "float", "for", "friend", "goto", "if", "inline", "int", "long",
                "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr",
                "operator", "or", "or_eq", "private", "protected", "public", "reflexpr",
                "register", "reinterpret_cast", "requires", "return", "short", "signed",
                "sizeof", "static", "static_assert", "static_cast", "struct", "switch",
                "synchronized", "template", "this", "thread_local", "throw", "true",
                "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
                "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"
            };
            return Contains(words, sizeof(words) / sizeof(words[0]), word);
        }

        /// <summary>按语言判断是否为保留字。</summary>
        /// <param name="word">候选标识符。</param>
        /// <param name="cplusplus">true 按 C++20，false 按 C11。</param>
        /// <returns>是保留字返回 true。</returns>
        [[nodiscard]] static bool IsReserved(StringView word, bool cplusplus) noexcept
        {
            return cplusplus ? IsCPlusPlusKeyword(word) : IsCKeyword(word);
        }

        /// <summary>判断是否为合法 C/C++ 标识符（关键字不另行排除）。</summary>
        /// <param name="word">候选文本。</param>
        /// <returns>首字符非数字且全部为字母数字下划线返回 true。</returns>
        [[nodiscard]] static bool IsIdentifier(StringView word) noexcept
        {
            if (word.IsEmpty()) { return false; }
            const char first = word[0];
            if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z') ||
                  first == '_'))
            {
                return false;
            }
            for (SizeType index = 1; index < word.Length(); ++index)
            {
                const char ch = word[index];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                      (ch >= '0' && ch <= '9') || ch == '_'))
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>在关键字表中线性查找。</summary>
        /// <param name="words">关键字表。</param>
        /// <param name="count">表长度。</param>
        /// <param name="word">候选词。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Contains(const char* const* words, SizeType count,
                                             StringView word) noexcept
        {
            for (SizeType index = 0; index < count; ++index)
            {
                if (word == StringView(words[index])) { return true; }
            }
            return false;
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/SourceLineTable.h ----
// ============================================================================
//  ASL/CodeDom/SourceLineTable.h
//  源码行起始偏移表：单遍建表 + 二分行列定位 + 行长度计算
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  诊断输出、断点映射与代码高亮需要把字节偏移转换为行/列或读取整行。
//  每次遇到错误再线性数换行符在长文件上代价高；本文件预先记录每行起始
//  偏移，之后用二分查找定位行列，且构建函数只写调用方数组并按行数返回
//  总数，允许容量不足时探测所需条目数。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>源码行起始表构建与偏移定位工具。</summary>
    class SourceLineTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SourceLineTable() = delete;

        /// <summary>统计源码行数（以 \n 分段）。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>行数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType LineCount(StringView source) noexcept
        {
            if (source.IsEmpty()) { return 0; }
            SizeType lines = 1;
            const SizeType sourceLength = source.Length();
            for (SizeType i = 0; i < sourceLength; ++i)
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
            const SizeType sourceLength = source.Length();
            for (SizeType i = 0; i < sourceLength; ++i)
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
            const SizeType sourceLength = source.Length();
            while (pos < sourceLength)
            {
                const char ch = source[pos];
                if (ch == '\r' || ch == '\n') { break; }
                ++pos;
            }
            return pos - lineStart;
        }
    };
}  // namespace ASL::CodeDom

// ---- 合并自 CodeDom/TypeRefFormat.h ----
// ============================================================================
//  ASL/CodeDom/TypeRefFormat.h
//  泛型类型名格式与反引号元数据解析：零分配拼接与顶层逗号计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  C#/Java/TypeScript 代码生成经常组合命名空间、类型名与泛型实参列表，
//  而反射元数据又用 `1 表示泛型元数。本文件提供命名空间前缀拼接、
//  泛型参数列表格式化、反引号元数拆解及尖括号感知的顶层逗号计数，
//  避免反复构造中间字符串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "CodeTextPerfKernels.h"

namespace ASL::CodeDom
{
    /// <summary>泛型类型名拆解与格式化工具。</summary>
    class TypeRefFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TypeRefFormat() = delete;

        /// <summary>拆解 CLR 风格反引号元数（如 List`1 → List、1）。</summary>
        /// <param name="name">类型名。</param>
        /// <param name="baseName">成功时写入去元数的名称。</param>
        /// <param name="arity">成功时写入元数；无反引号为 0。</param>
        /// <returns>合法返回 true；空输入或非法数字返回 false。</returns>
        [[nodiscard]] static bool SplitArity(StringView name,
                                               StringView& baseName,
                                               SizeType& arity) noexcept
        {
            if (name.IsEmpty()) { return false; }
            SizeType tick = static_cast<SizeType>(-1);
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                if (name[i] == '`')
                {
                    if (tick != static_cast<SizeType>(-1)) { return false; }
                    tick = i;
                }
            }
            if (tick == static_cast<SizeType>(-1))
            {
                baseName = name;
                arity = 0;
                return true;
            }
            if (tick + 1 >= name.Length()) { return false; }
            SizeType value = 0;
            for (SizeType i = tick + 1; i < name.Length(); ++i)
            {
                if (name[i] < '0' || name[i] > '9') { return false; }
                value = value * 10 + static_cast<SizeType>(name[i] - '0');
                if (value > 1000000u) { return false; }
            }
            baseName = name.SubView(0, tick);
            arity = value;
            return true;
        }

        /// <summary>统计尖括号嵌套中的顶层逗号个数。</summary>
        /// <param name="text">类型参数列表文本。</param>
        /// <returns>顶层逗号个数；括号未配对时仍按深度统计。</returns>
        [[nodiscard]] static SizeType CountTopLevelCommas(StringView text) noexcept
        {
            SizeType depth = 0;
            SizeType commas = 0;
            bool hasAngle = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '<') { ++depth; hasAngle = true; }
                else if (ch == '>' && depth > 0) { --depth; }
                else if (ch == ',')
                {
                    const SizeType targetDepth = hasAngle ? 1 : 0;
                    if (depth == targetDepth) { ++commas; }
                }
            }
            return commas;
        }

        /// <summary>格式化命名空间、类型名与可选泛型实参列表。</summary>
        /// <param name="ns">命名空间，可为空。</param>
        /// <param name="name">类型名。</param>
        /// <param name="arguments">泛型实参视图数组，可为空。</param>
        /// <param name="argumentCount">泛型实参个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(StringView ns, StringView name,
                                               const StringView* arguments,
                                               SizeType argumentCount,
                                               String& output)
        {
            output.Clear();
            output.Reserve(name.Length());
            Append(output, ns);
            if (!ns.IsEmpty() && !name.IsEmpty())
            {
                output.PushBack(':');
                output.PushBack(':');
            }
            Append(output, name);
            if (arguments != nullptr && argumentCount > 0)
            {
                output.PushBack('<');
                for (SizeType i = 0; i < argumentCount; ++i)
                {
                    if (i != 0) { output.PushBack(','); output.PushBack(' '); }
                    Append(output, arguments[i]);
                }
                output.PushBack('>');
            }
            return output.Length();
        }

        /// <summary>用 ", " 连接多个类型名。</summary>
        /// <param name="names">类型名数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType JoinArguments(const StringView* names,
                                                      SizeType count,
                                                      String& output)
        {
            output.Clear();
            output.Reserve(count);
            if (names == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0) { output.PushBack(','); output.PushBack(' '); }
                Append(output, names[i]);
            }
            return output.Length();
        }

    private:
        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                output.PushBack(text[i]);
            }
        }
    };
}  // namespace ASL::CodeDom
