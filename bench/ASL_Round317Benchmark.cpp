// ============================================================================
//  bench/ASL_Round317Benchmark.cpp
//  第317轮重型设施基准：Wasm MVP 执行 / 渲染图编译 / 符号求导
//
//  用法：./build.sh facilitybench
//
//  说明
//  --------------------------------------------------------------------------
//  * 每个场景先做结果校验，再计时；失败时返回非零；
//  * Wasm：循环求和（整数）与递归 fib（调用开销）；
//  * RenderGraph：256 pass / 128 资源的静态编译吞吐；
//  * Symbolic：128 变量的表达式构建 + 符号求导 / 求值 / 反向梯度；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/Emulation/Wasm/WasmMvpInterpreter.h"
#include "../ASL/Graphics/Compute/RenderGraphCompiler.h"
#include "../ASL/Mathematics/Symbolic.h"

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

    WasmModuleImage BuildWasmModule()
    {
        WasmModuleBuilder module;
        const UInt32 unary = module.AddType({WasmValueType::I32}, {WasmValueType::I64});
        const UInt32 recursive = module.AddType({WasmValueType::I32},
                                                {WasmValueType::I32});

        // sum(n)：i64 累加 0..n-1
        WasmCodeBuilder sum;
        sum.Block().Loop()
            .LocalGet(1).LocalGet(0).Op(0x4F).BrIf(1)          // i >= n -> 退出
            .LocalGet(2).LocalGet(1).Op(0xAD).Op(0x7C).LocalSet(2)  // s += extend_u(i)
            .LocalGet(1).I32Const(1).Op(0x6A).LocalSet(1)       // ++i
            .Br(0)
            .End().End()
            .LocalGet(2).End();
        module.AddFunction(unary, {WasmValueType::I32, WasmValueType::I64}, sum.Code());

        // fib(n)：递归调用自身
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
        module.AddFunction(recursive, {}, fib.Code());
        return module.TakeImage();
    }

    RenderGraphCompiler BuildRenderGraph()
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
            pass.Name = String("pass");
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
    // ---------------------------------------------------------------- Wasm
    {
        WasmExecutionEngine engine(BuildWasmModule());
        if (!engine.IsValid())
        {
            std::printf("[facilitybench] Wasm 模块无效：%s\n", engine.Error().CStr());
            return 1;
        }
        String error;
        WasmRunOptions options;
        options.MaxSteps = 100000000;
        constexpr UInt32 SumCount = 1000000;
        const auto sumResult = engine.Invoke(0, {WasmValue::FromI32(SumCount)}, error,
                                             options);
        if (sumResult.empty() || sumResult[0].I64() != 499999500000ull)
        {
            std::printf("[facilitybench] Wasm 求和结果错误：%s\n", error.CStr());
            return 1;
        }
        const auto fibResult = engine.Invoke(1, {WasmValue::FromI32(20)}, error, options);
        if (fibResult.empty() || fibResult[0].I32() != 6765u)
        {
            std::printf("[facilitybench] Wasm fib 结果错误：%s\n", error.CStr());
            return 1;
        }

        const double sumMs = MeasureMilliseconds([&]()
        {
            const auto result = engine.Invoke(0, {WasmValue::FromI32(SumCount)}, error,
                                              options);
            g_sink += result.empty() ? 0 : result[0].I64();
        }, 8);
        const double fibMs = MeasureMilliseconds([&]()
        {
            const auto result = engine.Invoke(1, {WasmValue::FromI32(20)}, error, options);
            g_sink += result.empty() ? 0 : result[0].I32();
        }, 8);
        std::printf("Wasm 循环求和 1e6    : %8.3f ms/次  %7.1f M迭代/s\n",
                    sumMs, (SumCount / 1.0e6) / (sumMs / 1000.0));
        std::printf("Wasm fib(20) 递归    : %8.3f ms/次\n", fibMs);
    }

    // ---------------------------------------------------------- RenderGraph
    {
        RenderGraphCompiler graph = BuildRenderGraph();
        String error;
        if (!graph.Compile(&error))
        {
            std::printf("[facilitybench] 渲染图编译失败：%s\n", error.CStr());
            return 1;
        }
        const RenderGraphStats stats = graph.Stats();
        const double compileMs = MeasureMilliseconds([&]()
        {
            (void)graph.Compile(&error);
            g_sink += graph.ExecutionOrder().size();
        }, 40);
        std::printf("RenderGraph 256 pass : %8.3f ms/次  kept=%u culled=%u barriers=%u\n",
                    compileMs, stats.KeptPasses, stats.CulledPasses, stats.Barriers);
        std::printf("                        peak=%llu B total=%llu B makespan=%.1f\n",
                    static_cast<unsigned long long>(stats.PeakBytes),
                    static_cast<unsigned long long>(stats.TotalBytes), stats.Makespan);
    }

    // -------------------------------------------------------------- Symbolic
    {
        constexpr UInt32 VariableCount = 128;
        std::vector<Float64> point(VariableCount);
        for (UInt32 i = 0; i < VariableCount; ++i)
        {
            point[i] = 0.5 + static_cast<Float64>(i) * 0.01;
        }

        const auto buildExpression = [&](SymbolicGraph& graph) -> SymbolicGraph::NodeId
        {
            SymbolicGraph::NodeId expression = graph.Constant(0.0);
            for (UInt32 i = 0; i < VariableCount; ++i)
            {
                const auto x = graph.Variable(i);
                const auto term = graph.Add(
                    graph.Multiply(graph.Sin(x), graph.Exp(graph.Multiply(
                        x, graph.Constant(0.01)))),
                    graph.Power(x, graph.Constant(2.0)));
                expression = graph.Add(expression, term);
            }
            return expression;
        };

        SymbolicGraph check;
        const auto checkRoot = buildExpression(check);
        const auto checkDerivative = check.Differentiate(checkRoot, 0);
        const Float64 value = check.Evaluate(checkRoot, point);
        const Float64 derivative = check.Evaluate(checkDerivative, point);
        std::vector<Float64> gradient;
        if (!check.Gradient(checkRoot, point, gradient) || gradient.size() != VariableCount)
        {
            std::printf("[facilitybench] 符号梯度失败\n");
            return 1;
        }
        if (!(value > 0.0) || !(derivative > 0.0))
        {
            std::printf("[facilitybench] 符号求值异常\n");
            return 1;
        }

        const double buildMs = MeasureMilliseconds([&]()
        {
            SymbolicGraph graph;
            const auto root = buildExpression(graph);
            const auto derived = graph.Differentiate(root, 0);
            g_sink += static_cast<std::uint64_t>(graph.Evaluate(derived, point));
        }, 20);
        SymbolicGraph evaluateGraph;
        const auto evaluateRoot = buildExpression(evaluateGraph);
        const double evaluateNs = MeasureMilliseconds([&]()
        {
            for (int i = 0; i < 2000; ++i)
            {
                g_sink += static_cast<std::uint64_t>(evaluateGraph.Evaluate(evaluateRoot, point));
            }
        }, 3) * 1.0e6 / 2000.0;
        const double gradientNs = MeasureMilliseconds([&]()
        {
            std::vector<Float64> result;
            for (int i = 0; i < 1000; ++i)
            {
                (void)evaluateGraph.Gradient(evaluateRoot, point, result);
                g_sink += static_cast<std::uint64_t>(result[0]);
            }
        }, 3) * 1.0e6 / 1000.0;
        std::printf("Symbolic 128 变量    : 构建+求导 %8.3f ms/次  nodes=%zu\n",
                    buildMs, check.NodeCount());
        std::printf("                        求值 %8.1f ns | 梯度 %8.1f ns\n",
                    evaluateNs, gradientNs);
    }

    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
