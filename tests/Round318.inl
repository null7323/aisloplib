// ============================================================================
//  第 318 轮：设施优化回归
//  覆盖：Wasm 预解码立即数 / 调用帧池、符号工作区重载 / 根节点裁剪、
//        渲染图 O(访问量) 生命周期 / 显式依赖、TypedScript 调用帧池。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"
#include "../ASL/Graphics/Compute/RenderGraphCompiler.h"
#include "../ASL/Mathematics/Symbolic.h"
#include "../ASL/Scripting/TypedScript.h"

#include <cmath>

namespace
{
    bool RunTyped318(const char* source, ::ASL::Scripting::TsValue& x,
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

    ::ASL::Emulation::Wasm::WasmModuleImage BuildWasm318Tests()
    {
        using namespace ::ASL::Emulation::Wasm;
        WasmModuleBuilder module;
        const UInt32 sumType = module.AddType({WasmValueType::I32}, {WasmValueType::I64});
        const UInt32 unary = module.AddType({WasmValueType::I32}, {WasmValueType::I32});
        const UInt32 binary = module.AddType({WasmValueType::I32, WasmValueType::I32},
                                             {WasmValueType::I32});
        const UInt32 nullary = module.AddType({}, {WasmValueType::I32});

        WasmCodeBuilder sum;
        sum.Block().Loop()
            .LocalGet(1).LocalGet(0).Op(0x4F).BrIf(1)
            .LocalGet(2).LocalGet(1).Op(0xAD).Op(0x7C).LocalSet(2)
            .LocalGet(1).I32Const(1).Op(0x6A).LocalSet(1)
            .Br(0)
            .End().End()
            .LocalGet(2).End();
        module.AddFunction(sumType, {WasmValueType::I32, WasmValueType::I64}, sum.Code());

        WasmCodeBuilder fib;
        fib.LocalGet(0).I32Const(2).Op(0x48)
            .If(0x7F)
            .LocalGet(0)
            .Else()
            .LocalGet(0).I32Const(1).Op(0x6B).Call(1)
            .LocalGet(0).I32Const(2).Op(0x6B).Call(1)
            .Op(0x6A)
            .End()
            .End();
        module.AddFunction(unary, {}, fib.Code());

        // select：a > 0 ? a : b
        WasmCodeBuilder select;
        select.LocalGet(0).LocalGet(1).LocalGet(0).I32Const(0).Op(0x4A)
            .Select().End();
        module.AddFunction(binary, {}, select.Code());

        // br_table 三层 block
        WasmCodeBuilder table;
        table.Block().Block().Block()
            .LocalGet(0)
            .BrTable({0, 1}, 2)
            .End().I32Const(100).Return()
            .End().I32Const(200).Return()
            .End().I32Const(300).End();
        module.AddFunction(unary, {}, table.Code());

        // 内存：静态 offset 立即数（地址 0 + offset 4）
        WasmCodeBuilder memory;
        memory.I32Const(0).I32Const(77).Memory(0x36, 2, 4)
            .I32Const(0).Memory(0x28, 2, 4)
            .End();
        module.AddFunction(nullary, {}, memory.Code());

        std::vector<UInt8> ram(16, 0);
        module.SetMemory(std::move(ram));
        return module.TakeImage();
    }
}  // namespace

void TestRound318()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Emulation::Wasm;
    using namespace ::ASL::Graphics::Compute;
    using namespace ::ASL::Mathematics;
    using namespace ::ASL::Scripting;

    CHECK_SECTION("Wasm318 / 预解码路径");
    {
        WasmExecutionEngine engine(BuildWasm318Tests());
        CHECK(engine.IsValid());
        WasmRunOptions options;
        options.MaxSteps = 10000000;
        String error;

        const auto sum = engine.Invoke(0, {WasmValue::FromI32(10)}, error, options);
        CHECK(sum.size() == 1u && sum[0].I64() == 45u);

        const auto fib = engine.Invoke(1, {WasmValue::FromI32(10)}, error, options);
        CHECK(fib.size() == 1u && fib[0].I32() == 55u);

        const auto selectA = engine.Invoke(
            2, {WasmValue::FromI32(7), WasmValue::FromI32(9)}, error, options);
        CHECK(selectA.size() == 1u && selectA[0].I32() == 7u);
        const auto selectB = engine.Invoke(
            2, {WasmValue::FromI32(0), WasmValue::FromI32(9)}, error, options);
        CHECK(selectB.size() == 1u && selectB[0].I32() == 9u);

        for (UInt32 selector = 0; selector < 4; ++selector)
        {
            const auto result = engine.Invoke(3, {WasmValue::FromI32(selector)}, error,
                                              options);
            const UInt32 expected = (selector == 0) ? 100u
                : (selector == 1) ? 200u : 300u;
            CHECK(result.size() == 1u && result[0].I32() == expected);
        }

        const auto memory = engine.Invoke(4, {}, error, options);
        CHECK(memory.size() == 1u && memory[0].I32() == 77u);
        CHECK(engine.Memory()[4] == 77u);
        CHECK(engine.Memory()[5] == 0u);

        // 预解码不改变错误路径。
        CHECK(engine.Invoke(1, {WasmValue::FromI64(1)}, error).empty());
        CHECK(error.Length() > 0);
    }

    CHECK_SECTION("RenderGraph318 / 生命周期与显式顺序");
    {
        RenderGraphCompiler graph;
        const UInt32 r0 = graph.AddResource(RenderGraphResource{64, 16, false, false});
        const UInt32 r1 = graph.AddResource(RenderGraphResource{128, 16, false, false});
        const UInt32 r2 = graph.AddResource(RenderGraphResource{64, 16, false, true});
        RenderGraphPass p0;
        p0.Writes = {r0};
        graph.AddPass(p0);
        RenderGraphPass p1;
        p1.Reads = {r0};
        p1.Writes = {r1};
        graph.AddPass(p1);
        RenderGraphPass p2;
        p2.Reads = {r1};
        p2.Writes = {r2};
        graph.AddPass(p2);

        String error;
        CHECK(graph.Compile(&error));
        CHECK(graph.ExecutionOrder().size() == 3u);
        CHECK(graph.FirstUse()[r0] == 0u);
        CHECK(graph.LastUse()[r0] == 1u);
        CHECK(graph.FirstUse()[r1] == 1u);
        CHECK(graph.LastUse()[r1] == 2u);
        CHECK(graph.FirstUse()[r2] == 2u);
        CHECK(graph.LastUse()[r2] == 2u);

        // r0 与 r2 生命周期不重叠，应共享同一偏移。
        CHECK(graph.Offsets()[r0] == graph.Offsets()[r2]);
        CHECK(graph.Offsets()[r1] != graph.Offsets()[r0]);
        CHECK(graph.Stats().PeakBytes < graph.Stats().TotalBytes);

        // 屏障：r0 写、r0 读 + r1 写、r1 读 + r2 写。
        CHECK(graph.Stats().Barriers == 5u);
        CHECK(graph.Stats().PeakBytes == 192u);

        // 显式依赖可以覆盖程序序。
        RenderGraphCompiler ordered;
        RenderGraphPass first;
        first.SideEffect = true;
        ordered.AddPass(first);
        RenderGraphPass second;
        second.SideEffect = true;
        ordered.AddPass(second);
        ordered.AddDependency(1, 0);
        CHECK(ordered.Compile(&error));
        CHECK(ordered.ExecutionOrder().size() == 2u);
        if (ordered.ExecutionOrder().size() == 2u)
        {
            CHECK(ordered.ExecutionOrder()[0] == 1u);
            CHECK(ordered.ExecutionOrder()[1] == 0u);
        }
    }

    CHECK_SECTION("Symbolic318 / 工作区重载与根节点裁剪");
    {
        SymbolicGraph graph;
        const auto x = graph.Variable(0);
        const auto root = graph.Add(
            graph.Add(graph.Power(x, graph.Constant(2.0)),
                      graph.Multiply(graph.Constant(3.0), x)),
            graph.Constant(2.0));
        const auto derivative = graph.Differentiate(root, 0);

        SymbolicGraph::SymbolicWorkspace workspace;
        CHECK(std::fabs(graph.Evaluate(root, {4.0}, workspace) - 30.0) <= 1.0e-12);
        CHECK(std::fabs(graph.Evaluate(root, {2.0}, workspace) - 12.0) <= 1.0e-12);
        CHECK(std::fabs(graph.Evaluate(derivative, {4.0}, workspace) - 11.0) <= 1.0e-12);

        std::vector<Float64> gradientSimple;
        std::vector<Float64> gradientWorkspace;
        CHECK(graph.Gradient(root, {3.0}, gradientSimple));
        CHECK(graph.Gradient(root, {3.0}, gradientWorkspace, workspace));
        CHECK(gradientSimple.size() == gradientWorkspace.size());
        for (SizeType i = 0; i < gradientSimple.size(); ++i)
        {
            CHECK(std::fabs(gradientSimple[i] - gradientWorkspace[i]) <= 0.0);
        }

        // 根节点裁剪：在 root 之后追加新表达式，旧根求值不受影响。
        const auto later = graph.Add(graph.Power(x, graph.Constant(3.0)),
                                     graph.Constant(1.0));
        CHECK(std::fabs(graph.Evaluate(root, {4.0}, workspace) - 30.0) <= 1.0e-12);
        CHECK(std::fabs(graph.Evaluate(later, {2.0}, workspace) - 9.0) <= 1.0e-12);

        // pow 特化：x^2 / x^3 / x^0.5。
        CHECK(std::fabs(graph.Evaluate(graph.Power(x, graph.Constant(2.0)), {4.0},
                                       workspace) - 16.0) <= 1.0e-12);
        CHECK(std::fabs(graph.Evaluate(graph.Power(x, graph.Constant(3.0)), {2.0},
                                       workspace) - 8.0) <= 1.0e-12);
        CHECK(std::fabs(graph.Evaluate(graph.Power(x, graph.Constant(0.5)), {9.0},
                                       workspace) - 3.0) <= 1.0e-12);
    }

    CHECK_SECTION("TypedScript318 / 调用帧池与嵌套实参");
    {
        TsDiagnostic diagnostic;
        TsValue value;

        // 同一深度上嵌套求值的实参调用：外层帧不能被内层覆盖。
        CHECK(RunTyped318(
            "fn inc(v: int) -> int { return v + 1; }"
            "fn add(a: int, b: int) -> int { return a + b; }"
            "let x: int = add(inc(1), inc(2));", value, diagnostic));
        CHECK(value.Int == 5);

        CHECK(RunTyped318(
            "fn inc(v: int) -> int { return v + 1; }"
            "fn combine(a: int, b: int) -> int { return a * 10 + b; }"
            "let x: int = combine(inc(2), inc(3));", value, diagnostic));
        CHECK(value.Int == 34);

        // 循环中重复调用，验证帧复用后参数不串。
        CHECK(RunTyped318(
            "fn square(v: int) -> int { return v * v; }"
            "let i: int = 0; let x: int = 0;"
            "while (i < 5) { x = x + square(i); i = i + 1; }", value, diagnostic));
        CHECK(value.Int == 30);

        // 递归仍然正确。
        CHECK(RunTyped318(
            "fn fib(n: int) -> int { if (n < 2) { return n; }"
            " return fib(n - 1) + fib(n - 2); }"
            "let x: int = fib(10);", value, diagnostic));
        CHECK(value.Int == 55);

        // 错误路径不受现场池影响。
        TypedScriptProgram program;
        CHECK(TypedScriptProgram::Compile(
            StringView("let a: int = 0; let x: int = 1 / a;"), program, diagnostic));
        CHECK(!program.Run(diagnostic));
        CHECK(diagnostic.Message.Length() > 0);
    }
}
