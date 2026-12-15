// ============================================================================
//  第 550 批：字节码模块级度量
//  oracle：多 chunk 汇总的指令/基本块/分支/回边/不可达计数、直方图累加、
//  Count/Hottest、非法 chunk 与空模块拒绝并清零报告。
// ============================================================================
#include "../ASL/Scripting/BytecodeMetrics.h"

static void TestRound550()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    auto makeInstruction = [](OpCode op, Int32 a = 0)
    {
        Instruction instruction;
        instruction.Op = op;
        instruction.A = a;
        return instruction;
    };

    ScriptModule module;
    ScriptChunk loop;
    loop.Name = "<loop>";
    loop.Constants.PushBack(ScriptValue::Number(1.0));
    loop.Code.Add(makeInstruction(OpCode::Constant, 0));
    loop.Code.Add(makeInstruction(OpCode::Jump, 0));
    loop.Code.Add(makeInstruction(OpCode::Halt));
    module.Chunks.Add(std::move(loop));

    ScriptChunk plain;
    plain.Name = "<plain>";
    plain.Constants.PushBack(ScriptValue::Number(2.0));
    plain.Code.Add(makeInstruction(OpCode::Constant, 0));
    plain.Code.Add(makeInstruction(OpCode::Pop));
    plain.Code.Add(makeInstruction(OpCode::Halt));
    module.Chunks.Add(std::move(plain));
    module.Success = true;

    CHECK_SECTION("本体550 / 模块汇总");
    {
        BytecodeMetricsReport report;
        CHECK(BytecodeMetrics::Analyze(module, report));
        CHECK(report.InstructionCount == 6);
        CHECK(report.BasicBlockCount == 3);
        CHECK(report.BranchCount == 1);
        CHECK(report.BackEdgeCount == 1);
        CHECK(report.UnreachableCount == 1);
        CHECK(BytecodeMetrics::Count(report, OpCode::Constant) == 2);
        CHECK(BytecodeMetrics::Count(report, OpCode::Halt) == 2);
        CHECK(BytecodeMetrics::Count(report, OpCode::Jump) == 1);
        CHECK(BytecodeMetrics::Count(report, OpCode::Pop) == 1);
        CHECK(BytecodeMetrics::Count(report, OpCode::Add) == 0);
        // Constant 与 Halt 并列，取枚举值较小者（Constant）
        CHECK(BytecodeMetrics::Hottest(report) == OpCode::Constant);
    }

    CHECK_SECTION("本体550 / 非法与空模块");
    {
        ScriptModule broken;
        ScriptChunk chunk;
        chunk.Name = "<broken>";
        chunk.Code.Add(makeInstruction(OpCode::Jump, 99));
        broken.Chunks.Add(std::move(chunk));
        broken.Success = true;

        BytecodeMetricsReport report;
        CHECK(!BytecodeMetrics::Analyze(broken, report));
        CHECK(report.InstructionCount == 0);
        CHECK(report.BranchCount == 0);
        CHECK(BytecodeMetrics::Count(report, OpCode::Jump) == 0);

        ScriptModule empty;
        BytecodeMetricsReport emptyReport;
        CHECK(!BytecodeMetrics::Analyze(empty, emptyReport));
        CHECK(emptyReport.InstructionCount == 0);
        CHECK(BytecodeMetrics::Hottest(emptyReport) == OpCode::Halt);
    }

    CHECK_SECTION("本体550 / 与单块一致");
    {
        BytecodeMetricsReport single;
        CHECK(BytecodeMetrics::Analyze(module.Chunks[1], single));
        BytecodeMetricsReport combined;
        CHECK(BytecodeMetrics::Analyze(module, combined));
        CHECK(single.InstructionCount == 3);
        CHECK(single.BasicBlockCount == 1);
        CHECK(single.BranchCount == 0);
        CHECK(combined.InstructionCount >= single.InstructionCount);
    }
}
