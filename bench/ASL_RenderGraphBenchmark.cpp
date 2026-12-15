// ============================================================================
//  bench/ASL_RenderGraphBenchmark.cpp
//  RenderGraphCompiler 冷暖编译对比
//
//  构图不计时：先测首次 Compile（冷），再测图未变更时的重复 Compile（暖）。
//  暖路径应在常数时间内返回上次成功结果。
// ============================================================================

#include "../ASL/Graphics/Compute/RenderGraphCompiler.h"

#include <chrono>
#include <cstdio>

using namespace ASL;
using namespace ASL::Graphics::Compute;

namespace
{
    using Clock = std::chrono::steady_clock;

    RenderGraphCompiler BuildGraph()
    {
        RenderGraphCompiler compiler;
        constexpr UInt32 resourceCount = 128;
        for (UInt32 index = 0; index < resourceCount; ++index)
        {
            RenderGraphResource resource;
            resource.Size = 1024ull * (index + 1);
            resource.Alignment = 256;
            resource.Output = (index == 0);
            (void)compiler.AddResource(resource);
        }
        constexpr UInt32 passCount = 512;
        for (UInt32 index = 0; index < passCount; ++index)
        {
            RenderGraphPass pass;
            pass.Name = String("pass");
            pass.Reads.push_back(index % resourceCount);
            pass.Writes.push_back((index + 1) % resourceCount);
            pass.Queue = (index % 3 == 0) ? RenderGraphQueue::Compute
                                          : RenderGraphQueue::Graphics;
            pass.Cost = 1.0;
            pass.SideEffect = (index + 1 == passCount);
            (void)compiler.AddPass(std::move(pass));
        }
        return compiler;
    }
}  // namespace

int main()
{
    RenderGraphCompiler compiler = BuildGraph();
    const auto coldStart = Clock::now();
    const bool coldOk = compiler.Compile();
    const auto coldEnd = Clock::now();
    const double coldMs =
        std::chrono::duration<double, std::milli>(coldEnd - coldStart).count();
    std::printf("[rg] cold compile=%s %.3f ms passes=%u kept=%u culled=%u barriers=%u\n",
                coldOk ? "ok" : "fail", coldMs,
                compiler.Stats().InputPasses, compiler.Stats().KeptPasses,
                compiler.Stats().CulledPasses, compiler.Stats().Barriers);

    constexpr Int32 iterations = 200000;
    UInt32 sink = 0;
    const auto warmStart = Clock::now();
    for (Int32 index = 0; index < iterations; ++index)
    {
        sink += compiler.Compile() ? 1u : 0u;
    }
    const auto warmEnd = Clock::now();
    const double warmMs =
        std::chrono::duration<double, std::milli>(warmEnd - warmStart).count();
    const double warmNs = warmMs * 1000000.0 / iterations;
    std::printf("[rg] warm compile %.3f ms total, %.1f ns/call, sink=%u\n",
                warmMs, warmNs, sink % 97);
    std::printf("[rg] cold %.1f ns/call vs warm %.1f ns/call -> %.1fx\n",
                coldMs * 1000000.0, warmNs,
                (coldMs * 1000000.0) / (warmNs > 0.0 ? warmNs : 1.0e-9));
    return 0;
}
