// ============================================================================
//  第 391 批：RenderGraphCompiler 暖缓存
//  oracle：重复 Compile 命中缓存且统计不变、错误串被清空；
//  修改入口使缓存失效并重新编译；失败图不会写入缓存。
// ============================================================================
#include "../ASL/Graphics/Compute/RenderGraphCompiler.h"

#include <cstddef>
#include <string>

static void TestRound391()
{
    using namespace ASL::Graphics::Compute;
    using ASL::UInt32;

    CHECK_SECTION("本体391 / 暖缓存命中");
    {
        RenderGraphCompiler compiler;
        RenderGraphResource output;
        output.Size = 1024;
        output.Output = true;
        (void)compiler.AddResource(output);
        RenderGraphResource intermediate;
        intermediate.Size = 512;
        (void)compiler.AddResource(intermediate);

        RenderGraphPass producer;
        producer.Name = ASL::String("producer");
        producer.Writes.push_back(0);
        (void)compiler.AddPass(producer);

        RenderGraphPass consumer;
        consumer.Name = ASL::String("consumer");
        consumer.Reads.push_back(0);
        consumer.Writes.push_back(1);
        (void)compiler.AddPass(consumer);

        CHECK(!compiler.IsCompiled());
        CHECK(compiler.Compile());
        CHECK(compiler.IsCompiled());
        const RenderGraphStats first = compiler.Stats();
        CHECK(first.InputPasses == 2);
        CHECK(first.KeptPasses == 1);
        CHECK(first.CulledPasses == 1);
        CHECK(first.Barriers >= 1);

        ASL::String error("stale");
        CHECK(compiler.Compile(&error));
        CHECK(error.IsEmpty());
        const RenderGraphStats second = compiler.Stats();
        CHECK(second.InputPasses == first.InputPasses);
        CHECK(second.KeptPasses == first.KeptPasses);
        CHECK(second.CulledPasses == first.CulledPasses);
        CHECK(second.Barriers == first.Barriers);
        CHECK(second.PeakBytes == first.PeakBytes);
        CHECK(second.Makespan == first.Makespan);
        CHECK(compiler.Barriers().size() == first.Barriers);

        // 修改入口使缓存失效
        RenderGraphPass effect;
        effect.Name = ASL::String("effect");
        effect.Reads.push_back(0);
        effect.Writes.push_back(1);
        effect.SideEffect = true;
        (void)compiler.AddPass(effect);
        CHECK(!compiler.IsCompiled());
        CHECK(compiler.Compile());
        CHECK(compiler.Stats().InputPasses == 3);
        CHECK(compiler.Stats().KeptPasses == 2);
        CHECK(compiler.Stats().CulledPasses == 1);

        RenderGraphResource extra;
        extra.Size = 256;
        (void)compiler.AddResource(extra);
        CHECK(!compiler.IsCompiled());
        CHECK(compiler.Compile());
        CHECK(compiler.Stats().InputPasses == 3);

        compiler.Clear();
        CHECK(!compiler.IsCompiled());
        CHECK(compiler.Stats().InputPasses == 0);
        CHECK(compiler.Barriers().empty());
        CHECK(compiler.Compile());
        CHECK(compiler.Stats().InputPasses == 0);
    }

    CHECK_SECTION("本体391 / 失败不缓存");
    {
        RenderGraphCompiler compiler;
        RenderGraphResource only;
        only.Size = 128;
        (void)compiler.AddResource(only);
        RenderGraphPass pass;
        pass.Name = ASL::String("bad");
        pass.Reads.push_back(7);
        (void)compiler.AddPass(pass);

        ASL::String error;
        CHECK(!compiler.Compile(&error));
        CHECK(!error.IsEmpty());
        CHECK(!compiler.IsCompiled());
        CHECK(!compiler.Compile());
        CHECK(!compiler.IsCompiled());

        RenderGraphCompiler dependency;
        (void)dependency.AddResource(only);
        (void)dependency.AddPass(RenderGraphPass{});
        dependency.AddDependency(0, 5);
        CHECK(!dependency.Compile());
        CHECK(!dependency.IsCompiled());
    }
}
