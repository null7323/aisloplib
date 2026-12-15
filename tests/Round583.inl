// ============================================================================
//  第 583 批：Markdown 子集解析（HTML / 纯文本）
//  oracle：HTML 转义、行内强调/代码/链接、块级标题/列表/引用/围栏代码/
//          分隔线/段落合并、CRLF、纯文本降级。
// ============================================================================
#include "../ASL/Formats/Markdown.h"

static void TestRound583()
{
    using namespace ASL;
    using namespace ASL::Formats;

    CHECK_SECTION("Markdown583 / HTML 转义与行内标记");
    {
        CHECK(Markdown::EscapeHtml(StringView("<a href=\"x\">&'")) ==
              String("&lt;a href=&quot;x&quot;&gt;&amp;&#39;"));
        CHECK(Markdown::EscapeHtml(StringView("")) == String(""));
        CHECK(Markdown::InlineToHtml(StringView("**bold**")) ==
              String("<strong>bold</strong>"));
        CHECK(Markdown::InlineToHtml(StringView("*it*")) == String("<em>it</em>"));
        CHECK(Markdown::InlineToHtml(StringView("_it_")) == String("<em>it</em>"));
        CHECK(Markdown::InlineToHtml(StringView("`a<b`")) ==
              String("<code>a&lt;b</code>"));
        CHECK(Markdown::InlineToHtml(StringView("[Google](https://x.com)")) ==
              String("<a href=\"https://x.com\">Google</a>"));
        CHECK(Markdown::InlineToHtml(StringView("a & b")) == String("a &amp; b"));
        CHECK(Markdown::InlineToHtml(StringView("**a*b*c**")) ==
              String("<strong>a<em>b</em>c</strong>"));
        // 未闭合标记按普通文本输出
        CHECK(Markdown::InlineToHtml(StringView("**x")) == String("**x"));
        CHECK(Markdown::InlineToHtml(StringView("`x")) == String("`x"));
        CHECK(Markdown::InlineToHtml(StringView("[x](y")) == String("[x](y"));
    }

    CHECK_SECTION("Markdown583 / 块级：标题/段落/分隔线");
    {
        CHECK(Markdown::ToHtml(StringView("# Title")) == String("<h1>Title</h1>\n"));
        CHECK(Markdown::ToHtml(StringView("## Sub **b**")) ==
              String("<h2>Sub <strong>b</strong></h2>\n"));
        CHECK(Markdown::ToHtml(StringView("###### Deep")) ==
              String("<h6>Deep</h6>\n"));
        // 连续非空行合并为一个段落
        CHECK(Markdown::ToHtml(StringView("one\ntwo\n\nnext")) ==
              String("<p>one two</p>\n<p>next</p>\n"));
        CHECK(Markdown::ToHtml(StringView("---")) == String("<hr>\n"));
        CHECK(Markdown::ToHtml(StringView("***")) == String("<hr>\n"));
        CHECK(Markdown::ToHtml(StringView("")) == String(""));
        MarkdownOptions xhtml;
        xhtml.XhtmlSelfClosing = true;
        CHECK(Markdown::ToHtml(StringView("___"), xhtml) == String("<hr/>\n"));
        CHECK(Markdown::ToHtml(StringView("# A\r\nB")) ==
              String("<h1>A</h1>\n<p>B</p>\n"));
    }

    CHECK_SECTION("Markdown583 / 块级：列表/引用/围栏代码");
    {
        CHECK(Markdown::ToHtml(StringView("- a\n- b\n\nc")) ==
              String("<ul>\n<li>a</li>\n<li>b</li>\n</ul>\n<p>c</p>\n"));
        CHECK(Markdown::ToHtml(StringView("* x\n+ y")) ==
              String("<ul>\n<li>x</li>\n<li>y</li>\n</ul>\n"));
        CHECK(Markdown::ToHtml(StringView("1. a\n2. b")) ==
              String("<ol>\n<li>a</li>\n<li>b</li>\n</ol>\n"));
        CHECK(Markdown::ToHtml(StringView("> quote **b**")) ==
              String("<blockquote><p>quote <strong>b</strong></p></blockquote>\n"));
        CHECK(Markdown::ToHtml(StringView("```cpp\nint a;\n```")) ==
              String("<pre><code class=\"language-cpp\">int a;\n</code></pre>\n"));
        CHECK(Markdown::ToHtml(StringView("```\n<b> & c\n```")) ==
              String("<pre><code>&lt;b&gt; &amp; c\n</code></pre>\n"));
        // 未闭合围栏在文末自动收尾
        CHECK(Markdown::ToHtml(StringView("```\nabc")) ==
              String("<pre><code>abc\n</code></pre>\n"));
        CHECK(Markdown::ToHtml(StringView("- a\n1. b")) ==
              String("<ul>\n<li>a</li>\n</ul>\n<ol>\n<li>b</li>\n</ol>\n"));
    }

    CHECK_SECTION("Markdown583 / 纯文本降级");
    {
        CHECK(Markdown::ToPlainText(StringView(
              "# T\n\n- a\n- **b**\n\n> q\n\n[L](u) and `c`")) ==
              String("T\n\na\nb\n\nq\n\nL and c\n"));
        CHECK(Markdown::ToPlainText(StringView("```\ncode **x**\n```")) ==
              String("code **x**\n"));
        CHECK(Markdown::ToPlainText(StringView("1. one\n2. two")) ==
              String("one\ntwo\n"));
        CHECK(Markdown::ToPlainText(StringView("---\nkeep")) == String("keep\n"));
        CHECK(Markdown::ToPlainText(StringView("")) == String(""));
        CHECK(Markdown::ToPlainText(StringView("_a_ *b*")) == String("a b\n"));
    }
}
