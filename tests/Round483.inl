// ============================================================================
//  第 483 批：脚本 —— Brainfuck 语言入口与数组/文本互操作
//  oracle：Run(Brainfuck) 产出输出文本、输入回显；Interop 数组 ↔ vector 双向。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound483()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    CHECK_SECTION("本体483 / Brainfuck 输出");
    {
        ScriptEngine engine;
        ScriptResult result;
        // 8 × 9 = 72 → 'H'
        CHECK(engine.Run(ScriptLanguage::Brainfuck,
                         StringView("++++++++[>+++++++++<-]>."), result));
        CHECK(result.Success);
        CHECK(result.Output == String("H"));
        CHECK(result.Value.IsString());
        CHECK(result.Value.AsString() == String("H"));
    }

    CHECK_SECTION("本体483 / Brainfuck 输入回显");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.RunBrainfuck(StringView(",."), StringView("Z"), result));
        CHECK(result.Success);
        CHECK(result.Output == String("Z"));
    }

    CHECK_SECTION("本体483 / 数组与数值向量");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript, StringView("[1, 2, 3.5]"), result));
        CHECK(result.Success);
        const std::vector<Float64> numbers =
            Interop::ToNumbers(engine.Runtime(), result.Value);
        CHECK(numbers.size() == 3);
        CHECK(numbers[0] == 1.0 && numbers[1] == 2.0 && numbers[2] == 3.5);

        engine.SetGlobal(StringView("nums"),
                         Interop::FromNumbers(engine.Runtime(), {4, 5, 6}));
        ScriptResult sum;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("nums[0] + nums[2]"), sum));
        CHECK(sum.Success && sum.Value.AsNumber() == 10.0);
    }

    CHECK_SECTION("本体483 / 文本数组互操作");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("[\"a\", \"b\"]"), result));
        CHECK(result.Success);
        const std::vector<String> texts =
            Interop::ToTexts(engine.Runtime(), result.Value);
        CHECK(texts.size() == 2 && texts[0] == String("a") && texts[1] == String("b"));

        engine.SetGlobal(StringView("names"),
                         Interop::FromTexts(engine.Runtime(), {"x", "y"}));
        ScriptResult joined;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("names[0] + names[1]"), joined));
        CHECK(joined.Success && joined.Value.AsString() == String("xy"));
    }
}
