// ============================================================================
//  bench/ASL_OptimizationBenchmark.cpp
//  第318轮优化基准：Wasm 预解码/帧池、符号工作区、渲染图生命周期、类型语言帧池
//
//  用法：./build.sh optbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 同进程内给出“简单重载 vs 工作区重载”的对照；
//  * Wasm / 渲染图 / 类型语言的数字直接对应第 317/316 轮的同一场景；
//  * 所有场景先校验结果再计时，只用于同机相对比较。
// ============================================================================

#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"
#include "../ASL/Graphics/Compute/RenderGraphCompiler.h"
#include "../ASL/Mathematics/Symbolic.h"
#include "../ASL/Scripting/TypedScript.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace ASL;
using namespace ASL::Emulation::Wasm;
using namespace ASL::Graphics::Compute;
using namespace ASL::Mathematics;

namespace
{
    using Clock = std::chrono::high_resolution_clock;
    std::uint64_t g_sink = 0;

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename Function>
    double MeasureMilliseconds(Function&& function, int iterations)
    {
        for (int i = 0; i < 3; ++i) { function(); }
        const std::uint64_t begin = NowNanoseconds();
        for (int i = 0; i < iterations; ++i) { function(); }
        const std::uint64_t end = NowNanoseconds();
        return static_cast<double>(end - begin) / 1.0e6 / static_cast<double>(iterations);
    }

    WasmModuleImage BuildWasm318()
    {
        WasmModuleBuilder module;
        const UInt32 sumType = module.AddType({WasmValueType::I32}, {WasmValueType::I64});
        const UInt32 unary = module.AddType({WasmValueType::I32}, {WasmValueType::I32});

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
        return module.TakeImage();
    }

    RenderGraphCompiler BuildRenderGraph318()
    {
        RenderGraphCompiler graph;
        std::vector<UInt32> resources;
        for (UInt32 i = 0; i < 128; ++i)
        {
            resources.push_back(graph.AddResource(
                RenderGraphResource{4096, 256, (i % 16) == 0, i == 127}));
        }
        for (UInt32 i = 0; i < 256; ++i)
        {
            RenderGraphPass pass;
            pass.Reads = {resources[(i + 127) % 128]};
            pass.Writes = {resources[i % 128]};
            pass.Queue = ((i % 4) == 0) ? RenderGraphQueue::Compute
                                        : RenderGraphQueue::Graphics;
            pass.Cost = (pass.Queue == RenderGraphQueue::Compute) ? 2.0 : 1.0;
            pass.SideEffect = (i % 32) == 0;
            graph.AddPass(pass);
        }
        return graph;
    }
}  // namespace

int main()
{
    // ------------------------------------------------------ Symbolic workspace
    {
        constexpr UInt32 VariableCount = 128;
        std::vector<Float64> point(VariableCount);
        for (UInt32 i = 0; i < VariableCount; ++i)
        {
            point[i] = 0.5 + static_cast<Float64>(i) * 0.01;
        }
        SymbolicGraph graph;
        SymbolicGraph::NodeId root = graph.Constant(0.0);
        for (UInt32 i = 0; i < VariableCount; ++i)
        {
            const auto x = graph.Variable(i);
            root = graph.Add(
                root,
                graph.Add(
                    graph.Multiply(graph.Sin(x),
                                   graph.Exp(graph.Multiply(x, graph.Constant(0.01)))),
                    graph.Power(x, graph.Constant(2.0))));
        }
        const auto derivative = graph.Differentiate(root, 0);
        (void)graph.Evaluate(root, point);

        const double simpleEvalNs = MeasureMilliseconds([&]()
        {
            for (int i = 0; i < 2000; ++i)
            {
                g_sink += static_cast<std::uint64_t>(graph.Evaluate(root, point));
            }
        }, 3) * 1.0e6 / 2000.0;

        SymbolicGraph::SymbolicWorkspace workspace;
        (void)graph.Evaluate(root, point, workspace);
        const double workspaceEvalNs = MeasureMilliseconds([&]()
        {
            for (int i = 0; i < 2000; ++i)
            {
                g_sink += static_cast<std::uint64_t>(
                    graph.Evaluate(root, point, workspace));
            }
        }, 3) * 1.0e6 / 2000.0;

        std::vector<Float64> gradient;
        const double simpleGradientNs = MeasureMilliseconds([&]()
        {
            for (int i = 0; i < 1000; ++i)
            {
                (void)graph.Gradient(derivative, point, gradient);
                g_sink += static_cast<std::uint64_t>(gradient[0]);
            }
        }, 3) * 1.0e6 / 1000.0;

        SymbolicGraph::SymbolicWorkspace gradientWorkspace;
        const double workspaceGradientNs = MeasureMilliseconds([&]()
        {
            for (int i = 0; i < 1000; ++i)
            {
                (void)graph.Gradient(derivative, point, gradient, gradientWorkspace);
                g_sink += static_cast<std::uint64_t>(gradient[0]);
            }
        }, 3) * 1.0e6 / 1000.0;

        std::printf("Symbolic 128 变量求值  : 简单 %7.1f ns -> 工作区 %7.1f ns  %.2fx\n",
                    simpleEvalNs, workspaceEvalNs,
                    workspaceEvalNs > 0.0 ? simpleEvalNs / workspaceEvalNs : 0.0);
        std::printf("Symbolic 梯度          : 简单 %7.1f ns -> 工作区 %7.1f ns  %.2fx\n",
                    simpleGradientNs, workspaceGradientNs,
                    workspaceGradientNs > 0.0 ? simpleGradientNs / workspaceGradientNs : 0.0);
    }

    // ----------------------------------------------------------------- Wasm
    {
        WasmExecutionEngine engine(BuildWasm318());
        if (!engine.IsValid())
        {
            std::printf("[optbench] Wasm 无效：%s\n", engine.Error().CStr());
            return 1;
        }
        String error;
        WasmRunOptions options;
        options.MaxSteps = 100000000;
        constexpr UInt32 SumCount = 1000000;
        const auto sum = engine.Invoke(0, {WasmValue::FromI32(SumCount)}, error, options);
        const auto fib = engine.Invoke(1, {WasmValue::FromI32(20)}, error, options);
        if (sum.empty() || sum[0].I64() != 499999500000ull || fib.empty()
            || fib[0].I32() != 6765u)
        {
            std::printf("[optbench] Wasm 结果错误：%s\n", error.CStr());
            return 1;
        }
        const double sumMs = MeasureMilliseconds([&]()
        {
            g_sink += engine.Invoke(0, {WasmValue::FromI32(SumCount)}, error, options)[0].I64();
        }, 8);
        const double fibMs = MeasureMilliseconds([&]()
        {
            g_sink += engine.Invoke(1, {WasmValue::FromI32(20)}, error, options)[0].I32();
        }, 8);
        std::printf("Wasm 求和 1e6 / fib(20): %7.3f ms / %7.3f ms  (%.1f M迭代/s)\n",
                    sumMs, fibMs, (SumCount / 1.0e6) / (sumMs / 1000.0));
    }

    // ---------------------------------------------------------- RenderGraph
    {
        RenderGraphCompiler graph = BuildRenderGraph318();
        String error;
        if (!graph.Compile(&error)) { std::printf("[optbench] 渲染图失败\n"); return 1; }
        const double compileMs = MeasureMilliseconds([&]()
        {
            (void)graph.Compile(&error);
            g_sink += graph.ExecutionOrder().size();
        }, 40);
        std::printf("RenderGraph 256 pass   : %7.3f ms/次  barriers=%u peak=%llu B\n",
                    compileMs, graph.Stats().Barriers,
                    static_cast<unsigned long long>(graph.Stats().PeakBytes));
    }

    // ------------------------------------------------------------ TypedScript
    {
        using namespace ASL::Scripting;
        const char* source =
            "fn fib(n: int) -> int { if (n < 2) { return n; }"
            " return fib(n - 1) + fib(n - 2); }"
            "let x: int = fib(12);";
        TsDiagnostic diagnostic;
        TypedScriptProgram probe;
        if (!TypedScriptProgram::Compile(StringView(source), probe, diagnostic)
            || !probe.Run(diagnostic))
        {
            std::printf("[optbench] TypedScript 失败：%s\n", diagnostic.Message.CStr());
            return 1;
        }
        TsValue value;
        if (!probe.GetGlobal(StringView("x"), value) || value.Int != 144)
        {
            std::printf("[optbench] TypedScript 结果错误\n");
            return 1;
        }
        const double fibNs = MeasureMilliseconds([&]()
        {
            TypedScriptProgram program;
            (void)TypedScriptProgram::Compile(StringView(source), program, diagnostic);
            (void)program.Run(diagnostic);
            TsValue computed;
            (void)program.GetGlobal(StringView("x"), computed);
            g_sink += static_cast<std::uint64_t>(computed.Int);
        }, 20) * 1.0e6;
        std::printf("TypedScript fib(12)    : %7.1f ns/次\n", fibNs);
    }

    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
