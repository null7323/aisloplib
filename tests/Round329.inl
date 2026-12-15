// ============================================================================
//  第 329 批：GUI 代码生成（HTML）+ 脚本驱动 UI 动作（2 文件 / 5 能力）
//  UiMarkup → 布局 → HTML；TypedScript 编译 → 点击执行 → 写回控件。
// ============================================================================
#include "../ASL/Gui/UiHtmlGenerator.h"
#include "../ASL/Gui/UiScriptBinding.h"

namespace
{
    /// <summary>构建一个含标题与按钮的小文档。</summary>
    bool BuildDemoDocument(ASL::CodeDom::UiMarkupDocument& document)
    {
        const char* source =
            "StackPanel spacing=8 padding=12 width=320 height=200 {"
            "  TextBlock text=\"Hello & world\" name=title"
            "  Button text=\"Run\" name=go"
            "}";
        ASL::CodeDom::UiMarkupDiagnostic diagnostic;
        return ASL::CodeDom::UiMarkup::Build(ASL::StringView(source), document, diagnostic);
    }
}

void TestRound329()
{
    using namespace ::ASL;
    using namespace ::ASL::Gui;

    CHECK_SECTION("本体329 / 控件树生成 HTML");
    {
        CodeDom::UiMarkupDocument document;
        CHECK(BuildDemoDocument(document));
        UiRuntime runtime(std::move(document));
        const String html = UiHtmlGenerator::Generate(runtime, 320.0f, 200.0f,
                                                       StringView("Demo"));
        // 骨架与尺寸
        CHECK(html.IndexOf(StringView("<meta charset=\"utf-8\">")) != static_cast<SizeType>(-1));
        CHECK(html.IndexOf(StringView("width:320px")) != static_cast<SizeType>(-1));
        CHECK(html.IndexOf(StringView("<title>Demo</title>")) != static_cast<SizeType>(-1));
        // 控件语义类名
        CHECK(html.IndexOf(StringView("xcl-ui textblock")) != static_cast<SizeType>(-1));
        CHECK(html.IndexOf(StringView("xcl-ui button")) != static_cast<SizeType>(-1));
        // 文本经 HTML 转义
        CHECK(html.IndexOf(StringView("Hello &amp; world")) != static_cast<SizeType>(-1));
        // 按钮文本
        CHECK(html.IndexOf(StringView(">Run</div>")) != static_cast<SizeType>(-1));
    }

    CHECK_SECTION("本体329 / 脚本动作写回控件");
    {
        CodeDom::UiMarkupDocument document;
        CHECK(BuildDemoDocument(document));
        UiRuntime runtime(std::move(document));
        runtime.Layout(320.0f, 200.0f);

        UiScriptBinding binding;
        CHECK(binding.Attach(runtime, StringView("go"),
                              StringView("let result: int = 40 + 2;"),
                              StringView("title")));
        CHECK(binding.LastSucceeded());
        // 按钮位于 y=34..62，点击 (100,45)
        CHECK(runtime.ClickAt(100.0f, 45.0f));
        CHECK(binding.LastSucceeded());
        auto* block = dynamic_cast<Graphics::Ui::TextBlock*>(runtime.Find(StringView("title")));
        CHECK(block != nullptr);
        if (block != nullptr) { CHECK(block->Text() == String("42")); }

        // 再次点击仍然有效（脚本可重复执行）
        CHECK(runtime.ClickAt(100.0f, 45.0f));
        if (block != nullptr) { CHECK(block->Text() == String("42")); }
    }

    CHECK_SECTION("本体329 / 浮点、布尔与错误路径");
    {
        CodeDom::UiMarkupDocument document;
        CHECK(BuildDemoDocument(document));
        UiRuntime runtime(std::move(document));
        runtime.Layout(320.0f, 200.0f);
        auto* block = dynamic_cast<Graphics::Ui::TextBlock*>(runtime.Find(StringView("title")));
        CHECK(block != nullptr);

        UiScriptBinding floatBinding;
        CHECK(floatBinding.Attach(runtime, StringView("go"),
                                   StringView("let result: float = 1.5 + 0.25;"),
                                   StringView("title")));
        CHECK(floatBinding.Execute());
        if (block != nullptr) { CHECK(block->Text() == String("1.75")); }

        UiScriptBinding boolBinding;
        CHECK(boolBinding.Attach(runtime, StringView("go"),
                                  StringView("let result: bool = 1 < 2;"),
                                  StringView("title")));
        CHECK(boolBinding.Execute());
        if (block != nullptr) { CHECK(block->Text() == String("true")); }

        // 编译错误：Attach 失败，诊断非空
        UiScriptBinding broken;
        CHECK(!broken.Attach(runtime, StringView("go"), StringView("let x: int = ;"),
                              StringView("title")));

        // 没有结果变量：执行成功但不改控件
        UiScriptBinding silent;
        CHECK(silent.Attach(runtime, StringView("go"), StringView("let other: int = 1;"),
                             StringView("title")));
        const String before = block != nullptr ? block->Text() : String();
        CHECK(silent.Execute());
        if (block != nullptr) { CHECK(block->Text() == before); }

        // 空脚本也应当可以编译（顶层为空）
        UiScriptBinding empty;
        CHECK(empty.Attach(runtime, StringView("go"), StringView(""), StringView("title")));
    }
}
