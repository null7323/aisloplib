// ============================================================================
//  第 331 批：VM 改造 + 本机/虚拟机互操作（2 文件 / 6 能力）
//  1) 顶层 let/var 进入全局表，宿主可读、可取箭头函数；
//  2) NativeInterop：类型化宿主函数注册、脚本闭包可重复调用；
//  3) WebAppHost::BindHandler：闭包作为事件处理器（可捕获状态）。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"
#include "../ASL/Gui/WebAppHost.h"

#include <cmath>
#include <memory>

void TestRound331()
{
    using namespace ::ASL;
    using namespace ::ASL::Scripting;

    CHECK_SECTION("本体331 / 顶层 let/var 可被宿主读取");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                          StringView("let n = 5; var m = 6; const k = 7;"), result));
        CHECK(engine.GetGlobal(StringView("n")).Type() == ScriptType::Number);
        CHECK(engine.GetGlobal(StringView("n")).AsNumber() == 5.0);
        CHECK(engine.GetGlobal(StringView("m")).AsNumber() == 6.0);
        CHECK(engine.GetGlobal(StringView("k")).AsNumber() == 7.0);
    }

    CHECK_SECTION("本体331 / 函数表达式与箭头函数可被宿主调用");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                          StringView("let f = (x) => x * 2;"
                                     "let g = function(a, b) { return a + b; };"), result));
        const ScriptValue arrow = engine.GetGlobal(StringView("f"));
        const ScriptValue expression = engine.GetGlobal(StringView("g"));
        CHECK(arrow.Type() == ScriptType::Function);
        CHECK(expression.Type() == ScriptType::Function);

        ScriptModule empty;
        ScriptResult callResult;
        CHECK(engine.Invoke(empty, arrow, std::vector<ScriptValue>{ScriptValue::Number(21)},
                             callResult));
        CHECK(callResult.Value.AsNumber() == 42.0);
        CHECK(engine.Invoke(empty, expression,
                             std::vector<ScriptValue>{ScriptValue::Number(2),
                                                      ScriptValue::Number(3)},
                             callResult));
        CHECK(callResult.Value.AsNumber() == 5.0);
    }

    CHECK_SECTION("本体331 / 类型化宿主函数与脚本闭包");
    {
        ScriptEngine engine;
        RegisterTyped(engine, StringView("repeat"),
                      [](int times, String text) -> String
                      {
                          String output;
                          for (int i = 0; i < times; ++i) { output += text; }
                          return output;
                      });
        RegisterTyped(engine, StringView("bump"), [](int value) -> int { return value + 1; });

        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                          StringView("let text = repeat(3, \"ab\");"
                                     "let next = bump(41);"
                                     "let make = (k) => (x) => x * k;"), result));
        CHECK(engine.GetGlobal(StringView("text")).AsString() == String("ababab"));
        CHECK(engine.GetGlobal(StringView("next")).AsNumber() == 42.0);

        // 宿主重复调用闭包（携带模块所有权）
        auto module = std::make_shared<ScriptModule>(engine.Compile(
            ScriptLanguage::JavaScript, StringView("let f = (x) => x + 1;")));
        ScriptResult runResult;
        CHECK(engine.Execute(*module, runResult));
        ScriptCallable callable(module, engine.GetGlobal(StringView("f")));
        CHECK(callable.IsValid());
        ScriptResult callResult;
        CHECK(callable.Call(engine, callResult, 41));
        CHECK(callResult.Value.AsNumber() == 42.0);
        CHECK(callable.Call(engine, callResult, 0));
        CHECK(callResult.Value.AsNumber() == 1.0);

        // 空可调用对象安全失败
        ScriptCallable empty;
        CHECK(!empty.IsValid());
        CHECK(!empty.Call(engine, callResult));
    }

    CHECK_SECTION("本体331 / 闭包作为 UI 事件处理器（捕获状态）");
    {
        Gui::WebAppHost app;
        const char* markup =
            "StackPanel spacing=8 padding=12 width=320 height=200 {"
            "  TextBlock text=\"0\" name=count"
            "  Button text=\"+2\" name=inc"
            "}";
        CHECK(app.Load(StringView(markup), 320.0f, 200.0f));
        auto* button = app.Runtime().Find(StringView("inc"));
        CHECK(button != nullptr);
        const auto bounds = button->Bounds();
        const float x = bounds.X + bounds.Width * 0.5f;
        const float y = bounds.Y + bounds.Height * 0.5f;

        CHECK(app.BindHandler(StringView("inc"), StringView(
            "let step = 2;"
            "() => { uiSetNumber(\"count\", uiGetNumber(\"count\") + step); }")));
        CHECK(app.ClickAt(x, y));
        CHECK(app.ClickAt(x, y));

        auto* label = dynamic_cast<Graphics::Ui::TextBlock*>(
            app.Runtime().Find(StringView("count")));
        CHECK(label != nullptr);
        if (label != nullptr) { CHECK(label->Text() == String("4")); }

        // 命名函数同样可绑定
        CHECK(app.BindHandler(StringView("inc"), StringView(
            "function handler() { uiSetNumber(\"count\", 100); }")));
        CHECK(app.ClickAt(x, y));
        if (label != nullptr) { CHECK(label->Text() == String("100")); }

        // 不产生函数值 → 失败
        CHECK(!app.BindHandler(StringView("inc"), StringView("let x = 1;")));
        CHECK(!app.LastError().IsEmpty());
        // 语法错误 → 失败（缺表达式，编译期即报错）
        CHECK(!app.BindHandler(StringView("inc"), StringView("let x = ;")));
    }
}
