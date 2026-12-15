// ============================================================================
//  第 537 批：Lua 位运算与幂运算
//  oracle：& | ~ 与 << >> 的数值结果、一元 ~、^ 的右结合与一元优先级、
//  位运算/移位/幂与比较/加减的优先级、~= 词法不受一元 ~ 影响。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound537()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    auto evaluate = [](const char* source, ScriptResult& result) {
        ScriptEngine engine;
        if (!engine.Run(ScriptLanguage::Lua, StringView(source), result))
        {
            return false;
        }
        return result.Success;
    };
    auto number = [&evaluate](const char* source, Float64& value) {
        ScriptResult result;
        if (!evaluate(source, result))
        {
            return false;
        }
        value = result.Value.AsNumber();
        return true;
    };

    CHECK_SECTION("本体537 / 位运算");
    {
        Float64 value = 0.0;
        CHECK(number("return 5 & 3", value));
        CHECK(value == 1.0);
        CHECK(number("return 5 | 3", value));
        CHECK(value == 7.0);
        CHECK(number("return 5 ~ 3", value));
        CHECK(value == 6.0);
        CHECK(number("return ~0", value));
        CHECK(value == -1.0);
        CHECK(number("return ~5", value));
        CHECK(value == -6.0);
    }

    CHECK_SECTION("本体537 / 移位");
    {
        Float64 value = 0.0;
        CHECK(number("return 1 << 4", value));
        CHECK(value == 16.0);
        CHECK(number("return -8 >> 1", value));
        CHECK(value == -4.0);
        CHECK(number("return 2 + 3 << 1", value));
        CHECK(value == 10.0);
        CHECK(number("return 1 << 2 + 1", value));
        CHECK(value == 8.0);
        CHECK(number("local s = 0 for i = 1, 3 do s = s | (1 << (i - 1)) end return s",
                     value));
        CHECK(value == 7.0);
    }

    CHECK_SECTION("本体537 / 幂运算");
    {
        Float64 value = 0.0;
        CHECK(number("return 2 ^ 10", value));
        CHECK(value == 1024.0);
        CHECK(number("return 2 ^ 3 ^ 2", value));
        CHECK(value == 512.0);
        CHECK(number("return -2 ^ 2", value));
        CHECK(value == -4.0);
        CHECK(number("return 2 ^ -1", value));
        CHECK(value == 0.5);
        CHECK(number("return 2 * 3 ^ 2", value));
        CHECK(value == 18.0);
    }

    CHECK_SECTION("本体537 / 优先级与 ~=");
    {
        Float64 value = 0.0;
        // Lua 中 | 优先于比较： (1|2) == 3 -> true
        CHECK(number("return 1 | 2 == 3", value));
        CHECK(value == 1.0);
        CHECK(number("return 1 & 3 | 4", value));
        CHECK(value == 5.0);
        CHECK(number("return 1 ~ 3 & 1", value));
        CHECK(value == 0.0);
        // ~= 仍是“不等于”
        CHECK(number("if 1 ~= 2 then return 1 else return 0 end", value));
        CHECK(value == 1.0);
        CHECK(number("if 2 ~= 2 then return 1 else return 0 end", value));
        CHECK(value == 0.0);
    }
}
