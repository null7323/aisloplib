// ============================================================================
//  第 134 轮：Markdown 定义列表（term + ": 定义" → dl/dt/dd）
//  PHP Markdown Extra / Pandoc 语义。期望 HTML 全部手工推导，全量串相等
//  断言；紧/松两种形态的 <p> 包装规则一并锁定。
// ============================================================================
#include "../ASL/Text/MarkdownRenderer.h"

namespace Round134Detail
{
    using Text::MarkdownRenderer;

    /// <summary>把多行输入拼成字符串（\n 连接）。</summary>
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
    //  基本：单 term 单定义（紧凑）
    // ------------------------------------------------------------------

    inline void TestDefinitionListBasic()
    {
        const String document = Lines({
            "Term",
            ": Definition text.",
        });
        CHECK(MarkdownRenderer::ToHtml(document) ==
              String("<dl>\n<dt>Term</dt>\n<dd>Definition text.</dd>\n</dl>"));
    }

    // ------------------------------------------------------------------
    //  多 term 共享一条定义；一条 term 多条定义
    // ------------------------------------------------------------------

    inline void TestDefinitionListGrouping()
    {
        // 两个 term 共享同一条定义
        const String shared = Lines({
            "Term 1",
            "Term 2",
            ": One definition.",
        });
        CHECK(MarkdownRenderer::ToHtml(shared) == String(
            "<dl>\n<dt>Term 1</dt>\n<dt>Term 2</dt>\n<dd>One definition.</dd>\n</dl>"));

        // 一条 term 两条定义
        const String multi = Lines({
            "Term",
            ": First.",
            ": Second.",
        });
        CHECK(MarkdownRenderer::ToHtml(multi) == String(
            "<dl>\n<dt>Term</dt>\n<dd>First.</dd>\n<dd>Second.</dd>\n</dl>"));

        // 定义之后再来一个新 term 组（前瞻成立才继续列表）
        const String groups = Lines({
            "Alpha",
            ": Alpha means alpha.",
            "Beta",
            ": Beta means beta.",
        });
        CHECK(MarkdownRenderer::ToHtml(groups) == String(
            "<dl>\n<dt>Alpha</dt>\n<dd>Alpha means alpha.</dd>\n"
            "<dt>Beta</dt>\n<dd>Beta means beta.</dd>\n</dl>"));
    }

    // ------------------------------------------------------------------
    //  多行定义（缩进 ≥4 延续）与行内语法
    // ------------------------------------------------------------------

    inline void TestDefinitionListContinuation()
    {
        // 延续行（缩进 4 空格）并入同一 dd；紧凑时剥外层 <p>，软换行保留 \n
        const String continued = Lines({
            "Install",
            ": Run the setup",
            "    program and wait.",
        });
        CHECK(MarkdownRenderer::ToHtml(continued) == String(
            "<dl>\n<dt>Install</dt>\n<dd>Run the setup\nprogram and wait.</dd>\n</dl>"));

        // term 与 dd 内容里的行内语法照常渲染
        const String styled = Lines({
            "**API**",
            ": The `Parse` entry point — see *docs*.",
        });
        CHECK(MarkdownRenderer::ToHtml(styled) == String(
            "<dl>\n<dt><strong>API</strong></dt>\n<dd>The <code>Parse</code> entry "
            "point — see <em>docs</em>.</dd>\n</dl>"));

        // dd 里的脚注引用照常编号（与第 133 轮的注册表互通）
        const String withNote = Lines({
            "Compiler",
            ": Uses ASL[^xcl].",
            "",
            "[^xcl]: The whole library.",
        });
        CHECK(MarkdownRenderer::ToHtml(withNote) == String(
            "<dl>\n<dt>Compiler</dt>\n<dd>Uses ASL<sup class=\"footnote-ref\">"
            "<a href=\"#fn-1\" id=\"fnref-1\">[1]</a></sup>.</dd>\n</dl>\n"
            "<hr />\n<section class=\"footnotes\">\n<ol>\n"
            "<li id=\"fn-1\"><p>The whole library.</p>"
            "<a href=\"#fnref-1\" class=\"footnote-back\">\xE2\x86\xA9</a></li>\n"
            "</ol>\n</section>"));
    }

    // ------------------------------------------------------------------
    //  松散形态：item 间空行 → 保留 <p> 包装
    // ------------------------------------------------------------------

    inline void TestDefinitionListLoose()
    {
        const String loose = Lines({
            "Term",
            "",
            ": Definition.",
        });
        CHECK(MarkdownRenderer::ToHtml(loose) == String(
            "<dl>\n<dt>Term</dt>\n<dd><p>Definition.</p></dd>\n</dl>"));

        // 多段 dd（定义内空行分隔）：多个 <p>
        const String multiparagraph = Lines({
            "Term",
            ": First part.",
            "",
            "    Second part.",
        });
        CHECK(MarkdownRenderer::ToHtml(multiparagraph) == String(
            "<dl>\n<dt>Term</dt>\n<dd><p>First part.</p>\n<p>Second part.</p></dd>\n</dl>"));
    }

    // ------------------------------------------------------------------
    //  边界：不成对的 ": " 行回落段落；冒号开头的普通文本不被误吞
    // ------------------------------------------------------------------

    inline void TestDefinitionListBoundaries()
    {
        // 块起始就是 ": " 行（前面没有 term）→ 不构成定义列表 → 普通段落
        const String orphan = Lines({
            ": Just a colon line.",
        });
        CHECK(MarkdownRenderer::ToHtml(orphan) ==
              String("<p>: Just a colon line.</p>"));

        // ":abc"（冒号后无空白）不是定义行 → term 前瞻失败 → 全部按段落
        const String tightColon = Lines({
            "Note",
            ":abc is not a marker.",
        });
        CHECK(MarkdownRenderer::ToHtml(tightColon) == String(
            "<p>Note\n:abc is not a marker.</p>"));

        // DL 之后的普通段落正常接续（前瞻失败 → 列表结束、交还主循环）
        const String followed = Lines({
            "Term",
            ": Definition.",
            "",
            "A later paragraph.",
        });
        CHECK(MarkdownRenderer::ToHtml(followed) == String(
            "<dl>\n<dt>Term</dt>\n<dd>Definition.</dd>\n</dl>\n<p>A later paragraph.</p>"));

        // 引用块内的定义列表（递归容器同样生效）
        const String inQuote = Lines({
            "> Term",
            "> : Defined inside.",
        });
        CHECK(MarkdownRenderer::ToHtml(inQuote) == String(
            "<blockquote>\n<dl>\n<dt>Term</dt>\n<dd>Defined inside.</dd>\n</dl>\n</blockquote>"));
    }
}

/// <summary>
/// 第 134 轮测试入口：Markdown 定义列表（分组/延续/紧松/边界/容器递归）。
/// </summary>
inline void TestRound134()
{
    Round134Detail::TestDefinitionListBasic();
    Round134Detail::TestDefinitionListGrouping();
    Round134Detail::TestDefinitionListContinuation();
    Round134Detail::TestDefinitionListLoose();
    Round134Detail::TestDefinitionListBoundaries();
}
