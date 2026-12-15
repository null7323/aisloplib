// ============================================================================
//  第 510 批：标签 break / continue
//  oracle：continue/break 定向到外层标签循环、标签块只接受 break 且跳到块尾、
//  while 标签 continue、无标签 break 仍只跳出内层、switch 标签 break、
//  缺失标签与非循环标签给出编译诊断。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound510()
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

    CHECK_SECTION("本体510 / 标签循环");
    {
        ScriptResult result;
        CHECK(evaluate("var count = 0;"
                       "outer: for (var i = 0; i < 3; i++) {"
                       "  for (var j = 0; j < 3; j++) {"
                       "    if (j === 1) { continue outer; }"
                       "    count++;"
                       "  }"
                       "}"
                       "count", result));
        CHECK(result.Value.AsNumber() == 3.0);

        CHECK(evaluate("var count = 0;"
                       "outer: for (var i = 0; i < 3; i++) {"
                       "  for (var j = 0; j < 3; j++) {"
                       "    if (i === 1 && j === 1) { break outer; }"
                       "    count++;"
                       "  }"
                       "}"
                       "count", result));
        CHECK(result.Value.AsNumber() == 4.0);

        CHECK(evaluate("var i = 0, s = 0;"
                       "outer: while (i < 3) {"
                       "  i++;"
                       "  var j = 0;"
                       "  while (j < 2) { j++; if (i === 2) { continue outer; } s++; }"
                       "}"
                       "s", result));
        CHECK(result.Value.AsNumber() == 4.0);
    }

    CHECK_SECTION("本体510 / 标签块与 switch");
    {
        ScriptResult result;
        CHECK(evaluate("var n = 0;"
                       "blk: { n++; break blk; n += 10; }"
                       "n", result));
        CHECK(result.Value.AsNumber() == 1.0);

        CHECK(evaluate("var s = 0;"
                       "outer: switch (1) {"
                       "  case 1:"
                       "    s = 1;"
                       "    for (var i = 0; i < 3; i++) { if (i === 1) { break outer; } s++; }"
                       "    s = 99;"
                       "    break;"
                       "  default: s = -1;"
                       "}"
                       "s", result));
        CHECK(result.Value.AsNumber() == 2.0);
    }

    CHECK_SECTION("本体510 / 无标签行为不变");
    {
        ScriptResult result;
        CHECK(evaluate("var n = 0;"
                       "for (var i = 0; i < 2; i++) {"
                       "  for (var j = 0; j < 5; j++) { if (j === 2) { break; } n++; }"
                       "}"
                       "n", result));
        CHECK(result.Value.AsNumber() == 4.0);
    }

    CHECK_SECTION("本体510 / 诊断");
    {
        ScriptResult result;
        CHECK(!evaluate("for (var i = 0; i < 1; i++) { break missing; }", result));
        CHECK(result.Error.Contains(String("label not found")));

        CHECK(!evaluate("mark: 1;", result));
        CHECK(result.Error.Contains(String("label must precede")));
    }
}
