// ============================================================================
//  第 519 批：数组 concat / fill / flat
//  oracle：concat 展开数组参数并保留标量、fill 原地区间填充（负下标/越界钳制）
//  且返回原数组、flat 按深度展平并对非数组返回空数组。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound519()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    auto evaluate = [](const char* source, ScriptResult& result) {
        ScriptEngine engine;
        if (!engine.Run(ScriptLanguage::JavaScript, StringView(source), result))
        {
            return false;
        }
        return result.Success;
    };

    CHECK_SECTION("本体519 / concat");
    {
        ScriptResult result;
        CHECK(evaluate("var r = concat([1, 2], [3], 4); r.length", result));
        CHECK(result.Value.AsNumber() == 4.0);
        CHECK(evaluate("concat([1, 2], [3], 4)[2]", result));
        CHECK(result.Value.AsNumber() == 3.0);
        CHECK(evaluate("concat([1, 2], [3], 4)[3]", result));
        CHECK(result.Value.AsNumber() == 4.0);
        CHECK(evaluate("concat([], []).length", result));
        CHECK(result.Value.AsNumber() == 0.0);
    }

    CHECK_SECTION("本体519 / fill");
    {
        ScriptResult result;
        CHECK(evaluate("var a = [1, 2, 3]; fill(a, 0); a[0] + a[1] + a[2]", result));
        CHECK(result.Value.AsNumber() == 0.0);
        CHECK(evaluate("var b = [1, 2, 3]; fill(b, 9, 1); b[0] * 10 + b[1] + b[2]", result));
        CHECK(result.Value.AsNumber() == 28.0);
        CHECK(evaluate("var c = [1, 2, 3, 4]; fill(c, 9, 1, 3); c[0] * 1000 + c[1] * 100 + c[2] * 10 + c[3]", result));
        CHECK(result.Value.AsNumber() == 1994.0);
        CHECK(evaluate("var d = [1, 2, 3]; fill(d, 7, -1); d[0] + d[1] * 10 + d[2] * 100", result));
        CHECK(result.Value.AsNumber() == 721.0);
        CHECK(evaluate("var e = [1, 2]; fill(e, 5, 9); e[0] + e[1]", result));
        CHECK(result.Value.AsNumber() == 3.0);
        CHECK(evaluate("var f = [1]; fill(f, 2) === f", result));
        CHECK(result.Value.AsBoolean());
    }

    CHECK_SECTION("本体519 / flat");
    {
        ScriptResult result;
        CHECK(evaluate("flat([1, [2, [3]]]).length", result));
        CHECK(result.Value.AsNumber() == 3.0);
        CHECK(evaluate("flat([1, [2, [3]]], 2).length", result));
        CHECK(result.Value.AsNumber() == 3.0);
        CHECK(evaluate("flat([1, [2, [3]]], 2)[2]", result));
        CHECK(result.Value.AsNumber() == 3.0);
        CHECK(evaluate("flat([1, [2, [3]]])[1]", result));
        CHECK(result.Value.AsNumber() == 2.0);
        CHECK(evaluate("flat([[1], [2]])[1]", result));
        CHECK(result.Value.AsNumber() == 2.0);
        CHECK(evaluate("flat(1).length", result));
        CHECK(result.Value.AsNumber() == 0.0);
    }
}
