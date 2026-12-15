// ============================================================================
//  第 539 批：字节码常量折叠
//  oracle：算术/幂/位运算常量对折叠、级联折叠、一元 Neg、跳转落点阻止折叠、
//  字符串与非常量不折叠；折叠后 JS/Lua 运行结果不变。
// ============================================================================
#include "../ASL/Scripting/Optimizer.h"
#include "../ASL/Scripting/ScriptEngine.h"

static void TestRound539()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    CHECK_SECTION("本体539 / 算术级联");
    {
        ScriptModule module;
        ScriptChunk chunk;
        chunk.Name = "<fold>";
        chunk.Constants.PushBack(ScriptValue::Number(2.0));
        chunk.Constants.PushBack(ScriptValue::Number(3.0));
        chunk.Constants.PushBack(ScriptValue::Number(4.0));
        Instruction constant;
        constant.Op = OpCode::Constant;
        constant.A = 0;
        chunk.Code.Add(constant);
        constant.A = 1;
        chunk.Code.Add(constant);
        constant.A = 2;
        chunk.Code.Add(constant);
        Instruction mul;
        mul.Op = OpCode::Mul;
        chunk.Code.Add(mul);
        Instruction add;
        add.Op = OpCode::Add;
        chunk.Code.Add(add);
        Instruction halt;
        halt.Op = OpCode::Halt;
        chunk.Code.Add(halt);
        module.Chunks.Add(std::move(chunk));
        module.Success = true;

        ScriptOptimizer::Optimize(module);
        const ScriptChunk& optimized = module.Chunks[0];
        CHECK(optimized.Code.Count() == 2);
        CHECK(optimized.Code[0].Op == OpCode::Constant);
        CHECK(optimized.Code[1].Op == OpCode::Halt);
        const SizeType index = static_cast<SizeType>(optimized.Code[0].A);
        CHECK(index < optimized.Constants.Count());
        CHECK(optimized.Constants[index].AsNumber() == 14.0);
    }

    CHECK_SECTION("本体539 / 一元与位运算");
    {
        ScriptModule module;
        ScriptChunk chunk;
        chunk.Name = "<neg>";
        chunk.Constants.PushBack(ScriptValue::Number(5.0));
        Instruction constant;
        constant.Op = OpCode::Constant;
        constant.A = 0;
        chunk.Code.Add(constant);
        Instruction neg;
        neg.Op = OpCode::Neg;
        chunk.Code.Add(neg);
        Instruction halt;
        halt.Op = OpCode::Halt;
        chunk.Code.Add(halt);
        module.Chunks.Add(std::move(chunk));
        module.Success = true;
        ScriptOptimizer::Optimize(module);
        CHECK(module.Chunks[0].Code.Count() == 2);
        CHECK(module.Chunks[0].Constants[
                  static_cast<SizeType>(module.Chunks[0].Code[0].A)]
                  .AsNumber() == -5.0);

        ScriptModule bits;
        ScriptChunk bitChunk;
        bitChunk.Name = "<bits>";
        bitChunk.Constants.PushBack(ScriptValue::Number(5.0));
        bitChunk.Constants.PushBack(ScriptValue::Number(3.0));
        constant.A = 0;
        bitChunk.Code.Add(constant);
        constant.A = 1;
        bitChunk.Code.Add(constant);
        Instruction bitAnd;
        bitAnd.Op = OpCode::BitAnd;
        bitChunk.Code.Add(bitAnd);
        bitChunk.Code.Add(halt);
        bits.Chunks.Add(std::move(bitChunk));
        bits.Success = true;
        ScriptOptimizer::Optimize(bits);
        CHECK(bits.Chunks[0].Code.Count() == 2);
        CHECK(bits.Chunks[0].Constants[
                  static_cast<SizeType>(bits.Chunks[0].Code[0].A)]
                  .AsNumber() == 1.0);
    }

    CHECK_SECTION("本体539 / 跳转落点阻止折叠");
    {
        ScriptModule module;
        ScriptChunk chunk;
        chunk.Name = "<landing>";
        chunk.Constants.PushBack(ScriptValue::Number(2.0));
        chunk.Constants.PushBack(ScriptValue::Number(3.0));
        Instruction jump;
        jump.Op = OpCode::Jump;
        jump.A = 2;
        chunk.Code.Add(jump);
        Instruction constant;
        constant.Op = OpCode::Constant;
        constant.A = 0;
        chunk.Code.Add(constant);
        constant.A = 1;
        chunk.Code.Add(constant);
        Instruction add;
        add.Op = OpCode::Add;
        chunk.Code.Add(add);
        Instruction halt;
        halt.Op = OpCode::Halt;
        chunk.Code.Add(halt);
        module.Chunks.Add(std::move(chunk));
        module.Success = true;
        ScriptOptimizer::Optimize(module);
        // 第二个常量是跳转落点，禁止折叠
        CHECK(module.Chunks[0].Constants.Count() == 2);
        bool hasAdd = false;
        for (const Instruction& instruction : module.Chunks[0].Code)
        {
            if (instruction.Op == OpCode::Add) { hasAdd = true; }
        }
        CHECK(hasAdd);
    }

    CHECK_SECTION("本体539 / 运行结果不变");
    {
        auto evaluate = [](ScriptLanguage language, const char* source, Float64& value)
        {
            ScriptEngine engine;
            ScriptResult result;
            if (!engine.Run(language, StringView(source), result) || !result.Success)
            {
                return false;
            }
            value = result.Value.AsNumber();
            return true;
        };
        Float64 value = 0.0;
        CHECK(evaluate(ScriptLanguage::JavaScript, "2 + 3 * 4", value));
        CHECK(value == 14.0);
        CHECK(evaluate(ScriptLanguage::JavaScript, "2 ** 3 ** 2", value));
        CHECK(value == 512.0);
        CHECK(evaluate(ScriptLanguage::JavaScript, "6 & 3", value));
        CHECK(value == 2.0);
        CHECK(evaluate(ScriptLanguage::JavaScript, "10 > 3", value));
        CHECK(value == 1.0);
        CHECK(evaluate(ScriptLanguage::Lua, "2 ^ 3 ^ 2", value));
        CHECK(value == 512.0);
        CHECK(evaluate(ScriptLanguage::Lua, "5 | 2", value));
        CHECK(value == 7.0);

        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("'a' + 'b'"), result));
        CHECK(result.Value.AsString() == String("ab"));
    }
}
