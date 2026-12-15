// ============================================================================
//  第 524 批：脚本位运算
//  oracle：& | ^ ~ 的 ToInt32 语义、<< >> >>> 的移位量与符号处理、
//  位运算与相等/关系/加减的优先级、字符串与浮点的数值转换、反汇编名字。
// ============================================================================
#include "../ASL/Scripting/ScriptEngine.h"
#include "../ASL/Scripting/Disassembler.h"

static void TestRound524()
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
    auto number = [&evaluate](const char* source, Float64& value) {
        ScriptResult result;
        if (!evaluate(source, result))
        {
            return false;
        }
        value = result.Value.AsNumber();
        return true;
    };

    CHECK_SECTION("本体524 / 与或异或");
    {
        Float64 value = 0.0;
        CHECK(number("5 & 3", value));
        CHECK(value == 1.0);
        CHECK(number("5 | 3", value));
        CHECK(value == 7.0);
        CHECK(number("5 ^ 3", value));
        CHECK(value == 6.0);
        CHECK(number("~0", value));
        CHECK(value == -1.0);
        CHECK(number("~5", value));
        CHECK(value == -6.0);
        CHECK(number("'5' & 3", value));
        CHECK(value == 1.0);
    }

    CHECK_SECTION("本体524 / 移位");
    {
        Float64 value = 0.0;
        CHECK(number("1 << 4", value));
        CHECK(value == 16.0);
        CHECK(number("-8 >> 1", value));
        CHECK(value == -4.0);
        CHECK(number("-1 >>> 0", value));
        CHECK(value == 4294967295.0);
        CHECK(number("-1 >>> 1", value));
        CHECK(value == 2147483647.0);
        // 移位量按 32 取模
        CHECK(number("1 << 32", value));
        CHECK(value == 1.0);
        CHECK(number("1 << 33", value));
        CHECK(value == 2.0);
        CHECK(number("8 >> 33", value));
        CHECK(value == 4.0);
        CHECK(number("-1 >>> 32", value));
        CHECK(value == 4294967295.0);
    }

    CHECK_SECTION("本体524 / ToInt32 边界");
    {
        Float64 value = 0.0;
        CHECK(number("5.9 | 0", value));
        CHECK(value == 5.0);
        CHECK(number("-5.9 | 0", value));
        CHECK(value == -5.0);
        CHECK(number("0 / 0 | 0", value));
        CHECK(value == 0.0);
        CHECK(number("1 / 0 | 0", value));
        CHECK(value == 0.0);
        CHECK(number("4294967296 | 0", value));
        CHECK(value == 0.0);
        CHECK(number("4294967295 | 0", value));
        CHECK(value == -1.0);
        CHECK(number("-2147483649 | 0", value));
        CHECK(value == 2147483647.0);
    }

    CHECK_SECTION("本体524 / 优先级");
    {
        Float64 value = 0.0;
        // 相等优先于按位与：1 | (2 == 3) = 1
        CHECK(number("1 | 2 == 3", value));
        CHECK(value == 1.0);
        CHECK(number("(1 | 2) == 3", value));
        CHECK(value == 1.0);
        // 加减优先于移位
        CHECK(number("2 + 3 << 1", value));
        CHECK(value == 10.0);
        // 关系优先于按位与：1 < 2 & 3 > 2 = 1 & 1 = 1
        CHECK(number("1 < 2 & 3 > 2", value));
        CHECK(value == 1.0);
        // 与优先于异或，异或优先于或
        CHECK(number("1 & 3 | 4", value));
        CHECK(value == 5.0);
        CHECK(number("1 ^ 3 & 1", value));
        CHECK(value == 0.0);
        CHECK(number("1 | 2 ^ 3", value));
        CHECK(value == 1.0);
    }

    CHECK_SECTION("本体524 / 反汇编名字");
    {
        CHECK(String(Disassembler::OpName(OpCode::BitAnd)) == String("BitAnd"));
        CHECK(String(Disassembler::OpName(OpCode::BitOr)) == String("BitOr"));
        CHECK(String(Disassembler::OpName(OpCode::BitXor)) == String("BitXor"));
        CHECK(String(Disassembler::OpName(OpCode::ShiftLeft)) == String("ShiftLeft"));
        CHECK(String(Disassembler::OpName(OpCode::ShiftRight)) == String("ShiftRight"));
        CHECK(String(Disassembler::OpName(OpCode::ShiftRightUnsigned)) == String("ShiftRightUnsigned"));
        CHECK(String(Disassembler::OpName(OpCode::BitNot)) == String("BitNot"));
    }
}
