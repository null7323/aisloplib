// ============================================================================
//  第 133 轮：Markdown 脚注（[^label] 引用 + 定义 + 文档尾小节）
//  期望 HTML 全部按 Pandoc 风格手工推导；每条断言都是完整串相等，
//  不用子串匹配——脚注小节的拼接顺序（正文 → hr → section）也一并锁定。
// ============================================================================
#include "../ASL/Text/MarkdownRenderer.h"

namespace Round133Detail
{
    using Text::MarkdownRenderer;

    /// <summary>把多行输入拼成字符串（\n 连接，模拟真实文档）。</summary>
    [[nodiscard]] inline String Lines(std::initializer_list<const char*> rows)
    {
        std::string joined;
        for (const char* row : rows)
        {
            if (!joined.empty())
            {
                joined.push_back('\n');
            }
            joined += row;
        }
        return String(joined.data(), static_cast<SizeType>(joined.size()));
    }

    // ------------------------------------------------------------------
    //  基本引用 + 文档尾小节
    // ------------------------------------------------------------------

    inline void TestFootnoteBasic()
    {
        // 引用 → 上标编号回链；定义行从正文摘除；尾部追加 hr + section
        const String document = Lines({
            "Text with a note[^1].",
            "",
            "[^1]: The note text.",
        });
        const String expected = String(
            "<p>Text with a note<sup class=\"footnote-ref\">"
            "<a href=\"#fn-1\" id=\"fnref-1\">[1]</a></sup>.</p>\n"
            "<hr />\n<section class=\"footnotes\">\n<ol>\n"
            "<li id=\"fn-1\"><p>The note text.</p>"
            "<a href=\"#fnref-1\" class=\"footnote-back\">\xE2\x86\xA9</a></li>\n"
            "</ol>\n</section>");
        const String actual = MarkdownRenderer::ToHtml(document);
        CHECK(actual == expected);
    }

    // ------------------------------------------------------------------
    //  编号按**首次引用**顺序分配（定义顺序无关）
    // ------------------------------------------------------------------

    inline void TestFootnoteNumbering()
    {
        // 正文先引用 [^b] 再 [^a]：b=1、a=2，小节按 b、a 排列
        const String document = Lines({
            "A[^b] then B[^a].",
            "",
            "[^a]: A note.",
            "[^b]: B note.",
        });
        const String actual = MarkdownRenderer::ToHtml(document);
        const String expected = String(
            "<p>A<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\">[1]</a></sup>"
            " then B<sup class=\"footnote-ref\"><a href=\"#fn-2\" id=\"fnref-2\">[2]</a></sup>.</p>\n"
            "<hr />\n<section class=\"footnotes\">\n<ol>\n"
            "<li id=\"fn-1\"><p>B note.</p>"
            "<a href=\"#fnref-1\" class=\"footnote-back\">\xE2\x86\xA9</a></li>\n"
            "<li id=\"fn-2\"><p>A note.</p>"
            "<a href=\"#fnref-2\" class=\"footnote-back\">\xE2\x86\xA9</a></li>\n"
            "</ol>\n</section>");
        CHECK(actual == expected);
    }

    // ------------------------------------------------------------------
    //  同一脚注多处引用共用编号；未引用的定义不输出
    // ------------------------------------------------------------------

    inline void TestFootnoteReuseAndDropping()
    {
        // 两处引用 [^1] → 都是 [1]，小节只有一条
        const String reused = Lines({
            "First[^1] and second[^1].",
            "",
            "[^1]: Once.",
        });
        const String expectedReused = String(
            "<p>First<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\">[1]</a></sup>"
            " and second<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\">[1]</a></sup>.</p>\n"
            "<hr />\n<section class=\"footnotes\">\n<ol>\n"
            "<li id=\"fn-1\"><p>Once.</p>"
            "<a href=\"#fnref-1\" class=\"footnote-back\">\xE2\x86\xA9</a></li>\n"
            "</ol>\n</section>");
        CHECK(MarkdownRenderer::ToHtml(reused) == expectedReused);

        // 定义存在但从未被引用 → 整个小节都不输出（正文里也看不到）
        const String unreferenced = Lines({
            "Plain paragraph.",
            "",
            "[^1]: Never cited.",
        });
        CHECK(MarkdownRenderer::ToHtml(unreferenced) == String("<p>Plain paragraph.</p>"));

        // 引用不存在定义 → 字面文本；有引用但无定义 → 无小节
        const String ghost = Lines({
            "See[^ghost].",
        });
        CHECK(MarkdownRenderer::ToHtml(ghost) == String("<p>See[^ghost].</p>"));
    }

    // ------------------------------------------------------------------
    //  多段定义（缩进延续）与行内语法
    // ------------------------------------------------------------------

    inline void TestFootnoteContentBlocks()
    {
        // 延续行缩进 4 空格 + 中间空行 → 两个段落
        const String document = Lines({
            "X[^multi].",
            "",
            "[^multi]: First paragraph.",
            "",
            "    Second paragraph.",
        });
        const String actual = MarkdownRenderer::ToHtml(document);
        const String expected = String(
            "<p>X<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\">[1]</a></sup>.</p>\n"
            "<hr />\n<section class=\"footnotes\">\n<ol>\n"
            "<li id=\"fn-1\"><p>First paragraph.</p>\n<p>Second paragraph.</p>"
            "<a href=\"#fnref-1\" class=\"footnote-back\">\xE2\x86\xA9</a></li>\n"
            "</ol>\n</section>");
        CHECK(actual == expected);

        // 定义内容里的行内语法照常渲染（加粗），标题里的引用也编号
        const String styled = Lines({
            "## Heading[^s]",
            "",
            "[^s]: **bold** note.",
        });
        const String expectedStyled = String(
            "<h2>Heading<sup class=\"footnote-ref\"><a href=\"#fn-1\" id=\"fnref-1\">[1]</a></sup></h2>\n"
            "<hr />\n<section class=\"footnotes\">\n<ol>\n"
            "<li id=\"fn-1\"><p><strong>bold</strong> note.</p>"
            "<a href=\"#fnref-1\" class=\"footnote-back\">\xE2\x86\xA9</a></li>\n"
            "</ol>\n</section>");
        CHECK(MarkdownRenderer::ToHtml(styled) == expectedStyled);
    }

    // ------------------------------------------------------------------
    //  围栏内的 [^x]: 不算定义；Option 关闭时语法整体不生效
    // ------------------------------------------------------------------

    inline void TestFootnoteBoundaries()
    {
        // 围栏内的定义行按代码原样保留；引用因此未定义 → 字面文本、无小节
        const String fenced = Lines({
            "```",
            "[^1]: not a definition",
            "```",
            "",
            "Body[^1].",
        });
        const String actualFenced = MarkdownRenderer::ToHtml(fenced);
        CHECK(actualFenced == String(
            "<pre><code>[^1]: not a definition\n</code></pre>\n<p>Body[^1].</p>"));

        // FootnotesEnabled=false：脚注机件不参与解析，CommonMark 基础规则
        // 接管——定义行 [^1]: Hidden. 是合法**链接定义**（label "^1"），
        // 引用 [^1] 按 shortcut 引用链接渲染（链接文本为 ^1，无方括号）
        MarkdownRenderer::Options disabled;
        disabled.FootnotesEnabled = false;
        const String document = Lines({
            "Text[^1].",
            "",
            "[^1]: Hidden.",
        });
        const String actualDisabled = MarkdownRenderer::ToHtml(document, disabled);
        CHECK(actualDisabled == String(
            "<p>Text<a href=\"Hidden.\">^1</a>.</p>"));
    }

    // ------------------------------------------------------------------
    //  无脚注输入的回归锁：输出与启用前逐字节一致
    // ------------------------------------------------------------------

    inline void TestFootnoteRegression()
    {
        const String plain = Lines({
            "# Title",
            "",
            "Body **bold** and `code`.",
        });
        const String expected = String(
            "<h1>Title</h1>\n<p>Body <strong>bold</strong> and <code>code</code>.</p>");
        CHECK(MarkdownRenderer::ToHtml(plain) == expected);
        CHECK(MarkdownRenderer::ToHtml(String("")) == String(""));
    }
}

/// <summary>
/// 第 133 轮测试入口：Markdown 脚注引用/定义/小节输出与边界语义。
/// </summary>
inline void TestRound133()
{
    Round133Detail::TestFootnoteBasic();
    Round133Detail::TestFootnoteNumbering();
    Round133Detail::TestFootnoteReuseAndDropping();
    Round133Detail::TestFootnoteContentBlocks();
    Round133Detail::TestFootnoteBoundaries();
    Round133Detail::TestFootnoteRegression();
}
