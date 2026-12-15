// ============================================================================
//  第 500 批：脚本 try / catch / throw
//  oracle：throw 数值/字符串/对象、catch 绑定与无绑定、执行流在 throw 处中断、
//  嵌套 try 重抛、跨函数调用展开帧、break/continue/return 离开 try 时清理
//  处理器、未捕获异常返回失败并带值文本、finally/缺少 catch 的诊断。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound500()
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

    CHECK_SECTION("本体500 / 基本捕获");
    {
        ScriptResult result;
        CHECK(evaluate("var r = 0; try { throw 42; r = 1; } catch (e) { r = e; } r", result));
        CHECK(result.Value.AsNumber() == 42.0);

        CHECK(evaluate("var r = ''; try { throw 'boom'; } catch (e) { r = e; } r", result));
        CHECK(result.Value.AsString() == String("boom"));

        CHECK(evaluate("var r = 0; try { throw {code: 7}; } catch (e) { r = e.code; } r", result));
        CHECK(result.Value.AsNumber() == 7.0);
    }

    CHECK_SECTION("本体500 / 无绑定与作用域");
    {
        ScriptResult result;
        CHECK(evaluate("var r = 0; try { throw 1; } catch { r = 9; } r", result));
        CHECK(result.Value.AsNumber() == 9.0);

        // catch 形参只在该块内遮蔽外层同名变量
        CHECK(evaluate("var e = 'outer'; try { throw 1; } catch (e) { } e", result));
        CHECK(result.Value.AsString() == String("outer"));
    }

    CHECK_SECTION("本体500 / 嵌套与重抛");
    {
        ScriptResult result;
        CHECK(evaluate("var log = '';"
                       "try { try { throw 'x'; } catch (e) { log += 'i'; throw e; } }"
                       "catch (e2) { log += e2; }"
                       "log", result));
        CHECK(result.Value.AsString() == String("ix"));

        // 内层已捕获的异常不会泄漏到外层
        CHECK(evaluate("var log = '';"
                       "try { try { throw 1; } catch (e) { log += 'a'; } log += 'b'; }"
                       "catch (e2) { log += 'c'; }"
                       "log", result));
        CHECK(result.Value.AsString() == String("ab"));
    }

    CHECK_SECTION("本体500 / 跨函数展开");
    {
        ScriptResult result;
        CHECK(evaluate("function boom() { throw 'bad'; }"
                       "var r = ''; try { boom(); r = 'no'; } catch (e) { r = e; } r", result));
        CHECK(result.Value.AsString() == String("bad"));

        CHECK(evaluate("function inner() { throw 5; }"
                       "function outer() { inner(); return 1; }"
                       "var r = 0; try { outer(); } catch (e) { r = e; } r", result));
        CHECK(result.Value.AsNumber() == 5.0);
    }

    CHECK_SECTION("本体500 / 离开 try 的处理器清理");
    {
        ScriptResult result;
        CHECK(evaluate("var n = 0;"
                       "for (var i = 0; i < 3; i++) {"
                       "  try { if (i === 1) break; n++; } catch (e) { }"
                       "}"
                       "n", result));
        CHECK(result.Value.AsNumber() == 1.0);

        CHECK(evaluate("var n = 0;"
                       "for (var i = 0; i < 4; i++) {"
                       "  try { if (i % 2 === 0) continue; n++; } catch (e) { }"
                       "}"
                       "n", result));
        CHECK(result.Value.AsNumber() == 2.0);

        // return 离开 try 后，函数外再抛出不应被旧处理器接住
        CHECK(evaluate("function f() { try { return 7; } catch (e) { return 8; } }"
                       "var r = f();"
                       "var caught = false;"
                       "try { throw 'outside'; } catch (e) { caught = true; }"
                       "r + (caught ? 1 : 0)", result));
        CHECK(result.Value.AsNumber() == 8.0);
    }

    CHECK_SECTION("本体500 / 未捕获与诊断");
    {
        ScriptResult result;
        CHECK(evaluate("function f() { throw 'oops'; } f();", result) == false);
        CHECK(result.Error.Length() != 0);
        CHECK(result.Error.Contains(String("oops")));

        CHECK(evaluate("throw 3;", result) == false);
        CHECK(result.Error.Contains(String("uncaught exception")));

        CHECK(evaluate("try { } finally { }", result) == false);
        CHECK(result.Error.Contains(String("finally")));

        CHECK(evaluate("try { }", result) == false);
        CHECK(result.Error.Contains(String("catch")));
    }
}
