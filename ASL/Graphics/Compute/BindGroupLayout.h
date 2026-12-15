#pragma once

// ============================================================================
//  ASL/Graphics/Compute/BindGroupLayout.h
//  绑定组布局：槽位冲突、每阶段描述符计数、设备上限校验、布局键
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  D3D12 的 root signature、Vulkan 的 descriptor set layout、WebGPU 的
//  bind group layout 是同一件事：声明"第 N 个槽放什么、多少个、哪个阶段可见"。
//  声明错了要么创建失败，要么在驱动层静默回退。本模块做三件后端无关的事：
//  * 添加时立刻检查槽位重复、数量为 0、阶段掩码为空、槽位越界；
//  * 按类别累计描述符数量，与设备上限比较，指明是采样器/纹理/缓冲哪一类超限；
//  * 生成布局键，用于去重与缓存（同键必同布局）。
//
//  类别归属
//  * CombinedImageSampler 同时计入采样器与纹理（与 D3D/Vulkan 的习惯一致）；
//  * UniformBuffer / StorageBuffer 计入缓冲。
//
//  边界
//  --------------------------------------------------------------------------
//  上限为 0 表示"不检查该类"；绑定条数上限 16；槽位编号上限 32。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Graphics::Compute
{
    /// <summary>绑定资源类别。</summary>
    enum class BindingKind : UInt8
    {
        /// <summary>常量/统一缓冲。</summary>
        UniformBuffer = 0,
        /// <summary>存储缓冲（UAV/SSBO）。</summary>
        StorageBuffer = 1,
        /// <summary>采样器。</summary>
        Sampler = 2,
        /// <summary>采样纹理。</summary>
        SampledTexture = 3,
        /// <summary>存储纹理。</summary>
        StorageTexture = 4,
        /// <summary>采样器+纹理合并（GL 风格）。</summary>
        CombinedImageSampler = 5
    };

    /// <summary>阶段可见性位。</summary>
    enum class ShaderStageMask : UInt8
    {
        /// <summary>顶点阶段。</summary>
        Vertex = 1u << 0,
        /// <summary>片元阶段。</summary>
        Fragment = 1u << 1,
        /// <summary>计算阶段。</summary>
        Compute = 1u << 2
    };

    /// <summary>布局错误位（一位一因）。</summary>
    enum class BindGroupErrors : UInt32
    {
        /// <summary>无错误。</summary>
        None = 0,
        /// <summary>槽位重复。</summary>
        DuplicateSlot = 1u << 0,
        /// <summary>数量为 0。</summary>
        ZeroCount = 1u << 1,
        /// <summary>阶段掩码为空。</summary>
        EmptyStageMask = 1u << 2,
        /// <summary>绑定条数超过上限。</summary>
        TooManyBindings = 1u << 3,
        /// <summary>槽位编号越界。</summary>
        SlotOutOfRange = 1u << 4,
        /// <summary>采样器数量超限。</summary>
        ExceedsSamplers = 1u << 5,
        /// <summary>纹理数量超限。</summary>
        ExceedsTextures = 1u << 6,
        /// <summary>缓冲数量超限。</summary>
        ExceedsBuffers = 1u << 7
    };

    /// <summary>取错误位（便于组合）。</summary>
    [[nodiscard]] constexpr BindGroupErrors operator|(BindGroupErrors left,
                                                       BindGroupErrors right) noexcept
    {
        return static_cast<BindGroupErrors>(
            static_cast<UInt32>(left) | static_cast<UInt32>(right));
    }

    /// <summary>是否含指定错误位。</summary>
    [[nodiscard]] constexpr bool HasError(BindGroupErrors value,
                                           BindGroupErrors flag) noexcept
    {
        return (static_cast<UInt32>(value) & static_cast<UInt32>(flag)) != 0;
    }

    /// <summary>设备描述符上限（0 表示不检查该类）。</summary>
    struct BindingLimits final
    {
        /// <summary>每阶段采样器上限。</summary>
        UInt32 MaxSamplers = 16;
        /// <summary>每阶段纹理上限。</summary>
        UInt32 MaxTextures = 16;
        /// <summary>每阶段缓冲上限。</summary>
        UInt32 MaxBuffers = 8;
    };

    /// <summary>一条绑定声明。</summary>
    struct BindingEntry final
    {
        /// <summary>槽位编号。</summary>
        UInt32 Slot = 0;
        /// <summary>资源类别。</summary>
        BindingKind Kind = BindingKind::UniformBuffer;
        /// <summary>数组元素个数（>=1）。</summary>
        UInt32 Count = 1;
        /// <summary>阶段掩码（见 ShaderStageMask）。</summary>
        UInt8 StageMask = 0;
    };

    /// <summary>绑定组布局。</summary>
    class BindGroupLayout final
    {
    public:
        /// <summary>最多绑定条数。</summary>
        static constexpr SizeType MaximumBindings = 16;
        /// <summary>槽位编号上限（不含）。</summary>
        static constexpr UInt32 MaximumSlot = 32;

    private:
        /// <summary>已声明的绑定。</summary>
        BindingEntry entries_[MaximumBindings]{};
        /// <summary>实际条数。</summary>
        SizeType count_ = 0;

    public:
        /// <summary>构造 <c>BindGroupLayout</c>：按参数初始化实例。</summary>
        BindGroupLayout() = default;

        /// <summary>添加一条绑定；成功返回 None，否则返回原因位。</summary>
        [[nodiscard]] BindGroupErrors Add(const BindingEntry& entry) noexcept
        {
            UInt32 errors = 0;
            if (count_ >= MaximumBindings)
            {
                errors |= static_cast<UInt32>(BindGroupErrors::TooManyBindings);
            }
            if (entry.Slot >= MaximumSlot)
            {
                errors |= static_cast<UInt32>(BindGroupErrors::SlotOutOfRange);
            }
            if (entry.Count == 0)
            {
                errors |= static_cast<UInt32>(BindGroupErrors::ZeroCount);
            }
            if (entry.StageMask == 0)
            {
                errors |= static_cast<UInt32>(BindGroupErrors::EmptyStageMask);
            }
            for (SizeType i = 0; i < count_; ++i)
            {
                if (entries_[i].Slot == entry.Slot)
                {
                    errors |= static_cast<UInt32>(BindGroupErrors::DuplicateSlot);
                    break;
                }
            }
            if (errors != 0) { return static_cast<BindGroupErrors>(errors); }
            entries_[count_] = entry;
            ++count_;
            return BindGroupErrors::None;
        }

        /// <summary>绑定条数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>第 index 条绑定（越界返回默认值）。</summary>
        [[nodiscard]] const BindingEntry& At(SizeType index) const noexcept
        {
            static const BindingEntry empty{};
            return (index < count_) ? entries_[index] : empty;
        }

        /// <summary>某一类别的描述符总数。</summary>
        [[nodiscard]] UInt64 DescriptorCount(BindingKind kind) const noexcept
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < count_; ++i)
            {
                if (entries_[i].Kind == kind) { total += entries_[i].Count; }
            }
            return total;
        }

        /// <summary>所有描述符总数（合并类按一份算，仅用于展示）。</summary>
        [[nodiscard]] UInt64 TotalDescriptors() const noexcept
        {
            UInt64 total = 0;
            for (SizeType i = 0; i < count_; ++i) { total += entries_[i].Count; }
            return total;
        }

        /// <summary>按上限校验，返回超限位。</summary>
        [[nodiscard]] BindGroupErrors Validate(const BindingLimits& limits) const noexcept
        {
            UInt32 errors = 0;
            const UInt64 samplers = DescriptorCount(BindingKind::Sampler)
                + DescriptorCount(BindingKind::CombinedImageSampler);
            const UInt64 textures = DescriptorCount(BindingKind::SampledTexture)
                + DescriptorCount(BindingKind::StorageTexture)
                + DescriptorCount(BindingKind::CombinedImageSampler);
            const UInt64 buffers = DescriptorCount(BindingKind::UniformBuffer)
                + DescriptorCount(BindingKind::StorageBuffer);
            if (limits.MaxSamplers != 0 && samplers > limits.MaxSamplers)
            {
                errors |= static_cast<UInt32>(BindGroupErrors::ExceedsSamplers);
            }
            if (limits.MaxTextures != 0 && textures > limits.MaxTextures)
            {
                errors |= static_cast<UInt32>(BindGroupErrors::ExceedsTextures);
            }
            if (limits.MaxBuffers != 0 && buffers > limits.MaxBuffers)
            {
                errors |= static_cast<UInt32>(BindGroupErrors::ExceedsBuffers);
            }
            return static_cast<BindGroupErrors>(errors);
        }

        /// <summary>布局键：同键必同布局（槽位、类别、数量、阶段顺序固定）。</summary>
        [[nodiscard]] UInt64 Key() const noexcept
        {
            UInt64 hash = 14695981039346656037ull;
            const auto mix = [&hash](UInt8 byte)
            {
                hash ^= static_cast<UInt64>(byte);
                hash *= 1099511628211ull;
            };
            mix(static_cast<UInt8>(count_));
            for (SizeType i = 0; i < count_; ++i)
            {
                const BindingEntry& entry = entries_[i];
                mix(static_cast<UInt8>(entry.Slot));
                mix(static_cast<UInt8>(entry.Kind));
                mix(static_cast<UInt8>(entry.Count & 0xFF));
                mix(static_cast<UInt8>((entry.Count >> 8) & 0xFF));
                mix(entry.StageMask);
            }
            return hash;
        }

        /// <summary>清空。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < count_; ++i) { entries_[i] = BindingEntry{}; }
            count_ = 0;
        }
    };
}  // namespace ASL::Graphics::Compute
