// ============================================================================
//  第 315 轮：静态类型迷你语言 / GUI 标记代码生成 / UI 运行时
//  语言测试用已知数值与错误路径；GUI 用实时控件树 + 生成代码文本双重验证。
// ============================================================================
#include "../ASL/Scripting/TypedScript.h"
#include "../ASL/CodeDom/UiMarkup.h"
#include "../ASL/Gui/UiRuntime.h"

#include <cmath>

namespace
{
    /// <summary>侧效：编译并运行，成功时取全局 x。</summary>
    bool RunTyped315(const char* source, ::ASL::Scripting::TsValue& x,
                     ::ASL::Scripting::TsDiagnostic& diagnostic)
    {
        using namespace ::ASL;
        using namespace ::ASL::Scripting;
        TypedScriptProgram program;
        if (!TypedScriptProgram::Compile(StringView(source), program, diagnostic))
        {
            return false;
        }
        if (!program.Run(diagnostic)) { return false; }
        return program.GetGlobal(StringView("x"), x);
    }
}  // namespace

void TestRound315()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Scripting;
    using CodeDom::UiMarkup;
    using CodeDom::UiMarkupDiagnostic;
    using CodeDom::UiMarkupDocument;
    using Gui::UiRuntime;

    CHECK_SECTION("Scripting315 / 递归函数与整数运算");
    {
        TsDiagnostic diagnostic;
        TsValue value;
        CHECK(RunTyped315(
            "fn fact(n: int) -> int { if (n <= 1) { return 1; } return n * fact(n - 1); }"
            "let x: int = fact(5);", value, diagnostic));
        CHECK(value.Type == TsType::Int);
        CHECK(value.Int == 120);

        CHECK(RunTyped315(
            "fn fib(n: int) -> int { if (n < 2) { return n; }"
            " return fib(n - 1) + fib(n - 2); }"
            "let x: int = fib(10);", value, diagnostic));
        CHECK(value.Int == 55);

        CHECK(RunTyped315(
            "let x: int = 7 % 4;", value, diagnostic));
        CHECK(value.Int == 3);
        CHECK(RunTyped315(
            "let a: int = 5; let b: int = 2; let x: int = a / b;", value, diagnostic));
        CHECK(value.Int == 2);
    }

    CHECK_SECTION("Scripting315 / 浮点提升与 while 循环");
    {
        TsDiagnostic diagnostic;
        TsValue value;
        CHECK(RunTyped315(
            "let x: float = 1.5; let i: int = 0;"
            "while (i < 3) { x = x + 0.5; i = i + 1; }", value, diagnostic));
        CHECK(value.Type == TsType::Float);
        CHECK(std::fabs(value.Float - 3.0) <= 1.0e-9);

        CHECK(RunTyped315(
            "fn half(v: float) -> float { return v / 2; }"
            "let x: float = half(3);", value, diagnostic));
        CHECK(std::fabs(value.Float - 1.5) <= 1.0e-9);

        CHECK(RunTyped315(
            "let a: int = 1; let b: float = 0.25; let x: float = a + b * 2.0;",
            value, diagnostic));
        CHECK(std::fabs(value.Float - 1.5) <= 1.0e-9);
    }

    CHECK_SECTION("Scripting315 / 逻辑优先级与全局变量");
    {
        TsDiagnostic diagnostic;
        TsValue value;
        CHECK(RunTyped315(
            "let a: bool = true || false && false;"
            "let x: int = 0; if (a) { x = 1; }", value, diagnostic));
        CHECK(value.Int == 1);

        CHECK(RunTyped315(
            "let g: int = 2;"
            "fn bump() -> int { g = g + 1; return g; }"
            "let x: int = bump();", value, diagnostic));
        CHECK(value.Int == 3);

        // 无 return 的函数按类型零值返回。
        CHECK(RunTyped315(
            "fn nothing() -> int { let y: int = 1; }"
            "let x: int = nothing();", value, diagnostic));
        CHECK(value.Int == 0);
    }

    CHECK_SECTION("Scripting315 / 类型检查失败路径");
    {
        TypedScriptProgram program;
        TsDiagnostic diagnostic;
        CHECK(!TypedScriptProgram::Compile(
            StringView("let x: int = 1.5;"), program, diagnostic));
        CHECK(diagnostic.Message.Length() > 0);
        CHECK(!TypedScriptProgram::Compile(
            StringView("let x: int = y;"), program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("let x: int = 1; let x: int = 2;"), program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("if (1) { let x: int = 1; }"), program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("fn f(a: int) -> int { return a; } let x: int = f();"),
            program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("fn f() -> int { return 1.5; } let x: int = f();"),
            program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("fn f() -> int { return 1; } let x: bool = f();"),
            program, diagnostic));
        CHECK(!TypedScriptProgram::Compile(
            StringView("let x: nope = 1;"), program, diagnostic));
    }

    CHECK_SECTION("Scripting315 / 运行时错误与步数上限");
    {
        TypedScriptProgram program;
        TsDiagnostic diagnostic;
        CHECK(TypedScriptProgram::Compile(
            StringView("let a: int = 0; let x: int = 10 / a;"), program, diagnostic));
        CHECK(!program.Run(diagnostic));
        CHECK(diagnostic.Message.Length() > 0);

        CHECK(TypedScriptProgram::Compile(
            StringView("let i: int = 0; while (i < 100) { i = i + 1; }"),
            program, diagnostic));
        CHECK(!program.Run(diagnostic, 10));
        CHECK(diagnostic.Message.Length() > 0);

        // 正常预算下可完成。
        CHECK(TypedScriptProgram::Compile(
            StringView("let i: int = 0; while (i < 100) { i = i + 1; }"),
            program, diagnostic));
        CHECK(program.Run(diagnostic, 100000));
        TsValue value;
        CHECK(program.GetGlobal(StringView("i"), value));
        CHECK(value.Int == 100);
    }

    CHECK_SECTION("CodeDom315 / GUI 标记构建控件树");
    {
        const char* source =
            "StackPanel spacing=8 padding=12 width=320 height=200 {"
            "  TextBlock text=\"Hello\" fontScale=2 name=title"
            "  Button text=\"OK\" name=ok"
            "  TextBox placeholder=\"Name\" name=input"
            "  CheckBox text=\"Flag\" checked=true name=flag"
            "  Slider value=0.5 name=level"
            "}";
        UiMarkupDocument document;
        UiMarkupDiagnostic diagnostic;
        CHECK(UiMarkup::Build(StringView(source), document, diagnostic));
        CHECK(document.Root != nullptr);
        auto* panel = dynamic_cast<Graphics::Ui::StackPanel*>(document.Root.get());
        CHECK(panel != nullptr);
        if (panel != nullptr)
        {
            CHECK(panel->Children().size() == 5u);
        }
        CHECK(document.Names.size() == 5u);
        auto* title = dynamic_cast<Graphics::Ui::TextBlock*>(
            document.Find(StringView("title")));
        CHECK(title != nullptr);
        if (title != nullptr)
        {
            CHECK(title->Text() == StringView("Hello"));
        }
        auto* button = dynamic_cast<Graphics::Ui::Button*>(
            document.Find(StringView("ok")));
        CHECK(button != nullptr);
        if (button != nullptr) { CHECK(button->Text() == StringView("OK")); }
        auto* input = dynamic_cast<Graphics::Ui::TextBox*>(
            document.Find(StringView("input")));
        CHECK(input != nullptr);
        auto* flag = dynamic_cast<Graphics::Ui::CheckBox*>(
            document.Find(StringView("flag")));
        CHECK(flag != nullptr);
        auto* level = dynamic_cast<Graphics::Ui::Slider*>(
            document.Find(StringView("level")));
        CHECK(level != nullptr);
    }

    CHECK_SECTION("CodeDom315 / GUI 代码生成");
    {
        const char* source =
            "StackPanel spacing=8 padding=12 width=320 {"
            "  TextBlock text=\"Hello\" name=title"
            "  Button text=\"OK\" name=ok"
            "}";
        String code;
        UiMarkupDiagnostic diagnostic;
        CHECK(UiMarkup::GenerateCpp(StringView(source), code, diagnostic));
        const StringView view(code);
        CHECK(view.IndexOf(StringView("auto root = std::make_unique<ASL::Graphics::Ui::StackPanel>();"))
              != StringView::NPos);
        CHECK(view.IndexOf(StringView("root->SetSpacing(8);")) != StringView::NPos);
        CHECK(view.IndexOf(StringView("Thickness(12, 12, 12, 12));")) != StringView::NPos);
        CHECK(view.IndexOf(StringView("auto title = std::make_unique<ASL::Graphics::Ui::TextBlock>(ASL::String(\"Hello\"));"))
              != StringView::NPos);
        CHECK(view.IndexOf(StringView("root->AddChild(std::move(title));")) != StringView::NPos);
        CHECK(view.IndexOf(StringView("return root;")) != StringView::NPos);

        const char* horizontal =
            "StackPanel horizontal=true { TextBlock text=\"A\" }";
        CHECK(UiMarkup::GenerateCpp(StringView(horizontal), code, diagnostic));
        CHECK(StringView(code).IndexOf(StringView("Orientation::Horizontal")) != StringView::NPos);

        const char* scroll =
            "ScrollViewer { TextBlock text=\"Long\" }";
        CHECK(UiMarkup::GenerateCpp(StringView(scroll), code, diagnostic));
        CHECK(StringView(code).IndexOf(StringView("root->SetContent(std::move("))
              != StringView::NPos);
    }

    CHECK_SECTION("CodeDom315 / GUI 标记错误路径");
    {
        UiMarkupDocument document;
        UiMarkupDiagnostic diagnostic;
        CHECK(!UiMarkup::Build(StringView(""), document, diagnostic));
        CHECK(!UiMarkup::Build(StringView("Unknown { }"), document, diagnostic));
        CHECK(!UiMarkup::Build(StringView("StackPanel bogus=1"), document, diagnostic));
        CHECK(!UiMarkup::Build(StringView("StackPanel { TextBlock text=\"A\""),
                               document, diagnostic));
        CHECK(!UiMarkup::Build(
            StringView("StackPanel { TextBlock name=a TextBlock name=a }"),
            document, diagnostic));
        CHECK(!UiMarkup::Build(StringView("TextBlock name=1bad"), document, diagnostic));
        CHECK(!UiMarkup::Build(
            StringView("ScrollViewer { TextBlock TextBlock }"), document, diagnostic));

        // 转义文本。
        CHECK(UiMarkup::Build(
            StringView("TextBlock text=\"a\\\"b\\n\""), document, diagnostic));
        auto* block = dynamic_cast<Graphics::Ui::TextBlock*>(document.Root.get());
        CHECK(block != nullptr);
        if (block != nullptr)
        {
            CHECK(block->Text() == StringView("a\"b\n"));
        }
    }

    CHECK_SECTION("Gui315 / UI 运行时布局、命中与属性");
    {
        const char* source =
            "StackPanel spacing=8 padding=8 width=300 height=200 {"
            "  TextBlock text=\"Title\" name=title"
            "  Button text=\"Run\" name=run"
            "  CheckBox text=\"Enable\" name=flag"
            "  Slider value=0.25 name=level"
            "  ProgressBar value=0.5 name=bar"
            "}";
        UiMarkupDocument document;
        UiMarkupDiagnostic diagnostic;
        CHECK(UiMarkup::Build(StringView(source), document, diagnostic));
        UiRuntime runtime(std::move(document));
        runtime.Layout(300.0f, 200.0f);
        CHECK(runtime.Root() != nullptr);
        if (runtime.Root() != nullptr)
        {
            CHECK(std::fabs(runtime.Root()->Bounds().Width - 300.0f) <= 1.0e-4f);
            CHECK(std::fabs(runtime.Root()->Bounds().Height - 200.0f) <= 1.0e-4f);
        }
        CHECK(runtime.Find(StringView("run")) != nullptr);
        CHECK(runtime.Text(StringView("title")) == StringView("Title"));
        CHECK(runtime.SetText(StringView("title"), StringView("Updated")));
        CHECK(runtime.Text(StringView("title")) == StringView("Updated"));
        CHECK(runtime.SetChecked(StringView("flag"), true));
        CHECK(runtime.SetValue(StringView("level"), 0.75f));
        CHECK(runtime.SetValue(StringView("bar"), 0.9f));
        CHECK(!runtime.SetText(StringView("missing"), StringView("x")));
        CHECK(!runtime.SetChecked(StringView("title"), true));
        CHECK(!runtime.SetValue(StringView("title"), 0.5f));

        int clicks = 0;
        runtime.Bind(StringView("run"), [&clicks]() { ++clicks; });
        auto* run = runtime.Find(StringView("run"));
        CHECK(run != nullptr);
        if (run != nullptr)
        {
            const auto& bounds = run->Bounds();
            CHECK(runtime.ClickAt(bounds.X + bounds.Width * 0.5f,
                                  bounds.Y + bounds.Height * 0.5f));
            CHECK(clicks == 1);
        }
        CHECK(!runtime.ClickAt(-100.0f, -100.0f));
        CHECK(!runtime.Invoke(StringView("missing")));
        CHECK(runtime.Invoke(StringView("run")));
        CHECK(clicks == 2);
    }
}
