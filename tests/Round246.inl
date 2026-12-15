// ============================================================================
//  第 246 轮：绑定组布局（1 文件 / 6 能力，本体 Graphics/Compute）
//  oracle：tools/round246_oracle.py
//  合并类（CombinedImageSampler）同时计入采样器与纹理。
// ============================================================================
#include "../ASL/Graphics/Compute/BindGroupLayout.h"

void TestRound246()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体246 / 布局语义对拍");
    for (const auto& c : BgCases)
    {
        BindGroupLayout layout;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                got = static_cast<Int64>(static_cast<UInt32>(layout.Add(BindingEntry{
                    static_cast<UInt32>(op.a), static_cast<BindingKind>(op.b),
                    static_cast<UInt32>(op.c), static_cast<UInt8>(op.d)})));
                break;
            case 1: got = static_cast<Int64>(layout.DescriptorCount(
                        static_cast<BindingKind>(op.a))); break;
            case 2: got = static_cast<Int64>(layout.TotalDescriptors()); break;
            case 3:
            {
                BindingLimits limits;
                limits.MaxSamplers = static_cast<UInt32>(c.maxSamplers);
                limits.MaxTextures = static_cast<UInt32>(c.maxTextures);
                limits.MaxBuffers = static_cast<UInt32>(c.maxBuffers);
                got = static_cast<Int64>(static_cast<UInt32>(layout.Validate(limits)));
                break;
            }
            case 4: got = static_cast<Int64>(layout.Key() & 0xFFFFFFFFull); break;
            default: got = static_cast<Int64>(layout.Count()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体246 / 冲突、计数与键");
    {
        BindGroupLayout layout;
        CHECK(layout.Add(BindingEntry{0, BindingKind::UniformBuffer, 1,
                                      static_cast<UInt8>(ShaderStageMask::Vertex)})
              == BindGroupErrors::None);
        // 槽位重复
        CHECK(layout.Add(BindingEntry{0, BindingKind::Sampler, 1,
                                      static_cast<UInt8>(ShaderStageMask::Fragment)})
              == BindGroupErrors::DuplicateSlot);
        // 数量为 0
        CHECK(layout.Add(BindingEntry{1, BindingKind::Sampler, 0,
                                      static_cast<UInt8>(ShaderStageMask::Fragment)})
              == BindGroupErrors::ZeroCount);
        // 阶段掩码为空
        CHECK(layout.Add(BindingEntry{2, BindingKind::Sampler, 1, 0})
              == BindGroupErrors::EmptyStageMask);
        // 槽位越界
        CHECK(layout.Add(BindingEntry{32, BindingKind::Sampler, 1,
                                      static_cast<UInt8>(ShaderStageMask::Fragment)})
              == BindGroupErrors::SlotOutOfRange);

        CHECK(layout.Count() == 1);
        const UInt64 keyBefore = layout.Key();

        // 合并类同时计入采样器与纹理
        CHECK(layout.Add(BindingEntry{1, BindingKind::CombinedImageSampler, 2,
                                      static_cast<UInt8>(ShaderStageMask::Fragment)})
              == BindGroupErrors::None);
        // 合并类是独立类别；只有 Validate 会把它们折算进采样器/纹理上限
        CHECK(layout.DescriptorCount(BindingKind::CombinedImageSampler) == 2);
        CHECK(layout.DescriptorCount(BindingKind::Sampler) == 0);
        CHECK(layout.DescriptorCount(BindingKind::SampledTexture) == 0);
        CHECK(layout.DescriptorCount(BindingKind::UniformBuffer) == 1);
        CHECK(layout.Key() != keyBefore);

        BindingLimits tight;
        tight.MaxSamplers = 1;
        tight.MaxTextures = 1;
        tight.MaxBuffers = 1;
        const BindGroupErrors errors = layout.Validate(tight);
        CHECK(HasError(errors, BindGroupErrors::ExceedsSamplers));
        CHECK(HasError(errors, BindGroupErrors::ExceedsTextures));
        CHECK(!HasError(errors, BindGroupErrors::ExceedsBuffers));

        // 上限 0 表示不检查
        BindingLimits unlimited;
        unlimited.MaxSamplers = 0;
        unlimited.MaxTextures = 0;
        unlimited.MaxBuffers = 0;
        CHECK(layout.Validate(unlimited) == BindGroupErrors::None);

        layout.Clear();
        CHECK(layout.Count() == 0);
    }
}
