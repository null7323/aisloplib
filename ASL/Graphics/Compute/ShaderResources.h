#pragma once

// ============================================================================
//  ASL/Graphics/Compute/ShaderResources.h
//  着色器资源绑定：BufferView / DescriptorPool / ParameterLayout / ShaderPermutation / SubresourceRange / TextureLayout / ResourceAliasing / IndirectCommandLayout
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  八种类型都描述「GPU 资源如何被着色器访问」：缓冲视图、描述符池、参数布局、排列变体、子资源范围、纹理布局、别名分配、间接命令布局。
//  共享「纯元数据 + 显式校验」模型。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"

#include <cstring>

namespace ASL::Graphics::Compute
{
    /// <summary>向上取整到 alignment。</summary>
    [[nodiscard]] constexpr UInt64 RoundUp(UInt64 value, UInt64 alignment) noexcept
    {
        if (alignment == 0) { return value; }
        const UInt64 remainder = value % alignment;
        return (remainder == 0) ? value : value + (alignment - remainder);
    }

    // ========================================================================
    //  //  ASL/Graphics/Compute/BufferView.h
    //  //  GPU 缓冲视图：偏移/步长/元素数、越界判定、子视图
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  同一个 GPU 缓冲经常被拆成多段给不同内核用（结构化缓冲的数组视图、常量块
    //  //  中的一段、ring buffer 的尾部）。手写偏移最容易出两类错：算总字节时溢出，
    //  //  以及子视图超出父视图却没发现。本模块只描述视图、不持有内存：全 constexpr、
    //  //  所有乘法用 UInt64 承接，构造后 IsValid() 一次说清是否越界。
    //  //
    //  //  规则
    //  //  * 字节长度 = 步长 * 元素数；合法条件：步长/数量非 0 且 偏移+长度 <= 容量；
    //  //  * Subview(index, count) 返回父视图内的子段，越界返回无效视图；
    //  //  * 对齐起点与剩余字节只作为规划提示，不改动视图本身。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  容量、偏移、步长、数量均为 0 时视为无效视图（所有查询返回 0）。
    // ========================================================================


    /// <summary>GPU 缓冲视图（纯描述符）。</summary>
    struct BufferView final
    {
        /// <summary>容量字节数。</summary>
        UInt64 Capacity = 0;
        /// <summary>相对缓冲起点的偏移。</summary>
        UInt64 Offset = 0;
        /// <summary>单元素步长。</summary>
        UInt64 Stride = 0;
        /// <summary>元素数。</summary>
        UInt64 Count = 0;

        /// <summary>字节长度。</summary>
        [[nodiscard]] constexpr UInt64 ByteLength() const noexcept
        {
            return Stride * Count;
        }

        /// <summary>是否合法（不越界、非零尺寸）。</summary>
        [[nodiscard]] constexpr bool IsValid() const noexcept
        {
            if (Stride == 0 || Count == 0) { return false; }
            if (Offset > Capacity) { return false; }
            // 先除后乘，避免 UInt64 溢出后误判为合法
            if (Count > (Capacity - Offset) / Stride) { return false; }
            return true;
        }

        /// <summary>第 index 项的字节偏移（不检查下标）。</summary>
        [[nodiscard]] constexpr UInt64 OffsetOf(UInt64 index) const noexcept
        {
            return Offset + index * Stride;
        }

        /// <summary>是否包含该下标。</summary>
        [[nodiscard]] constexpr bool Contains(UInt64 index) const noexcept
        {
            return index < Count;
        }

        /// <summary>取子视图；越界返回全零视图。</summary>
        [[nodiscard]] constexpr BufferView Subview(UInt64 index, UInt64 count) const noexcept
        {
            BufferView result;
            if (!IsValid() || count == 0 || index > Count || count > Count - index)
            {
                return result;
            }
            result.Capacity = Capacity;
            result.Offset = Offset + index * Stride;
            result.Stride = Stride;
            result.Count = count;
            return result;
        }

        /// <summary>按 16 字节对齐的起点（规划提示）。</summary>
        [[nodiscard]] constexpr UInt64 AlignedOffset() const noexcept
        {
            return RoundUp(Offset, 16);
        }

        /// <summary>视图末尾到容量末尾的剩余字节（越界时返回 0）。</summary>
        [[nodiscard]] constexpr UInt64 RemainingBytes() const noexcept
        {
            if (!IsValid()) { return 0; }
            const UInt64 end = Offset + ByteLength();
            return (Capacity > end) ? (Capacity - end) : 0;
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/DescriptorPool.h
    //  //  描述符池：按类型独立位图、连续分配、释放与峰值统计
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  D3D12 的 descriptor heap、Vulkan 的 descriptor pool 都要求"一段连续的
    //  //  描述符槽"给一组资源（例如 8 个 SRV + 2 个 Sampler 一次绑定）。手工记槽位
    //  //  很快就会踩到已用的槽，而且池满时往往要到驱动报错才发现。本模块用位图管理
    //  //  5 类描述符，每种最多 32 槽，给出确定性的首次适配与失败前的可分配判定。
    //  //
    //  //  规则
    //  //  * Allocate(kind, count) 找最低的连续 count 个空槽，返回起始槽；
    //  //  * Free(kind, base) 只释放起始槽（整段一起还），否则返回 false；
    //  //  * 峰值按"已用槽数"计，不是历史最大单次请求。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  类型下标 >=5 或容量为 0 时视为不可用；count 为 0、超过容量都直接失败。
    // ========================================================================


    /// <summary>描述符类别。</summary>
    enum class DescriptorKind : UInt8
    {
        /// <summary>常量缓冲 / 着色器资源视图。</summary>
        CbvSrv = 0,
        /// <summary>无序访问视图。</summary>
        Uav = 1,
        /// <summary>采样器。</summary>
        Sampler = 2,
        /// <summary>渲染目标视图。</summary>
        RenderTarget = 3,
        /// <summary>深度模板视图。</summary>
        DepthStencil = 4
    };

    /// <summary>描述符池。</summary>
    class DescriptorPool final
    {
    public:
        /// <summary>类别数。</summary>
        static constexpr UInt32 KindCount = 5;
        /// <summary>每类最大槽数（受 UInt32 位图限制）。</summary>
        static constexpr UInt32 MaximumSlots = 32;
        /// <summary>分配失败返回值。</summary>
        static constexpr UInt32 InvalidSlot = 0xFFFFFFFFu;

    private:
        /// <summary>每类容量。</summary>
        UInt32 capacities_[KindCount]{};
        /// <summary>每类占用位图（1 = 已用）。</summary>
        UInt32 used_[KindCount]{};
        /// <summary>每类峰值占用槽数。</summary>
        UInt32 peak_[KindCount]{};
        /// <summary>每个起始槽对应的分配长度（释放时整段归还）。</summary>
        UInt8 lengths_[KindCount][MaximumSlots]{};

        /// <summary>类型下标是否合法。</summary>
        [[nodiscard]] static bool ValidKind(UInt32 kind) noexcept
        {
            return kind < KindCount;
        }

        /// <summary>位图中 1 的个数。</summary>
        [[nodiscard]] static UInt32 PopCount(UInt32 value) noexcept
        {
            UInt32 count = 0;
            while (value != 0)
            {
                value &= (value - 1);
                ++count;
            }
            return count;
        }

    public:
        /// <summary>按容量构造；容量会被夹到 [0, 32]。</summary>
        explicit constexpr DescriptorPool(const UInt32 (&capacities)[KindCount]) noexcept
        {
            for (UInt32 i = 0; i < KindCount; ++i)
            {
                capacities_[i] = (capacities[i] > MaximumSlots)
                    ? MaximumSlots : capacities[i];
            }
        }

        /// <summary>找连续 count 个空槽，返回起始槽；失败返回 InvalidSlot。</summary>
        [[nodiscard]] UInt32 Allocate(UInt32 kind, UInt32 count) noexcept
        {
            if (!ValidKind(kind) || count == 0 || count > capacities_[kind])
            {
                return InvalidSlot;
            }
            UInt32 run = 0;
            for (UInt32 slot = 0; slot < capacities_[kind]; ++slot)
            {
                if (((used_[kind] >> slot) & 1u) != 0)
                {
                    run = 0;
                    continue;
                }
                ++run;
                if (run == count)
                {
                    const UInt32 base = slot - count + 1;
                    const UInt32 mask = (count == 32)
                        ? 0xFFFFFFFFu : (((1u << count) - 1u) << base);
                    used_[kind] |= mask;
                    lengths_[kind][base] = static_cast<UInt8>(count);
                    const UInt32 occupied = PopCount(used_[kind]);
                    if (occupied > peak_[kind]) { peak_[kind] = occupied; }
                    return base;
                }
            }
            return InvalidSlot;
        }

        /// <summary>释放一段（以起始槽标识）；非起始槽或已空返回 false。</summary>
        [[nodiscard]] bool Free(UInt32 kind, UInt32 base) noexcept
        {
            if (!ValidKind(kind) || base >= capacities_[kind]) { return false; }
            // 只有分配起点可释放：中间槽/尾槽不记录长度，直接拒绝
            if (lengths_[kind][base] == 0) { return false; }
            const UInt32 length = static_cast<UInt32>(lengths_[kind][base]);
            for (UInt32 slot = base;
                 slot < capacities_[kind] && slot < base + length; ++slot)
            {
                used_[kind] &= ~(1u << slot);
                lengths_[kind][slot] = 0;
            }
            return true;
        }

        /// <summary>已用槽数。</summary>
        [[nodiscard]] UInt32 Used(UInt32 kind) const noexcept
        {
            return ValidKind(kind) ? PopCount(used_[kind]) : 0;
        }

        /// <summary>空闲槽数。</summary>
        [[nodiscard]] UInt32 FreeCount(UInt32 kind) const noexcept
        {
            return ValidKind(kind) ? (capacities_[kind] - PopCount(used_[kind])) : 0;
        }

        /// <summary>历史峰值占用槽数。</summary>
        [[nodiscard]] UInt32 Peak(UInt32 kind) const noexcept
        {
            return ValidKind(kind) ? peak_[kind] : 0;
        }

        /// <summary>首个空闲槽（全满返回 InvalidSlot）。</summary>
        [[nodiscard]] UInt32 FirstFree(UInt32 kind) const noexcept
        {
            if (!ValidKind(kind)) { return InvalidSlot; }
            for (UInt32 slot = 0; slot < capacities_[kind]; ++slot)
            {
                if (((used_[kind] >> slot) & 1u) == 0) { return slot; }
            }
            return InvalidSlot;
        }

        /// <summary>不修改池，判断能否分配连续 count 槽。</summary>
        [[nodiscard]] bool CanAllocate(UInt32 kind, UInt32 count) const noexcept
        {
            if (!ValidKind(kind) || count == 0 || count > capacities_[kind])
            {
                return false;
            }
            UInt32 run = 0;
            for (UInt32 slot = 0; slot < capacities_[kind]; ++slot)
            {
                run = (((used_[kind] >> slot) & 1u) != 0) ? 0 : (run + 1);
                if (run >= count) { return true; }
            }
            return false;
        }

        /// <summary>清空所有槽与峰值。</summary>
        void Reset() noexcept
        {
            for (UInt32 i = 0; i < KindCount; ++i)
            {
                used_[i] = 0;
                peak_[i] = 0;
                for (UInt32 slot = 0; slot < MaximumSlots; ++slot)
                {
                    lengths_[i][slot] = 0;
                }
            }
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/ParameterLayout.h
    //  //  GPU 参数布局：std140 / std430 / WGSL 的类型尺寸、对齐、数组步长与结构体布局
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  把 C++ 结构体上传到常量缓冲/存储缓冲时，错一个偏移就是整块数据错位，而且
    //  //  往往在 GPU 侧才表现为"数值不对"。三种主流布局的对齐规则又各不相同：
    //  //  std140 把数组与结构体强制按 16 字节对齐，std430 只按成员自然对齐，WGSL 与
    //  //  std430 接近但结构体对齐规则独立。本模块把这些规则固化成 constexpr 函数与
    //  //  一个增量布局构建器，编译期即可算偏移，运行时零成本。
    //  //
    //  //  规则摘要（本实现采用）
    //  //  * 标量 4/4；vec2 8/8；vec3 12/16；vec4 16/16；mat3 48/16；mat4 64/16；
    //  //  * std140：数组步长与结构体对齐都向上取整到 16；
    //  //  * std430 / WGSL：数组步长 = 元素尺寸按元素对齐向上取整，结构体对齐 = 最大成员对齐；
    //  //  * 结构体总大小 = 末成员末尾按结构体对齐向上取整。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  零对齐按原值处理；count 为 0 的数组只占 0 字节但仍会推动对齐。
    // ========================================================================


    /// <summary>目标着色器布局。</summary>
    enum class ShaderLayout : UInt8
    {
        /// <summary>std140（常量缓冲，数组/结构体 16 字节对齐）。</summary>
        Std140 = 0,
        /// <summary>std430（存储缓冲，自然对齐）。</summary>
        Std430 = 1,
        /// <summary>WGSL（WebGPU）。</summary>
        Wgsl = 2
    };

    /// <summary>参数类型。</summary>
    enum class ParameterType : UInt8
    {
        /// <summary>32 位浮点。</summary>
        Float = 0,
        /// <summary>32 位有符号整数。</summary>
        Int32 = 1,
        /// <summary>32 位无符号整数。</summary>
        UInt32 = 2,
        /// <summary>布尔（按 4 字节存放）。</summary>
        Bool = 3,
        /// <summary>二维向量。</summary>
        Vec2 = 4,
        /// <summary>三维向量。</summary>
        Vec3 = 5,
        /// <summary>四维向量。</summary>
        Vec4 = 6,
        /// <summary>3x3 矩阵。</summary>
        Mat3 = 7,
        /// <summary>4x4 矩阵。</summary>
        Mat4 = 8
    };

    /// <summary>类型布局：尺寸与对齐。</summary>
    struct TypeLayout final
    {
        /// <summary>字节尺寸。</summary>
        UInt32 Size = 0;
        /// <summary>字节对齐。</summary>
        UInt32 Alignment = 1;
    };


    /// <summary>类型在指定布局下的尺寸与对齐。</summary>
    [[nodiscard]] constexpr TypeLayout LayoutOf(ParameterType type,
                                                 ShaderLayout layout) noexcept
    {
        (void)layout;   // 三类布局在本组基础类型上一致；差异体现在数组与结构体
        switch (type)
        {
        case ParameterType::Float:
        case ParameterType::Int32:
        case ParameterType::UInt32:
        case ParameterType::Bool: return TypeLayout{4, 4};
        case ParameterType::Vec2: return TypeLayout{8, 8};
        case ParameterType::Vec3: return TypeLayout{12, 16};
        case ParameterType::Vec4: return TypeLayout{16, 16};
        case ParameterType::Mat3: return TypeLayout{48, 16};
        case ParameterType::Mat4: return TypeLayout{64, 16};
        default: return TypeLayout{4, 4};
        }
    }

    /// <summary>数组元素步长。</summary>
    [[nodiscard]] constexpr UInt64 ArrayStride(ParameterType element,
                                               ShaderLayout layout) noexcept
    {
        const TypeLayout info = LayoutOf(element, layout);
        const UInt64 required = (layout == ShaderLayout::Std140) ? 16 : info.Alignment;
        return RoundUp(info.Size, required);
    }

    /// <summary>数组整体的对齐要求。</summary>
    [[nodiscard]] constexpr UInt64 ArrayAlignment(ParameterType element,
                                                   ShaderLayout layout) noexcept
    {
        return (layout == ShaderLayout::Std140) ? 16
                                               : LayoutOf(element, layout).Alignment;
    }

    /// <summary>结构体对齐：std140 强制 16，其余取成员最大对齐。</summary>
    [[nodiscard]] constexpr UInt64 StructAlignment(UInt64 maximumMemberAlignment,
                                                    ShaderLayout layout) noexcept
    {
        return (layout == ShaderLayout::Std140)
            ? RoundUp(maximumMemberAlignment, 16)
            : maximumMemberAlignment;
    }

    /// <summary>增量布局构建器（零分配，纯值语义）。</summary>
    class LayoutBuilder final
    {
    private:
        /// <summary>目标布局。</summary>
        ShaderLayout layout_ = ShaderLayout::Std140;
        /// <summary>当前写入位置。</summary>
        UInt64 cursor_ = 0;
        /// <summary>成员最大对齐。</summary>
        UInt64 maximumAlignment_ = 1;

    public:
        /// <summary>构造；baseOffset 用于嵌套在已有偏移之后。</summary>
        explicit constexpr LayoutBuilder(ShaderLayout layout = ShaderLayout::Std140,
                                          UInt64 baseOffset = 0) noexcept
            : layout_(layout)
            , cursor_(baseOffset)
        {
        }

        /// <summary>重置布局类型与起始偏移。</summary>
        constexpr void Reset(ShaderLayout layout, UInt64 baseOffset = 0) noexcept
        {
            layout_ = layout;
            cursor_ = baseOffset;
            maximumAlignment_ = 1;
        }

        /// <summary>追加一个成员，返回其偏移。</summary>
        [[nodiscard]] constexpr UInt64 Add(ParameterType type) noexcept
        {
            const TypeLayout info = LayoutOf(type, layout_);
            const UInt64 offset = RoundUp(cursor_, info.Alignment);
            cursor_ = offset + info.Size;
            if (info.Alignment > maximumAlignment_) { maximumAlignment_ = info.Alignment; }
            return offset;
        }

        /// <summary>追加数组，返回首元素偏移。</summary>
        [[nodiscard]] constexpr UInt64 AddArray(ParameterType element, UInt32 count) noexcept
        {
            const UInt64 alignment = ArrayAlignment(element, layout_);
            const UInt64 stride = ArrayStride(element, layout_);
            const UInt64 offset = RoundUp(cursor_, alignment);
            cursor_ = offset + stride * count;
            if (alignment > maximumAlignment_) { maximumAlignment_ = alignment; }
            return offset;
        }

        /// <summary>追加嵌套结构体（已知其对齐与大小），返回偏移。</summary>
        [[nodiscard]] constexpr UInt64 AddStruct(UInt64 alignment, UInt64 size) noexcept
        {
            const UInt64 effective = (alignment == 0) ? 1 : alignment;
            const UInt64 offset = RoundUp(cursor_, effective);
            cursor_ = offset + size;
            if (effective > maximumAlignment_) { maximumAlignment_ = effective; }
            return offset;
        }

        /// <summary>当前已写入字节数（未按结构体对齐收尾）。</summary>
        [[nodiscard]] constexpr UInt64 Offset() const noexcept { return cursor_; }

        /// <summary>结构体对齐。</summary>
        [[nodiscard]] constexpr UInt64 Alignment() const noexcept
        {
            return StructAlignment(maximumAlignment_, layout_);
        }

        /// <summary>结构体总大小（按对齐收尾）。</summary>
        [[nodiscard]] constexpr UInt64 Size() const noexcept
        {
            return RoundUp(cursor_, Alignment());
        }

        /// <summary>当前布局。</summary>
        [[nodiscard]] constexpr ShaderLayout Layout() const noexcept { return layout_; }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/ShaderPermutation.h
    //  //  着色器变体表：开关名、关键字文本、变体键、组合数、掩码校验
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  一个着色器常常有十几组编译开关（法线贴图、阴影级联数、皮肤、雾……），
    //  //  按位组合后要生成"关键字列表"交给编译器，还要一个稳定的键做变体缓存。
    //  //  手写这段逻辑最容易出两类错：键随开关注册顺序漂移导致缓存永远不命中，
    //  //  以及把未定义的位当成有效开关（编译器直接报未知关键字）。
    //  //  本模块把开关表固化成 constexpr 友好的结构，键由"排序后的关键字文本"
    //  //  FNV-1a 得出，与注册顺序无关。
    //  //
    //  //  规则
    //  //  * 开关以位编号注册，重复注册返回 false，超过 16 个返回 false；
    //  //  * 关键字文本按位号升序、空格分隔；
    //  //  * 变体键 = FNV-1a(关键字文本) 取低 32 位；
    //  //  * 组合数 = 2^(已注册数量)；
    //  //  * 掩码中出现未注册位即视为非法。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空掩码得到空文本、键为 FNV 初值；位号 >= 32 不受理。
    // ========================================================================


    /// <summary>着色器变体开关表。</summary>
    class PermutationTable final
    {
    public:
        /// <summary>最多开关数。</summary>
        static constexpr SizeType MaximumFlags = 16;

    private:
        /// <summary>已注册位号（按注册序存放，输出时再排序）。</summary>
        UInt32 bits_[MaximumFlags]{};
        /// <summary>已注册数量。</summary>
        SizeType count_ = 0;

        /// <summary>是否已注册该位。</summary>
        [[nodiscard]] bool Contains(UInt32 bit) const noexcept
        {
            for (SizeType i = 0; i < count_; ++i)
            {
                if (bits_[i] == bit) { return true; }
            }
            return false;
        }

        /// <summary>按位号升序取第 index 个已注册位（选择排序，规模极小）。</summary>
        [[nodiscard]] UInt32 SortedBit(SizeType index) const noexcept
        {
            UInt32 result = 0;
            bool first = true;
            for (SizeType candidate = 0; candidate < count_; ++candidate)
            {
                UInt32 smaller = 0;
                for (SizeType other = 0; other < count_; ++other)
                {
                    if (bits_[other] < bits_[candidate]) { ++smaller; }
                }
                if (smaller == index)
                {
                    if (first) { result = bits_[candidate]; first = false; }
                }
            }
            return result;
        }

    public:
        /// <summary>构造 <c>PermutationTable</c>：按参数初始化实例。</summary>
        PermutationTable() = default;

        /// <summary>注册一个开关位；重复或已满返回 false。</summary>
        [[nodiscard]] bool DefineFlag(UInt32 bit) noexcept
        {
            if (count_ >= MaximumFlags || bit >= 32) { return false; }
            if (Contains(bit)) { return false; }
            bits_[count_++] = bit;
            return true;
        }

        /// <summary>已注册开关数。</summary>
        [[nodiscard]] SizeType FlagCount() const noexcept { return count_; }

        /// <summary>该位是否已注册。</summary>
        [[nodiscard]] bool HasFlag(UInt32 bit) const noexcept { return Contains(bit); }

        /// <summary>掩码是否只用到已注册位。</summary>
        [[nodiscard]] bool IsValidMask(UInt32 mask) const noexcept
        {
            UInt32 defined = 0;
            for (SizeType i = 0; i < count_; ++i) { defined |= (1u << bits_[i]); }
            return (mask & ~defined) == 0;
        }

        /// <summary>掩码中已注册位的个数。</summary>
        [[nodiscard]] SizeType SetFlagCount(UInt32 mask) const noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < count_; ++i)
            {
                if (((mask >> bits_[i]) & 1u) != 0) { ++total; }
            }
            return total;
        }

        /// <summary>组合数：2^已注册数量。</summary>
        [[nodiscard]] UInt64 CombinationCount() const noexcept
        {
            return static_cast<UInt64>(1) << count_;
        }

        /// <summary>生成关键字文本（按位号升序、空格分隔）。</summary>
        [[nodiscard]] String KeywordText(UInt32 mask) const
        {
            String text;
            bool first = true;
            for (SizeType index = 0; index < count_; ++index)
            {
                const UInt32 bit = SortedBit(index);
                if (((mask >> bit) & 1u) == 0) { continue; }
                if (!first) { text.Append(' '); }
                first = false;
                text.Append("FLAG_");
                text.Append(Number(bit));
            }
            return text;
        }

        /// <summary>变体键：对关键字文本做 FNV-1a，取低 32 位。</summary>
        [[nodiscard]] UInt32 VariantKey(UInt32 mask) const
        {
            const String text = KeywordText(mask);
            UInt64 hash = 14695981039346656037ull;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt64>(static_cast<unsigned char>(text[i]));
                hash *= 1099511628211ull;
            }
            return static_cast<UInt32>(hash & 0xFFFFFFFFull);
        }

    private:
        /// <summary>无符号整数转文本。</summary>
        [[nodiscard]] static String Number(UInt32 value)
        {
            char buffer[12]{};
            SizeType length = 0;
            if (value == 0)
            {
                buffer[0] = '0';
                length = 1;
            }
            else
            {
                char reversed[12]{};
                SizeType count = 0;
                UInt32 current = value;
                while (current != 0 && count < sizeof(reversed))
                {
                    reversed[count++] = static_cast<char>('0' + (current % 10));
                    current /= 10;
                }
                for (SizeType i = 0; i < count; ++i)
                {
                    buffer[i] = reversed[count - 1 - i];
                }
                length = count;
            }
            return String(buffer, length);
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/SubresourceRange.h
    //  //  子资源范围：归一化、重叠/包含、交集、扁平索引
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  纹理上传、mip 生成、RTV/DSV 创建都要指定"哪些 mip 的哪些数组层"。手写范围
    //  //  经常出现两个问题：请求数量超过资源实际 mip 层数导致越界，以及两个范围是否
    //  //  重叠判断错（从而重复上传或漏传）。本模块只做整数范围运算：constexpr、
    //  //  零分配，可与 TextureLayout 的 mip 层数直接对接。
    //  //
    //  //  规则
    //  //  * Normalize：起点必须小于总数，数量会被夹到剩余量；起点非法或数量为 0 时
    //  //    整个范围归零并返回 false；
    //  //  * 重叠要求 mip 区间与 slice 区间**同时**相交；包含要求两个方向都覆盖；
    //  //  * 交集数量 = 相交的 mip 数 * 相交的 slice 数；
    //  //  * 扁平索引按 mip 优先：MipAt(i) = mipBase + i/sliceCount，
    //  //    SliceAt(i) = sliceBase + i%sliceCount。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  无效范围（数量为 0）与任何范围都不重叠、不包含；交集为 0。
    // ========================================================================


    /// <summary>纹理子资源范围（mip × 数组层）。</summary>
    struct SubresourceRange final
    {
        /// <summary>起始 mip。</summary>
        UInt32 MipBase = 0;
        /// <summary>mip 层数。</summary>
        UInt32 MipCount = 0;
        /// <summary>起始数组层。</summary>
        UInt32 SliceBase = 0;
        /// <summary>数组层数。</summary>
        UInt32 SliceCount = 0;

        /// <summary>归一化到资源实际尺寸；非法时整个范围归零并返回 false。</summary>
        [[nodiscard]] constexpr bool Normalize(UInt32 totalMips, UInt32 totalSlices) noexcept
        {
            if (MipBase >= totalMips || SliceBase >= totalSlices
                || MipCount == 0 || SliceCount == 0)
            {
                MipBase = 0;
                MipCount = 0;
                SliceBase = 0;
                SliceCount = 0;
                return false;
            }
            const UInt32 remainingMips = totalMips - MipBase;
            const UInt32 remainingSlices = totalSlices - SliceBase;
            if (MipCount > remainingMips) { MipCount = remainingMips; }
            if (SliceCount > remainingSlices) { SliceCount = remainingSlices; }
            return true;
        }

        /// <summary>是否有效（非空）。</summary>
        [[nodiscard]] constexpr bool IsValid() const noexcept
        {
            return MipCount != 0 && SliceCount != 0;
        }

        /// <summary>子资源总数。</summary>
        [[nodiscard]] constexpr UInt64 Count() const noexcept
        {
            return static_cast<UInt64>(MipCount) * SliceCount;
        }

        /// <summary>两个范围是否重叠（mip 与 slice 同时相交）。</summary>
        [[nodiscard]] static constexpr bool Overlaps(const SubresourceRange& left,
                                                       const SubresourceRange& right) noexcept
        {
            if (!left.IsValid() || !right.IsValid()) { return false; }
            const UInt64 leftMipEnd = static_cast<UInt64>(left.MipBase) + left.MipCount;
            const UInt64 rightMipEnd = static_cast<UInt64>(right.MipBase) + right.MipCount;
            const UInt64 leftSliceEnd = static_cast<UInt64>(left.SliceBase) + left.SliceCount;
            const UInt64 rightSliceEnd = static_cast<UInt64>(right.SliceBase) + right.SliceCount;
            return left.MipBase < rightMipEnd && right.MipBase < leftMipEnd
                && left.SliceBase < rightSliceEnd && right.SliceBase < leftSliceEnd;
        }

        /// <summary>outer 是否完整包含 inner。</summary>
        [[nodiscard]] static constexpr bool Contains(const SubresourceRange& outer,
                                                       const SubresourceRange& inner) noexcept
        {
            if (!outer.IsValid() || !inner.IsValid()) { return false; }
            return outer.MipBase <= inner.MipBase
                && static_cast<UInt64>(inner.MipBase) + inner.MipCount
                    <= static_cast<UInt64>(outer.MipBase) + outer.MipCount
                && outer.SliceBase <= inner.SliceBase
                && static_cast<UInt64>(inner.SliceBase) + inner.SliceCount
                    <= static_cast<UInt64>(outer.SliceBase) + outer.SliceCount;
        }

        /// <summary>交集子资源数（不相交为 0）。</summary>
        [[nodiscard]] static constexpr UInt64 IntersectionCount(
            const SubresourceRange& left, const SubresourceRange& right) noexcept
        {
            if (!Overlaps(left, right)) { return 0; }
            const UInt32 mip = static_cast<UInt32>(
                Min64(static_cast<UInt64>(left.MipBase) + left.MipCount,
                      static_cast<UInt64>(right.MipBase) + right.MipCount)
                - Max64(left.MipBase, right.MipBase));
            const UInt32 slice = static_cast<UInt32>(
                Min64(static_cast<UInt64>(left.SliceBase) + left.SliceCount,
                      static_cast<UInt64>(right.SliceBase) + right.SliceCount)
                - Max64(left.SliceBase, right.SliceBase));
            return static_cast<UInt64>(mip) * slice;
        }

        /// <summary>扁平索引对应的 mip（越界返回 MipBase）。</summary>
        [[nodiscard]] constexpr UInt32 MipAt(UInt64 index) const noexcept
        {
            if (SliceCount == 0 || !IsValid()) { return MipBase; }
            return MipBase + static_cast<UInt32>(index / SliceCount);
        }

        /// <summary>扁平索引对应的数组层（越界返回 SliceBase）。</summary>
        [[nodiscard]] constexpr UInt32 SliceAt(UInt64 index) const noexcept
        {
            if (SliceCount == 0 || !IsValid()) { return SliceBase; }
            return SliceBase + static_cast<UInt32>(index % SliceCount);
        }

    private:
        /// <summary>较小值。</summary>
        [[nodiscard]] static constexpr UInt64 Min64(UInt64 left, UInt64 right) noexcept
        {
            return (left < right) ? left : right;
        }

        /// <summary>较大值。</summary>
        [[nodiscard]] static constexpr UInt64 Max64(UInt64 left, UInt64 right) noexcept
        {
            return (left > right) ? left : right;
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/TextureLayout.h
    //  //  纹理布局：mip 链、行间距对齐、切片与总字节、子资源索引
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  上传纹理时必须按"行间距对齐到 256 字节"来填数据，否则驱动会拒绝或读错位；
    //  //  计算缓冲大小时又要按 mip 链逐级累加。这些规则本身不复杂，但每个后端都要
    //  //  重写一遍，且很容易把 BC 压缩块（4x4 一像素块）算错。本模块把它们固化成
    //  //  constexpr 函数：给定宽高、格式字节数与块尺寸，一次算出所有布局量。
    //  //
    //  //  规则
    //  //  * mip 层数：宽高都降到 1 为止（1024x1024 → 11 级，100x1 → 7 级）；
    //  //  * 行间距 = ceil(宽 / 块宽) * 字节每块，再向上对齐到 256；
    //  //  * 切片字节 = 各级 (行间距 * ceil(高 / 块高)) 之和；
    //  //  * 总字节 = 切片字节 * 数组层数；
    //  //  * 子资源索引 = mip + mipLevels * arraySlice。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  块宽/块高为 0 时按 1 处理；尺寸为 1 的维度不再减半；数组层数为 0 时按 1 算。
    // ========================================================================


    /// <summary>默认行间距对齐（D3D12/Vulkan 的通用要求）。</summary>
    inline constexpr UInt32 DefaultRowPitchAlignment = 256;

    /// <summary>完整 mip 链的层数。</summary>
    [[nodiscard]] constexpr UInt32 MipLevelCount(UInt32 width, UInt32 height) noexcept
    {
        UInt32 w = (width == 0) ? 1 : width;
        UInt32 h = (height == 0) ? 1 : height;
        UInt32 levels = 1;
        while (w > 1 || h > 1)
        {
            w = (w > 1) ? (w / 2) : 1;
            h = (h > 1) ? (h / 2) : 1;
            ++levels;
        }
        return levels;
    }

    /// <summary>第 level 级 mip 的尺寸（宽高各自独立减半，不小于 1）。</summary>
    [[nodiscard]] constexpr UInt32 MipDimension(UInt32 base, UInt32 level) noexcept
    {
        UInt32 value = (base == 0) ? 1 : base;
        for (UInt32 i = 0; i < level; ++i)
        {
            value = (value > 1) ? (value / 2) : 1;
        }
        return value;
    }

    /// <summary>行间距：按块宽折算后向上对齐。</summary>
    [[nodiscard]] constexpr UInt64 RowPitch(UInt32 width, UInt32 bytesPerBlock,
                                             UInt32 blockWidth,
                                             UInt32 alignment = DefaultRowPitchAlignment) noexcept
    {
        const UInt32 blocks = (width == 0) ? 1 : width;
        const UInt32 block = (blockWidth == 0) ? 1 : blockWidth;
        const UInt32 blockCount = (blocks + block - 1) / block;
        return RoundUp(static_cast<UInt64>(blockCount) * bytesPerBlock, alignment);
    }

    /// <summary>单个数组切片的字节数（含全部 mip）。</summary>
    [[nodiscard]] constexpr UInt64 SliceSize(UInt32 width, UInt32 height,
                                              UInt32 bytesPerBlock, UInt32 blockWidth,
                                              UInt32 blockHeight, UInt32 mipLevels) noexcept
    {
        const UInt32 levels = (mipLevels == 0) ? 1 : mipLevels;
        const UInt32 blockH = (blockHeight == 0) ? 1 : blockHeight;
        UInt64 total = 0;
        for (UInt32 level = 0; level < levels; ++level)
        {
            const UInt32 levelWidth = MipDimension(width, level);
            const UInt32 levelHeight = MipDimension(height, level);
            const UInt64 pitch = RowPitch(levelWidth, bytesPerBlock, blockWidth);
            const UInt64 rows = (levelHeight + blockH - 1) / blockH;
            total += pitch * rows;
        }
        return total;
    }

    /// <summary>整个资源字节数（切片 * 数组层数）。</summary>
    [[nodiscard]] constexpr UInt64 TotalSize(UInt32 width, UInt32 height,
                                              UInt32 bytesPerBlock, UInt32 blockWidth,
                                              UInt32 blockHeight, UInt32 mipLevels,
                                              UInt32 arraySize) noexcept
    {
        const UInt64 slice = SliceSize(width, height, bytesPerBlock, blockWidth,
                                       blockHeight, mipLevels);
        const UInt32 layers = (arraySize == 0) ? 1 : arraySize;
        return slice * layers;
    }

    /// <summary>子资源索引。</summary>
    [[nodiscard]] constexpr UInt32 SubresourceIndex(UInt32 mipLevel, UInt32 arraySlice,
                                                      UInt32 mipLevels) noexcept
    {
        const UInt32 levels = (mipLevels == 0) ? 1 : mipLevels;
        return mipLevel + levels * arraySlice;
    }

    /// <summary>常用格式的字节每块（BC 系列按 4x4 块计）。</summary>
    [[nodiscard]] constexpr UInt32 BytesPerBlock(UInt32 bytesPerPixel, UInt32 blockWidth,
                                                  UInt32 blockHeight) noexcept
    {
        const UInt32 block = ((blockWidth == 0) ? 1 : blockWidth)
            * ((blockHeight == 0) ? 1 : blockHeight);
        return bytesPerPixel * block;
    }

    // ========================================================================
    //  //  ASL/Graphics/Compute/ResourceAliasing.h
    //  //  瞬态资源别名：按生命周期复用同一段显存，计算峰值占用
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  一帧里的中间纹理/缓冲往往"用完就废"，但生命周期不重叠的资源完全可以共享
    //  //  同一段显存（aliasing）。手工排布既容易重叠踩数据，又很难压到峰值最小。
    //  //  本模块用确定性的贪心：按首次使用排序，逐个放到"不与任何**同时存活**资源
    //  //  冲突的最低对齐偏移"，最后给出按 16 字节收尾的峰值。
    //  //
    //  //  规则
    //  //  * 生命周期为闭区间 [FirstUse, LastUse]，区间不重叠即可复用；
    //  //  * 偏移必须满足各自 Alignment（0 视为 1）；
    //  //  * 峰值 = 所有 (偏移 + 尺寸) 的最大值，向上取整到 16 字节；
    //  //  * 结果只依赖输入顺序与生命周期，不依赖哈希容器，跨平台一致。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空输入返回 0；offsets 为空指针时只算峰值（不写偏移）；无法放置的条目
    //  //  保持 Unplaced（正常输入不会出现）。
    // ========================================================================


    /// <summary>一条瞬态资源需求。</summary>
    struct TransientResource final
    {
        /// <summary>字节尺寸。</summary>
        UInt64 Size = 0;
        /// <summary>起始对齐（0 视为 1）。</summary>
        UInt64 Alignment = 16;
        /// <summary>首次使用 pass 下标。</summary>
        UInt32 FirstUse = 0;
        /// <summary>最后使用 pass 下标（闭区间）。</summary>
        UInt32 LastUse = 0;
    };

    /// <summary>瞬态资源别名分配器。</summary>
    class TransientAllocator final
    {
    public:
        /// <summary>未放置标记。</summary>
        static constexpr UInt64 Unplaced = static_cast<UInt64>(-1);

    private:
        /// <summary>向上对齐。</summary>
        [[nodiscard]] static UInt64 AlignUp(UInt64 value, UInt64 alignment) noexcept
        {
            if (alignment == 0) { return value; }
            const UInt64 remainder = value % alignment;
            return (remainder == 0) ? value : value + (alignment - remainder);
        }

        /// <summary>两个生命周期是否重叠。</summary>
        [[nodiscard]] static bool Overlaps(const TransientResource& left,
                                            const TransientResource& right) noexcept
        {
            return !(left.LastUse < right.FirstUse || right.LastUse < left.FirstUse);
        }

    public:
        /// <summary>构造 <c>TransientAllocator</c>：按参数初始化实例。</summary>
        TransientAllocator() = delete;

        /// <summary>规划偏移；返回峰值字节数。</summary>
        /// <param name="resources">资源列表。</param>
        /// <param name="count">条目数。</param>
        /// <param name="offsets">输出偏移（容量 >= count，可为空）。</param>
        [[nodiscard]] static UInt64 Plan(const TransientResource* resources, SizeType count,
                                          UInt64* offsets)
        {
            if (resources == nullptr || count == 0) { return 0; }
            if (offsets != nullptr)
            {
                for (SizeType i = 0; i < count; ++i) { offsets[i] = Unplaced; }
            }
            UInt64 peak = 0;
            for (SizeType step = 0; step < count; ++step)
            {
                // 选下一个：首次使用最早者优先，同值按原索引，保证确定性
                SizeType best = count;
                for (SizeType i = 0; i < count; ++i)
                {
                    const bool placed = (offsets != nullptr)
                        ? (offsets[i] != Unplaced)
                        : false;
                    if (placed) { continue; }
                    if (best == count
                        || resources[i].FirstUse < resources[best].FirstUse
                        || (resources[i].FirstUse == resources[best].FirstUse && i < best))
                    {
                        best = i;
                    }
                }
                if (best == count) { break; }
                const UInt64 alignment = (resources[best].Alignment == 0)
                    ? 1 : resources[best].Alignment;
                UInt64 candidate = 0;
                for (;;)
                {
                    bool conflict = false;
                    for (SizeType j = 0; j < count; ++j)
                    {
                        if (offsets != nullptr && offsets[j] == Unplaced) { continue; }
                        if (!Overlaps(resources[best], resources[j])) { continue; }
                        const UInt64 placedOffset = (offsets != nullptr) ? offsets[j] : 0;
                        if (candidate < placedOffset + resources[j].Size
                            && placedOffset < candidate + resources[best].Size)
                        {
                            candidate = AlignUp(placedOffset + resources[j].Size, alignment);
                            conflict = true;
                            break;
                        }
                    }
                    if (!conflict) { break; }
                }
                if (offsets != nullptr) { offsets[best] = candidate; }
                const UInt64 end = candidate + resources[best].Size;
                if (end > peak) { peak = end; }
            }
            return AlignUp(peak, 16);
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/IndirectCommandLayout.h
    //  //  间接命令缓冲：dispatch/draw 参数的写入与读回、容量校验
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  间接派发把参数放在 GPU 可读的缓冲里，CPU 侧先填好结构。三种命令的参数个数
    //  //  不同（dispatch 3 个 uint、draw 4 个、drawIndexed 5 个），错一个偏移就会让
    //  //  GPU 读到别人的数据。本模块把布局尺寸与读写封装成无依赖的纯函数：
    //  //  只操作调用方给的字节区、不分配、不做字节序转换（主机小端时直通）。
    //  //
    //  //  布局
    //  //  * Dispatch：GroupsX, GroupsY, GroupsZ（12 字节）；
    //  //  * Draw：VertexCount, InstanceCount, FirstVertex, FirstInstance（16 字节）；
    //  //  * DrawIndexed：IndexCount, InstanceCount, FirstIndex, BaseVertex, FirstInstance
    //  //    （20 字节，BaseVertex 按 UInt32 位模式存放）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  写入前检查容量，不足返回 false 且不动缓冲；读取越界返回 0；
    //  //  RequiredBytes 对未知命令类型返回 0。
    // ========================================================================


    /// <summary>间接命令类型。</summary>
    enum class IndirectCommandKind : UInt8
    {
        /// <summary>计算派发（12 字节）。</summary>
        Dispatch = 0,
        /// <summary>非索引绘制（16 字节）。</summary>
        Draw = 1,
        /// <summary>索引绘制（20 字节）。</summary>
        DrawIndexed = 2
    };

    /// <summary>间接派发参数。</summary>
    struct IndirectDispatch final
    {
        /// <summary>X 组数。</summary>
        UInt32 GroupsX = 0;
        /// <summary>Y 组数。</summary>
        UInt32 GroupsY = 0;
        /// <summary>Z 组数。</summary>
        UInt32 GroupsZ = 0;
    };

    /// <summary>非索引绘制参数。</summary>
    struct IndirectDraw final
    {
        /// <summary>顶点数。</summary>
        UInt32 VertexCount = 0;
        /// <summary>实例数。</summary>
        UInt32 InstanceCount = 0;
        /// <summary>首顶点。</summary>
        UInt32 FirstVertex = 0;
        /// <summary>首实例。</summary>
        UInt32 FirstInstance = 0;
    };

    /// <summary>间接命令布局工具。</summary>
    class IndirectCommandLayout final
    {
    public:
        /// <summary>构造 <c>IndirectCommandLayout</c>：按参数初始化实例。</summary>
        IndirectCommandLayout() = delete;

        /// <summary>单条命令的字节数。</summary>
        [[nodiscard]] static constexpr UInt32 CommandBytes(IndirectCommandKind kind) noexcept
        {
            switch (kind)
            {
            case IndirectCommandKind::Dispatch: return 12;
            case IndirectCommandKind::Draw: return 16;
            case IndirectCommandKind::DrawIndexed: return 20;
            default: return 0;
            }
        }

        /// <summary>count 条命令所需字节数。</summary>
        [[nodiscard]] static constexpr UInt64 RequiredBytes(IndirectCommandKind kind,
                                                             UInt64 count) noexcept
        {
            return static_cast<UInt64>(CommandBytes(kind)) * count;
        }

        /// <summary>把偏移向上对齐。</summary>
        [[nodiscard]] static constexpr UInt64 AlignOffset(UInt64 offset,
                                                            UInt64 alignment) noexcept
        {
            return RoundUp(offset, alignment);
        }

        /// <summary>写入 dispatch 参数；容量不足返回 false。</summary>
        [[nodiscard]] static bool WriteDispatch(void* buffer, UInt64 capacity, UInt64 offset,
                                                  const IndirectDispatch& arguments) noexcept
        {
            if (buffer == nullptr || offset > capacity || capacity - offset < 12) { return false; }
            unsigned char* bytes = static_cast<unsigned char*>(buffer) + offset;
            WriteUInt32(bytes, arguments.GroupsX);
            WriteUInt32(bytes + 4, arguments.GroupsY);
            WriteUInt32(bytes + 8, arguments.GroupsZ);
            return true;
        }

        /// <summary>读回 dispatch 参数；越界返回全零。</summary>
        [[nodiscard]] static IndirectDispatch ReadDispatch(const void* buffer,
                                                             UInt64 capacity,
                                                             UInt64 offset) noexcept
        {
            IndirectDispatch result;
            if (buffer == nullptr || offset > capacity || capacity - offset < 12)
            {
                return result;
            }
            const unsigned char* bytes = static_cast<const unsigned char*>(buffer) + offset;
            result.GroupsX = ReadUInt32(bytes);
            result.GroupsY = ReadUInt32(bytes + 4);
            result.GroupsZ = ReadUInt32(bytes + 8);
            return result;
        }

        /// <summary>写入 draw 参数；容量不足返回 false。</summary>
        [[nodiscard]] static bool WriteDraw(void* buffer, UInt64 capacity, UInt64 offset,
                                             const IndirectDraw& arguments) noexcept
        {
            if (buffer == nullptr || offset > capacity || capacity - offset < 16) { return false; }
            unsigned char* bytes = static_cast<unsigned char*>(buffer) + offset;
            WriteUInt32(bytes, arguments.VertexCount);
            WriteUInt32(bytes + 4, arguments.InstanceCount);
            WriteUInt32(bytes + 8, arguments.FirstVertex);
            WriteUInt32(bytes + 12, arguments.FirstInstance);
            return true;
        }

        /// <summary>读回 draw 参数；越界返回全零。</summary>
        [[nodiscard]] static IndirectDraw ReadDraw(const void* buffer, UInt64 capacity,
                                                     UInt64 offset) noexcept
        {
            IndirectDraw result;
            if (buffer == nullptr || offset > capacity || capacity - offset < 16)
            {
                return result;
            }
            const unsigned char* bytes = static_cast<const unsigned char*>(buffer) + offset;
            result.VertexCount = ReadUInt32(bytes);
            result.InstanceCount = ReadUInt32(bytes + 4);
            result.FirstVertex = ReadUInt32(bytes + 8);
            result.FirstInstance = ReadUInt32(bytes + 12);
            return result;
        }

    private:
        /// <summary>写一个 32 位整数（主机字节序）。</summary>
        static void WriteUInt32(unsigned char* target, UInt32 value) noexcept
        {
            std::memcpy(target, &value, sizeof(value));
        }

        /// <summary>读一个 32 位整数（主机字节序）。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const unsigned char* source) noexcept
        {
            UInt32 value = 0;
            std::memcpy(&value, source, sizeof(value));
            return value;
        }
    };

}  // namespace ASL::Graphics::Compute
