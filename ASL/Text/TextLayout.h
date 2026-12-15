#pragma once

// ============================================================================
//  ASL/Text/TextLayout.h
//  终端文本排版：测量、折行、截断、对齐、分页、缩进
//
//  为什么单独成头
//  --------------------------------------------------------------------------
//    DisplayWidth.h 只回答「这一串占几列」，GraphemeClusters.h 只回答「怎么
//    按字素簇切」。上层真正要的是排版动作：一段文本在 80 列里怎么折、标题放
//    不下时怎么截、多列表格怎么把列起点对齐、一页 40 行怎么切页。这些动作的
//    宽度口径必须与 DisplayWidth 完全一致，否则「折行时算 79 列」和「渲染时
//    量出 81 列」会互相打架，表格必然错位。
//
//  宽度口径（全文统一）
//  --------------------------------------------------------------------------
//    * 一切宽度都是「终端显示列」（display column），绝不是字节数：
//      "中文" 是 4 列 / 6 字节，"abc" 是 3 列 / 3 字节。
//    * 宽度最终来源只有一个：ASL::Text::DisplayWidth::Of（按码点累加，
//      控制字符 0 列、CJK 与常见 Emoji 2 列、其余 1 列）。
//      LayoutDetail::WidthOf 只是把它转成 Int32 的薄包装，不另立标准。
//    * 折行与截断的「切点」由 GraphemeClusters::Segment 给出，保证不把
//      ZWJ Emoji、组合附加符号、CRLF 拦腰切开；但每个切点的宽度仍用
//      DisplayWidth 现算，所以本头输出的每一行，拿去喂 DisplayWidth::Of
//      得到的列数一定不超过调用方给定的上限。
//    * '\t' 在 DisplayWidth::Of 里是控制字符（0 列），排版时必须展开：
//      本头把每个 '\t' 按 TabWidth 列计入（不是「对齐到制表位」的语义，
//      而是固定宽度展开，行为可预测、便于断言）。
//    * '\n'、"\r\n"、单独的 '\r' 都算硬换行；'\r' 与 '\n' 自身计 0 列。
//
//  已知局限
//  --------------------------------------------------------------------------
//    * 行首禁则只覆盖常见闭合标点（见 LayoutDetail::IsClosingPunctuation），
//      不做完整 UAX #14 断行、不做行尾禁则（开标点不出现在行尾）、不处理
//      中西文之间的自动间距。
//    * 折行按「贪心」而不是 Knuth-Plass 最优断行：逐行尽量塞满，遇到断点
//      回退。终端日志与表格场景够用，两端对齐的排版质量不如专业排版引擎。
//    * 所有接口都不抛异常；非法输入（负数宽度、空文本、nullptr 视图）按
//      本文件各自的注释返回空结果。
//
//  内容
//  --------------------------------------------------------------------------
//    TextMetrics / TextMeasure   —— 行数、最大行宽、总宽度、带 tab 展开测宽；
//    WrapMode / WrapOptions / WordWrapper —— 按宽度折行，支持中英混排；
//    TextTruncator               —— 尾部截断与中间省略（路径场景）；
//    HorizontalTextAlign / TextAligner —— 左中右补齐、两端对齐、列对齐；
//    PageBreak / TextPaginator   —— 按行数分页，标题不落页尾；
//    IndentedText                —— 统一缩进与悬挂缩进。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "DisplayWidth.h"
#include "GraphemeClusters.h"

namespace ASL::Text
{
    /// <summary>
    /// 排版内部使用的私有工具：字素簇切分、按 DisplayWidth 口径测宽、
    /// 硬换行切分、闭合标点判定。不属于公开 API，随时可能调整。
    /// </summary>
    namespace LayoutDetail
    {
        /// <summary>默认制表符展开列数；与 TextMeasure::DisplayWidth 的默认参数保持一致。</summary>
        inline constexpr Int32 DefaultTabWidth = 4;

        /// <summary>一个字素簇在本头内部使用的视图：字节范围 + 排版属性。</summary>
        struct Cluster
        {
            /// <summary>簇在源串中的起始字节下标（含）。</summary>
            SizeType Begin = 0;
            /// <summary>簇在源串中的结束字节下标（不含）。</summary>
            SizeType End = 0;
            /// <summary>簇的显示列数：空白簇按 TabWidth 展开，其余按 DisplayWidth 现算。</summary>
            Int32 Width = 0;
            /// <summary>簇是否为可折叠空白（ASCII 空格或制表符），折行时据此裁剪行尾。</summary>
            bool Space = false;
            /// <summary>簇是否为宽字符（宽度至少 2 列），中英混排时据此在字间断行。</summary>
            bool Wide = false;
            /// <summary>簇是否以闭合标点开头，折行时用于避免标点落在行首。</summary>
            bool Closing = false;
        };

        /// <summary>
        /// 按 DisplayWidth 的口径取显示列数（唯一的宽度来源，不做任何本地复制）。
        /// </summary>
        /// <param name="text">UTF-8 视图；空视图或 nullptr 返回 0。</param>
        /// <returns>显示列数，已截断到 Int32 范围。</returns>
        [[nodiscard]] inline Int32 WidthOf(const StringView& text) noexcept
        {
            return static_cast<Int32>(ASL::Text::DisplayWidth::Of(text));
        }

        /// <summary>把调用方传入的制表符宽度规整为非负值，负数按 0 列处理。</summary>
        /// <param name="tabWidth">调用方给出的每制表符列数。</param>
        /// <returns>不小于 0 的列数。</returns>
        [[nodiscard]] inline Int32 NormalizeTabWidth(Int32 tabWidth) noexcept
        {
            return tabWidth < 0 ? 0 : tabWidth;
        }

        /// <summary>
        /// 码点是否是「不允许出现在行首」的闭合标点。
        /// </summary>
        /// <param name="codePoint">码点值（由 CharWidth::DecodeUtf8 解出）。</param>
        /// <returns>属于禁则集合时返回 true。</returns>
        /// <remarks>
        /// 覆盖范围（简化版，够终端排版用）：
        /// 中文全角 ，。、；：！？ 与 ）」』》〉】］｝；
        /// 西文 , . ; : ! ? ) ] } 与弯引号 ” ’。
        /// 未覆盖开标点（（「《 等）的行尾禁则，也未覆盖数字与单位之间的空格禁则。
        /// </remarks>
        [[nodiscard]] inline bool IsClosingPunctuation(UInt32 codePoint) noexcept
        {
            switch (codePoint)
            {
            case 0x0021:    // !
            case 0x0029:    // )
            case 0x002C:    // ,
            case 0x002E:    // .
            case 0x003A:    // :
            case 0x003B:    // ;
            case 0x003F:    // ?
            case 0x005D:    // ]
            case 0x007D:    // }
            case 0x2019:    // 右单引号
            case 0x201D:    // 右双引号
            case 0x3001:    // 、
            case 0x3002:    // 。
            case 0x3009:    // 〉
            case 0x300B:    // 》
            case 0x300D:    // 」
            case 0x300F:    // 』
            case 0x3011:    // 】
            case 0xFF01:    // 全角感叹号
            case 0xFF09:    // 全角右括号
            case 0xFF0C:    // 全角逗号
            case 0xFF1A:    // 全角冒号
            case 0xFF1B:    // 全角分号
            case 0xFF1F:    // 全角问号
            case 0xFF3D:    // 全角右方括号
            case 0xFF5D:    // 全角右花括号
                return true;
            default:
                return false;
            }
        }

        /// <summary>
        /// 按 '\n' / "\r\n" / '\r' 切出硬换行后的每一行（零拷贝视图）。
        /// </summary>
        /// <param name="text">整段文本；空文本返回空列表。</param>
        /// <returns>行视图列表；文本以换行结尾时最后一项是空视图。</returns>
        /// <remarks>只切分、不折行、不去空白；"\r\n" 作为一个整体消费，避免多出空行。</remarks>
        [[nodiscard]] inline Collections::List<StringView> SplitHardLines(const StringView& text)
        {
            Collections::List<StringView> lines;
            const char* data = text.Data();
            const SizeType length = text.Length();
            if (data == nullptr || length == 0)
            {
                return lines;
            }
            SizeType lineStart = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char value = data[i];
                if (value != '\n' && value != '\r')
                {
                    continue;
                }
                lines.Add(StringView(data + lineStart, i - lineStart));
                if (value == '\r' && i + 1 < length && data[i + 1] == '\n')
                {
                    ++i;
                }
                lineStart = i + 1;
            }
            lines.Add(StringView(data + lineStart, length - lineStart));
            return lines;
        }

        /// <summary>
        /// 把一行按字素簇切分，并预计算宽度、空白、宽字符、闭合标点四项属性。
        /// </summary>
        /// <param name="line">单行文本视图（不含换行符）。</param>
        /// <param name="tabWidth">制表符展开列数，调用方需先规整为非负。</param>
        /// <returns>簇列表；空行返回空列表。</returns>
        /// <remarks>
        /// 切点来自 GraphemeClusters::Segment（不切开 ZWJ Emoji 与组合符号），
        /// 每个簇的宽度单独交给 DisplayWidth 计算，因此与本头其余宽度断言同源。
        /// </remarks>
        [[nodiscard]] inline Collections::List<Cluster> SegmentLine(const StringView& line,
                                                                    Int32 tabWidth)
        {
            Collections::List<Cluster> result;
            const char* data = line.Data();
            const SizeType length = line.Length();
            if (data == nullptr || length == 0)
            {
                return result;
            }
            const Collections::List<GraphemeCluster> clusters = GraphemeClusters::Segment(data, length);
            for (SizeType i = 0; i < clusters.Count(); ++i)
            {
                const GraphemeCluster& grapheme = clusters[i];
                Cluster cluster;
                cluster.Begin = grapheme.ByteStart;
                cluster.End = grapheme.ByteEnd;
                const SizeType byteCount = grapheme.ByteEnd - grapheme.ByteStart;
                const char firstByte = data[grapheme.ByteStart];
                if (byteCount == 1 && firstByte == '\t')
                {
                    cluster.Width = tabWidth;
                    cluster.Space = true;
                }
                else if (byteCount == 1 && firstByte == ' ')
                {
                    cluster.Width = 1;
                    cluster.Space = true;
                }
                else
                {
                    cluster.Width = WidthOf(StringView(data + grapheme.ByteStart, byteCount));
                }
                cluster.Wide = cluster.Width >= 2;
                SizeType probe = grapheme.ByteStart;
                const UInt32 codePoint = CharWidth::DecodeUtf8(data, length, probe);
                cluster.Closing = IsClosingPunctuation(codePoint);
                result.Add(cluster);
            }
            return result;
        }

        /// <summary>按簇下标区间拼出一个 String（字节连续，直接一次拷贝）。</summary>
        /// <param name="source">源行视图，簇的下标都相对于它。</param>
        /// <param name="clusters">该行的簇列表。</param>
        /// <param name="first">起始簇下标（含）。</param>
        /// <param name="last">结束簇下标（不含）。</param>
        /// <returns>拼接结果；区间为空时返回空字符串。</returns>
        [[nodiscard]] inline String BuildClusterRange(const StringView& source,
                                                     const Collections::List<Cluster>& clusters,
                                                     SizeType first, SizeType last)
        {
            String line;
            if (last <= first || last > clusters.Count())
            {
                return line;
            }
            const SizeType begin = clusters[first].Begin;
            const SizeType end = clusters[last - 1].End;
            if (end > begin)
            {
                line.Append(StringView(source.Data() + begin, end - begin));
            }
            return line;
        }

        /// <summary>从簇下标处向后推进到「词尾」：遇到空白或宽字符边界为止。</summary>
        /// <param name="clusters">该行的簇列表。</param>
        /// <param name="start">起点簇下标，至少会返回 start + 1。</param>
        /// <returns>词尾的结束簇下标（不含）。</returns>
        /// <remarks>
        /// 供 BreakLongWords 为 false 时使用：宁可整词超宽独占一行，也不在词中间断开。
        /// </remarks>
        [[nodiscard]] inline SizeType ExtendToWordEnd(const Collections::List<Cluster>& clusters,
                                                     SizeType start)
        {
            const SizeType count = clusters.Count();
            SizeType end = start + 1;
            while (end < count && !clusters[end].Space && !clusters[end].Wide &&
                   !clusters[end - 1].Wide)
            {
                ++end;
            }
            return end;
        }

        /// <summary>判断能否在簇下标 position 之前断行（即 position - 1 与 position 之间）。</summary>
        /// <param name="clusters">该行的簇列表。</param>
        /// <param name="position">候选断点，取值需落在 (0, Count()] 内。</param>
        /// <returns>该处可以断行时返回 true。</returns>
        /// <remarks>
        /// 允许断行的三种情形：前一个簇是空白（词的结尾）、前一个簇是宽字符、
        /// 后一个簇是宽字符。后两条保证「没有空格的中文句子」仍能逐字折行，
        /// 而不是被当成一个永不折断的长单词。
        /// </remarks>
        [[nodiscard]] inline bool CanBreakBefore(const Collections::List<Cluster>& clusters,
                                                 SizeType position) noexcept
        {
            if (position == 0 || position >= clusters.Count())
            {
                return false;
            }
            return clusters[position - 1].Space || clusters[position - 1].Wide ||
                   clusters[position].Wide;
        }
    }  // namespace LayoutDetail

    /// <summary>一段文本（按硬换行分行）的行数统计结果，宽度单位一律为显示列。</summary>
    struct TextMetrics
    {
        /// <summary>硬换行切出的行数；空文本为 0，文本以换行结尾时会多算一个空行。</summary>
        Int32 LineCount = 0;
        /// <summary>所有行中最宽一行的显示列数；没有任何行时为 0。</summary>
        Int32 MaxLineWidth = 0;
        /// <summary>各行显示列数之和；配合 LineCount 可算平均行宽（含行尾空白所占的列）。</summary>
        Int32 TotalWidth = 0;
    };

    /// <summary>
    /// 文本测量：把一段 UTF-8 文本换算成行数与显示列宽，'\t' 可按固定列宽展开。
    /// </summary>
    /// <remarks>
    /// 宽度口径完全来自 DisplayWidth::Of（码点级：CJK 与常见 Emoji 记 2 列），
    /// 因此 Measure 的结果与后续 Align / AlignColumns 的补齐列数可以直接比较。
    /// 行尾空白计入宽度，这是有意的：对齐时要看到「aaa   」和「aaa」的差异。
    /// </remarks>
    class TextMeasure final
    {
    public:
        /// <summary>不允许实例化：本类只提供静态测量，实例化没有任何意义。</summary>
        TextMeasure() = delete;

        /// <summary>
        /// 统计行数、最大行宽与总宽度；'\n'、"\r\n"、'\r' 都算硬换行。
        /// </summary>
        /// <param name="text">待测文本；nullptr 视图按空串处理，返回三项全 0。</param>
        /// <returns>行数 / 最大行宽 / 总宽度，单位均为显示列（制表符按 4 列展开）。</returns>
        [[nodiscard]] static TextMetrics Measure(const StringView& text)
        {
            TextMetrics metrics;
            const Collections::List<StringView> lines = LayoutDetail::SplitHardLines(text);
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                const Int32 width = DisplayWidth(lines[i], LayoutDetail::DefaultTabWidth);
                metrics.LineCount += 1;
                metrics.TotalWidth += width;
                if (width > metrics.MaxLineWidth)
                {
                    metrics.MaxLineWidth = width;
                }
            }
            return metrics;
        }

        /// <summary>
        /// 计算一段文本的显示列数，其中每个 '\t' 按 tabWidth 列计入而不是 0 列。
        /// </summary>
        /// <param name="text">待测文本；可为多行，换行符本身计 0 列。</param>
        /// <param name="tabWidth">每个制表符占用的列数；负数按 0 处理。</param>
        /// <returns>显示列数（不含任何隐式补齐）。</returns>
        /// <remarks>
        /// 除制表符外，其余字符的宽度直接调用 DisplayWidth::Of 分段累加，
        /// 不在这里维护第二套宽度表。
        /// </remarks>
        [[nodiscard]] static Int32 DisplayWidth(const StringView& text,
                                                Int32 tabWidth = LayoutDetail::DefaultTabWidth)
        {
            const char* data = text.Data();
            const SizeType length = text.Length();
            if (data == nullptr || length == 0)
            {
                return 0;
            }
            const Int32 expanded = LayoutDetail::NormalizeTabWidth(tabWidth);
            Int32 width = 0;
            SizeType segmentStart = 0;
            for (SizeType i = 0; i <= length; ++i)
            {
                if (i < length && data[i] != '\t')
                {
                    continue;
                }
                if (i > segmentStart)
                {
                    width += LayoutDetail::WidthOf(
                        StringView(data + segmentStart, i - segmentStart));
                }
                if (i < length)
                {
                    width += expanded;
                }
                segmentStart = i + 1;
            }
            return width;
        }
    };

    /// <summary>折行策略。</summary>
    enum class WrapMode : UInt8
    {
        /// <summary>不折行：只按原有硬换行切分，超宽的行原样保留。</summary>
        NoWrap,
        /// <summary>按列硬折：任意列位置都能断开，适合日志、无空格标识符。</summary>
        Wrap,
        /// <summary>按词折行：优先在空格与宽字符边界断开，超长单词按 BreakLongWords 决定是否硬断。</summary>
        WrapWord
    };

    /// <summary>折行参数。</summary>
    struct WrapOptions
    {
        /// <summary>每行允许的最大显示列数；小于等于 0 时 WordWrapper 返回空列表。</summary>
        Int32 MaxWidth = 80;
        /// <summary>折行策略，默认按词折行并允许在中文等宽字符之间断开。</summary>
        WrapMode Mode = WrapMode::WrapWord;
        /// <summary>单个词宽于 MaxWidth 时是否允许硬断；false 时该词整词独占一行（允许超宽）。</summary>
        bool BreakLongWords = true;
        /// <summary>每个制表符展开的列数；负数按 0 处理。</summary>
        Int32 TabWidth = LayoutDetail::DefaultTabWidth;
    };

    /// <summary>
    /// 按显示列宽把文本折成多行，中英混排可用。
    /// </summary>
    /// <remarks>
    /// 断行规则（WrapWord）：
    /// 1) 优先在空白之后断开，行尾空白会被裁掉，续行开头的空白会被吞掉；
    /// 2) 没有空白的宽字符（中文 / 日文 / 全角）可以在任意两字之间断开，
    ///    因此「这是一段没有空格的中文」不会被当成一个永不折断的长单词；
    /// 3) 行首若是闭合标点（见 LayoutDetail::IsClosingPunctuation），把前一个
    ///    字符一起下移到下一行，避免出现「。」「，」打头的行；
    /// 4) 单行放不下一个簇时（例如一行 80 列的容器里塞了一个 2 列汉字但预算
    ///    只有 1 列），无论 BreakLongWords 如何都必须输出该簇，此时该行必然超宽。
    /// 所有输出行都不含行尾空白，原有的硬换行一律保留。
    /// </remarks>
    class WordWrapper final
    {
    private:
        /// <summary>把一行硬换行内容折成若干行并追加到输出列表。</summary>
        /// <param name="line">单行文本视图（已由调用方切掉换行符）。</param>
        /// <param name="options">折行参数，MaxWidth 已由调用方保证大于 0。</param>
        /// <param name="output">输出行列表，追加写入。</param>
        static void WrapHardLine(const StringView& line, const WrapOptions& options,
                                 Collections::List<String>& output)
        {
            String copied;
            copied.Append(line);
            if (options.Mode == WrapMode::NoWrap)
            {
                output.Add(std::move(copied));
                return;
            }

            const Collections::List<LayoutDetail::Cluster> clusters =
                LayoutDetail::SegmentLine(line, LayoutDetail::NormalizeTabWidth(options.TabWidth));
            const SizeType count = clusters.Count();
            if (count == 0)
            {
                output.Add(String());
                return;
            }

            const Int32 maxWidth = options.MaxWidth;
            SizeType position = 0;
            bool firstPiece = true;
            while (position < count)
            {
                if (!firstPiece)
                {
                    // 续行不保留断点处的空白，避免行首出现空格
                    while (position < count && clusters[position].Space)
                    {
                        ++position;
                    }
                    if (position >= count)
                    {
                        break;
                    }
                }
                firstPiece = false;

                const SizeType lineStart = position;
                Int32 width = 0;
                SizeType fitEnd = position;
                while (fitEnd < count && width + clusters[fitEnd].Width <= maxWidth)
                {
                    width += clusters[fitEnd].Width;
                    ++fitEnd;
                }
                if (fitEnd >= count)
                {
                    output.Add(LayoutDetail::BuildClusterRange(line, clusters, lineStart, count));
                    break;
                }

                SizeType breakEnd = fitEnd;
                if (fitEnd == lineStart)
                {
                    // 连一个簇都放不下：能硬断就独占一行，否则整词下移
                    breakEnd = (options.Mode == WrapMode::WrapWord && !options.BreakLongWords)
                             ? LayoutDetail::ExtendToWordEnd(clusters, lineStart)
                             : lineStart + 1;
                }
                else if (options.Mode == WrapMode::WrapWord)
                {
                    if (clusters[fitEnd].Space)
                    {
                        // 溢出的位置正好是空白：说明本行由若干个完整单词组成，
                        // 直接在此断开是最贪心的选择（"jumps over" 不该退成 "jumps"）。
                        breakEnd = fitEnd;
                    }
                    else
                    {
                        bool found = false;
                        for (SizeType candidate = fitEnd; candidate > lineStart + 1; --candidate)
                        {
                            if (LayoutDetail::CanBreakBefore(clusters, candidate))
                            {
                                breakEnd = candidate;
                                found = true;
                                break;
                            }
                        }
                        if (!found)
                        {
                            // 整段没有任何可断点（超宽单词）：按配置硬断或整词下移
                            breakEnd = options.BreakLongWords
                                     ? fitEnd
                                     : LayoutDetail::ExtendToWordEnd(clusters, lineStart);
                        }
                    }
                }

                // 行首禁则：下一行若以闭合标点打头，就把当前行末字符也带下去
                while (breakEnd > lineStart + 1)
                {
                    SizeType next = breakEnd;
                    while (next < count && clusters[next].Space)
                    {
                        ++next;
                    }
                    if (next < count && clusters[next].Closing)
                    {
                        --breakEnd;
                        continue;
                    }
                    break;
                }

                SizeType trimmedEnd = breakEnd;
                while (trimmedEnd > lineStart && clusters[trimmedEnd - 1].Space)
                {
                    --trimmedEnd;
                }
                output.Add(LayoutDetail::BuildClusterRange(line, clusters, lineStart, trimmedEnd));
                position = breakEnd;
            }
        }

    public:
        /// <summary>不允许实例化：折行是无状态操作。</summary>
        WordWrapper() = delete;

        /// <summary>
        /// 把文本折成多行；每一行的显示列数保证不超过 options.MaxWidth，
        /// 唯一的例外是单个簇（或 BreakLongWords 为 false 时的单个词）本身就超宽。
        /// </summary>
        /// <param name="text">待折文本；空文本返回空列表（0 行），原硬换行保留。</param>
        /// <param name="options">折行参数，MaxWidth 小于等于 0 时返回空列表。</param>
        /// <returns>折行结果，每项都不含行尾空白与换行符。</returns>
        [[nodiscard]] static Collections::List<String> Wrap(const StringView& text,
                                                            const WrapOptions& options)
        {
            Collections::List<String> result;
            if (options.MaxWidth <= 0 || text.Length() == 0)
            {
                return result;
            }
            const Collections::List<StringView> lines = LayoutDetail::SplitHardLines(text);
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                WrapHardLine(lines[i], options, result);
            }
            return result;
        }

        /// <summary>折行后用 '\n' 连接成一个字符串，便于直接打印或落盘。</summary>
        /// <param name="text">待折文本。</param>
        /// <param name="options">折行参数。</param>
        /// <returns>以 '\n' 分隔的多行文本；空输入返回空字符串。</returns>
        [[nodiscard]] static String WrapToText(const StringView& text, const WrapOptions& options)
        {
            const Collections::List<String> lines = Wrap(text, options);
            return String::Join('\n', lines);
        }
    };

    /// <summary>
    /// 按显示宽度截断文本：尾部省略号与中间省略号两种策略。
    /// </summary>
    /// <remarks>
    /// 截断点永远落在字素簇边界上（GraphemeClusters::Segment 给出的切点），
    /// 因此不可能把「中」字的 3 个字节切开、也不可能把 ZWJ Emoji 拆成两半；
    /// 每个候选簇的宽度用 DisplayWidth 现算，结果宽度保证不超过 maxWidth。
    /// </remarks>
    class TextTruncator final
    {
    private:
        /// <summary>按显示列宽硬截断，只在字素簇边界处停手。</summary>
        /// <param name="text">源文本视图。</param>
        /// <param name="maxWidth">允许的显示列数；小于等于 0 返回空串。</param>
        /// <returns>截断结果，宽度不超过 maxWidth。</returns>
        [[nodiscard]] static String TruncateToWidth(const StringView& text, Int32 maxWidth)
        {
            String result;
            if (maxWidth <= 0 || text.Length() == 0)
            {
                return result;
            }
            const Collections::List<GraphemeCluster> clusters =
                GraphemeClusters::Segment(text.Data(), text.Length());
            Int32 width = 0;
            SizeType cut = 0;
            for (SizeType i = 0; i < clusters.Count(); ++i)
            {
                const GraphemeCluster& cluster = clusters[i];
                const Int32 clusterWidth = LayoutDetail::WidthOf(
                    StringView(text.Data() + cluster.ByteStart, cluster.ByteEnd - cluster.ByteStart));
                if (width + clusterWidth > maxWidth)
                {
                    break;
                }
                width += clusterWidth;
                cut = cluster.ByteEnd;
            }
            if (cut > 0)
            {
                result.Append(StringView(text.Data(), cut));
            }
            return result;
        }

    public:
        /// <summary>不允许实例化：截断是无状态操作。</summary>
        TextTruncator() = delete;

        /// <summary>
        /// 超出 maxWidth 时截断并在尾部追加省略号，结果显示宽度不超过 maxWidth。
        /// </summary>
        /// <param name="text">源文本；宽度已不超过 maxWidth 时原样返回。</param>
        /// <param name="maxWidth">结果允许的最大显示列数；小于等于 0 返回空串。</param>
        /// <param name="ellipsis">省略号文本，默认 "..."；宽度按显示列计算。</param>
        /// <returns>截断后的文本。</returns>
        /// <remarks>
        /// 省略号自身宽度大于等于 maxWidth 时不再保留任何原文，而是把省略号
        /// 本身按 maxWidth 硬截断（例如 maxWidth 为 2、省略号为 "..." 时得到 ".."）。
        /// 这样返回值永远不会超宽，便于表格列对齐。
        /// </remarks>
        [[nodiscard]] static String Truncate(const StringView& text, Int32 maxWidth,
                                             const StringView& ellipsis = StringView("..."))
        {
            String result;
            if (maxWidth <= 0)
            {
                return result;
            }
            if (LayoutDetail::WidthOf(text) <= maxWidth)
            {
                result.Append(text);
                return result;
            }
            const Int32 ellipsisWidth = LayoutDetail::WidthOf(ellipsis);
            if (ellipsisWidth >= maxWidth)
            {
                return TruncateToWidth(ellipsis, maxWidth);
            }
            result = TruncateToWidth(text, maxWidth - ellipsisWidth);
            result.Append(ellipsis);
            return result;
        }

        /// <summary>
        /// 保留头尾、省略中间，适合路径与文件名；结果显示宽度不超过 maxWidth。
        /// </summary>
        /// <param name="text">源文本；宽度已不超过 maxWidth 时原样返回。</param>
        /// <param name="maxWidth">结果允许的最大显示列数；小于等于 0 返回空串。</param>
        /// <param name="ellipsis">中间省略号，默认 "..."。</param>
        /// <returns>形如 "C:\Us...\x.txt" 的文本。</returns>
        /// <remarks>
        /// 去掉省略号后的预算对半分：头部多拿一列（(budget + 1) / 2），尾部拿剩下的。
        /// 头尾在字节上发生重叠（只可能出现在零宽簇边界）时直接丢弃尾部，保证不重复输出。
        /// </remarks>
        [[nodiscard]] static String TruncateMiddle(const StringView& text, Int32 maxWidth,
                                                   const StringView& ellipsis = StringView("..."))
        {
            String result;
            if (maxWidth <= 0)
            {
                return result;
            }
            const SizeType length = text.Length();
            if (length == 0)
            {
                return result;
            }
            if (LayoutDetail::WidthOf(text) <= maxWidth)
            {
                result.Append(text);
                return result;
            }
            const Int32 ellipsisWidth = LayoutDetail::WidthOf(ellipsis);
            if (ellipsisWidth >= maxWidth)
            {
                return TruncateToWidth(ellipsis, maxWidth);
            }

            const Int32 budget = maxWidth - ellipsisWidth;
            const Int32 headBudget = (budget + 1) / 2;
            const Int32 tailBudget = budget - headBudget;

            const Collections::List<GraphemeCluster> clusters =
                GraphemeClusters::Segment(text.Data(), length);

            Int32 headWidth = 0;
            SizeType headEnd = 0;
            for (SizeType i = 0; i < clusters.Count(); ++i)
            {
                const GraphemeCluster& cluster = clusters[i];
                const Int32 clusterWidth = LayoutDetail::WidthOf(
                    StringView(text.Data() + cluster.ByteStart, cluster.ByteEnd - cluster.ByteStart));
                if (headWidth + clusterWidth > headBudget)
                {
                    break;
                }
                headWidth += clusterWidth;
                headEnd = cluster.ByteEnd;
            }

            Int32 tailWidth = 0;
            SizeType tailStart = length;
            for (SizeType i = clusters.Count(); i > 0; --i)
            {
                const GraphemeCluster& cluster = clusters[i - 1];
                const Int32 clusterWidth = LayoutDetail::WidthOf(
                    StringView(text.Data() + cluster.ByteStart, cluster.ByteEnd - cluster.ByteStart));
                if (tailWidth + clusterWidth > tailBudget)
                {
                    break;
                }
                tailWidth += clusterWidth;
                tailStart = cluster.ByteStart;
            }

            if (headEnd > 0)
            {
                result.Append(StringView(text.Data(), headEnd));
            }
            result.Append(ellipsis);
            if (tailStart > headEnd && tailStart < length)
            {
                result.Append(StringView(text.Data() + tailStart, length - tailStart));
            }
            return result;
        }
    };

    /// <summary>水平对齐方式，用于按显示列补齐到固定宽度。</summary>
    enum class HorizontalTextAlign : UInt8
    {
        /// <summary>左对齐：右侧补空格。</summary>
        Left,
        /// <summary>居中：两侧补空格，奇数个空格时右侧多一个。</summary>
        Center,
        /// <summary>右对齐：左侧补空格。</summary>
        Right
    };

    /// <summary>
    /// 把多行文本按显示列补齐 / 拉伸 / 排成列，用于终端表格与状态面板。
    /// </summary>
    /// <remarks>
    /// 补齐列数一律用 DisplayWidth 量（与 WordWrapper 折行口径一致），
    /// 不按字节数补齐，否则中文列会整体左移。已超宽的行不会被截断，原样返回。
    /// </remarks>
    class TextAligner final
    {
    private:
        /// <summary>
        /// 对单行做两端对齐：把行内空白重新分配，使该行显示宽度恰好等于 width。
        /// </summary>
        /// <param name="line">待拉伸的单行文本（不含换行符）。</param>
        /// <param name="width">目标显示列数，调用方保证大于 0。</param>
        /// <returns>拉伸后的行；空白不足两个词、或原本已够宽时原样返回拷贝。</returns>
        /// <remarks>原文里的连续空白会折叠成一个间隙再重新分配，只把 ASCII 空格视作间隙。</remarks>
        [[nodiscard]] static String JustifyLine(const String& line, Int32 width)
        {
            String untouched;
            untouched.Append(line);
            const SizeType length = line.Length();
            if (length == 0 || LayoutDetail::WidthOf(line) >= width)
            {
                return untouched;
            }

            Collections::List<StringView> words;
            bool inWord = false;
            SizeType wordStart = 0;
            for (SizeType i = 0; i <= length; ++i)
            {
                const bool isSpace = (i < length) && (line[i] == ' ');
                if (i == length || isSpace)
                {
                    if (inWord)
                    {
                        words.Add(StringView(line.Data() + wordStart, i - wordStart));
                        inWord = false;
                    }
                }
                else if (!inWord)
                {
                    inWord = true;
                    wordStart = i;
                }
            }
            if (words.Count() < 2)
            {
                return untouched;
            }

            Int32 contentWidth = 0;
            for (SizeType i = 0; i < words.Count(); ++i)
            {
                contentWidth += LayoutDetail::WidthOf(words[i]);
            }
            const Int32 gaps = static_cast<Int32>(words.Count()) - 1;
            // 词与词之间原本各占 1 列，需要补的是「目标宽度 - 词宽和 - 间隙数」
            const Int32 padding = width - contentWidth - gaps;
            if (padding <= 0)
            {
                return untouched;
            }
            const Int32 baseShare = padding / gaps;
            const Int32 remainder = padding % gaps;

            String result;
            for (SizeType i = 0; i < words.Count(); ++i)
            {
                result.Append(words[i]);
                if (i + 1 < words.Count())
                {
                    Int32 share = 1 + baseShare;
                    if (static_cast<Int32>(i) < remainder)
                    {
                        ++share;
                    }
                    for (Int32 k = 0; k < share; ++k)
                    {
                        result.PushBack(' ');
                    }
                }
            }
            return result;
        }

    public:
        /// <summary>不允许实例化：对齐是无状态操作。</summary>
        TextAligner() = delete;

        /// <summary>把每一行补齐到 width 列：左对齐右侧补空格，居中两侧平分，右对齐左侧补空格。</summary>
        /// <param name="lines">待对齐的行（每项不含换行符）。</param>
        /// <param name="width">目标显示列数；负数按 0 处理，已超宽的行原样返回。</param>
        /// <param name="align">对齐方式。</param>
        /// <returns>与输入等长的新行列表，每行显示宽度等于 width（原本更宽的行除外）。</returns>
        [[nodiscard]] static Collections::List<String> Align(const Collections::List<String>& lines,
                                                            Int32 width,
                                                            HorizontalTextAlign align)
        {
            Collections::List<String> result;
            const SizeType target = width < 0 ? 0 : static_cast<SizeType>(width);
            const WidthAlignment mode = align == HorizontalTextAlign::Right ? WidthAlignment::Right
                                     : align == HorizontalTextAlign::Center ? WidthAlignment::Center
                                     : WidthAlignment::Left;
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                result.Add(DisplayWidth::Pad(lines[i], target, mode));
            }
            return result;
        }

        /// <summary>
        /// 两端对齐：把每行内部的空隙均匀撑开，使除最后一行外每行恰好 width 列。
        /// </summary>
        /// <param name="lines">段落的所有行。</param>
        /// <param name="width">目标显示列数；小于等于 0 时原样返回拷贝。</param>
        /// <returns>拉伸后的行列表；最后一行、空行、只有一个词的行保持原样。</returns>
        /// <remarks>
        /// 多余的空格从行首方向的间隙开始依次多给一列（余数分配），所以
        /// 同一行的间隙宽度差不超过 1 列，视觉上不会出现大洞。
        /// </remarks>
        [[nodiscard]] static Collections::List<String> Justify(const Collections::List<String>& lines,
                                                               Int32 width)
        {
            Collections::List<String> result;
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                const bool isLastLine = (i + 1 == lines.Count());
                if (isLastLine || width <= 0)
                {
                    String untouched;
                    untouched.Append(lines[i]);
                    result.Add(std::move(untouched));
                    continue;
                }
                result.Add(JustifyLine(lines[i], width));
            }
            return result;
        }

        /// <summary>
        /// 把二维单元格排成对齐的表格行：每列宽度取该列所有单元格的最大显示列数，
        /// 再在列尾补 columnPadding 个空格。
        /// </summary>
        /// <param name="rows">行列表，每行是若干单元格；各行单元格数可以不同。</param>
        /// <param name="columnPadding">列间额外空格数；负数按 0 处理。</param>
        /// <returns>等长的字符串列表，每个字符串不含行尾空白。</returns>
        /// <remarks>
        /// 每行的最后一列不补空格，因此结果可以直接写进日志而不带尾随空白；
        /// 缺列的行直接结束，不会补出空洞。列起点的对齐依赖调用方使用等宽字体。
        /// </remarks>
        [[nodiscard]] static Collections::List<String> AlignColumns(
            const Collections::List<Collections::List<String>>& rows, Int32 columnPadding = 2)
        {
            Collections::List<String> result;
            if (rows.Count() == 0)
            {
                return result;
            }

            SizeType columnCount = 0;
            for (SizeType i = 0; i < rows.Count(); ++i)
            {
                if (rows[i].Count() > columnCount)
                {
                    columnCount = rows[i].Count();
                }
            }

            Collections::List<Int32> widths;
            for (SizeType column = 0; column < columnCount; ++column)
            {
                Int32 widest = 0;
                for (SizeType i = 0; i < rows.Count(); ++i)
                {
                    if (column >= rows[i].Count())
                    {
                        continue;
                    }
                    const Int32 cellWidth = LayoutDetail::WidthOf(rows[i][column]);
                    if (cellWidth > widest)
                    {
                        widest = cellWidth;
                    }
                }
                widths.Add(widest);
            }

            const Int32 padding = columnPadding < 0 ? 0 : columnPadding;
            for (SizeType i = 0; i < rows.Count(); ++i)
            {
                const Collections::List<String>& cells = rows[i];
                String line;
                for (SizeType column = 0; column < cells.Count(); ++column)
                {
                    line.Append(cells[column]);
                    if (column + 1 >= cells.Count())
                    {
                        continue;
                    }
                    Int32 filler = widths[column] - LayoutDetail::WidthOf(cells[column]) + padding;
                    for (Int32 k = 0; k < filler; ++k)
                    {
                        line.PushBack(' ');
                    }
                }
                result.Add(std::move(line));
            }
            return result;
        }
    };

    /// <summary>一页（或一段连续行）的切分结果，下标以传入的行列表为准。</summary>
    struct PageBreak
    {
        /// <summary>该页第一行在输入列表中的下标（从 0 开始）。</summary>
        SizeType StartLine = 0;
        /// <summary>该页包含的行数，至少为 1；所有页的 LineCount 之和等于输入总行数。</summary>
        SizeType LineCount = 0;
    };

    /// <summary>
    /// 按每页行数把行列表切成若干页，并可避免标题落在页尾。
    /// </summary>
    /// <remarks>
    /// keepWithNext 的判定是简化规则：行首（忽略前导空白）为 '#'，或行尾（忽略尾随
    /// 空白）为 ':'，视为「与下一行同页」的标题行。若这样的行恰好是某页的最后一行
    /// 且后面还有内容，就把它推到下一页，页内行数相应减一。
    /// </remarks>
    class TextPaginator final
    {
    private:
        /// <summary>判断某行是否应当与下一行留在同一页（标题行特征）。</summary>
        /// <param name="line">待判定的行文本（不含换行符）。</param>
        /// <returns>行首为 '#' 或行尾为 ':' 时返回 true。</returns>
        [[nodiscard]] static bool HasKeepWithNext(const String& line)
        {
            const StringView view(line);
            const StringView leading = view.TrimStart();
            if (!leading.IsEmpty() && leading[0] == '#')
            {
                return true;
            }
            const StringView trailing = view.TrimEnd();
            return !trailing.IsEmpty() && trailing.Back() == ':';
        }

    public:
        /// <summary>不允许实例化：分页是无状态操作。</summary>
        TextPaginator() = delete;

        /// <summary>
        /// 按每页最多 linesPerPage 行切页，返回每页的起始行与行数。
        /// </summary>
        /// <param name="lines">待分页的所有行。</param>
        /// <param name="linesPerPage">每页行数上限；为 0 时返回空列表（不抛异常）。</param>
        /// <param name="keepWithNext">是否把标题行从页尾推到下一页；每页至少保留 1 行。</param>
        /// <returns>页列表；输入为空时返回空列表。</returns>
        [[nodiscard]] static Collections::List<PageBreak> Paginate(const Collections::List<String>& lines,
                                                                  SizeType linesPerPage,
                                                                  bool keepWithNext = true)
        {
            Collections::List<PageBreak> pages;
            const SizeType total = lines.Count();
            if (total == 0 || linesPerPage == 0)
            {
                return pages;
            }

            SizeType start = 0;
            while (start < total)
            {
                SizeType pageLines = linesPerPage;
                if (pageLines > total - start)
                {
                    pageLines = total - start;
                }
                SizeType end = start + pageLines;
                if (keepWithNext && pageLines > 1 && end < total &&
                    HasKeepWithNext(lines[end - 1]))
                {
                    --end;
                }
                PageBreak page;
                page.StartLine = start;
                page.LineCount = end - start;
                pages.Add(page);
                start = end;
            }
            return pages;
        }
    };

    /// <summary>
    /// 行级缩进工具：统一缩进与悬挂缩进（列表项效果）。
    /// </summary>
    /// <remarks>
    /// 两种缩进都以「行」为单位处理：'0 字节的行视为空行，符合「空行不加前缀、
    /// 保留段落间距」的视觉习惯；只含空白字符的行不算空行，仍会加前缀。
    /// </remarks>
    class IndentedText final
    {
    public:
        /// <summary>不允许实例化：缩进是无状态操作。</summary>
        IndentedText() = delete;

        /// <summary>
        /// 给每行加统一前缀，用于整体缩进一段文本（引用块、嵌套列表）。
        /// </summary>
        /// <param name="text">源文本，可含硬换行；空文本返回空串。</param>
        /// <param name="prefix">每行前缀，通常为空格或 "| "，可以为空。</param>
        /// <param name="indentEmptyLines">空行是否也加前缀；false 时保留空行原样。</param>
        /// <returns>缩进后的文本，硬换行数量与原文一致（含结尾换行）。</returns>
        [[nodiscard]] static String Indent(const StringView& text, const StringView& prefix,
                                           bool indentEmptyLines = false)
        {
            String result;
            if (text.Length() == 0)
            {
                return result;
            }
            const Collections::List<StringView> lines = LayoutDetail::SplitHardLines(text);
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                const bool isEmpty = lines[i].IsEmpty();
                if (!isEmpty || indentEmptyLines)
                {
                    result.Append(prefix);
                }
                if (!isEmpty)
                {
                    result.Append(lines[i]);
                }
                if (i + 1 < lines.Count())
                {
                    result.PushBack('\n');
                }
            }
            return result;
        }

        /// <summary>
        /// 悬挂缩进：首行用 firstPrefix，折行后的续行用 restPrefix，形成列表项的悬挂效果。
        /// </summary>
        /// <param name="text">源文本，可以是多段（硬换行会分别折行）。</param>
        /// <param name="width">行的总显示列数上限，前缀宽度包含在内。</param>
        /// <param name="firstPrefix">首行前缀，例如 "- " 或 "1. "。</param>
        /// <param name="restPrefix">续行前缀，通常与首行前缀等宽的空格，例如 "  "。</param>
        /// <returns>悬挂缩进后的文本；原有的硬换行与空行都保留。</returns>
        /// <remarks>
        /// 折行预算取 width 减去两种前缀中较宽者，因此无论首行还是续行都不会因为
        /// 前缀而超宽（较窄的那种前缀会留下少量余量）。预算不足 1 列时按 1 列处理，
        /// 此时长单词会被强行折开而不是抛出错误。空行保持为空，不写前缀。
        /// </remarks>
        [[nodiscard]] static String HangingIndent(const StringView& text, Int32 width,
                                                  const StringView& firstPrefix,
                                                  const StringView& restPrefix)
        {
            String result;
            if (text.Length() == 0)
            {
                return result;
            }
            const Int32 firstWidth = LayoutDetail::WidthOf(firstPrefix);
            const Int32 restWidth = LayoutDetail::WidthOf(restPrefix);
            const Int32 maxPrefix = firstWidth > restWidth ? firstWidth : restWidth;
            Int32 budget = width - maxPrefix;
            if (budget < 1)
            {
                budget = 1;
            }

            WrapOptions options;
            options.MaxWidth = budget;
            options.Mode = WrapMode::WrapWord;
            options.BreakLongWords = true;
            const Collections::List<String> wrapped = WordWrapper::Wrap(text, options);
            for (SizeType i = 0; i < wrapped.Count(); ++i)
            {
                if (!wrapped[i].IsEmpty())
                {
                    result.Append(i == 0 ? firstPrefix : restPrefix);
                    result.Append(wrapped[i]);
                }
                if (i + 1 < wrapped.Count())
                {
                    result.PushBack('\n');
                }
            }
            return result;
        }
    };
}  // namespace ASL::Text
