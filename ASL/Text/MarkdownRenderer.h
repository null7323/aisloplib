#pragma once

// ============================================================================
//  ASL/Text/MarkdownRenderer.h
//  MarkdownRenderer —— CommonMark 子集 → HTML 渲染器（header-only，零依赖）
//
//  与 Extension/Text/Markdown.h 的分工
//  --------------------------------------------------------------------------
//    * Extension 的 <c>ASL::Text::Markdown</c> 是 **生成器**：把结构化内容写成
//      Markdown 文本（InlineCode / Link / Heading / BulletList / Table ...）。
//    * 本文件的 <c>ASL::Text::MarkdownRenderer</c> 是 **渲染器**：把 Markdown
//      解析成 HTML。两者一写一读，方向相反，故不共用类名。
//
//  设计目标
//  --------------------------------------------------------------------------
//    * 面向"渲染不可信 Markdown"的场景（评论、Issue、日志说明、文档预览）：
//      默认不放行原始 HTML，任何 <script>、事件属性、<iframe> 都只能以文本
//      形式出现，从根上消除存储型 XSS 的主要入口。
//    * 覆盖常见写作所需的块级 / 行内语法，输出与 CommonMark 参考实现
//      （commonmark.js dingus）对齐；不追求 100% 规范一致性，未支持的语法
//      在文件末尾集中列出，避免使用者误判。
//
//  为什么是"两阶段"而不是一步替换
//  --------------------------------------------------------------------------
//    Markdown 的块级结构（列表缩进、引用前缀、围栏开闭）必须先把行归组，
//    行内语法（强调、链接、代码）才有确定的边界。若用正则逐条替换，强调符
//    会跨越代码块、链接文本会吞掉后续行，嵌套列表也几乎无法正确处理。
//    因此这里分两步：
//      1) 块级：按行扫描 + 容器递归（引用 / 列表各自把"去掉前缀后的子行"
//         交给同一套块解析器），天然支持任意嵌套；
//      2) 行内：单趟扫描 + 分隔符栈（CommonMark 的 delimiter stack 简化版），
//         先产出片段，再统一配对 * / _，避免递归下降在 "***both***"、
//         "**a *b* c**" 这类交错输入上产生裸标记。
//
//  转义时机（安全关键）
//  --------------------------------------------------------------------------
//    * 所有文本节点在"写入输出片段的那一刻"转义 & < > " '（见 EscapeText）。
//      文本先按 Markdown 语法切分，再对切分后的纯文本转义；顺序反过来会把
//      `*` 之类的语法字符也变成实体，语法直接失效。
//    * 代码块 / 行内代码的内容同样转义，但不再做任何行内解析，因此代码里的
//      `<div>`、`**` 都原样显示。
//    * 链接 / 图片的 href、src、title、alt 作为 HTML 属性值单独转义，避免
//      引号闭合属性注入。
//    * 只有 Options::AllowRawHtml 为 true 时，块级 HTML 才原样透传；该开关
//      默认关闭，因为一旦透传，渲染结果就等价于把输入直接拼进页面，
//      <script>、onerror=、javascript: 等都由输入方控制，本库无法再做兜底。
//
//  未支持的语法（明确边界）
//  --------------------------------------------------------------------------
//    * GFM 表格 / 任务列表已支持（第 55 轮）——表格仅在块起始位置识别
//      （不打断已开始的段落）、不支持单元格内多行内容；任务列表标记
//      [ ] / [x] / [X] 必须在列表项首行最前；
//    * 删除线（~~x~~）已支持（第 55 轮，恰好两个波浪线，不跨段、不嵌套配对）；
//      脚注、定义列表、数学公式；
//    * 引用式链接 / 图片（[x][id]、[id]: url）、链接引用定义；
//    * 行内 HTML 标签（即使 AllowRawHtml=true 也只透传"块级"HTML，
//      行内 <span>、<br> 会被当作普通文本转义 / 显示）；
//    * HTML 实体（输入 &amp; 会被转义成 &amp;amp;，不做实体解码）；
//    * 制表符作为块级缩进（缩进代码块 / 列表续行只认同空格，Tab 按普通
//      空白处理）；1-3 空格以外的缩进代码块边界不做部分缩进补偿；
//    * 围栏代码 info string 只取第一个词作为 language- class；
//    * 段落中的惰性续行在引用 / 列表里做了简化处理，极端嵌套组合可能与
//      CommonMark 参考实现有空白或分段差异；
//    * 智能标点、自动链接扩展（裸 URL 识别）、标题属性语法 {#id}。
//
//  输出约定
//  --------------------------------------------------------------------------
//    * 块与块之间用 '\n' 连接，不输出结尾换行；
//    * 行内软换行输出 '\n'，BreaksAsHardBreak 或行尾两空格 / 反斜杠换行
//      输出 <br />（XhtmlSelfClosing=false 时为 <br>）；
//    * 空输入返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <map>
#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>
    /// Markdown（CommonMark 子集）→ HTML 渲染器。
    /// </summary>
    /// <remarks>
    /// 纯静态工具类，无可变状态，线程安全（所有中间状态都在调用栈上）。
    /// 输入按 UTF-8 字节处理：本渲染器只识别 ASCII 标记字符，多字节字符
    /// 原样透传并参与 HTML 转义，因此中文、Emoji 不会被破坏。
    /// </remarks>
    class MarkdownRenderer final
    {
    public:
        /// <summary>渲染行为开关。</summary>
        struct Options final
        {
            /// <summary>
            /// 是否允许块级 HTML 原样透传。默认 false。
            /// </summary>
            /// <remarks>
            /// 这是本模块最重要的安全开关。Markdown 渲染结果通常直接插入
            /// 网页，若允许原始 HTML，输入方就能写入 &lt;script&gt;、
            /// &lt;img onerror=...&gt;、&lt;iframe&gt; 等主动内容，等价于
            /// 把 XSS 能力交给任何能提交 Markdown 的人。因此默认关闭：
            /// 关闭时 &lt; 与 &gt; 一律转义为文本。只有输入完全可信（例如
            /// 本地文档、已过白名单清洗的内容）时才建议打开。
            /// </remarks>
            bool AllowRawHtml = false;

            /// <summary>
            /// 单个换行是否渲染为硬换行（&lt;br /&gt;）。默认 false。
            /// </summary>
            /// <remarks>
            /// CommonMark 默认把段落内换行视为"软换行"（输出换行符，由 CSS
            /// 决定是否折行）。聊天、评论等场景通常希望"回车即换行"，此时
            /// 打开本开关即可，无需用户每行补两个空格。
            /// </remarks>
            bool BreaksAsHardBreak = false;

            /// <summary>
            /// 空元素是否使用 XHTML 自闭合形式（&lt;hr /&gt; / &lt;br /&gt; /
            /// &lt;img ... /&gt;）。默认 true。
            /// </summary>
            /// <remarks>
            /// 需要嵌入 XHTML 文档或做 XML 解析时保持 true；纯 HTML5 且
            /// 介意多余斜杠时设为 false，输出 &lt;hr&gt; / &lt;br&gt; /
            /// &lt;img ...&gt;。
            /// </remarks>
            bool XhtmlSelfClosing = true;

            /// <summary>
            /// 是否启用脚注语法（第 133 轮）。默认 true。
            /// </summary>
            /// <remarks>
            /// 启用时：定义行 <c>[^label]: 内容</c> 从正文块流中摘除，
            /// 行内引用 <c>[^label]</c> 渲染为上标编号回链，文档尾部追加
            /// &lt;hr /&gt; + &lt;section class="footnotes"&gt; 编号列表。
            /// 关闭时脚注机件不参与解析：定义行由 CommonMark **链接定义**
            /// 规则接管（label 为 "^1" 这类原文），引用按 shortcut 引用
            /// 链接渲染——与主流 CommonMark 渲染器的行为一致，不是字面
            /// 文本。需要"彻底没有脚注语义"的下游用本开关。
            /// </remarks>
            bool FootnotesEnabled = true;
        };

        /// <summary>禁用实例化：全部能力都是静态函数。</summary>
        MarkdownRenderer() = delete;

        /// <summary>把 Markdown 文本渲染为 HTML。</summary>
        /// <param name="markdown">输入文本（UTF-8）。</param>
        /// <param name="options">渲染开关；默认禁止原始 HTML。</param>
        /// <returns>HTML 片段；空输入返回空串，不包裹额外容器。</returns>
        /// <remarks>
        /// 支持的块级语法：ATX / Setext 标题、段落、水平线、引用（可嵌套）、
        /// 围栏与缩进代码块、无序 / 有序列表（可嵌套、可混排）、块级 HTML
        /// （仅 AllowRawHtml）、脚注定义（[^label]:，第 133 轮）、定义列表
        /// （term + ": 定义"，第 134 轮）。行内语法：强调、加粗、行内代码、
        /// 链接、图片、自动链接、反斜杠转义、硬换行、脚注引用（[^label]，
        /// 第 133 轮）。
        /// </remarks>
        [[nodiscard]] static String ToHtml(StringView markdown, const Options& options);

        /// <summary>仅做 HTML 文本转义：&amp; &lt; &gt; " '。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>可直接放入 HTML 文本节点或双引号属性值的字符串。</returns>
        /// <remarks>
        /// 供上层复用（例如自行渲染代码块、拼装属性）。五个字符全部转义是
        /// 为了让结果同时适用于文本节点与属性值：文本节点里多转义引号无害，
        /// 属性值里少转义引号则会闭合属性、引入注入。
        /// </remarks>
        [[nodiscard]] static String EscapeHtml(StringView text);
    };

    namespace Implementation
    {
        /// <summary>
        /// Markdown 渲染引擎：块级扫描 + 行内分隔符栈的全部实现。
        /// </summary>
        /// <remarks>
        /// 放在 <c>Implementation</c> 下仅为避免污染公共 API；所有成员都是
        /// 静态 / 栈上对象，不持有跨调用状态，因此可重入。
        /// </remarks>
        struct MarkdownEngine final
        {
            // ----------------------------------------------------------------
            //  数据结构
            // ----------------------------------------------------------------

            /// <summary>行内输出片段：前缀标签 + 字面内容 + 后缀标签。</summary>
            /// <remarks>
            /// 强调配对时不给每个分隔符单独建标签，而是把 &lt;em&gt; 追加到
            /// 开启片段的 Suffix、把 &lt;/em&gt; 前插到闭合片段的 Prefix，
            /// 这样无需在 vector 中间插入元素，索引也不会失效。
            /// </remarks>
            struct Chunk
            {
                /// <summary>片段自身的字面内容（普通文本已转义，分隔符保持原样）。</summary>
                std::string Html;
                /// <summary>该片段之前要输出的闭合标签。</summary>
                std::string Prefix;
                /// <summary>该片段之后要输出的开启标签。</summary>
                std::string Suffix;
            };

            /// <summary>* / _ 分隔符运行（run）的配对信息。</summary>
            struct Delimiter
            {
                /// <summary>标记字符：'*' 或 '_'。</summary>
                char Marker;
                /// <summary>对应片段在 Chunks 中的下标。</summary>
                std::size_t ChunkIndex;
                /// <summary>尚未配对的字符数。</summary>
                int Count;
                /// <summary>按左右侧翼规则是否可开启强调。</summary>
                bool CanOpen;
                /// <summary>按左右侧翼规则是否可闭合强调。</summary>
                bool CanClose;
            };

            /// <summary>列表标记解析结果。</summary>
            struct ListMarker
            {
                /// <summary>标记前的空格数（0..3 才是本层的列表）。</summary>
                std::size_t Indent;
                /// <summary>是否有序列表。</summary>
                bool Ordered;
                /// <summary>有序列表起始编号。</summary>
                int Start;
                /// <summary>无序列表的标记字符（'-' / '+' / '*'）。</summary>
                char Bullet;
                /// <summary>有序列表的分隔符（'.' / ')'）。</summary>
                char Delimiter;
                /// <summary>首行内容起始偏移（字符下标）。</summary>
                std::size_t ContentOffset;
            };

            /// <summary>围栏代码块起始信息。</summary>
            struct FenceInfo
            {
                /// <summary>围栏字符：'`' 或 '~'。</summary>
                char Marker;
                /// <summary>围栏长度（至少 3）。</summary>
                std::size_t Length;
                /// <summary>起始围栏的缩进空格数。</summary>
                std::size_t Indent;
                /// <summary>info string（已去首尾空白）。</summary>
                std::string Info;
            };

            // ----------------------------------------------------------------
            //  字符与字符串小工具
            // ----------------------------------------------------------------

            /// <summary>转义单个字符并追加到输出。</summary>
            /// <param name="output">目标缓冲。</param>
            /// <param name="value">字符。</param>
            /// <remarks>
            /// 五个字符：&amp; 必须最先处理（否则会二次转义）；&lt; &gt; 阻断
            /// 标签；双引号阻断属性闭合；单引号兼顾使用单引号包裹属性的下游。
            /// </remarks>
            static void AppendEscaped(std::string& output, char value)
            {
                switch (value)
                {
                case '&': output += "&amp;"; break;
                case '<': output += "&lt;"; break;
                case '>': output += "&gt;"; break;
                case '"': output += "&quot;"; break;
                case '\'': output += "&#39;"; break;
                default: output.push_back(value); break;
                }
            }

            /// <summary>转义一段字节。</summary>
            /// <param name="data">起始位置。</param>
            /// <param name="length">字节数。</param>
            /// <returns>转义后的字符串。</returns>
            static std::string EscapeText(const char* data, std::size_t length)
            {
                std::string output;
                output.reserve(length);
                for (std::size_t i = 0; i < length; ++i)
                {
                    AppendEscaped(output, data[i]);
                }
                return output;
            }

            /// <summary>转义 std::string。</summary>
            /// <param name="text">源文本。</param>
            /// <returns>转义后的字符串。</returns>
            static std::string EscapeText(const std::string& text)
            {
                return EscapeText(text.data(), text.size());
            }

            /// <summary>是否为行内空白（CommonMark 的 Unicode 空白按 ASCII 近似）。</summary>
            /// <param name="value">字符。</param>
            /// <returns>空格 / 制表 / 换行 / 回车 / 换页 / 垂直制表时为 true。</returns>
            static bool IsInlineWhitespace(char value)
            {
                return value == ' ' || value == '\t' || value == '\n'
                    || value == '\r' || value == '\f' || value == '\v';
            }

            /// <summary>是否为 CommonMark 定义的 ASCII 标点。</summary>
            /// <param name="value">字符。</param>
            /// <returns>属于 <c>!"#$%&amp;'()*+,-./:;&lt;=&gt;?@[\]^_`{|}~</c> 时为 true。</returns>
            static bool IsAsciiPunctuation(char value)
            {
                switch (value)
                {
                case '!': case '"': case '#': case '$': case '%': case '&':
                case '\'': case '(': case ')': case '*': case '+': case ',':
                case '-': case '.': case '/': case ':': case ';': case '<':
                case '=': case '>': case '?': case '@': case '[': case '\\':
                case ']': case '^': case '_': case '`': case '{': case '|':
                case '}': case '~':
                    return true;
                default:
                    return false;
                }
            }

            /// <summary>是否 ASCII 数字。</summary>
            /// <param name="value">字符。</param>
            /// <returns>属于 '0'..'9' 时为 true。</returns>
            static bool IsAsciiDigit(char value)
            {
                return value >= '0' && value <= '9';
            }

            /// <summary>是否 ASCII 字母。</summary>
            /// <param name="value">字符。</param>
            /// <returns>属于 A-Z / a-z 时为 true。</returns>
            static bool IsAsciiAlpha(char value)
            {
                return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z');
            }

            /// <summary>是否 ASCII 字母或数字。</summary>
            /// <param name="value">字符。</param>
            /// <returns>字母或数字时为 true。</returns>
            static bool IsAsciiAlphaNumeric(char value)
            {
                return IsAsciiAlpha(value) || IsAsciiDigit(value);
            }

            /// <summary>去除行首空格 / 制表符。</summary>
            /// <param name="text">源行。</param>
            /// <returns>去掉缩进后的副本。</returns>
            static std::string TrimLeft(const std::string& text)
            {
                std::size_t begin = 0;
                while (begin < text.size() && (text[begin] == ' ' || text[begin] == '\t'))
                {
                    ++begin;
                }
                return text.substr(begin);
            }

            /// <summary>去除行尾空格 / 制表符。</summary>
            /// <param name="text">源行。</param>
            /// <returns>去掉行尾空白的副本。</returns>
            static std::string TrimRight(const std::string& text)
            {
                std::size_t length = text.size();
                while (length > 0 && (text[length - 1] == ' ' || text[length - 1] == '\t'))
                {
                    --length;
                }
                return text.substr(0, length);
            }

            /// <summary>是否空行（只含空格 / 制表符）。</summary>
            /// <param name="text">一行文本。</param>
            /// <returns>无可见字符时为 true。</returns>
            static bool IsBlankLine(const std::string& text)
            {
                for (char value : text)
                {
                    if (value != ' ' && value != '\t')
                    {
                        return false;
                    }
                }
                return true;
            }

            /// <summary>行首空格数量。</summary>
            /// <param name="text">一行文本。</param>
            /// <returns>连续半角空格的数量（Tab 不计入，见文件头的未支持列表）。</returns>
            static std::size_t LeadingSpaces(const std::string& text)
            {
                std::size_t count = 0;
                while (count < text.size() && text[count] == ' ')
                {
                    ++count;
                }
                return count;
            }

            /// <summary>取第一个空白分隔的词。</summary>
            /// <param name="text">源文本。</param>
            /// <returns>第一个词。</returns>
            static std::string FirstWord(const std::string& text)
            {
                std::size_t end = 0;
                while (end < text.size() && !IsInlineWhitespace(text[end]))
                {
                    ++end;
                }
                return text.substr(0, end);
            }

            /// <summary>把多个块用 '\n' 连接成一个字符串。</summary>
            /// <param name="blocks">块列表。</param>
            /// <returns>连接结果。</returns>
            static std::string JoinBlocks(const std::vector<std::string>& blocks)
            {
                std::string joined;
                for (std::size_t i = 0; i < blocks.size(); ++i)
                {
                    if (i != 0)
                    {
                        joined.push_back('\n');
                    }
                    joined += blocks[i];
                }
                return joined;
            }

            /// <summary>按行切分输入，并把 CRLF / CR 统一成 LF。</summary>
            /// <param name="markdown">输入视图。</param>
            /// <returns>行列表（不含换行符）。</returns>
            /// <remarks>
            /// 统一换行是块解析的前提：标题下划线、围栏闭合都按"行"判断，
            /// 残留的 '\r' 会让 "---\r" 匹配失败。末尾换行不产生额外空行，
            /// 因为空行在块解析中本来就会被跳过。
            /// </remarks>
            static std::vector<std::string> SplitLines(StringView markdown)
            {
                std::vector<std::string> lines;
                std::string current;
                const char* data = markdown.Data();
                const std::size_t length = markdown.Length();
                for (std::size_t i = 0; i < length; ++i)
                {
                    const char value = data[i];
                    if (value == '\r')
                    {
                        if (i + 1 < length && data[i + 1] == '\n')
                        {
                            ++i;
                        }
                        lines.push_back(current);
                        current.clear();
                    }
                    else if (value == '\n')
                    {
                        lines.push_back(current);
                        current.clear();
                    }
                    else
                    {
                        current.push_back(value);
                    }
                }
                if (!current.empty())
                {
                    lines.push_back(current);
                }
                return lines;
            }

            // ----------------------------------------------------------------
            //  块级语法识别
            // ----------------------------------------------------------------

            /// <summary>解析 ATX 标题（# 到 ######）。</summary>
            /// <param name="line">一行文本。</param>
            /// <param name="level">输出标题级别 1..6。</param>
            /// <param name="content">输出标题内容（已去掉闭合 # 序列）。</param>
            /// <returns>匹配时为 true。</returns>
            /// <remarks>
            /// CommonMark 要求 # 后必须是空白或行尾；闭合 # 序列只有在前面
            /// 是空白（或整行都是 #）时才被剥离，"C#" 不会被误剥。
            /// </remarks>
            static bool TryParseAtxHeading(const std::string& line, int& level, std::string& content)
            {
                std::size_t cursor = 0;
                while (cursor < line.size() && line[cursor] == ' ' && cursor < 4)
                {
                    ++cursor;
                }
                if (cursor > 3 || cursor >= line.size() || line[cursor] != '#')
                {
                    return false;
                }
                std::size_t hashes = 0;
                while (cursor + hashes < line.size() && line[cursor + hashes] == '#')
                {
                    ++hashes;
                }
                if (hashes > 6)
                {
                    return false;
                }
                std::size_t after = cursor + hashes;
                if (after < line.size() && line[after] != ' ' && line[after] != '\t')
                {
                    return false;
                }
                while (after < line.size() && (line[after] == ' ' || line[after] == '\t'))
                {
                    ++after;
                }
                std::string text = TrimRight(line.substr(after));

                std::size_t cut = text.size();
                while (cut > 0 && text[cut - 1] == '#')
                {
                    --cut;
                }
                if (cut < text.size() && (cut == 0 || text[cut - 1] == ' ' || text[cut - 1] == '\t'))
                {
                    text = TrimRight(text.substr(0, cut));
                }
                level = static_cast<int>(hashes);
                content = text;
                return true;
            }

            /// <summary>解析 Setext 标题下划线（=== 或 ---）。</summary>
            /// <param name="line">一行文本。</param>
            /// <param name="level">输出标题级别：1 或 2。</param>
            /// <returns>匹配时为 true。</returns>
            /// <remarks>
            /// 只能在"已有段落"时调用：单独一行 --- 是水平线，不是标题。
            /// </remarks>
            static bool TryParseSetext(const std::string& line, int& level)
            {
                std::size_t cursor = 0;
                while (cursor < line.size() && line[cursor] == ' ' && cursor < 4)
                {
                    ++cursor;
                }
                if (cursor > 3 || cursor >= line.size())
                {
                    return false;
                }
                const char marker = line[cursor];
                if (marker != '=' && marker != '-')
                {
                    return false;
                }
                std::size_t count = 0;
                while (cursor + count < line.size() && line[cursor + count] == marker)
                {
                    ++count;
                }
                for (std::size_t i = cursor + count; i < line.size(); ++i)
                {
                    if (line[i] != ' ' && line[i] != '\t')
                    {
                        return false;
                    }
                }
                level = (marker == '=') ? 1 : 2;
                return true;
            }

            /// <summary>是否为水平线（--- / *** / ___，允许空格分隔）。</summary>
            /// <param name="line">一行文本。</param>
            /// <returns>匹配时为 true。</returns>
            /// <remarks>
            /// 要求至少 3 个同一标记字符，且行内不能出现其他非空白字符，
            /// 因此 "* * *" 是水平线，而 "* item" 不是。
            /// </remarks>
            static bool IsThematicBreak(const std::string& line)
            {
                std::size_t cursor = 0;
                while (cursor < line.size() && line[cursor] == ' ' && cursor < 4)
                {
                    ++cursor;
                }
                if (cursor > 3 || cursor >= line.size())
                {
                    return false;
                }
                const char marker = line[cursor];
                if (marker != '-' && marker != '*' && marker != '_')
                {
                    return false;
                }
                std::size_t count = 0;
                for (std::size_t i = cursor; i < line.size(); ++i)
                {
                    if (line[i] == marker)
                    {
                        ++count;
                    }
                    else if (line[i] != ' ' && line[i] != '\t')
                    {
                        return false;
                    }
                }
                return count >= 3;
            }

            /// <summary>解析围栏代码块起始行。</summary>
            /// <param name="line">一行文本。</param>
            /// <param name="fence">输出围栏信息。</param>
            /// <returns>匹配时为 true。</returns>
            /// <remarks>
            /// 反引号围栏的 info string 不允许再出现反引号（CommonMark 规定），
            /// 否则 "```a`b" 会被误判为围栏；~~~ 无此限制。
            /// </remarks>
            static bool TryParseFenceStart(const std::string& line, FenceInfo& fence)
            {
                std::size_t cursor = 0;
                while (cursor < line.size() && line[cursor] == ' ' && cursor < 4)
                {
                    ++cursor;
                }
                if (cursor > 3 || cursor >= line.size())
                {
                    return false;
                }
                const char marker = line[cursor];
                if (marker != '`' && marker != '~')
                {
                    return false;
                }
                std::size_t length = 0;
                while (cursor + length < line.size() && line[cursor + length] == marker)
                {
                    ++length;
                }
                if (length < 3)
                {
                    return false;
                }
                std::string info = line.substr(cursor + length);
                if (marker == '`' && info.find('`') != std::string::npos)
                {
                    return false;
                }
                std::size_t begin = 0;
                while (begin < info.size() && (info[begin] == ' ' || info[begin] == '\t'))
                {
                    ++begin;
                }
                std::size_t end = info.size();
                while (end > begin && (info[end - 1] == ' ' || info[end - 1] == '\t'))
                {
                    --end;
                }
                fence.Marker = marker;
                fence.Length = length;
                fence.Indent = cursor;
                fence.Info = info.substr(begin, end - begin);
                return true;
            }

            /// <summary>是否为指定围栏的闭合行。</summary>
            /// <param name="line">一行文本。</param>
            /// <param name="marker">围栏字符。</param>
            /// <param name="minimumLength">起始围栏长度。</param>
            /// <returns>闭合行只能由同种字符（长度不小于起始）和空白组成。</returns>
            static bool IsFenceClose(const std::string& line, char marker, std::size_t minimumLength)
            {
                std::size_t cursor = 0;
                while (cursor < line.size() && line[cursor] == ' ' && cursor < 4)
                {
                    ++cursor;
                }
                if (cursor > 3)
                {
                    return false;
                }
                std::size_t length = 0;
                while (cursor + length < line.size() && line[cursor + length] == marker)
                {
                    ++length;
                }
                if (length < minimumLength)
                {
                    return false;
                }
                for (std::size_t i = cursor + length; i < line.size(); ++i)
                {
                    if (line[i] != ' ' && line[i] != '\t')
                    {
                        return false;
                    }
                }
                return true;
            }

            /// <summary>解析列表项标记。</summary>
            /// <param name="line">一行文本。</param>
            /// <param name="marker">输出标记信息。</param>
            /// <returns>匹配时为 true。</returns>
            /// <remarks>
            /// 只接受 0..3 空格缩进的标记（更深的缩进属于上一层的续行）。
            /// 标记后必须是空白或行尾；有序列表编号最多 9 位，超出按普通
            /// 段落处理，避免溢出。内容缩进遵循 CommonMark：标记后 1..4 个
            /// 空格算内容缩进，5 个以上只吃掉 1 个（其余属于代码块缩进）。
            /// </remarks>
            static bool TryParseListMarker(const std::string& line, ListMarker& marker)
            {
                std::size_t indent = 0;
                while (indent < line.size() && line[indent] == ' ')
                {
                    ++indent;
                }
                if (indent > 3 || indent >= line.size())
                {
                    return false;
                }
                marker.Indent = indent;
                marker.Ordered = false;
                marker.Start = 1;
                marker.Bullet = 0;
                marker.Delimiter = 0;
                std::size_t cursor = indent;
                const char first = line[cursor];
                if (first == '-' || first == '+' || first == '*')
                {
                    marker.Bullet = first;
                    ++cursor;
                }
                else if (IsAsciiDigit(first))
                {
                    int value = 0;
                    std::size_t digits = 0;
                    while (cursor < line.size() && IsAsciiDigit(line[cursor]))
                    {
                        if (digits >= 9)
                        {
                            return false;
                        }
                        value = value * 10 + (line[cursor] - '0');
                        ++digits;
                        ++cursor;
                    }
                    if (cursor >= line.size() || (line[cursor] != '.' && line[cursor] != ')'))
                    {
                        return false;
                    }
                    marker.Ordered = true;
                    marker.Start = value;
                    marker.Delimiter = line[cursor];
                    ++cursor;
                }
                else
                {
                    return false;
                }

                if (cursor < line.size() && line[cursor] != ' ' && line[cursor] != '\t')
                {
                    return false;
                }
                std::size_t spaces = 0;
                std::size_t content = cursor;
                while (content < line.size() && (line[content] == ' ' || line[content] == '\t'))
                {
                    ++content;
                    ++spaces;
                }
                if (content >= line.size())
                {
                    marker.ContentOffset = content;
                }
                else if (spaces <= 4)
                {
                    marker.ContentOffset = content;
                }
                else
                {
                    marker.ContentOffset = cursor + 1;
                }
                return true;
            }

            /// <summary>是否看起来像块级 HTML 起始行。</summary>
            /// <param name="line">一行文本。</param>
            /// <returns>以 &lt; 开始且形态像标签 / 注释 / 声明时为 true。</returns>
            /// <remarks>
            /// 只用于 AllowRawHtml=true 时的透传判定。特意排除
            /// &lt;scheme:...&gt; 形式，否则 "&lt;http://a&gt;" 独占一行时会被
            /// 误当成 HTML 块，而 CommonMark 把它当自动链接段落。
            /// 真正的标签合法性不做完整校验：本开关只应在可信输入上打开。
            /// </remarks>
            static bool LooksLikeHtmlBlock(const std::string& line)
            {
                std::size_t cursor = 0;
                while (cursor < line.size() && line[cursor] == ' ' && cursor < 4)
                {
                    ++cursor;
                }
                if (cursor > 3 || cursor + 1 >= line.size() || line[cursor] != '<')
                {
                    return false;
                }
                const char next = line[cursor + 1];
                if (next == '!' || next == '?')
                {
                    return true;
                }
                if (next == '/')
                {
                    return cursor + 2 < line.size() && IsAsciiAlpha(line[cursor + 2]);
                }
                if (!IsAsciiAlpha(next))
                {
                    return false;
                }
                std::size_t scan = cursor + 1;
                while (scan < line.size() && (IsAsciiAlphaNumeric(line[scan]) || line[scan] == '-'))
                {
                    ++scan;
                }
                return scan >= line.size() || line[scan] != ':';
            }

            /// <summary>当前行是否会中断段落（块级起始行）。</summary>
            /// <param name="line">一行文本。</param>
            /// <param name="options">渲染开关。</param>
            /// <returns>会开始新块时为 true。</returns>
            /// <remarks>
            /// Setext 下划线故意不算"中断"：段落扫描时先检查它并转成标题，
            /// 若这里返回 true，"Title\n-----" 会被拆成段落 + 水平线。
            /// </remarks>
            static bool IsBlockStartLine(const std::string& line, const MarkdownRenderer::Options& options)
            {
                if (IsBlankLine(line))
                {
                    return true;
                }
                int level = 0;
                std::string content;
                if (TryParseAtxHeading(line, level, content))
                {
                    return true;
                }
                FenceInfo fence;
                if (TryParseFenceStart(line, fence))
                {
                    return true;
                }
                if (IsThematicBreak(line))
                {
                    return true;
                }
                std::size_t cursor = 0;
                while (cursor < line.size() && line[cursor] == ' ')
                {
                    ++cursor;
                }
                if (cursor <= 3 && cursor < line.size() && line[cursor] == '>')
                {
                    return true;
                }
                ListMarker marker;
                if (TryParseListMarker(line, marker))
                {
                    return true;
                }
                if (LeadingSpaces(line) >= 4)
                {
                    return true;
                }
                return options.AllowRawHtml && LooksLikeHtmlBlock(line);
            }

            // ----------------------------------------------------------------
            //  行内语法（单趟扫描 + 分隔符栈）
            // ----------------------------------------------------------------

            /// <summary>解析行内代码 span（反引号）。</summary>
            /// <param name="text">行内源文本。</param>
            /// <param name="start">起始反引号下标。</param>
            /// <param name="content">输出代码内容（换行已换成空格、已按规范去掉一对边界空格）。</param>
            /// <param name="endIndex">输出结束下标（闭合反引号之后）。</param>
            /// <returns>找到同长度闭合运行时为 true。</returns>
            /// <remarks>
            /// CommonMark 要求闭合运行长度与开启完全相同：`` `a`` 里的两个
            /// 反引号不能闭合单个反引号。因此这里先数开启长度，再按"整段运行"
            /// 跳过不匹配的反引号。
            /// </remarks>
            static bool ParseCodeSpan(const std::string& text, std::size_t start,
                                      std::string& content, std::size_t& endIndex)
            {
                if (start >= text.size() || text[start] != '`')
                {
                    return false;
                }
                std::size_t openRun = 1;
                while (start + openRun < text.size() && text[start + openRun] == '`')
                {
                    ++openRun;
                }
                std::size_t cursor = start + openRun;
                std::size_t closeAt = std::string::npos;
                while (cursor < text.size())
                {
                    if (text[cursor] == '`')
                    {
                        std::size_t closeRun = 1;
                        while (cursor + closeRun < text.size() && text[cursor + closeRun] == '`')
                        {
                            ++closeRun;
                        }
                        if (closeRun == openRun)
                        {
                            closeAt = cursor;
                            break;
                        }
                        cursor += closeRun;
                    }
                    else
                    {
                        ++cursor;
                    }
                }
                if (closeAt == std::string::npos)
                {
                    return false;
                }
                content = text.substr(start + openRun, closeAt - start - openRun);
                for (char& value : content)
                {
                    if (value == '\n')
                    {
                        value = ' ';
                    }
                }
                if (content.size() >= 2 && content.front() == ' ' && content.back() == ' ')
                {
                    bool allSpaces = true;
                    for (char value : content)
                    {
                        if (value != ' ')
                        {
                            allSpaces = false;
                            break;
                        }
                    }
                    if (!allSpaces)
                    {
                        content.erase(content.begin());
                        content.pop_back();
                    }
                }
                endIndex = closeAt + openRun;
                return true;
            }

            /// <summary>解析链接 / 图片的目标部分：(url "title")。</summary>
            /// <param name="text">行内源文本。</param>
            /// <param name="cursor">输入输出游标，进入时指向 '(' 之后。</param>
            /// <param name="destination">输出 URL。</param>
            /// <param name="title">输出标题。</param>
            /// <param name="hasTitle">输出是否存在标题。</param>
            /// <returns>语法完整时 true，且游标停在 ')' 之后。</returns>
            /// <remarks>
            /// 支持 &lt;url&gt; 形式、反斜杠转义、括号成对嵌套（URL 里可以有
            /// 括号）；标题支持 "..." / '...' / (...) 三种引法。
            /// </remarks>
            static bool ParseDestination(const std::string& text, std::size_t& cursor,
                                         std::string& destination, std::string& title, bool& hasTitle)
            {
                destination.clear();
                title.clear();
                hasTitle = false;
                while (cursor < text.size() && IsInlineWhitespace(text[cursor]))
                {
                    ++cursor;
                }
                if (cursor >= text.size())
                {
                    return false;
                }
                if (text[cursor] == '<')
                {
                    ++cursor;
                    while (cursor < text.size() && text[cursor] != '>')
                    {
                        if (text[cursor] == '\n' || text[cursor] == '<')
                        {
                            return false;
                        }
                        if (text[cursor] == '\\' && cursor + 1 < text.size())
                        {
                            destination.push_back(text[cursor + 1]);
                            cursor += 2;
                        }
                        else
                        {
                            destination.push_back(text[cursor]);
                            ++cursor;
                        }
                    }
                    if (cursor >= text.size())
                    {
                        return false;
                    }
                    ++cursor;
                }
                else
                {
                    int depth = 0;
                    while (cursor < text.size())
                    {
                        const char value = text[cursor];
                        if (value == '\\' && cursor + 1 < text.size())
                        {
                            destination.push_back(text[cursor + 1]);
                            cursor += 2;
                            continue;
                        }
                        if (value == '(')
                        {
                            ++depth;
                            destination.push_back(value);
                            ++cursor;
                            continue;
                        }
                        if (value == ')')
                        {
                            if (depth == 0)
                            {
                                break;
                            }
                            --depth;
                            destination.push_back(value);
                            ++cursor;
                            continue;
                        }
                        if (IsInlineWhitespace(value))
                        {
                            break;
                        }
                        if (value == '<')
                        {
                            return false;
                        }
                        destination.push_back(value);
                        ++cursor;
                    }
                    if (depth != 0)
                    {
                        return false;
                    }
                }

                const std::size_t beforeWhitespace = cursor;
                while (cursor < text.size() && IsInlineWhitespace(text[cursor]))
                {
                    ++cursor;
                }
                if (cursor > beforeWhitespace && cursor < text.size()
                    && (text[cursor] == '"' || text[cursor] == '\'' || text[cursor] == '('))
                {
                    const char opener = text[cursor];
                    const char closer = (opener == '(') ? ')' : opener;
                    ++cursor;
                    std::string collected;
                    while (cursor < text.size() && text[cursor] != closer)
                    {
                        if (text[cursor] == '\\' && cursor + 1 < text.size())
                        {
                            collected.push_back(text[cursor + 1]);
                            cursor += 2;
                        }
                        else
                        {
                            collected.push_back(text[cursor]);
                            ++cursor;
                        }
                    }
                    if (cursor >= text.size())
                    {
                        return false;
                    }
                    ++cursor;
                    title = collected;
                    hasTitle = true;
                }
                while (cursor < text.size() && IsInlineWhitespace(text[cursor]))
                {
                    ++cursor;
                }
                if (cursor >= text.size() || text[cursor] != ')')
                {
                    return false;
                }
                ++cursor;
                return true;
            }

            /// <summary>解析链接或图片的完整结构。</summary>
            /// <param name="text">行内源文本。</param>
            /// <param name="start">起始下标，指向 '[' 或 '![' 的 '!'。</param>
            /// <param name="isImage">输出是否为图片。</param>
            /// <param name="label">输出方括号内的标签原文。</param>
            /// <param name="destination">输出 URL。</param>
            /// <param name="title">输出标题。</param>
            /// <param name="hasTitle">输出是否存在标题。</param>
            /// <param name="endIndex">输出结束下标（')' 之后）。</param>
            /// <returns>结构完整时为 true。</returns>
            /// <remarks>
            /// 方括号按深度配对，跳过转义与行内代码，因此 [a [b] c](url) 的
            /// 标签是 "a [b] c"；不匹配时调用方按普通 '[' 文本处理。
            /// 本实现只支持行内链接，引用式链接未实现（见文件头）。
            /// </remarks>
            static bool ParseLinkAt(const std::string& text, std::size_t start, bool& isImage,
                                    std::string& label, std::string& destination,
                                    std::string& title, bool& hasTitle, std::size_t& endIndex)
            {
                isImage = false;
                std::size_t open = start;
                if (start >= text.size())
                {
                    return false;
                }
                if (text[start] == '!')
                {
                    if (start + 1 >= text.size() || text[start + 1] != '[')
                    {
                        return false;
                    }
                    isImage = true;
                    open = start + 1;
                }
                else if (text[start] != '[')
                {
                    return false;
                }

                std::size_t cursor = open + 1;
                int depth = 1;
                while (cursor < text.size())
                {
                    const char value = text[cursor];
                    if (value == '\\' && cursor + 1 < text.size())
                    {
                        cursor += 2;
                        continue;
                    }
                    if (value == '`')
                    {
                        std::string ignored;
                        std::size_t afterCode = 0;
                        if (ParseCodeSpan(text, cursor, ignored, afterCode))
                        {
                            cursor = afterCode;
                        }
                        else
                        {
                            std::size_t run = 1;
                            while (cursor + run < text.size() && text[cursor + run] == '`')
                            {
                                ++run;
                            }
                            cursor += run;
                        }
                        continue;
                    }
                    if (value == '[')
                    {
                        ++depth;
                        ++cursor;
                        continue;
                    }
                    if (value == ']')
                    {
                        --depth;
                        if (depth == 0)
                        {
                            break;
                        }
                        ++cursor;
                        continue;
                    }
                    ++cursor;
                }
                if (cursor >= text.size())
                {
                    return false;
                }
                const std::size_t close = cursor;
                if (close + 1 >= text.size() || text[close + 1] != '(')
                {
                    return false;
                }
                std::size_t parseAt = close + 2;
                if (!ParseDestination(text, parseAt, destination, title, hasTitle))
                {
                    return false;
                }
                label = text.substr(open + 1, close - open - 1);
                endIndex = parseAt;
                return true;
            }

            /// <summary>URI 自动链接的 scheme 判定。</summary>
            /// <param name="value">&lt;...&gt; 内的文本。</param>
            /// <returns>形如 scheme:... 时为 true（scheme 2..32 字符）。</returns>
            static bool IsUriAutolink(const std::string& value)
            {
                std::size_t i = 0;
                if (i >= value.size() || !IsAsciiAlpha(value[i]))
                {
                    return false;
                }
                ++i;
                while (i < value.size()
                       && (IsAsciiAlphaNumeric(value[i]) || value[i] == '+' || value[i] == '.'
                           || value[i] == '-'))
                {
                    ++i;
                }
                if (i < 2 || i >= value.size() || value[i] != ':')
                {
                    return false;
                }
                return true;
            }

            /// <summary>电子邮件自动链接判定（简化：单个 @、域名含点）。</summary>
            /// <param name="value">&lt;...&gt; 内的文本。</param>
            /// <returns>形如 local@domain.tld 时为 true。</returns>
            static bool IsEmailAutolink(const std::string& value)
            {
                const std::size_t at = value.find('@');
                if (at == std::string::npos || at == 0 || at + 1 >= value.size())
                {
                    return false;
                }
                if (value.find('@', at + 1) != std::string::npos)
                {
                    return false;
                }
                return value.find('.', at + 1) != std::string::npos;
            }

            /// <summary>解析 &lt;...&gt; 自动链接。</summary>
            /// <param name="text">行内源文本。</param>
            /// <param name="start">起始 '&lt;' 下标。</param>
            /// <param name="endIndex">输出结束下标（'&gt;' 之后）。</param>
            /// <param name="href">输出 href 值（邮件带 mailto:）。</param>
            /// <param name="label">输出可见文本。</param>
            /// <returns>是 URI / 邮件自动链接时为 true。</returns>
            static bool ParseAutolink(const std::string& text, std::size_t start,
                                      std::size_t& endIndex, std::string& href, std::string& label)
            {
                if (start >= text.size() || text[start] != '<')
                {
                    return false;
                }
                std::size_t cursor = start + 1;
                while (cursor < text.size() && text[cursor] != '>')
                {
                    const char value = text[cursor];
                    if (value == '<' || IsInlineWhitespace(value))
                    {
                        return false;
                    }
                    ++cursor;
                }
                if (cursor >= text.size())
                {
                    return false;
                }
                const std::string inner = text.substr(start + 1, cursor - start - 1);
                if (inner.empty())
                {
                    return false;
                }
                if (IsUriAutolink(inner))
                {
                    href = inner;
                    label = inner;
                    endIndex = cursor + 1;
                    return true;
                }
                if (IsEmailAutolink(inner))
                {
                    href = "mailto:" + inner;
                    label = inner;
                    endIndex = cursor + 1;
                    return true;
                }
                return false;
            }

            /// <summary>把行内 Markdown 压成纯文本（用于图片 alt）。</summary>
            /// <param name="text">标签原文。</param>
            /// <returns>去掉强调 / 代码定界符、链接目标后的文本。</returns>
            /// <remarks>
            /// alt 是属性值，不能包含标签；这里只保留可见文字，最后统一由
            /// EscapeText 转义。图片嵌套图片时递归取内层 alt。
            /// </remarks>
            static std::string StripInlineMarkup(const std::string& text)
            {
                std::string output;
                std::size_t i = 0;
                while (i < text.size())
                {
                    const char value = text[i];
                    if (value == '\\' && i + 1 < text.size())
                    {
                        output.push_back(text[i + 1]);
                        i += 2;
                        continue;
                    }
                    if (value == '`')
                    {
                        std::string content;
                        std::size_t endIndex = 0;
                        if (ParseCodeSpan(text, i, content, endIndex))
                        {
                            output += content;
                            i = endIndex;
                            continue;
                        }
                        ++i;
                        continue;
                    }
                    if ((value == '!' && i + 1 < text.size() && text[i + 1] == '[') || value == '[')
                    {
                        bool isImage = false;
                        std::string label;
                        std::string destination;
                        std::string title;
                        bool hasTitle = false;
                        std::size_t endIndex = 0;
                        if (ParseLinkAt(text, i, isImage, label, destination, title, hasTitle, endIndex))
                        {
                            output += StripInlineMarkup(label);
                            i = endIndex;
                            continue;
                        }
                        output.push_back(value);
                        ++i;
                        continue;
                    }
                    if (value == '*' || value == '_')
                    {
                        ++i;
                        continue;
                    }
                    if (value == '<')
                    {
                        std::size_t endIndex = 0;
                        std::string href;
                        std::string label;
                        if (ParseAutolink(text, i, endIndex, href, label))
                        {
                            output += label;
                            i = endIndex;
                            continue;
                        }
                    }
                    if (value == '\n')
                    {
                        output.push_back(' ');
                        ++i;
                        continue;
                    }
                    output.push_back(value);
                    ++i;
                }
                return output;
            }

            /// <summary>一条引用式链接定义（CommonMark link reference definition）。</summary>
            struct LinkDefinition final
            {
                /// <summary>目标地址。</summary>
                std::string Destination;
                /// <summary>标题（可选）。</summary>
                std::string Title;
                /// <summary>是否带有标题。</summary>
                bool HasTitle = false;
            };

            /// <summary>引用式链接定义表：规范化标签 → 定义。</summary>
            using LinkDefinitionMap = std::map<std::string, LinkDefinition>;

            /// <summary>单条脚注定义：内容行（已摘掉 <c>[^label]:</c> 前缀与缩进）。</summary>
            struct FootnoteDefinition final
            {
                /// <summary>内容行（可多段：缩进延续行 + 中间空行）。</summary>
                std::vector<std::string> Lines;
            };

            /// <summary>脚注定义表：标签原文 → 定义（标签**区分大小写**，见下）。</summary>
            using FootnoteDefinitionMap = std::map<std::string, FootnoteDefinition>;

            /// <summary>
            /// 脚注注册表：定义表（预扫描收集）+ 引用顺序（行内渲染期填充）。
            /// </summary>
            /// <remarks>
            /// 编号 = 首次引用顺序（1 起），与 Pandoc 一致；只渲染**被引用过**
            /// 的定义，未被引用的定义静默丢弃。标签匹配是原文精确比较——
            /// 链接标签的"小写 + 空白折叠"规范化是 CommonMark 给链接的规则，
            /// 脚注扩展（Pandoc / PHP-Markdown-Extra）没有规定，保持原样最不
            /// 意外。整个注册表随一次 RenderDocument 调用生灭，不跨调用持有。
            /// </remarks>
            struct FootnoteRegistry final
            {
                /// <summary>定义表（预扫描收集）。</summary>
                FootnoteDefinitionMap Definitions;
                /// <summary>被引用过的标签，按首次引用顺序。</summary>
                std::vector<std::string> Order;
                /// <summary>标签 → 1 起编号。</summary>
                std::map<std::string, std::size_t> Numbers;

                /// <summary>取标签的编号；首次出现时分配下一个编号。</summary>
                /// <param name="label">脚注标签原文。</param>
                /// <returns>1 起的编号。</returns>
                std::size_t NumberFor(const std::string& label)
                {
                    const auto found = Numbers.find(label);
                    if (found != Numbers.end())
                    {
                        return found->second;
                    }
                    const std::size_t number = Order.size() + 1;
                    Order.push_back(label);
                    Numbers.emplace(label, number);
                    return number;
                }
            };

            /// <summary>
            /// 解析一行是否为脚注定义起始：<c>^ {0,3}[^label]:</c>。
            /// </summary>
            /// <param name="line">输入行。</param>
            /// <param name="label">输出标签（[ ] 之间的原文）。</param>
            /// <param name="rest">输出 ":" 之后的行内剩余文本。</param>
            /// <returns>是脚注定义返回 true。</returns>
            /// <remarks>
            /// 与链接定义 <c>[label]:</c> 的区别只在 <c>^</c> 前缀；缩进上限
            /// 3 空格与 CommonMark 块级结构一致。代码围栏内的同名行不算
            /// （调用方负责围栏状态）。
            /// </remarks>
            [[nodiscard]] static bool TryParseFootnoteDefinitionLine(
                const std::string& line, std::string& label, std::string& rest)
            {
                std::size_t indent = 0;
                while (indent < line.size() && line[indent] == ' ')
                {
                    ++indent;
                }
                if (indent > 3 || indent + 2 > line.size() ||
                    line.compare(indent, 2, "[^") != 0)
                {
                    return false;
                }
                const std::size_t close = line.find(']', indent + 2);
                if (close == std::string::npos || close == indent + 2)
                {
                    return false;
                }
                if (close + 1 >= line.size() || line[close + 1] != ':')
                {
                    return false;
                }
                label = line.substr(indent + 2, close - indent - 2);
                rest = line.substr(close + 2);
                return true;
            }

            /// <summary>
            /// 预扫描脚注定义：收集定义内容并产出**摘除了定义块**的正文行流。
            /// </summary>
            /// <param name="lines">全部输入行。</param>
            /// <param name="bodyLines">输出：摘除脚注定义块后的正文行流。</param>
            /// <param name="footnotes">定义写入的注册表。</param>
            /// <remarks>
            /// 定义块 = 定义行 + 后续"缩进 ≥4 空格或空白"的延续行（Pandoc
            /// 的延续规则）；遇到首个非空白且缩进不足的行即结束。延续行统一
            /// 剥掉 4 空格基准缩进，使多段内容走普通块渲染。围栏内的
            /// <c>[^x]:</c> 不算定义（与 CollectLinkDefinitions 同一围栏状态机）。
            /// </remarks>
            static void CollectFootnoteDefinitions(const std::vector<std::string>& lines,
                                                   std::vector<std::string>& bodyLines,
                                                   FootnoteRegistry& footnotes)
            {
                bool inFence = false;
                FenceInfo fence;
                std::size_t index = 0;
                while (index < lines.size())
                {
                    const std::string& line = lines[index];
                    if (inFence)
                    {
                        bodyLines.push_back(line);
                        if (IsFenceClose(line, fence.Marker, fence.Length))
                        {
                            inFence = false;
                        }
                        ++index;
                        continue;
                    }

                    std::string label;
                    std::string rest;
                    if (TryParseFootnoteDefinitionLine(line, label, rest))
                    {
                        FootnoteDefinition definition;
                        if (!rest.empty())
                        {
                            definition.Lines.push_back(rest);
                        }
                        ++index;
                        // 延续行：缩进 ≥4 的非空行，或空行（连续空行保留，
                        // 段落边界靠"空行后紧跟非缩进行"结束）。
                        std::size_t pendingBlanks = 0;
                        while (index < lines.size())
                        {
                            const std::string& candidate = lines[index];
                            if (IsBlankLine(candidate))
                            {
                                ++pendingBlanks;
                                ++index;
                                continue;
                            }
                            std::size_t spaces = 0;
                            while (spaces < candidate.size() && candidate[spaces] == ' ')
                            {
                                ++spaces;
                            }
                            if (spaces < 4)
                            {
                                break;  // 非缩进行 = 定义块结束（该行回到正文流）
                            }
                            if (!definition.Lines.empty())
                            {
                                for (std::size_t blank = 0; blank < pendingBlanks; ++blank)
                                {
                                    definition.Lines.push_back(std::string());
                                }
                            }
                            pendingBlanks = 0;
                            definition.Lines.push_back(candidate.substr(4));
                            ++index;
                        }
                        // 尾部悬空空行不属于定义（回到正文流）
                        index -= pendingBlanks;
                        // 定义块整体从正文流摘除（不 push_back 任何行）；
                        // 首个定义生效（重复标签取先出现者，与链接一致）
                        footnotes.Definitions.emplace(std::move(label), std::move(definition));
                        continue;
                    }

                    bodyLines.push_back(line);
                    FenceInfo opened;
                    if (TryParseFenceStart(line, opened))
                    {
                        inFence = true;
                        fence = opened;
                    }
                    ++index;
                }
            }

            /// <summary>规范化链接标签：小写 + 空白折叠 + 去首尾（CommonMark 规则）。</summary>
            /// <param name="label">原始标签。</param>
            /// <returns>规范化后的标签。</returns>
            [[nodiscard]] static std::string NormalizeLinkLabel(const std::string& label)
            {
                std::string normalized;
                bool pendingSpace = false;
                for (const char c : label)
                {
                    if (c == ' ' || c == '\t' || c == '\n')
                    {
                        pendingSpace = !normalized.empty();
                        continue;
                    }
                    if (pendingSpace)
                    {
                        normalized.push_back(' ');
                        pendingSpace = false;
                    }
                    normalized.push_back((c >= 'A' && c <= 'Z')
                                             ? static_cast<char>(c - 'A' + 'a')
                                             : c);
                }
                return normalized;
            }

            /// <summary>
            /// 解析引用式链接定义行：` {0,3}[label]: destination ["title"]`。
            /// </summary>
            /// <param name="line">候选行。</param>
            /// <param name="label">输出规范化标签。</param>
            /// <param name="definition">输出去义（目标 + 标题）。</param>
            /// <returns>是定义行时为 true。</returns>
            /// <remarks>
            /// 标题与目标只认**同一行**内的写法（CommonMark 允许标题换行的多行
            /// 定义，此处不支持，已列入边界清单）；标签内容须非空。
            /// </remarks>
            static bool TryParseLinkDefinitionLine(const std::string& line,
                                                   std::string& label,
                                                   LinkDefinition& definition)
            {
                // 最多 3 个空格缩进（4 空格起是缩进代码块）
                std::size_t index = 0;
                while (index < 3 && index < line.size() && line[index] == ' ')
                {
                    ++index;
                }
                if (index >= line.size() || line[index] != '[')
                {
                    return false;
                }
                // 找配对的 ']'（跳过转义与代码段；标签内不允许嵌套 '['，按
                // CommonMark 定义标签是"除未配对 '[' 外的任意文本"，这里取
                // 第一个 ']' 即可）
                std::size_t cursor = index + 1;
                std::string rawLabel;
                bool escaped = false;
                while (cursor < line.size())
                {
                    const char value = line[cursor];
                    if (escaped)
                    {
                        rawLabel.push_back(value);
                        escaped = false;
                        ++cursor;
                        continue;
                    }
                    if (value == '\\' && cursor + 1 < line.size())
                    {
                        escaped = true;
                        ++cursor;
                        continue;
                    }
                    if (value == ']')
                    {
                        break;
                    }
                    rawLabel.push_back(value);
                    ++cursor;
                }
                if (cursor >= line.size() || line[cursor] != ']')
                {
                    return false;
                }
                ++cursor;
                if (cursor >= line.size() || line[cursor] != ':')
                {
                    return false;
                }
                ++cursor;
                label = NormalizeLinkLabel(rawLabel);
                if (label.empty())
                {
                    return false;
                }
                // 目标：<...> 或非空白字节串
                while (cursor < line.size() && (line[cursor] == ' ' || line[cursor] == '\t'))
                {
                    ++cursor;
                }
                if (cursor < line.size() && line[cursor] == '<')
                {
                    ++cursor;
                    while (cursor < line.size() && line[cursor] != '>' && line[cursor] != '\n')
                    {
                        if (line[cursor] == ' ' || line[cursor] == '\t')
                        {
                            return false;
                        }
                        definition.Destination.push_back(line[cursor]);
                        ++cursor;
                    }
                    if (cursor >= line.size() || line[cursor] != '>')
                    {
                        return false;
                    }
                    ++cursor;
                }
                else
                {
                    while (cursor < line.size() && line[cursor] != ' ' && line[cursor] != '\t')
                    {
                        definition.Destination.push_back(line[cursor]);
                        ++cursor;
                    }
                }
                if (definition.Destination.empty())
                {
                    return false;
                }
                // 可选标题：空白 + 引号包裹，之后只允许空白到行尾
                std::size_t probe = cursor;
                while (probe < line.size() && (line[probe] == ' ' || line[probe] == '\t'))
                {
                    ++probe;
                }
                if (probe < line.size())
                {
                    const char quote = line[probe];
                    if (quote == '"' || quote == '\'' || quote == '(')
                    {
                        const char closing = quote == '(' ? ')' : quote;
                        ++probe;
                        std::string title;
                        bool ok = false;
                        while (probe < line.size())
                        {
                            if (line[probe] == '\\'
                                && probe + 1 < line.size()
                                && (line[probe + 1] == quote || line[probe + 1] == '\\'))
                            {
                                title.push_back(line[probe + 1]);
                                probe += 2;
                                continue;
                            }
                            if (line[probe] == closing)
                            {
                                ok = true;
                                ++probe;
                                break;
                            }
                            title.push_back(line[probe]);
                            ++probe;
                        }
                        if (!ok)
                        {
                            return false;
                        }
                        while (probe < line.size() &&
                               (line[probe] == ' ' || line[probe] == '\t'))
                        {
                            ++probe;
                        }
                        if (probe != line.size())
                        {
                            return false;   // 标题后还有其他内容 → 不是定义行
                        }
                        definition.Title = title;
                        definition.HasTitle = true;
                    }
                    else
                    {
                        return false;   // 目标后既不是标题也不是行尾
                    }
                }
                return true;
            }

            /// <summary>预扫描：收集全部引用式链接定义。</summary>
            /// <param name="lines">全文档行。</param>
            /// <param name="links">输出定义表（已按规范化标签去重，首个生效）。</param>
            /// <remarks>
            /// 围栏代码块内的行跳过（fence 跟踪）；缩进 4+ 的行天然不匹配
            /// 定义行模式（缩进代码块）。CommonMark 允许定义出现在容器
            /// （引用/列表）内——这里按"任意非围栏行"近似，已列入边界清单。
            /// </remarks>
            static void CollectLinkDefinitions(const std::vector<std::string>& lines,
                                               LinkDefinitionMap& links)
            {
                bool inFence = false;
                FenceInfo fence;
                for (const std::string& line : lines)
                {
                    if (!inFence)
                    {
                        std::string label;
                        LinkDefinition definition;
                        if (TryParseLinkDefinitionLine(line, label, definition))
                        {
                            // 首个定义生效（CommonMark：重复标签取先出现者）
                            links.emplace(label, definition);
                            continue;
                        }
                        FenceInfo opened;
                        if (TryParseFenceStart(line, opened))
                        {
                            inFence = true;
                            fence = opened;
                        }
                        continue;
                    }
                    if (IsFenceClose(line, fence.Marker, fence.Length))
                    {
                        inFence = false;
                    }
                }
            }

            /// <summary>
            /// 行内渲染器：一次扫描产出片段，再统一配对强调分隔符。
            /// </summary>
            struct InlineRenderer final
            {
                /// <summary>源文本。</summary>
                // 按值持有：构造点曾把 substr() 临时对象绑进引用（悬垂隐患），
                // 值拷贝一次性消除这类生命周期问题（每段一次拷贝，代价可忽略）。
                const std::string Text;
                /// <summary>渲染开关。</summary>
                const MarkdownRenderer::Options& Config;
                /// <summary>引用式链接定义表（文档级，只读）。</summary>
                const LinkDefinitionMap& Links;
                /// <summary>脚注注册表（文档级；编号在这里按首次引用分配）。</summary>
                FootnoteRegistry* Footnotes;
                /// <summary>输出片段。</summary>
                std::vector<Chunk> Chunks;
                /// <summary>待配对的 * / _ 运行。</summary>
                std::vector<Delimiter> Markers;
                /// <summary>尚未落片的普通文本（保持原文，落片时统一转义）。</summary>
                std::string Pending;

                /// <summary>构造。</summary>
                /// <param name="text">行内源文本。</param>
                /// <param name="options">渲染开关。</param>
                /// <param name="links">引用式链接定义表。</param>
                /// <param name="footnotes">脚注注册表（可为 nullptr = 语法关闭）。</param>
                InlineRenderer(const std::string& text, const MarkdownRenderer::Options& options,
                               const LinkDefinitionMap& links, FootnoteRegistry* footnotes)
                    : Text(text)
                    , Config(options)
                    , Links(links)
                    , Footnotes(footnotes)
                {
                }

                /// <summary>把待处理文本转义后落成一个片段。</summary>
                void Flush()
                {
                    if (!Pending.empty())
                    {
                        Chunks.push_back(Chunk{ EscapeText(Pending), std::string(), std::string() });
                        Pending.clear();
                    }
                }

                /// <summary>追加一段已构造好的 HTML 片段。</summary>
                /// <param name="html">HTML（调用方保证其中动态内容已转义）。</param>
                void PushHtml(const std::string& html)
                {
                    Flush();
                    Chunks.push_back(Chunk{ html, std::string(), std::string() });
                }

                /// <summary>追加一个硬换行标签（受 XhtmlSelfClosing 影响）。</summary>
                void PushLineBreak()
                {
                    PushHtml(Config.XhtmlSelfClosing ? std::string("<br />\n") : std::string("<br>\n"));
                }

                /// <summary>处理行内代码；不是完整代码 span 时按字面反引号处理。</summary>
                /// <param name="index">输入输出下标。</param>
                /// <returns>总是 true（消费了至少一个字符）。</returns>
                bool ConsumeCodeSpan(std::size_t& index)
                {
                    std::string content;
                    std::size_t endIndex = 0;
                    if (ParseCodeSpan(Text, index, content, endIndex))
                    {
                        PushHtml("<code>" + EscapeText(content) + "</code>");
                        index = endIndex;
                        return true;
                    }
                    std::size_t run = 1;
                    while (index + run < Text.size() && Text[index + run] == '`')
                    {
                        ++run;
                    }
                    Pending.append(Text, index, run);
                    index += run;
                    return true;
                }

                /// <summary>
                /// 解析引用式链接/图片的形状（CommonMark full / collapsed /
                /// shortcut 三种），不查表。
                /// </summary>
                /// <param name="index">输入输出下标。</param>
                /// <param name="isImage">输出是否图片（`![...]`）。</param>
                /// <param name="textLabel">输出方括号内的文本。</param>
                /// <param name="refLabel">输出用于查表的标签（collapsed 时 = 文本）。</param>
                /// <param name="endIndex">输出消费结束的下标。</param>
                /// <returns>形状成立时为 true（查表失败仍可能返回 true）。</returns>
                bool ParseReferenceShape(std::size_t& index, bool& isImage,
                                         std::string& textLabel, std::string& refLabel,
                                         std::size_t& endIndex) const
                {
                    isImage = false;
                    std::size_t open = index;
                    if (open < Text.size() && Text[open] == '!')
                    {
                        if (open + 1 >= Text.size() || Text[open + 1] != '[')
                        {
                            return false;
                        }
                        isImage = true;
                        open = open + 1;
                    }
                    if (open >= Text.size() || Text[open] != '[')
                    {
                        return false;
                    }
                    // 找配对的 ']'（跳过转义、代码段、嵌套括号）
                    std::size_t cursor = open + 1;
                    int depth = 1;
                    while (cursor < Text.size())
                    {
                        const char value = Text[cursor];
                        if (value == '\\' && cursor + 1 < Text.size())
                        {
                            cursor += 2;
                            continue;
                        }
                        if (value == '`')
                        {
                            std::string ignored;
                            std::size_t afterCode = 0;
                            if (ParseCodeSpan(Text, cursor, ignored, afterCode))
                            {
                                cursor = afterCode;
                            }
                            else
                            {
                                std::size_t run = 1;
                                while (cursor + run < Text.size() && Text[cursor + run] == '`')
                                {
                                    ++run;
                                }
                                cursor += run;
                            }
                            continue;
                        }
                        if (value == '[')
                        {
                            ++depth;
                        }
                        else if (value == ']')
                        {
                            --depth;
                            if (depth == 0)
                            {
                                break;
                            }
                        }
                        ++cursor;
                    }
                    if (cursor >= Text.size() || Text[cursor] != ']')
                    {
                        return false;
                    }
                    const std::size_t close = cursor;
                    textLabel = Text.substr(open + 1, close - open - 1);
                    // 后随 '['：full（[text][label]）或 collapsed（[text][]）
                    if (close + 1 < Text.size() && Text[close + 1] == '[')
                    {
                        std::size_t scan = close + 2;
                        std::string inner;
                        bool escaped = false;
                        while (scan < Text.size())
                        {
                            const char value = Text[scan];
                            if (escaped)
                            {
                                inner.push_back(value);
                                escaped = false;
                                ++scan;
                                continue;
                            }
                            if (value == '\\')
                            {
                                escaped = true;
                                ++scan;
                                continue;
                            }
                            if (value == ']')
                            {
                                break;
                            }
                            inner.push_back(value);
                            ++scan;
                        }
                        if (scan >= Text.size())
                        {
                            return false;
                        }
                        refLabel = inner.empty() ? textLabel : inner;
                        endIndex = scan + 1;
                        return true;
                    }
                    // 后随 '('：这是残缺的行内链接（ParseLinkAt 已失败），不算快捷引用
                    if (close + 1 < Text.size() && Text[close + 1] == '(')
                    {
                        return false;
                    }
                    // shortcut：[label] 本身即标签
                    refLabel = textLabel;
                    endIndex = close + 1;
                    return true;
                }

                /// <summary>尝试把 <c>[^label]</c> 解析为脚注引用。</summary>
                /// <param name="index">输入输出下标。</param>
                /// <returns>命中已定义的脚注并渲染时为 true；否则调用方按普通
                /// 字符继续（最终输出字面文本）。</returns>
                /// <remarks>
                /// 输出形态（Pandoc 风格）：
                /// &lt;sup class="footnote-ref"&gt;&lt;a href="#fn-N"
                /// id="fnref-N"&gt;[N]&lt;/a&gt;&lt;/sup&gt;，N 由注册表按首次
                /// 引用顺序分配。标签未定义时返回 false，让链接解析器接手
                /// ——最坏情况下输出转义后的字面 [^label]，绝不吞内容。
                /// </remarks>
                bool ConsumeFootnoteRef(std::size_t& index)
                {
                    if (Footnotes == nullptr || index + 1 >= Text.size() ||
                        Text[index + 1] != '^')
                    {
                        return false;
                    }
                    const std::size_t close = Text.find(']', index + 2);
                    if (close == std::string::npos || close == index + 2)
                    {
                        return false;
                    }
                    const std::string label = Text.substr(index + 2, close - index - 2);
                    const auto definition = Footnotes->Definitions.find(label);
                    if (definition == Footnotes->Definitions.end())
                    {
                        return false;
                    }
                    const std::size_t number = Footnotes->NumberFor(label);
                    std::string html = "<sup class=\"footnote-ref\"><a href=\"#fn-";
                    html += std::to_string(number);
                    html += "\" id=\"fnref-";
                    html += std::to_string(number);
                    html += "\">[";
                    html += std::to_string(number);
                    html += "]</a></sup>";
                    PushHtml(html);
                    index = close + 1;
                    return true;
                }

                /// <summary>尝试以**引用式**解析链接/图片（full / collapsed / shortcut）。</summary>
                /// <param name="index">输入输出下标。</param>
                /// <returns>查表命中并渲染时为 true；否则调用方按普通字符继续。</returns>
                bool ConsumeReferenceLink(std::size_t& index)
                {
                    if (Links.empty())
                    {
                        return false;
                    }
                    bool isImage = false;
                    std::string textLabel;
                    std::string refLabel;
                    std::size_t endIndex = 0;
                    if (!ParseReferenceShape(index, isImage, textLabel, refLabel, endIndex))
                    {
                        return false;
                    }
                    const auto found = Links.find(NormalizeLinkLabel(refLabel));
                    if (found == Links.end())
                    {
                        return false;   // 未定义的标签 → 按字面量渲染
                    }
                    const LinkDefinition& definition = found->second;
                    if (isImage)
                    {
                        std::string html = "<img src=\"" + EscapeText(definition.Destination)
                                         + "\" alt=\"" + EscapeText(StripInlineMarkup(textLabel)) + "\"";
                        if (definition.HasTitle)
                        {
                            html += " title=\"" + EscapeText(definition.Title) + "\"";
                        }
                        html += Config.XhtmlSelfClosing ? " />" : ">";
                        PushHtml(html);
                    }
                    else
                    {
                        InlineRenderer nested(textLabel, Config, Links, Footnotes);
                        std::string html = "<a href=\"" + EscapeText(definition.Destination) + "\"";
                        if (definition.HasTitle)
                        {
                            html += " title=\"" + EscapeText(definition.Title) + "\"";
                        }
                        html += ">" + nested.Run() + "</a>";
                        PushHtml(html);
                    }
                    index = endIndex;
                    return true;
                }

                /// <summary>尝试处理链接或图片。</summary>
                /// <param name="index">输入输出下标。</param>
                /// <returns>成功解析时为 true；否则调用方按普通字符继续。</returns>
                bool ConsumeLink(std::size_t& index)
                {
                    bool isImage = false;
                    std::string label;
                    std::string destination;
                    std::string title;
                    bool hasTitle = false;
                    std::size_t endIndex = 0;
                    if (!ParseLinkAt(Text, index, isImage, label, destination, title, hasTitle, endIndex))
                    {
                        return false;
                    }
                    if (isImage)
                    {
                        std::string html = "<img src=\"" + EscapeText(destination)
                                         + "\" alt=\"" + EscapeText(StripInlineMarkup(label)) + "\"";
                        if (hasTitle)
                        {
                            html += " title=\"" + EscapeText(title) + "\"";
                        }
                        html += Config.XhtmlSelfClosing ? " />" : ">";
                        PushHtml(html);
                    }
                    else
                    {
                        InlineRenderer nested(label, Config, Links, Footnotes);
                        std::string html = "<a href=\"" + EscapeText(destination) + "\"";
                        if (hasTitle)
                        {
                            html += " title=\"" + EscapeText(title) + "\"";
                        }
                        html += ">" + nested.Run() + "</a>";
                        PushHtml(html);
                    }
                    index = endIndex;
                    return true;
                }

                /// <summary>尝试处理 &lt;...&gt; 自动链接。</summary>
                /// <param name="index">输入输出下标。</param>
                /// <returns>成功解析时为 true；否则调用方按普通字符继续。</returns>
                bool ConsumeAutolink(std::size_t& index)
                {
                    std::size_t endIndex = 0;
                    std::string href;
                    std::string label;
                    if (!ParseAutolink(Text, index, endIndex, href, label))
                    {
                        return false;
                    }
                    PushHtml("<a href=\"" + EscapeText(href) + "\">" + EscapeText(label) + "</a>");
                    index = endIndex;
                    return true;
                }

                /// <summary>
                /// 从 <paramref name="startIndex"/> 之后寻找成对的关闭 ~~（GFM 删除线）。
                /// 跳过代码段与反斜杠转义；~~ 嵌套不做递归配对（简化，见边界清单）。
                /// </summary>
                /// <param name="startIndex">开启 ~~ 之后的下标。</param>
                /// <param name="closeIndex">输出关闭 ~~ 的下标。</param>
                /// <returns>找到时为 true。</returns>
                bool FindStrikethroughClose(std::size_t startIndex, std::size_t& closeIndex)
                {
                    std::size_t i = startIndex;
                    while (i + 1 < Text.size())
                    {
                        const char value = Text[i];
                        if (value == '\\')
                        {
                            i += 2;   // 转义对，两个字符都不参与配对
                            continue;
                        }
                        if (value == '`')
                        {
                            // 代码段整体跳过（ParseCodeSpan 失败则跳过这一个反引号）
                            std::string ignored;
                            std::size_t endIndex = 0;
                            if (ParseCodeSpan(Text, i, ignored, endIndex))
                            {
                                i = endIndex;
                            }
                            else
                            {
                                ++i;
                            }
                            continue;
                        }
                        if (value == '~' && Text[i + 1] == '~')
                        {
                            closeIndex = i;
                            return true;
                        }
                        ++i;
                    }
                    return false;
                }

                /// <summary>尝试处理 GFM 删除线 ~~text~~。</summary>
                /// <param name="index">输入输出下标。</param>
                /// <returns>成功解析成对时为 true；否则调用方按普通字符继续。</returns>
                /// <remarks>
                /// 只处理恰好两个波浪线（`~~~x~~~` 等更长运行保持字面量，简化
                /// 处理已在文件头边界清单注明）；开启与关闭之间不跨段落——
                /// 行内渲染以段落为单位，天然满足 GFM "删除线不跨段" 规则。
                /// </remarks>
                bool ConsumeStrikethrough(std::size_t& index)
                {
                    if (index + 2 < Text.size() && Text[index + 2] == '~')
                    {
                        return false;   // ~~~ 及更长运行不处理
                    }
                    std::size_t closeIndex = 0;
                    if (!FindStrikethroughClose(index + 2, closeIndex))
                    {
                        return false;
                    }
                    // 注意：InlineRenderer 的 Text 成员是 const 引用，必须绑定到
                    // **具名**局部变量——直接绑 substr() 临时对象会在语句结束后
                    // 悬垂（MSVC 下 Run() 读到空/垃圾；clang 恰好侥幸不出错）。
                    const std::string content = Text.substr(index + 2, closeIndex - index - 2);
                    InlineRenderer nested(content, Config, Links, Footnotes);
                    PushHtml("<del>" + nested.Run() + "</del>");
                    index = closeIndex + 2;
                    return true;
                }

                /// <summary>CommonMark "rule of 3"：避免把 **a* 之类的运行错配。</summary>
                /// <param name="opener">候选开启运行。</param>
                /// <param name="closer">当前闭合运行。</param>
                /// <returns>本对应当跳过时为 true。</returns>
                static bool IsRuleOfThree(const Delimiter& opener, const Delimiter& closer)
                {
                    if (!(opener.CanClose || closer.CanOpen))
                    {
                        return false;
                    }
                    if ((opener.Count + closer.Count) % 3 != 0)
                    {
                        return false;
                    }
                    return !(opener.Count % 3 == 0 && closer.Count % 3 == 0);
                }

                /// <summary>配对全部强调分隔符。</summary>
                /// <remarks>
                /// 对每个可闭合运行，向左寻找最近的同字符可开启运行；每轮消耗
                /// 2 个（&lt;strong&gt;）或 1 个（&lt;em&gt;）字符。标签挂在片段
                /// 的 Prefix / Suffix 上，因此同一对分隔符剩余字符还能继续配对
                /// （***both*** → &lt;strong&gt;&lt;em&gt;...&lt;/em&gt;&lt;/strong&gt;）。
                /// </remarks>
                void ResolveMarkers()
                {
                    for (std::size_t closer = 0; closer < Markers.size(); ++closer)
                    {
                        while (Markers[closer].Count > 0 && Markers[closer].CanClose)
                        {
                            std::size_t openerIndex = Markers.size();
                            for (std::size_t scan = closer; scan > 0; --scan)
                            {
                                const Delimiter& candidate = Markers[scan - 1];
                                if (candidate.Marker != Markers[closer].Marker
                                    || !candidate.CanOpen || candidate.Count <= 0)
                                {
                                    continue;
                                }
                                if (IsRuleOfThree(candidate, Markers[closer]))
                                {
                                    continue;
                                }
                                openerIndex = scan - 1;
                                break;
                            }
                            if (openerIndex == Markers.size())
                            {
                                break;
                            }
                            Delimiter& opener = Markers[openerIndex];
                            Delimiter& closerMarker = Markers[closer];
                            const int use = (opener.Count >= 2 && closerMarker.Count >= 2) ? 2 : 1;
                            const char* openTag = (use == 2) ? "<strong>" : "<em>";
                            const char* closeTag = (use == 2) ? "</strong>" : "</em>";
                            Chunk& openChunk = Chunks[opener.ChunkIndex];
                            openChunk.Html.resize(openChunk.Html.size() - static_cast<std::size_t>(use));
                            openChunk.Suffix += openTag;
                            Chunk& closeChunk = Chunks[closerMarker.ChunkIndex];
                            closeChunk.Html.erase(0, static_cast<std::size_t>(use));
                            closeChunk.Prefix = std::string(closeTag) + closeChunk.Prefix;
                            opener.Count -= use;
                            closerMarker.Count -= use;
                        }
                    }
                }

                /// <summary>执行扫描、配对并序列化。</summary>
                /// <returns>HTML 片段。</returns>
                std::string Run()
                {
                    std::size_t i = 0;
                    while (i < Text.size())
                    {
                        const char value = Text[i];
                        if (value == '\\')
                        {
                            if (i + 1 < Text.size() && Text[i + 1] == '\n')
                            {
                                while (!Pending.empty() && Pending.back() == ' ')
                                {
                                    Pending.pop_back();
                                }
                                PushLineBreak();
                                i += 2;
                                continue;
                            }
                            if (i + 1 < Text.size() && IsAsciiPunctuation(Text[i + 1]))
                            {
                                Pending.push_back(Text[i + 1]);
                                i += 2;
                                continue;
                            }
                            Pending.push_back('\\');
                            ++i;
                            continue;
                        }
                        if (value == '`')
                        {
                            ConsumeCodeSpan(i);
                            continue;
                        }
                        if (value == '~' && i + 1 < Text.size() && Text[i + 1] == '~')
                        {
                            if (ConsumeStrikethrough(i))
                            {
                                continue;
                            }
                        }
                        if (value == '!' && i + 1 < Text.size() && Text[i + 1] == '[')
                        {
                            if (ConsumeLink(i))
                            {
                                continue;
                            }
                            if (ConsumeReferenceLink(i))
                            {
                                continue;
                            }
                        }
                        if (value == '[')
                        {
                            if (ConsumeFootnoteRef(i))
                            {
                                continue;
                            }
                            if (ConsumeLink(i))
                            {
                                continue;
                            }
                            if (ConsumeReferenceLink(i))
                            {
                                continue;
                            }
                        }
                        if (value == '<')
                        {
                            if (ConsumeAutolink(i))
                            {
                                continue;
                            }
                        }
                        if (value == '*' || value == '_')
                        {
                            std::size_t run = 1;
                            while (i + run < Text.size() && Text[i + run] == value)
                            {
                                ++run;
                            }
                            const char previous = (i == 0) ? '\n' : Text[i - 1];
                            const char following = (i + run < Text.size()) ? Text[i + run] : '\n';
                            const bool previousSpace = IsInlineWhitespace(previous);
                            const bool followingSpace = IsInlineWhitespace(following);
                            const bool previousPunct = IsAsciiPunctuation(previous);
                            const bool followingPunct = IsAsciiPunctuation(following);
                            // CommonMark 左右侧翼：标点/空白的组合决定能否开启或闭合。
                            const bool leftFlanking = !followingSpace
                                && (!followingPunct || previousSpace || previousPunct);
                            const bool rightFlanking = !previousSpace
                                && (!previousPunct || followingSpace || followingPunct);
                            bool canOpen = leftFlanking;
                            bool canClose = rightFlanking;
                            if (value == '_')
                            {
                                // 下划线额外限制：词内下划线（foo_bar）不构成强调。
                                canOpen = leftFlanking && (!rightFlanking || previousPunct);
                                canClose = rightFlanking && (!leftFlanking || followingPunct);
                            }
                            Flush();
                            Chunks.push_back(Chunk{ std::string(run, value), std::string(), std::string() });
                            Markers.push_back(Delimiter{ value, Chunks.size() - 1,
                                                         static_cast<int>(run), canOpen, canClose });
                            i += run;
                            continue;
                        }
                        if (value == '\n')
                        {
                            std::size_t spaces = 0;
                            while (!Pending.empty() && Pending.back() == ' ')
                            {
                                Pending.pop_back();
                                ++spaces;
                            }
                            const bool hardBreak = spaces >= 2;
                            Flush();
                            if (hardBreak || Config.BreaksAsHardBreak)
                            {
                                PushLineBreak();
                            }
                            else
                            {
                                PushHtml("\n");
                            }
                            ++i;
                            continue;
                        }
                        Pending.push_back(value);
                        ++i;
                    }
                    Flush();
                    ResolveMarkers();

                    std::string output;
                    for (const Chunk& chunk : Chunks)
                    {
                        output += chunk.Prefix;
                        output += chunk.Html;
                        output += chunk.Suffix;
                    }
                    return output;
                }
            };

            /// <summary>渲染一段行内文本。</summary>
            /// <param name="text">源文本（可含 '\n' 作为软换行）。</param>
            /// <param name="options">渲染开关。</param>
            /// <param name="links">引用式链接定义表（文档级）。</param>
            /// <param name="footnotes">脚注注册表（引用编号在这里分配；可为 nullptr）。</param>
            /// <returns>HTML。</returns>
            static std::string RenderInline(const std::string& text,
                                            const MarkdownRenderer::Options& options,
                                            const LinkDefinitionMap& links,
                                            FootnoteRegistry* footnotes)
            {
                InlineRenderer renderer(text, options, links, footnotes);
                return renderer.Run();
            }

            // ----------------------------------------------------------------
            //  块级渲染
            // ----------------------------------------------------------------

            /// <summary>渲染一个列表（含全部同层项），并把 index 推到列表之后。</summary>
            /// <param name="lines">当前容器的行集合。</param>
            /// <param name="index">输入输出行下标。</param>
            /// <param name="end">行集合结束位置。</param>
            /// <param name="options">渲染开关。</param>
            /// <param name="blocks">输出块列表。</param>
            /// <remarks>
            /// 每个列表项把自己"去掉内容缩进"后的子行交给 RenderBlocks 递归，
            /// 因此嵌套列表、引用、代码块无需特殊分支。紧凑列表（tight）
            /// 会剥掉顶层段落的 &lt;p&gt;，与 CommonMark 的 &lt;li&gt;a&lt;/li&gt;
            /// 形态一致；出现空行则整表转 loose，保留 &lt;p&gt;。
            /// </remarks>
            static void RenderList(const std::vector<std::string>& lines, std::size_t& index,
                                   std::size_t end, const MarkdownRenderer::Options& options,
                                   const LinkDefinitionMap& links, FootnoteRegistry* footnotes,
                                   std::vector<std::string>& blocks)
            {
                ListMarker first;
                if (index >= end || !TryParseListMarker(lines[index], first))
                {
                    return;
                }
                const bool ordered = first.Ordered;
                const int startNumber = first.Start;
                const char bullet = first.Bullet;
                const char delimiter = first.Delimiter;
                const std::size_t baseIndent = first.Indent;

                std::vector<std::vector<std::string>> items;
                bool loose = false;
                std::size_t i = index;

                while (i < end)
                {
                    ListMarker marker;
                    if (!TryParseListMarker(lines[i], marker))
                    {
                        break;
                    }
                    if (marker.Indent != baseIndent || marker.Ordered != ordered)
                    {
                        break;
                    }
                    if (ordered ? marker.Delimiter != delimiter : marker.Bullet != bullet)
                    {
                        break;
                    }

                    std::vector<std::string> itemLines;
                    const std::string& head = lines[i];
                    itemLines.push_back(marker.ContentOffset < head.size()
                                            ? head.substr(marker.ContentOffset)
                                            : std::string());
                    ++i;

                    bool sawBlank = false;
                    while (i < end)
                    {
                        if (IsBlankLine(lines[i]))
                        {
                            itemLines.push_back(std::string());
                            sawBlank = true;
                            ++i;
                            continue;
                        }
                        const std::size_t indent = LeadingSpaces(lines[i]);
                        if (indent >= marker.ContentOffset)
                        {
                            // 只剥掉内容缩进，保留多出来的缩进（嵌套代码块需要）。
                            itemLines.push_back(lines[i].substr(marker.ContentOffset));
                            ++i;
                            continue;
                        }
                        ListMarker nextMarker;
                        if (TryParseListMarker(lines[i], nextMarker))
                        {
                            break;
                        }
                        // 惰性续行：没有空行隔开且不是新块起始，归入本项。
                        if (!sawBlank && !IsBlockStartLine(lines[i], options))
                        {
                            itemLines.push_back(TrimLeft(lines[i]));
                            ++i;
                            continue;
                        }
                        break;
                    }

                    std::size_t trailingBlanks = 0;
                    while (!itemLines.empty() && IsBlankLine(itemLines.back()))
                    {
                        itemLines.pop_back();
                        ++trailingBlanks;
                    }
                    for (const std::string& itemLine : itemLines)
                    {
                        if (IsBlankLine(itemLine))
                        {
                            loose = true;
                            break;
                        }
                    }
                    if (trailingBlanks > 0 && i < end)
                    {
                        loose = true;
                    }
                    items.push_back(itemLines);
                }
                index = i;

                std::string html = ordered ? "<ol" : "<ul";
                if (ordered && startNumber != 1)
                {
                    html += " start=\"" + std::to_string(startNumber) + "\"";
                }
                html += ">\n";

                for (std::size_t itemIndex = 0; itemIndex < items.size(); ++itemIndex)
                {
                    // GFM 任务列表：首行以 [ ] / [x] / [X] + 空格开头时，
                    // 剥掉标记、在 <li> 开头放 checkbox（勾选带 checked=""）
                    std::string taskPrefix;
                    if (!items[itemIndex].empty())
                    {
                        std::string firstLine = TrimLeft(items[itemIndex].front());
                        bool checked = false;
                        std::size_t restStart = 0;
                        if (TryParseTaskMarker(firstLine, checked, restStart))
                        {
                            items[itemIndex][0] = firstLine.substr(restStart);
                            taskPrefix = checked
                                             ? "<input checked=\"\" disabled=\"\" type=\"checkbox\"> "
                                             : "<input disabled=\"\" type=\"checkbox\"> ";
                        }
                    }
                    std::vector<std::string> itemBlocks;
                    RenderBlocks(items[itemIndex], 0, items[itemIndex].size(), options, links, footnotes, itemBlocks);
                    std::string content;
                    for (std::size_t blockIndex = 0; blockIndex < itemBlocks.size(); ++blockIndex)
                    {
                        std::string piece = itemBlocks[blockIndex];
                        if (!loose && piece.size() >= 7
                            && piece.compare(0, 3, "<p>") == 0
                            && piece.compare(piece.size() - 4, 4, "</p>") == 0)
                        {
                            piece = piece.substr(3, piece.size() - 7);
                        }
                        if (blockIndex != 0)
                        {
                            content.push_back('\n');
                        }
                        content += piece;
                    }
                    html += "<li>" + taskPrefix + content + "</li>";
                    if (itemIndex + 1 < items.size())
                    {
                        html.push_back('\n');
                    }
                }
                html += "\n" + std::string(ordered ? "</ol>" : "</ul>");
                blocks.push_back(html);
            }

            /// <summary>渲染引用块，并把 index 推到引用之后。</summary>
            /// <param name="lines">当前容器的行集合。</param>
            /// <param name="index">输入输出行下标。</param>
            /// <param name="end">行集合结束位置。</param>
            /// <param name="options">渲染开关。</param>
            /// <param name="blocks">输出块列表。</param>
            /// <remarks>
            /// 每行剥掉一层 '&gt;'（以及其后的一个空格）后递归渲染，嵌套引用
            /// 由此自然成立。允许 CommonMark 的惰性续行：无 '&gt;' 且不是新块
            /// 起始的非空行归入引用；但空行会终止引用（简化点，见文件头）。
            /// </remarks>
            static void RenderQuote(const std::vector<std::string>& lines, std::size_t& index,
                                    std::size_t end, const MarkdownRenderer::Options& options,
                                    const LinkDefinitionMap& links, FootnoteRegistry* footnotes,
                                    std::vector<std::string>& blocks)
            {
                std::vector<std::string> inner;
                std::size_t i = index;
                while (i < end)
                {
                    const std::string& current = lines[i];
                    std::size_t marker = 0;
                    while (marker < current.size() && current[marker] == ' ')
                    {
                        ++marker;
                    }
                    if (marker <= 3 && marker < current.size() && current[marker] == '>')
                    {
                        std::size_t content = marker + 1;
                        if (content < current.size()
                            && (current[content] == ' ' || current[content] == '\t'))
                        {
                            ++content;
                        }
                        inner.push_back(current.substr(content));
                        ++i;
                        continue;
                    }
                    if (IsBlankLine(current))
                    {
                        break;
                    }
                    if (!inner.empty() && !IsBlockStartLine(current, options))
                    {
                        inner.push_back(current);
                        ++i;
                        continue;
                    }
                    break;
                }
                index = i;

                std::vector<std::string> innerBlocks;
                RenderBlocks(inner, 0, inner.size(), options, links, footnotes, innerBlocks);
                if (innerBlocks.empty())
                {
                    blocks.push_back("<blockquote>\n</blockquote>");
                }
                else
                {
                    blocks.push_back("<blockquote>\n" + JoinBlocks(innerBlocks) + "\n</blockquote>");
                }
            }

            /// <summary>GFM 表格单元格的对齐方式。</summary>
            enum class TableColumnAlign
            {
                /// <summary>未指定（不输出 align 属性）。</summary>
                None,
                /// <summary>:--- 左对齐。</summary>
                Left,
                /// <summary>:---: 居中。</summary>
                Center,
                /// <summary>---: 右对齐。</summary>
                Right,
            };

            /// <summary>去掉行尾空白。</summary>
            static std::string TrimRightSpaces(const std::string& text)
            {
                std::size_t end = text.size();
                while (end > 0 && (text[end - 1] == ' ' || text[end - 1] == '\t'))
                {
                    --end;
                }
                return text.substr(0, end);
            }

            /// <summary>
            /// 按 GFM 规则切分表格行：管道分隔（\| 转义不切分、反引号代码段内
            /// 不切分），行首/行尾的单根管道可省略，省略时去掉对应的空端格。
            /// </summary>
            /// <param name="row">表格行。</param>
            /// <param name="cells">输出切分后的单元格（已去转义与首尾空白）。</param>
            static void SplitTableRow(const std::string& row, std::vector<std::string>& cells)
            {
                cells.clear();
                const bool leadingPipe = !row.empty() && row.front() == '|';
                const bool trailingPipe = !row.empty() && row.back() == '|';
                std::vector<std::string> raw;
                std::string current;
                bool escaped = false;
                std::size_t openRun = 0;   // 0 = 不在代码段内；否则是开段反引号串长度
                for (std::size_t i = 0; i < row.size(); ++i)
                {
                    const char c = row[i];
                    if (escaped)
                    {
                        // GFM: \| 表示字面量管道，不切分单元格
                        if (c != '|')
                        {
                            current.push_back('\\');
                        }
                        current.push_back(c);
                        escaped = false;
                        continue;
                    }
                    if (c == '\\')
                    {
                        escaped = true;
                        continue;
                    }
                    if (c == '`')
                    {
                        // 代码段内的管道不切分：反引号串按"等长配对"开闭段
                        std::size_t run = 1;
                        while (i + run < row.size() && row[i + run] == '`')
                        {
                            ++run;
                        }
                        if (run == openRun)
                        {
                            openRun = 0;
                        }
                        else
                        {
                            openRun = run;
                        }
                        for (std::size_t k = 0; k < run; ++k)
                        {
                            current.push_back('`');
                        }
                        i += run - 1;
                        continue;
                    }
                    if (c == '|' && openRun == 0)
                    {
                        raw.push_back(current);
                        current.clear();
                        continue;
                    }
                    current.push_back(c);
                }
                raw.push_back(current);
                // 行首/行尾管道只产生一个"空端格"时去掉它；中间的空格是合法空单元格
                std::size_t first = leadingPipe && raw.size() > 1 ? 1u : 0u;
                std::size_t last = trailingPipe && raw.size() > first ? raw.size() - 1u : raw.size();
                for (std::size_t i = first; i < last; ++i)
                {
                    std::string cell = raw[i];
                    const std::size_t begin = cell.find_first_not_of(' ');
                    const std::size_t finish = cell.find_last_not_of(' ');
                    if (begin == std::string::npos)
                    {
                        cells.push_back(std::string());
                        continue;
                    }
                    cells.push_back(cell.substr(begin, finish - begin + 1));
                }
            }

            /// <summary>解析 GFM 分隔行（:--- / :---: / --- 等），失败返回 false。</summary>
            /// <param name="row">候选行。</param>
            /// <param name="aligns">输出每列对齐方式。</param>
            /// <returns>是分隔行时为 true。</returns>
            static bool TryParseTableDelimiter(const std::string& row,
                                               std::vector<TableColumnAlign>& aligns)
            {
                if (row.find('|') == std::string::npos && row.find('-') == std::string::npos)
                {
                    return false;
                }
                std::vector<std::string> cells;
                SplitTableRow(row, cells);
                if (cells.empty())
                {
                    return false;
                }
                std::vector<TableColumnAlign> parsed;
                for (const std::string& cell : cells)
                {
                    // 语法：可选冒号 + 至少一个 '-' + 可选冒号，允许首尾空白
                    std::size_t begin = 0;
                    std::size_t finish = cell.size();
                    while (begin < finish && (cell[begin] == ' ' || cell[begin] == '\t'))
                    {
                        ++begin;
                    }
                    while (finish > begin && (cell[finish - 1] == ' ' || cell[finish - 1] == '\t'))
                    {
                        --finish;
                    }
                    const std::string body = cell.substr(begin, finish - begin);
                    if (body.empty())
                    {
                        return false;
                    }
                    TableColumnAlign align = TableColumnAlign::None;
                    std::size_t index = 0;
                    if (body[index] == ':')
                    {
                        align = TableColumnAlign::Left;
                        ++index;
                    }
                    std::size_t dashes = 0;
                    while (index < body.size() && body[index] == '-')
                    {
                        ++dashes;
                        ++index;
                    }
                    if (dashes == 0)
                    {
                        return false;
                    }
                    if (index < body.size())
                    {
                        if (body[index] == ':' && index + 1 == body.size())
                        {
                            align = align == TableColumnAlign::Left
                                        ? TableColumnAlign::Center
                                        : TableColumnAlign::Right;
                            ++index;
                        }
                        else
                        {
                            return false;
                        }
                    }
                    parsed.push_back(align);
                }
                aligns = parsed;
                return true;
            }

            /// <summary>渲染 GFM 表格并把行号推到表格之后。</summary>
            /// <param name="lines">行集合。</param>
            /// <param name="headerIndex">表头行下标。</param>
            /// <param name="end">行集合结束位置。</param>
            /// <param name="options">渲染开关。</param>
            /// <param name="blocks">输出块列表。</param>
            /// <returns>表格结束后的行下标（下一条待处理行）。</returns>
            /// <remarks>
            /// 对齐按 GFM 规范输出 <c>align</c> 属性；表头单元格 &lt;th&gt;，
            /// 表体 &lt;td&gt;。单元格数与分隔行列数对齐：不足补空格、超出截断
            /// （GFM 规范行为）。表体行持续到空行或无管道的行。
            /// </remarks>
            static std::size_t RenderTable(const std::vector<std::string>& lines,
                                           std::size_t headerIndex, std::size_t end,
                                           const MarkdownRenderer::Options& options,
                                           const LinkDefinitionMap& links,
                                           FootnoteRegistry* footnotes,
                                           std::vector<std::string>& blocks)
            {
                std::vector<TableColumnAlign> aligns;
                if (!TryParseTableDelimiter(lines[headerIndex + 1], aligns) || aligns.empty())
                {
                    return headerIndex;
                }
                std::vector<std::string> headerCells;
                SplitTableRow(lines[headerIndex], headerCells);

                std::string html = "<table>\n<thead>\n<tr>\n";
                for (std::size_t column = 0; column < aligns.size(); ++column)
                {
                    const std::string content =
                        column < headerCells.size() ? headerCells[column] : std::string();
                    html += "<th";
                    if (aligns[column] == TableColumnAlign::Left)
                    {
                        html += " align=\"left\"";
                    }
                    else if (aligns[column] == TableColumnAlign::Center)
                    {
                        html += " align=\"center\"";
                    }
                    else if (aligns[column] == TableColumnAlign::Right)
                    {
                        html += " align=\"right\"";
                    }
                    html += ">" + RenderInline(content, options, links, footnotes) + "</th>\n";
                }
                html += "</tr>\n</thead>\n";

                std::size_t i = headerIndex + 2;
                std::vector<std::string> bodyRows;
                while (i < end && !IsBlankLine(lines[i]) && lines[i].find('|') != std::string::npos)
                {
                    bodyRows.push_back(lines[i]);
                    ++i;
                }
                if (bodyRows.empty())
                {
                    html += "<tbody>\n</tbody>\n</table>";
                }
                else
                {
                    html += "<tbody>\n";
                    for (const std::string& row : bodyRows)
                    {
                        std::vector<std::string> cells;
                        SplitTableRow(row, cells);
                        html += "<tr>\n";
                        for (std::size_t column = 0; column < aligns.size(); ++column)
                        {
                            const std::string content =
                                column < cells.size() ? cells[column] : std::string();
                            html += "<td>" + RenderInline(content, options, links, footnotes) + "</td>\n";
                        }
                        html += "</tr>\n";
                    }
                    html += "</tbody>\n</table>";
                }
                blocks.push_back(html);
                return i;
            }

            /// <summary>
            /// 识别列表项首部的任务列表标记（GFM task list）：
            /// [ ] / [x] / [X] + 至少一个空格。
            /// </summary>
            /// <param name="line">列表项首行（前导空白已去除）。</param>
            /// <param name="checked">输出是否勾选。</param>
            /// <param name="restStart">输出正文的起始下标。</param>
            /// <returns>是任务列表标记时为 true。</returns>
            static bool TryParseTaskMarker(const std::string& line, bool& checked,
                                           std::size_t& restStart)
            {
                if (line.size() < 4 || line[0] != '[' || line[2] != ']')
                {
                    return false;
                }
                const char state = line[1];
                if (state != ' ' && state != 'x' && state != 'X')
                {
                    return false;
                }
                if (line[3] != ' ')
                {
                    return false;
                }
                checked = state != ' ';
                restStart = 3;
                while (restStart < line.size() && line[restStart] == ' ')
                {
                    ++restStart;
                }
                return true;
            }

            /// <summary>判断一行是否为定义列表的定义行：<c>^ {0,3}:(空白|行尾)</c>。</summary>
            /// <param name="line">输入行。</param>
            /// <returns>是定义行返回 true。</returns>
            /// <remarks>
            /// ":" 之后必须紧跟空白或行尾——冒号开头的普通文本（":abc"）不算，
            /// 避免误吞正文。缩进上限 3 空格与 CommonMark 块级结构一致。
            /// </remarks>
            [[nodiscard]] static bool IsDefinitionMarkerLine(const std::string& line)
            {
                std::size_t indent = 0;
                while (indent < line.size() && line[indent] == ' ')
                {
                    ++indent;
                }
                if (indent > 3 || indent >= line.size() || line[indent] != ':')
                {
                    return false;
                }
                return indent + 1 == line.size() ||
                       line[indent + 1] == ' ' || line[indent + 1] == '\t';
            }

            /// <summary>判断一行是否可作定义列表的 **term** 行。</summary>
            /// <param name="line">输入行。</param>
            /// <param name="options">渲染开关（块起始判定需要）。</param>
            /// <returns>可作 term 返回 true。</returns>
            /// <remarks>
            /// 排除三类：空白/缩进 ≥4（那是代码块）、定义行自身、链接定义行
            /// 与其他块级结构（标题/围栏/引用/列表……）。term 组的前瞻扫描
            /// 会用同一判定保证"组内行"都是纯文本。
            /// </remarks>
            [[nodiscard]] static bool IsDefinitionTermLine(const std::string& line,
                                                           const MarkdownRenderer::Options& options)
            {
                if (IsBlankLine(line) || LeadingSpaces(line) >= 4)
                {
                    return false;
                }
                if (IsDefinitionMarkerLine(line))
                {
                    return false;
                }
                std::string ignoredLabel;
                LinkDefinition ignoredDefinition;
                if (TryParseLinkDefinitionLine(line, ignoredLabel, ignoredDefinition))
                {
                    return false;
                }
                return !IsBlockStartLine(line, options);
            }

            /// <summary>判断 lines[index] 起是否构成定义列表。</summary>
            /// <param name="lines">行集合。</param>
            /// <param name="index">候选 term 行下标。</param>
            /// <param name="end">结束下标。</param>
            /// <param name="options">渲染开关。</param>
            /// <returns>构成定义列表返回 true。</returns>
            /// <remarks>
            /// 形态：**连续** term 行（term 之间不掺空行）→ 可选空行（松散
            /// 形态）→ 定义行。前瞻越过整个 term 组是必须的——两个 term 共享
            /// 一条定义时，index+1 是第二个 term 而非定义行。
            /// </remarks>
            [[nodiscard]] static bool IsDefinitionListStart(const std::vector<std::string>& lines,
                                                            std::size_t index, std::size_t end,
                                                            const MarkdownRenderer::Options& options)
            {
                if (index >= end || !IsDefinitionTermLine(lines[index], options))
                {
                    return false;
                }
                std::size_t probe = index + 1;
                while (probe < end && IsDefinitionTermLine(lines[probe], options))
                {
                    ++probe;
                }
                while (probe < end && IsBlankLine(lines[probe]))
                {
                    ++probe;
                }
                return probe < end && IsDefinitionMarkerLine(lines[probe]);
            }

            /// <summary>渲染定义列表（PHP Markdown Extra / Pandoc 语义）。</summary>
            /// <param name="lines">行集合。</param>
            /// <param name="index">输入输出下标（推到列表之后）。</param>
            /// <param name="end">结束下标。</param>
            /// <param name="options">渲染开关。</param>
            /// <param name="links">引用式链接定义表。</param>
            /// <param name="footnotes">脚注注册表（term/dd 里的引用照常编号）。</param>
            /// <param name="blocks">输出块列表。</param>
            /// <remarks>
            /// 结构：<c>term 行(可多条)</c> + <c>: 定义(可多条)</c>，渲染为
            /// &lt;dl&gt; / &lt;dt&gt; / &lt;dd&gt;。延续行缩进 ≥4 空格并剥掉
            /// 基准缩进；dd 内容与脚注定义同一套子块渲染。松散判定：item
            /// 之间出现空行 → 单段 dd 也保留 &lt;p&gt; 包装；紧凑时剥掉唯一
            /// 的外层 &lt;p&gt;（与列表的 tight 语义一致）。新 term 组的
            /// 前瞻失败（后面不是 ": " 行）即结束列表，剩余行交还主循环。
            /// </remarks>
            static void RenderDefinitionList(const std::vector<std::string>& lines,
                                             std::size_t& index, std::size_t end,
                                             const MarkdownRenderer::Options& options,
                                             const LinkDefinitionMap& links,
                                             FootnoteRegistry* footnotes,
                                             std::vector<std::string>& blocks)
            {
                std::string html = "<dl>\n";
                bool loose = false;
                bool pendingBlank = false;

                while (true)
                {
                    // ---- 收集一个 term 组：连续 term 行 → 可选空行 → 必须是
                    //      定义行（否则整个组回退为普通段落渲染）----
                    std::vector<std::string> terms;
                    std::size_t probe = index;
                    while (probe < end && IsDefinitionTermLine(lines[probe], options))
                    {
                        terms.push_back(TrimLeft(lines[probe]));
                        ++probe;
                    }
                    if (terms.empty())
                    {
                        break;
                    }
                    std::size_t groupBlanks = 0;
                    while (probe < end && IsBlankLine(lines[probe]))
                    {
                        ++groupBlanks;
                        ++probe;
                    }
                    if (probe >= end || !IsDefinitionMarkerLine(lines[probe]))
                    {
                        break;  // 后面不是定义行：列表结束，剩余行交还主循环
                    }
                    loose = loose || groupBlanks > 0;
                    pendingBlank = pendingBlank || groupBlanks > 0;
                    for (const std::string& term : terms)
                    {
                        html += "<dt>" + RenderInline(term, options, links, footnotes)
                                + "</dt>\n";
                    }
                    index = probe;

                    // ---- 收集该 term 组的一条或多条定义 ----
                    while (index < end && IsDefinitionMarkerLine(lines[index]))
                    {
                        loose = loose || pendingBlank;
                        pendingBlank = false;
                        const std::string& markerLine = lines[index];
                        const std::size_t markerIndent = LeadingSpaces(markerLine);
                        std::vector<std::string> content;
                        const std::string firstText =
                            TrimLeft(markerLine.substr(markerIndent + 1));
                        if (!firstText.empty())
                        {
                            content.push_back(firstText);
                        }
                        ++index;
                        std::size_t pendingContentBlanks = 0;
                        while (index < end)
                        {
                            const std::string& candidate = lines[index];
                            if (IsBlankLine(candidate))
                            {
                                ++pendingContentBlanks;
                                ++index;
                                continue;
                            }
                            if (LeadingSpaces(candidate) < 4)
                            {
                                break;  // 缩进不足 = 本条定义结束
                            }
                            if (!content.empty())
                            {
                                for (std::size_t blank = 0; blank < pendingContentBlanks; ++blank)
                                {
                                    content.push_back(std::string());
                                }
                            }
                            pendingContentBlanks = 0;
                            content.push_back(candidate.substr(4));
                            ++index;
                        }
                        // 尾部悬空空行归还主循环（不属于本条定义）
                        index -= pendingContentBlanks;

                        std::vector<std::string> ddBlocks;
                        RenderBlocks(content, 0, content.size(), options, links,
                                     footnotes, ddBlocks);
                        std::string dd = "<dd>";
                        const bool singleParagraph = ddBlocks.size() == 1 &&
                                                     ddBlocks[0].size() > 7 &&
                                                     ddBlocks[0].compare(0, 3, "<p>") == 0 &&
                                                     ddBlocks[0].compare(
                                                         ddBlocks[0].size() - 4, 4, "</p>") == 0;
                        if (!loose && singleParagraph)
                        {
                            // 紧凑列表：剥掉唯一的外层 <p>（与列表 tight 一致）
                            dd += ddBlocks[0].substr(3, ddBlocks[0].size() - 7);
                        }
                        else
                        {
                            dd += JoinBlocks(ddBlocks);
                        }
                        html += dd + "</dd>\n";
                    }
                }

                html += "</dl>";
                blocks.push_back(std::move(html));
            }

            /// <summary>渲染一组行（容器的块序列）。</summary>
            /// <param name="lines">行集合。</param>
            /// <param name="begin">起始下标。</param>
            /// <param name="end">结束下标。</param>
            /// <param name="options">渲染开关。</param>
            /// <param name="blocks">输出块列表（每项是完整 HTML 块）。</param>
            /// <remarks>
            /// 优先级按 CommonMark 的块起始顺序：空行 → ATX → 围栏 → 引用 →
            /// 水平线 → HTML 块 → 列表 → 缩进代码 → 表格 → 定义列表（第 134 轮）
            /// → 段落（含 Setext）。
            /// 水平线必须早于列表：`* * *` 既像列表又像水平线，规范判为后者。
            /// 表格只在块起始位置识别（不打断已开始的段落）。
            /// </remarks>
            static void RenderBlocks(const std::vector<std::string>& lines, std::size_t begin,
                                     std::size_t end, const MarkdownRenderer::Options& options,
                                     const LinkDefinitionMap& links, FootnoteRegistry* footnotes,
                                     std::vector<std::string>& blocks)
            {
                std::size_t i = begin;
                while (i < end)
                {
                    const std::string& line = lines[i];
                    if (IsBlankLine(line))
                    {
                        ++i;
                        continue;
                    }

                    int headingLevel = 0;
                    std::string headingContent;
                    if (TryParseAtxHeading(line, headingLevel, headingContent))
                    {
                        const std::string tag = "h" + std::to_string(headingLevel);
                        blocks.push_back("<" + tag + ">" + RenderInline(headingContent, options, links, footnotes)
                                         + "</" + tag + ">");
                        ++i;
                        continue;
                    }

                    FenceInfo fence;
                    if (TryParseFenceStart(line, fence))
                    {
                        ++i;
                        std::string code;
                        while (i < end)
                        {
                            if (IsFenceClose(lines[i], fence.Marker, fence.Length))
                            {
                                ++i;
                                break;
                            }
                            std::string contentLine = lines[i];
                            if (fence.Indent > 0)
                            {
                                std::size_t strip = 0;
                                while (strip < fence.Indent && strip < contentLine.size()
                                       && contentLine[strip] == ' ')
                                {
                                    ++strip;
                                }
                                contentLine = contentLine.substr(strip);
                            }
                            code += contentLine;
                            code.push_back('\n');
                            ++i;
                        }
                        std::string html = "<pre><code";
                        if (!fence.Info.empty())
                        {
                            html += " class=\"language-" + EscapeText(FirstWord(fence.Info)) + "\"";
                        }
                        html += ">" + EscapeText(code) + "</code></pre>";
                        blocks.push_back(html);
                        continue;
                    }

                    std::size_t quoteMarker = 0;
                    while (quoteMarker < line.size() && line[quoteMarker] == ' ')
                    {
                        ++quoteMarker;
                    }
                    if (quoteMarker <= 3 && quoteMarker < line.size() && line[quoteMarker] == '>')
                    {
                        RenderQuote(lines, i, end, options, links, footnotes, blocks);
                        continue;
                    }

                    if (IsThematicBreak(line))
                    {
                        blocks.push_back(options.XhtmlSelfClosing ? "<hr />" : "<hr>");
                        ++i;
                        continue;
                    }

                    if (options.AllowRawHtml && LooksLikeHtmlBlock(line))
                    {
                        std::string html;
                        while (i < end && !IsBlankLine(lines[i]))
                        {
                            if (!html.empty())
                            {
                                html.push_back('\n');
                            }
                            html += lines[i];
                            ++i;
                        }
                        blocks.push_back(html);
                        continue;
                    }

                    ListMarker marker;
                    if (TryParseListMarker(line, marker))
                    {
                        RenderList(lines, i, end, options, links, footnotes, blocks);
                        continue;
                    }

                    if (LeadingSpaces(line) >= 4)
                    {
                        std::string code;
                        while (i < end)
                        {
                            if (IsBlankLine(lines[i]))
                            {
                                code.push_back('\n');
                                ++i;
                                continue;
                            }
                            if (LeadingSpaces(lines[i]) < 4)
                            {
                                break;
                            }
                            code += lines[i].substr(4);
                            code.push_back('\n');
                            ++i;
                        }
                        while (!code.empty() && code.back() == '\n')
                        {
                            code.pop_back();
                        }
                        code.push_back('\n');
                        blocks.push_back("<pre><code>" + EscapeText(code) + "</code></pre>");
                        continue;
                    }

                    // GFM 表格：表头行 + 分隔行。分隔行与表头含 `|` 是必要条件；
                    // 只在块起始位置识别（不打算打断已开始的段落）。
                    if (i + 1 < end && line.find('|') != std::string::npos)
                    {
                        std::vector<TableColumnAlign> tableProbe;
                        if (TryParseTableDelimiter(lines[i + 1], tableProbe))
                        {
                            i = RenderTable(lines, i, end, options, links, footnotes, blocks);
                            continue;
                        }
                    }

                    // 引用式链接定义行：预扫描已收集进定义表，这里只消费不渲染。
                    // （只在块起始位置识别——不打断已开始的段落。）
                    {
                        std::string ignoredLabel;
                        LinkDefinition ignoredDefinition;
                        if (TryParseLinkDefinitionLine(line, ignoredLabel, ignoredDefinition))
                        {
                            ++i;
                            continue;
                        }
                    }

                    // 定义列表（第 134 轮）：term 行后紧跟 ": " 定义行。
                    // 只在块起始位置识别（不打断已开始的段落）。
                    if (IsDefinitionListStart(lines, i, end, options))
                    {
                        RenderDefinitionList(lines, i, end, options, links, footnotes, blocks);
                        continue;
                    }

                    // 段落：累积连续非块起始行；若下一行是 Setext 下划线，
                    // 把已累积的内容整体升级成标题，而不是另起水平线。
                    std::string paragraph;
                    bool heading = false;
                    bool firstLine = true;
                    while (i < end)
                    {
                        if (IsBlankLine(lines[i]))
                        {
                            break;
                        }
                        if (!firstLine)
                        {
                            int setextLevel = 0;
                            if (TryParseSetext(lines[i], setextLevel))
                            {
                                const std::string tag = "h" + std::to_string(setextLevel);
                                blocks.push_back("<" + tag + ">" + RenderInline(paragraph, options, links, footnotes)
                                                 + "</" + tag + ">");
                                heading = true;
                                ++i;
                                break;
                            }
                            if (IsBlockStartLine(lines[i], options))
                            {
                                break;
                            }
                        }
                        if (!firstLine)
                        {
                            paragraph.push_back('\n');
                        }
                        paragraph += TrimLeft(lines[i]);
                        firstLine = false;
                        ++i;
                    }
                    if (!heading)
                    {
                        blocks.push_back("<p>" + RenderInline(paragraph, options, links, footnotes) + "</p>");
                    }
                }
            }

            /// <summary>入口：把 Markdown 视图渲染为 ASL 字符串。</summary>
            /// <param name="markdown">输入视图。</param>
            /// <param name="options">渲染开关。</param>
            /// <returns>HTML；空输入为空串。</returns>
            static String RenderDocument(StringView markdown, const MarkdownRenderer::Options& options)
            {
                std::string output;
                if (!markdown.IsEmpty())
                {
                    const std::vector<std::string> lines = SplitLines(markdown);
                    // 预扫描收集引用式链接定义，再做块级 + 行内渲染
                    LinkDefinitionMap links;
                    CollectLinkDefinitions(lines, links);

                    // 脚注（第 133 轮）：预扫描收集定义并从正文流摘除；
                    // 引用编号在行内渲染期按首次引用顺序分配
                    FootnoteRegistry footnotes;
                    std::vector<std::string> bodyLines;
                    if (options.FootnotesEnabled)
                    {
                        CollectFootnoteDefinitions(lines, bodyLines, footnotes);
                    }
                    else
                    {
                        bodyLines = lines;
                    }
                    FootnoteRegistry* footnotesInUse =
                        options.FootnotesEnabled ? &footnotes : nullptr;

                    std::vector<std::string> blocks;
                    RenderBlocks(bodyLines, 0, bodyLines.size(), options, links,
                                 footnotesInUse, blocks);
                    output = JoinBlocks(blocks);

                    // 脚注小节：只输出**被引用过**的定义，按首次引用顺序。
                    // 定义内容走同一 RenderBlocks/RenderInline（脚注里还可以
                    // 再引用脚注，编号顺着正文继续）。
                    if (options.FootnotesEnabled && !footnotes.Order.empty())
                    {
                        std::vector<std::string> items;
                        for (const std::string& label : footnotes.Order)
                        {
                            const std::size_t number = footnotes.Numbers[label];
                            const FootnoteDefinition& definition =
                                footnotes.Definitions[label];
                            std::vector<std::string> itemBlocks;
                            RenderBlocks(definition.Lines, 0, definition.Lines.size(),
                                         options, links, footnotesInUse, itemBlocks);
                            std::string item = "<li id=\"fn-" + std::to_string(number)
                                               + "\">";
                            if (!itemBlocks.empty())
                            {
                                item += JoinBlocks(itemBlocks);
                            }
                            item += "<a href=\"#fnref-" + std::to_string(number)
                                    + "\" class=\"footnote-back\">\u21a9</a></li>";
                            items.push_back(std::move(item));
                        }
                        const std::string rule =
                            options.XhtmlSelfClosing ? "<hr />\n" : "<hr>\n";
                        output += "\n" + rule + "<section class=\"footnotes\">\n<ol>\n"
                                  + JoinBlocks(items) + "\n</ol>\n</section>";
                    }
                }
                String result;
                if (!output.empty())
                {
                    result.Assign(output.data(), output.size());
                }
                return result;
            }
        };
    }  // namespace Implementation

    /// <summary>函数 <c>ToHtml</c>：按参数完成对应操作。</summary>
    /// <param name="markdown">输入参数 <c>markdown</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    inline String MarkdownRenderer::ToHtml(StringView markdown, const Options& options = {})
    {
        return Implementation::MarkdownEngine::RenderDocument(markdown, options);
    }

    /// <summary>函数 <c>EscapeHtml</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline String MarkdownRenderer::EscapeHtml(StringView text)
    {
        const std::string escaped = Implementation::MarkdownEngine::EscapeText(text.Data(), text.Length());
        String result;
        if (!escaped.empty())
        {
            result.Assign(escaped.data(), escaped.size());
        }
        return result;
    }
}  // namespace ASL::Text
