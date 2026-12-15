#pragma once

// ============================================================================
//  ASL/Graphics/Compute/PipelineState.h
//  图形管线状态：默认值、合法性校验（位掩码）、状态键哈希
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  管线状态有几十个字段，非法组合（深度写入但没开深度测试、模板开启但深度
//  关闭、写掩码为 0 的混合目标）在各后端都只报一句笼统的"创建失败"。本模块
//  用纯数据结构描述这些状态，并在**提交给驱动之前**用一位一因的掩码指出问题，
//  同时给出可做状态排序/去重的 64 位状态键。
//
//  内容
//  * RasterizerState / DepthStencilState / BlendTarget / BlendState；
//  * PipelineState（含拓扑、样本数、图元重启）；
//  * Validate() → PipelineErrors 位掩码（一位一因）；
//  * StateKey() → FNV-1a 64 位键（字段顺序固定，浮点不参与，避免 -0.0 差异）；
//  * DefaultOpaque() / DefaultTransparent() 预设。
//
//  边界
//  --------------------------------------------------------------------------
//  校验只做与后端无关的通用规则，不检查具体格式支持；样本数只接受
//  1/2/4/8/16；深度偏移按 D3D 的 [-16, 15] 区间。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Graphics::Compute
{
    /// <summary>图元拓扑。</summary>
    enum class PrimitiveTopology : UInt8
    {
        /// <summary>点列表。</summary>
        PointList = 0,
        /// <summary>线段列表。</summary>
        LineList = 1,
        /// <summary>线段带。</summary>
        LineStrip = 2,
        /// <summary>三角形列表。</summary>
        TriangleList = 3,
        /// <summary>三角形带。</summary>
        TriangleStrip = 4
    };

    /// <summary>剔除模式。</summary>
    enum class CullMode : UInt8
    {
        /// <summary>不剔除。</summary>
        None = 0,
        /// <summary>剔除背面。</summary>
        Back = 1,
        /// <summary>剔除正面。</summary>
        Front = 2
    };

    /// <summary>填充模式。</summary>
    enum class FillMode : UInt8
    {
        /// <summary>实体填充。</summary>
        Solid = 0,
        /// <summary>线框。</summary>
        Wireframe = 1
    };

    /// <summary>比较函数。</summary>
    enum class ComparisonFunction : UInt8
    {
        /// <summary>总通过。</summary>
        Always = 0,
        /// <summary>永不通过。</summary>
        Never = 1,
        /// <summary>小于。</summary>
        Less = 2,
        /// <summary>小于等于。</summary>
        LessEqual = 3,
        /// <summary>等于。</summary>
        Equal = 4,
        /// <summary>不等于。</summary>
        NotEqual = 5,
        /// <summary>大于等于。</summary>
        GreaterEqual = 6,
        /// <summary>大于。</summary>
        Greater = 7
    };

    /// <summary>混合运算。</summary>
    enum class BlendOperation : UInt8
    {
        /// <summary>相加。</summary>
        Add = 0,
        /// <summary>相减（源 - 目标）。</summary>
        Subtract = 1,
        /// <summary>相减（目标 - 源）。</summary>
        ReverseSubtract = 2,
        /// <summary>取较小。</summary>
        Min = 3,
        /// <summary>取较大。</summary>
        Max = 4
    };

    /// <summary>管线校验错误位（一位一因，可组合）。</summary>
    enum class PipelineErrors : UInt32
    {
        /// <summary>无错误。</summary>
        None = 0,
        /// <summary>样本数不在 1/2/4/8/16 内。</summary>
        InvalidSampleCount = 1u << 0,
        /// <summary>启用的混合目标写掩码为 0。</summary>
        EmptyWriteMask = 1u << 1,
        /// <summary>启用的混合目标使用了非法混合运算。</summary>
        InvalidBlendOperation = 1u << 2,
        /// <summary>开启模板但未开启深度。</summary>
        StencilWithoutDepth = 1u << 3,
        /// <summary>开启深度写入但未开启深度测试。</summary>
        DepthWriteWithoutTest = 1u << 4,
        /// <summary>深度偏移超出 [-16, 15]。</summary>
        DepthBiasOutOfRange = 1u << 5,
        /// <summary>点列表开启了图元重启（无意义）。</summary>
        RestartOnPointList = 1u << 6,
        /// <summary>渲染目标数不在 1..8 内。</summary>
        InvalidTargetCount = 1u << 7
    };

    /// <summary>取错误位。</summary>
    [[nodiscard]] constexpr PipelineErrors operator|(PipelineErrors left,
                                                      PipelineErrors right) noexcept
    {
        return static_cast<PipelineErrors>(
            static_cast<UInt32>(left) | static_cast<UInt32>(right));
    }

    /// <summary>是否含指定错误位。</summary>
    [[nodiscard]] constexpr bool HasError(PipelineErrors value,
                                            PipelineErrors flag) noexcept
    {
        return (static_cast<UInt32>(value) & static_cast<UInt32>(flag)) != 0;
    }

    /// <summary>光栅化状态。</summary>
    struct RasterizerState final
    {
        /// <summary>填充模式。</summary>
        FillMode Fill = FillMode::Solid;
        /// <summary>剔除模式。</summary>
        CullMode Cull = CullMode::Back;
        /// <summary>正面是否为逆时针。</summary>
        bool FrontCounterClockwise = false;
        /// <summary>是否裁剪深度。</summary>
        bool DepthClip = true;
        /// <summary>常量深度偏移（-16..15）。</summary>
        Int32 DepthBias = 0;
        /// <summary>斜率相关深度偏移。</summary>
        Float32 SlopeScaledDepthBias = 0.0f;
        /// <summary>深度偏移钳制。</summary>
        Float32 DepthBiasClamp = 0.0f;
    };

    /// <summary>深度/模板状态。</summary>
    struct DepthStencilState final
    {
        /// <summary>是否启用深度测试。</summary>
        bool DepthEnable = true;
        /// <summary>是否写入深度。</summary>
        bool DepthWrite = true;
        /// <summary>深度比较函数。</summary>
        ComparisonFunction DepthFunc = ComparisonFunction::Less;
        /// <summary>是否启用模板。</summary>
        bool StencilEnable = false;
        /// <summary>模板读掩码。</summary>
        UInt8 StencilReadMask = 0xFF;
        /// <summary>模板写掩码。</summary>
        UInt8 StencilWriteMask = 0xFF;
    };

    /// <summary>单个渲染目标的混合状态。</summary>
    struct BlendTarget final
    {
        /// <summary>是否启用混合。</summary>
        bool Enable = false;
        /// <summary>写掩码（RGBA 四位）。</summary>
        UInt8 WriteMask = 0x0F;
        /// <summary>颜色混合运算。</summary>
        BlendOperation ColorOperation = BlendOperation::Add;
        /// <summary>Alpha 混合运算。</summary>
        BlendOperation AlphaOperation = BlendOperation::Add;
    };

    /// <summary>混合状态（最多 8 个目标）。</summary>
    struct BlendState final
    {
        /// <summary>最大目标数。</summary>
        static constexpr UInt32 MaximumTargets = 8;

        /// <summary>各目标状态。</summary>
        BlendTarget Targets[MaximumTargets]{};
        /// <summary>实际目标数。</summary>
        UInt32 TargetCount = 1;
        /// <summary>是否启用 alpha-to-coverage。</summary>
        bool AlphaToCoverage = false;
    };

    /// <summary>完整管线状态。</summary>
    struct PipelineState final
    {
        /// <summary>光栅化状态。</summary>
        RasterizerState Raster{};
        /// <summary>深度模板状态。</summary>
        DepthStencilState DepthStencil{};
        /// <summary>混合状态。</summary>
        BlendState Blend{};
        /// <summary>图元拓扑。</summary>
        PrimitiveTopology Topology = PrimitiveTopology::TriangleList;
        /// <summary>样本数。</summary>
        UInt32 SampleCount = 1;
        /// <summary>是否启用图元重启（仅带索引时有效）。</summary>
        bool PrimitiveRestart = false;
    };

    /// <summary>校验管线状态，返回错误位组合。</summary>
    [[nodiscard]] constexpr PipelineErrors Validate(const PipelineState& state) noexcept
    {
        UInt32 errors = 0;
        const UInt32 samples = state.SampleCount;
        if (samples != 1 && samples != 2 && samples != 4 && samples != 8 && samples != 16)
        {
            errors |= static_cast<UInt32>(PipelineErrors::InvalidSampleCount);
        }
        if (state.Blend.TargetCount < 1 || state.Blend.TargetCount > BlendState::MaximumTargets)
        {
            errors |= static_cast<UInt32>(PipelineErrors::InvalidTargetCount);
        }
        const UInt32 targetCount = (state.Blend.TargetCount > BlendState::MaximumTargets)
            ? BlendState::MaximumTargets : state.Blend.TargetCount;
        for (UInt32 i = 0; i < targetCount; ++i)
        {
            const BlendTarget& target = state.Blend.Targets[i];
            if (!target.Enable) { continue; }
            if (target.WriteMask == 0)
            {
                errors |= static_cast<UInt32>(PipelineErrors::EmptyWriteMask);
            }
            if (static_cast<UInt8>(target.ColorOperation) > 4
                || static_cast<UInt8>(target.AlphaOperation) > 4)
            {
                errors |= static_cast<UInt32>(PipelineErrors::InvalidBlendOperation);
            }
        }
        if (state.DepthStencil.StencilEnable && !state.DepthStencil.DepthEnable)
        {
            errors |= static_cast<UInt32>(PipelineErrors::StencilWithoutDepth);
        }
        if (state.DepthStencil.DepthWrite && !state.DepthStencil.DepthEnable)
        {
            errors |= static_cast<UInt32>(PipelineErrors::DepthWriteWithoutTest);
        }
        if (state.Raster.DepthBias < -16 || state.Raster.DepthBias > 15)
        {
            errors |= static_cast<UInt32>(PipelineErrors::DepthBiasOutOfRange);
        }
        if (state.PrimitiveRestart && state.Topology == PrimitiveTopology::PointList)
        {
            errors |= static_cast<UInt32>(PipelineErrors::RestartOnPointList);
        }
        return static_cast<PipelineErrors>(errors);
    }

    /// <summary>状态键：字段顺序固定，用于排序与去重（浮点不参与）。</summary>
    [[nodiscard]] constexpr UInt64 StateKey(const PipelineState& state) noexcept
    {
        UInt64 hash = 14695981039346656037ull;
        const auto mix = [&hash](UInt8 byte)
        {
            hash ^= static_cast<UInt64>(byte);
            hash *= 1099511628211ull;
        };
        mix(static_cast<UInt8>(state.SampleCount > 255 ? 255 : state.SampleCount));
        mix(static_cast<UInt8>(state.Topology));
        mix(static_cast<UInt8>(state.Raster.Cull));
        mix(static_cast<UInt8>(state.Raster.Fill));
        mix(state.DepthStencil.DepthEnable ? 1u : 0u);
        mix(state.DepthStencil.DepthWrite ? 1u : 0u);
        mix(static_cast<UInt8>(state.DepthStencil.DepthFunc));
        mix(state.DepthStencil.StencilEnable ? 1u : 0u);
        mix(state.DepthStencil.StencilReadMask);
        mix(state.DepthStencil.StencilWriteMask);
        mix(static_cast<UInt8>(state.Blend.TargetCount > 255 ? 255 : state.Blend.TargetCount));
        mix(state.PrimitiveRestart ? 1u : 0u);
        mix(static_cast<UInt8>(state.Raster.DepthBias & 0xFF));
        for (UInt32 i = 0; i < BlendState::MaximumTargets; ++i)
        {
            const BlendTarget& target = state.Blend.Targets[i];
            mix(target.Enable ? 1u : 0u);
            mix(target.WriteMask);
            mix(static_cast<UInt8>(target.ColorOperation));
            mix(static_cast<UInt8>(target.AlphaOperation));
        }
        return hash;
    }

    /// <summary>不透明预设：深度测试+写入、无混合、背面剔除。</summary>
    [[nodiscard]] constexpr PipelineState DefaultOpaque() noexcept
    {
        PipelineState state;
        state.Raster.Cull = CullMode::Back;
        state.Raster.Fill = FillMode::Solid;
        state.DepthStencil.DepthEnable = true;
        state.DepthStencil.DepthWrite = true;
        state.DepthStencil.DepthFunc = ComparisonFunction::Less;
        state.Blend.TargetCount = 1;
        state.Blend.Targets[0].Enable = false;
        state.Blend.Targets[0].WriteMask = 0x0F;
        state.SampleCount = 1;
        return state;
    }

    /// <summary>透明预设：混合开启、不写深度、双面。</summary>
    [[nodiscard]] constexpr PipelineState DefaultTransparent() noexcept
    {
        PipelineState state = DefaultOpaque();
        state.Raster.Cull = CullMode::None;
        state.DepthStencil.DepthWrite = false;
        state.Blend.Targets[0].Enable = true;
        state.Blend.Targets[0].ColorOperation = BlendOperation::Add;
        state.Blend.Targets[0].AlphaOperation = BlendOperation::Add;
        return state;
    }
}  // namespace ASL::Graphics::Compute
