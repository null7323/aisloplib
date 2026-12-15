// ============================================================================
//  第 245 轮：图形管线状态（1 文件 / 5 能力，本体 Graphics/Compute）
//  oracle：tools/round245_oracle.py
//  校验用一位一因的掩码，状态键用固定字段顺序的 FNV-1a。
// ============================================================================
#include "../ASL/Graphics/Compute/PipelineState.h"

void TestRound245()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    constexpr PipelineState opaque = DefaultOpaque();
    static_assert(Validate(opaque) == PipelineErrors::None);
    static_assert(opaque.DepthStencil.DepthEnable && opaque.DepthStencil.DepthWrite);
    static_assert(!opaque.Blend.Targets[0].Enable);
    // 状态键只依赖字段：同预设必同键
    static_assert(StateKey(DefaultOpaque()) == StateKey(DefaultOpaque()));

    CHECK_SECTION("本体245 / 状态语义对拍");
    for (const auto& c : Ps245Cases)
    {
        PipelineState state;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: state.SampleCount = static_cast<UInt32>(op.a); break;
            case 1: state.Topology = static_cast<PrimitiveTopology>(op.a); break;
            case 2: state.Raster.Cull = static_cast<CullMode>(op.a); break;
            case 3: state.Raster.Fill = static_cast<FillMode>(op.a); break;
            case 4:
                state.DepthStencil.DepthEnable = (op.a != 0);
                state.DepthStencil.DepthWrite = (op.b != 0);
                state.DepthStencil.DepthFunc = static_cast<ComparisonFunction>(op.c);
                break;
            case 5:
                state.DepthStencil.StencilEnable = (op.a != 0);
                state.DepthStencil.StencilReadMask = static_cast<UInt8>(op.b);
                state.DepthStencil.StencilWriteMask = static_cast<UInt8>(op.c);
                break;
            case 6:
                state.Blend.Targets[op.a].Enable = (op.b != 0);
                state.Blend.Targets[op.a].WriteMask = static_cast<UInt8>(op.c);
                state.Blend.Targets[op.a].ColorOperation =
                    static_cast<BlendOperation>(op.d);
                state.Blend.Targets[op.a].AlphaOperation =
                    static_cast<BlendOperation>(op.e);
                break;
            case 7: state.Blend.TargetCount = static_cast<UInt32>(op.a); break;
            case 8: state.PrimitiveRestart = (op.a != 0); break;
            case 9: state.Raster.DepthBias = op.a; break;
            case 10: got = static_cast<Int64>(static_cast<UInt32>(Validate(state))); break;
            default: got = static_cast<Int64>(StateKey(state) & 0xFFFFFFFFull); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体245 / 预设与错误位组合");
    {
        const PipelineState transparent = DefaultTransparent();
        CHECK(Validate(transparent) == PipelineErrors::None);
        CHECK(transparent.Blend.Targets[0].Enable);
        CHECK(!transparent.DepthStencil.DepthWrite);
        CHECK(StateKey(transparent) != StateKey(opaque));

        // 多个错误可同时出现，且互不覆盖
        PipelineState broken = opaque;
        broken.DepthStencil.DepthEnable = false;    // 深度关但写开 → 1<<4
        broken.DepthStencil.StencilEnable = true;   // 模板开但深度关 → 1<<3
        broken.Raster.DepthBias = 99;               // 越界 → 1<<5
        broken.SampleCount = 3;                     // 非法样本数 → 1<<0
        const PipelineErrors errors = Validate(broken);
        CHECK(HasError(errors, PipelineErrors::InvalidSampleCount));
        CHECK(HasError(errors, PipelineErrors::StencilWithoutDepth));
        CHECK(HasError(errors, PipelineErrors::DepthWriteWithoutTest));
        CHECK(HasError(errors, PipelineErrors::DepthBiasOutOfRange));
        CHECK(!HasError(errors, PipelineErrors::EmptyWriteMask));

        // 写掩码为 0 的"启用"目标才报错
        PipelineState masked = opaque;
        masked.Blend.Targets[0].Enable = true;
        masked.Blend.Targets[0].WriteMask = 0;
        CHECK(HasError(Validate(masked), PipelineErrors::EmptyWriteMask));
        masked.Blend.Targets[0].Enable = false;
        CHECK(!HasError(Validate(masked), PipelineErrors::EmptyWriteMask));

        // 边界值：深度偏移 -16 与 15 合法，-17 与 16 非法
        PipelineState bias = opaque;
        bias.Raster.DepthBias = -16;
        CHECK(!HasError(Validate(bias), PipelineErrors::DepthBiasOutOfRange));
        bias.Raster.DepthBias = 15;
        CHECK(!HasError(Validate(bias), PipelineErrors::DepthBiasOutOfRange));
        bias.Raster.DepthBias = -17;
        CHECK(HasError(Validate(bias), PipelineErrors::DepthBiasOutOfRange));
        bias.Raster.DepthBias = 16;
        CHECK(HasError(Validate(bias), PipelineErrors::DepthBiasOutOfRange));
    }
}
