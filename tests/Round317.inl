// ============================================================================
//  第 317 轮：Wasm MVP 执行内核 / 可扩展渲染图编译器 / 符号计算 DAG
//  语言与图编译用已知数值与错误路径；符号部分用闭式解 + 有限差分双重验证。
// ============================================================================
#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"
#include "../ASL/Graphics/Compute/RenderGraphCompiler.h"
#include "../ASL/Mathematics/Symbolic.h"

#include <cmath>

namespace
{
    /// <summary>构造一个含求和 / fib / 内存 / 浮点 / 阶乘 / br_table 的 Wasm 模块。</summary>
    ::ASL::Emulation::Wasm::WasmModuleImage BuildWasm317()
    {
        using namespace ::ASL::Emulation::Wasm;
        WasmModuleBuilder module;
        const UInt32 sumType = module.AddType({WasmValueType::I32}, {WasmValueType::I64});
        const UInt32 unaryType = module.AddType({WasmValueType::I32}, {WasmValueType::I32});
        const UInt32 nullaryType = module.AddType({}, {WasmValueType::I32});
        const UInt32 f64Type = module.AddType({WasmValueType::F64}, {WasmValueType::F64});

        // 0: sum(n) = 0 + 1 + ... + (n-1)
        WasmCodeBuilder sum;
        sum.Block().Loop()
            .LocalGet(1).LocalGet(0).Op(0x4F).BrIf(1)
            .LocalGet(2).LocalGet(1).Op(0xAD).Op(0x7C).LocalSet(2)
            .LocalGet(1).I32Const(1).Op(0x6A).LocalSet(1)
            .Br(0)
            .End().End()
            .LocalGet(2).End();
        module.AddFunction(sumType, {WasmValueType::I32, WasmValueType::I64}, sum.Code());

        // 1: fib(n)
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
        module.AddFunction(unaryType, {}, fib.Code());

        // 2: 内存写入 / 读回（i32.store、i32.load、store8、load8_u、store16、load16_u）
        WasmCodeBuilder memory;
        memory.I32Const(4).I32Const(0x12345678).Memory(0x36, 2, 0)
            .I32Const(1).I32Const(0xAB).Memory(0x3A, 0, 0)
            .I32Const(2).I32Const(0xBEEF).Memory(0x3B, 1, 0)
            .I32Const(4).Memory(0x28, 2, 0)
            .I32Const(1).Memory(0x2D, 0, 0).Op(0x6A)
            .I32Const(2).Memory(0x2F, 1, 0).Op(0x6A)
            .End();
        module.AddFunction(nullaryType, {}, memory.Code());

        // 3: f64.sqrt
        WasmCodeBuilder squareRoot;
        squareRoot.LocalGet(0).Op(0x9F).End();
        module.AddFunction(f64Type, {}, squareRoot.Code());

        // 4: fact(n)
        WasmCodeBuilder factorial;
        factorial.LocalGet(0).I32Const(1).Op(0x4C)
            .If(0x7F)
            .I32Const(1)
            .Else()
            .LocalGet(0).LocalGet(0).I32Const(1).Op(0x6B).Call(4).Op(0x6C)
            .End()
            .End();
        module.AddFunction(unaryType, {}, factorial.Code());

        // 5: br_table 三层 block
        WasmCodeBuilder table;
        table.Block().Block().Block()
            .LocalGet(0)
            .BrTable({0, 1}, 2)
            .End().I32Const(100).Return()
            .End().I32Const(200).Return()
            .End().I32Const(300).End();
        module.AddFunction(unaryType, {}, table.Code());

        std::vector<UInt8> ram(32, 0);
        module.SetMemory(std::move(ram));
        return module.TakeImage();
    }

    /// <summary>构造一个只有单函数的模块并用给定内存大小执行。</summary>
    ::ASL::Emulation::Wasm::WasmExecutionEngine MakeWasm317(
        const ::ASL::Emulation::Wasm::WasmCodeBuilder& code,
        ::ASL::Emulation::Wasm::WasmValueType result, std::size_t memorySize)
    {
        using namespace ::ASL::Emulation::Wasm;
        WasmModuleBuilder module;
        const UInt32 type = module.AddType({}, {result});
        module.AddFunction(type, {}, code.Code());
        std::vector<UInt8> ram(memorySize, 0);
        module.SetMemory(std::move(ram));
        return WasmExecutionEngine(module.TakeImage());
    }
}  // namespace

void TestRound317()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Emulation::Wasm;
    using namespace ::ASL::Graphics::Compute;
    using namespace ::ASL::Mathematics;

    CHECK_SECTION("Wasm317 / 循环、递归与数值");
    {
        WasmExecutionEngine engine(BuildWasm317());
        CHECK(engine.IsValid());
        WasmRunOptions options;
        options.MaxSteps = 10000000;
        String error;

        const auto sum = engine.Invoke(0, {WasmValue::FromI32(10)}, error, options);
        CHECK(sum.size() == 1u);
        if (!sum.empty())
        {
            CHECK(sum[0].Type == WasmValueType::I64);
            CHECK(sum[0].I64() == 45u);
        }

        const auto fib = engine.Invoke(1, {WasmValue::FromI32(10)}, error, options);
        CHECK(fib.size() == 1u);
        if (!fib.empty()) { CHECK(fib[0].I32() == 55u); }

        const auto root = engine.Invoke(3, {WasmValue::FromF64(9.0)}, error, options);
        CHECK(root.size() == 1u);
        if (!root.empty()) { CHECK(std::fabs(root[0].F64() - 3.0) <= 1.0e-12); }

        const auto fact = engine.Invoke(4, {WasmValue::FromI32(5)}, error, options);
        CHECK(fact.size() == 1u);
        if (!fact.empty()) { CHECK(fact[0].I32() == 120u); }
    }

    CHECK_SECTION("Wasm317 / 线性内存与 br_table");
    {
        WasmExecutionEngine engine(BuildWasm317());
        CHECK(engine.IsValid());
        String error;
        WasmRunOptions options;
        options.MaxSteps = 1000000;

        const auto memory = engine.Invoke(2, {}, error, options);
        CHECK(memory.size() == 1u);
        if (!memory.empty())
        {
            const UInt32 expected = 0x12345678u + 0xABu + 0xBEEFu;
            CHECK(memory[0].I32() == expected);
        }
        CHECK(engine.Memory()[4] == 0x78u);
        CHECK(engine.Memory()[5] == 0x56u);
        CHECK(engine.Memory()[6] == 0x34u);
        CHECK(engine.Memory()[7] == 0x12u);
        CHECK(engine.Memory()[1] == 0xABu);
        CHECK(engine.Memory()[2] == 0xEFu);
        CHECK(engine.Memory()[3] == 0xBEu);

        const UInt32 expectedSelectors[4] = {100u, 200u, 300u, 300u};
        for (UInt32 selector = 0; selector < 4; ++selector)
        {
            const auto result = engine.Invoke(5, {WasmValue::FromI32(selector)}, error,
                                              options);
            CHECK(result.size() == 1u);
            if (!result.empty()) { CHECK(result[0].I32() == expectedSelectors[selector]); }
        }
    }

    CHECK_SECTION("Wasm317 / 错误路径");
    {
        // 不支持的操作码（return_call，尾调用提案）在构造期被拒绝。
        {
            WasmModuleBuilder module;
            const UInt32 type = module.AddType({}, {});
            WasmCodeBuilder code;
            code.Op(0x12).End();
            module.AddFunction(type, {}, code.Code());
            WasmExecutionEngine engine(module.TakeImage());
            CHECK(!engine.IsValid());
            CHECK(engine.Error().Length() > 0);
        }
        // 越界内存访问、除零、无限循环、结果类型不匹配都在执行期报错。
        {
            WasmCodeBuilder outOfBounds;
            outOfBounds.I32Const(1000).Memory(0x28, 2, 0).End();
            WasmExecutionEngine engine = MakeWasm317(outOfBounds, WasmValueType::I32, 16);
            String error;
            CHECK(engine.IsValid());
            CHECK(engine.Invoke(0, {}, error).empty());
            CHECK(error.Length() > 0);
        }
        {
            WasmCodeBuilder division;
            division.I32Const(1).I32Const(0).Op(0x6D).End();
            WasmExecutionEngine engine = MakeWasm317(division, WasmValueType::I32, 0);
            String error;
            CHECK(engine.Invoke(0, {}, error).empty());
            CHECK(error.Length() > 0);
        }
        {
            WasmCodeBuilder infinite;
            infinite.Loop().Br(0).End().I32Const(1).End();
            WasmExecutionEngine engine = MakeWasm317(infinite, WasmValueType::I32, 0);
            String error;
            WasmRunOptions options;
            options.MaxSteps = 100;
            CHECK(engine.Invoke(0, {}, error, options).empty());
            CHECK(error.Length() > 0);
        }
        {
            WasmCodeBuilder mismatch;
            mismatch.I64Const(1).End();
            WasmExecutionEngine engine = MakeWasm317(mismatch, WasmValueType::I32, 0);
            String error;
            CHECK(engine.Invoke(0, {}, error).empty());
            CHECK(error.Length() > 0);
        }
        // 实参类型不匹配。
        {
            WasmExecutionEngine engine(BuildWasm317());
            String error;
            CHECK(engine.Invoke(1, {WasmValue::FromI64(3)}, error).empty());
            CHECK(error.Length() > 0);
        }
    }

    CHECK_SECTION("RenderGraph317 / 剔除、屏障与队列调度");
    {
        RenderGraphCompiler graph;
        const UInt32 r0 = graph.AddResource(RenderGraphResource{64, 16, false, false});
        const UInt32 r1 = graph.AddResource(RenderGraphResource{128, 16, false, true});
        const UInt32 r2 = graph.AddResource(RenderGraphResource{256, 16, false, false});

        RenderGraphPass produce;
        produce.Name = String("produce");
        produce.Writes = {r0};
        produce.Cost = 1.0;
        graph.AddPass(produce);

        RenderGraphPass consume;
        consume.Name = String("consume");
        consume.Reads = {r0};
        consume.Writes = {r1};
        consume.Cost = 2.0;
        graph.AddPass(consume);

        RenderGraphPass dead;
        dead.Name = String("dead");
        dead.Writes = {r2};
        dead.Cost = 5.0;
        graph.AddPass(dead);

        RenderGraphPass async;
        async.Name = String("async");
        async.Queue = RenderGraphQueue::Compute;
        async.Cost = 4.0;
        async.SideEffect = true;
        graph.AddPass(async);

        String error;
        CHECK(graph.Compile(&error));
        CHECK(error.IsEmpty());
        const RenderGraphStats& stats = graph.Stats();
        CHECK(stats.InputPasses == 4u);
        CHECK(stats.KeptPasses == 3u);
        CHECK(stats.CulledPasses == 1u);
        CHECK(graph.CulledPasses().size() == 1u);
        if (!graph.CulledPasses().empty()) { CHECK(graph.CulledPasses()[0] == 2u); }

        CHECK(graph.ExecutionOrder().size() == 3u);
        if (graph.ExecutionOrder().size() == 3u)
        {
            CHECK(graph.ExecutionOrder()[0] == 0u);
            CHECK(graph.ExecutionOrder()[1] == 1u);
            CHECK(graph.ExecutionOrder()[2] == 3u);
        }

        CHECK(stats.Barriers == 3u);
        if (graph.Barriers().size() == 3u)
        {
            CHECK(graph.Barriers()[0].Resource == r0);
            CHECK(graph.Barriers()[0].Before == ResourceState::Common);
            CHECK(graph.Barriers()[0].After == ResourceState::RenderTarget);
            CHECK(graph.Barriers()[1].Before == ResourceState::RenderTarget);
            CHECK(graph.Barriers()[1].After == ResourceState::ShaderRead);
            CHECK(graph.Barriers()[2].Resource == r1);
        }

        CHECK(std::fabs(stats.Makespan - 4.0) <= 1.0e-9);
        CHECK(std::fabs(stats.GraphicsBusy - 3.0) <= 1.0e-9);
        CHECK(std::fabs(stats.ComputeBusy - 4.0) <= 1.0e-9);
        CHECK(stats.PeakBytes <= stats.TotalBytes);
    }

    CHECK_SECTION("RenderGraph317 / 大规模别名与显式依赖");
    {
        RenderGraphCompiler graph;
        std::vector<UInt32> resources;
        for (UInt32 i = 0; i < 40; ++i)
        {
            resources.push_back(graph.AddResource(
                RenderGraphResource{16, 16, false, i == 39}));
        }
        for (UInt32 i = 0; i < 40; ++i)
        {
            RenderGraphPass pass;
            if (i != 0) { pass.Reads = {resources[i - 1]}; }
            pass.Writes = {resources[i]};
            graph.AddPass(pass);
        }
        String error;
        CHECK(graph.Compile(&error));
        CHECK(graph.Stats().KeptPasses == 40u);
        CHECK(graph.Stats().TotalBytes == 640u);
        CHECK(graph.Stats().PeakBytes < graph.Stats().TotalBytes);
        CHECK(graph.Stats().AliasedResources > 0u);
        CHECK(graph.ExecutionOrder().size() == 40u);

        // 成环的显式依赖必须被拒绝。
        RenderGraphCompiler cycle;
        RenderGraphPass first;
        first.SideEffect = true;
        cycle.AddPass(first);
        RenderGraphPass second;
        second.SideEffect = true;
        cycle.AddPass(second);
        cycle.AddDependency(0, 1);
        cycle.AddDependency(1, 0);
        CHECK(!cycle.Compile(&error));
        CHECK(error.Length() > 0);

        // 资源越界。
        RenderGraphCompiler invalid;
        invalid.AddResource(RenderGraphResource{16, 16, false, true});
        RenderGraphPass bad;
        bad.Reads = {7};
        invalid.AddPass(bad);
        CHECK(!invalid.Compile(&error));
        CHECK(error.Length() > 0);
    }

    CHECK_SECTION("Symbolic317 / 多项式求导与化简");
    {
        SymbolicGraph graph;
        const auto x = graph.Variable(0);
        const auto f = graph.Add(
            graph.Add(graph.Power(x, graph.Constant(2.0)),
                      graph.Multiply(graph.Constant(3.0), x)),
            graph.Constant(2.0));
        CHECK(std::fabs(graph.Evaluate(f, {4.0}) - 30.0) <= 1.0e-12);

        const auto df = graph.Differentiate(f, 0);
        CHECK(std::fabs(graph.Evaluate(df, {4.0}) - 11.0) <= 1.0e-12);

        const auto zero = graph.Constant(0.0);
        const auto one = graph.Constant(1.0);
        CHECK(graph.Add(x, zero) == x);
        CHECK(graph.Multiply(x, one) == x);
        CHECK(graph.Power(x, zero) == one);
        CHECK(graph.Divide(x, one) == x);
        CHECK(graph.Negate(graph.Negate(x)) == x);
        const auto cancelled = graph.Subtract(x, x);
        CHECK(std::fabs(graph.Evaluate(cancelled, {7.0})) <= 0.0);

        // CSE：同样结构必须复用同一节点。
        const auto repeatedA = graph.Add(x, x);
        const auto repeatedB = graph.Add(x, x);
        CHECK(repeatedA == repeatedB);
        CHECK(graph.NodeCount() < 32u);
    }

    CHECK_SECTION("Symbolic317 / 反向梯度与有限差分");
    {
        SymbolicGraph graph;
        const auto x0 = graph.Variable(0);
        const auto x1 = graph.Variable(1);
        const auto root = graph.Add(
            graph.Multiply(graph.Sin(x0), graph.Exp(x1)),
            graph.Log(graph.Add(x0, graph.Constant(2.0))));

        const std::vector<Float64> point = {0.5, 1.0};
        const Float64 expectedValue = std::sin(0.5) * std::exp(1.0) + std::log(2.5);
        CHECK(std::fabs(graph.Evaluate(root, point) - expectedValue) <= 1.0e-12);

        std::vector<Float64> gradient;
        CHECK(graph.Gradient(root, point, gradient));
        CHECK(gradient.size() == 2u);
        if (gradient.size() == 2u)
        {
            const Float64 expected0 = std::cos(0.5) * std::exp(1.0) + 1.0 / 2.5;
            const Float64 expected1 = std::sin(0.5) * std::exp(1.0);
            CHECK(std::fabs(gradient[0] - expected0) <= 1.0e-12);
            CHECK(std::fabs(gradient[1] - expected1) <= 1.0e-12);
        }

        // 有限差分独立校验（中心差分）。
        const Float64 step = 1.0e-5;
        const Float64 fPlus = graph.Evaluate(
            root, {point[0] + step, point[1]});
        const Float64 fMinus = graph.Evaluate(
            root, {point[0] - step, point[1]});
        const Float64 numeric = (fPlus - fMinus) / (2.0 * step);
        CHECK(std::fabs(numeric - gradient[0]) <= 1.0e-7);

        const String text = graph.ToString(root);
        CHECK(StringView(text).IndexOf(StringView("sin(")) != StringView::NPos);
        CHECK(StringView(text).IndexOf(StringView("x0")) != StringView::NPos);

        // 无效节点。
        CHECK(graph.Evaluate(SymbolicGraph::InvalidNode, {}) == 0.0);
        std::vector<Float64> invalidGradient;
        CHECK(!graph.Gradient(SymbolicGraph::InvalidNode, {}, invalidGradient));
    }
}
