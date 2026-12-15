#pragma once

// ============================================================================
//  ASL/Graphics/Compute/ArgumentBuffer.h
//  内核参数打包缓冲：按 std140/std430/WGSL 布局写入调用方提供的字节区
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  上传内核参数最怕两件事：偏移算错、越界写。本类把两者都收敛到一处：
//  * 复用 ParameterLayout 的对齐/步长规则，不重复实现；
//  * 只写调用方给的缓冲，**自身不分配任何内存**；
//  * 每次写入先做容量检查，失败返回 InvalidOffset 而不是踩内存；
//  * 构造与重置时清零，保证填充字节确定（便于逐字节对拍与缓存比较）。
//
//  使用方式
//     std::uint8_t storage[256];
//     ArgumentBuffer arguments(storage, sizeof(storage), ShaderLayout::Std140);
//     arguments.WriteVec3(1, 2, 3);
//     arguments.WriteFloat(0.5f);
//     upload(storage, arguments.Size());
//
//  边界
//  --------------------------------------------------------------------------
//  缓冲为空或容量为 0 时所有写入失败；字节序为主机原生（当前平台为小端）。
// ============================================================================

#include "../../Core/Types.h"
#include "ParameterLayout.h"

#include <cstring>

namespace ASL::Graphics::Compute
{
    /// <summary>按布局写入的零分配参数缓冲。</summary>
    class ArgumentBuffer final
    {
    public:
        /// <summary>写入失败时的返回值。</summary>
        static constexpr UInt64 InvalidOffset = static_cast<UInt64>(-1);

    private:
        /// <summary>目标字节区（借用）。</summary>
        unsigned char* buffer_ = nullptr;
        /// <summary>容量。</summary>
        UInt64 capacity_ = 0;
        /// <summary>当前写入位置。</summary>
        UInt64 cursor_ = 0;
        /// <summary>已出现的最大对齐。</summary>
        UInt64 maximumAlignment_ = 1;
        /// <summary>目标布局。</summary>
        ShaderLayout layout_ = ShaderLayout::Std140;

        /// <summary>清零整个容量。</summary>
        void ZeroFill() noexcept
        {
            if (buffer_ != nullptr && capacity_ != 0)
            {
                std::memset(buffer_, 0, capacity_);
            }
        }

        /// <summary>是否还能写下 bytes 字节。</summary>
        [[nodiscard]] bool Ensure(UInt64 bytes) const noexcept
        {
            return buffer_ != nullptr && cursor_ + bytes <= capacity_;
        }

        /// <summary>按对齐推进游标并返回新位置（有副作用，故不标 nodiscard）。</summary>
        UInt64 AlignCursor(UInt64 alignment) noexcept
        {
            cursor_ = RoundUp(cursor_, alignment);
            return cursor_;
        }

        /// <summary>写入原始字节（调用方已确保容量与对齐）。</summary>
        void Put(const void* data, UInt64 bytes) noexcept
        {
            std::memcpy(buffer_ + cursor_, data, bytes);
            cursor_ += bytes;
        }

    public:
        /// <summary>构造并清零。</summary>
        ArgumentBuffer(void* buffer, UInt64 capacity,
                       ShaderLayout layout = ShaderLayout::Std140) noexcept
            : buffer_(static_cast<unsigned char*>(buffer))
            , capacity_(capacity)
            , layout_(layout)
        {
            ZeroFill();
        }

        /// <summary>重新开始并清零。</summary>
        void Reset() noexcept
        {
            cursor_ = 0;
            maximumAlignment_ = 1;
            ZeroFill();
        }

        /// <summary>切换布局（会重置）。</summary>
        void SetLayout(ShaderLayout layout) noexcept
        {
            layout_ = layout;
            Reset();
        }

        /// <summary>目标布局。</summary>
        [[nodiscard]] ShaderLayout Layout() const noexcept { return layout_; }

        /// <summary>是否可用。</summary>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return buffer_ != nullptr && capacity_ != 0;
        }

        /// <summary>写 float。</summary>
        [[nodiscard]] UInt64 WriteFloat(Float32 value) noexcept
        {
            AlignCursor(4);
            if (!Ensure(4)) { return InvalidOffset; }
            Put(&value, 4);
            if (maximumAlignment_ < 4) { maximumAlignment_ = 4; }
            return cursor_ - 4;
        }

        /// <summary>写 int32。</summary>
        [[nodiscard]] UInt64 WriteInt32(Int32 value) noexcept
        {
            AlignCursor(4);
            if (!Ensure(4)) { return InvalidOffset; }
            Put(&value, 4);
            if (maximumAlignment_ < 4) { maximumAlignment_ = 4; }
            return cursor_ - 4;
        }

        /// <summary>写 uint32。</summary>
        [[nodiscard]] UInt64 WriteUInt32(UInt32 value) noexcept
        {
            AlignCursor(4);
            if (!Ensure(4)) { return InvalidOffset; }
            Put(&value, 4);
            if (maximumAlignment_ < 4) { maximumAlignment_ = 4; }
            return cursor_ - 4;
        }

        /// <summary>写布尔（4 字节，0/1）。</summary>
        [[nodiscard]] UInt64 WriteBool(bool value) noexcept
        {
            const UInt32 stored = value ? 1u : 0u;
            AlignCursor(4);
            if (!Ensure(4)) { return InvalidOffset; }
            Put(&stored, 4);
            if (maximumAlignment_ < 4) { maximumAlignment_ = 4; }
            return cursor_ - 4;
        }

        /// <summary>写 vec2。</summary>
        [[nodiscard]] UInt64 WriteVec2(Float32 x, Float32 y) noexcept
        {
            const Float32 values[2] = {x, y};
            AlignCursor(8);
            if (!Ensure(8)) { return InvalidOffset; }
            Put(values, 8);
            if (maximumAlignment_ < 8) { maximumAlignment_ = 8; }
            return cursor_ - 8;
        }

        /// <summary>写 vec3（12 字节，按 16 对齐，尾部不自动补齐）。</summary>
        [[nodiscard]] UInt64 WriteVec3(Float32 x, Float32 y, Float32 z) noexcept
        {
            const Float32 values[3] = {x, y, z};
            AlignCursor(16);
            if (!Ensure(12)) { return InvalidOffset; }
            Put(values, 12);
            if (maximumAlignment_ < 16) { maximumAlignment_ = 16; }
            return cursor_ - 12;
        }

        /// <summary>写 vec4。</summary>
        [[nodiscard]] UInt64 WriteVec4(Float32 x, Float32 y, Float32 z, Float32 w) noexcept
        {
            const Float32 values[4] = {x, y, z, w};
            AlignCursor(16);
            if (!Ensure(16)) { return InvalidOffset; }
            Put(values, 16);
            if (maximumAlignment_ < 16) { maximumAlignment_ = 16; }
            return cursor_ - 16;
        }

        /// <summary>写 4x4 矩阵（16 个 float，列主序由调用方保证）。</summary>
        [[nodiscard]] UInt64 WriteMat4(const Float32* values) noexcept
        {
            if (values == nullptr) { return InvalidOffset; }
            AlignCursor(16);
            if (!Ensure(64)) { return InvalidOffset; }
            Put(values, 64);
            if (maximumAlignment_ < 16) { maximumAlignment_ = 16; }
            return cursor_ - 64;
        }

        /// <summary>写原始字节块（按 4 字节对齐）。</summary>
        [[nodiscard]] UInt64 WriteBytes(const void* data, UInt64 bytes) noexcept
        {
            if (data == nullptr && bytes != 0) { return InvalidOffset; }
            AlignCursor(4);
            if (!Ensure(bytes)) { return InvalidOffset; }
            if (bytes != 0) { Put(data, bytes); }
            if (maximumAlignment_ < 4) { maximumAlignment_ = 4; }
            return cursor_ - bytes;
        }

        /// <summary>手动对齐（返回对齐后的游标）。</summary>
        [[nodiscard]] UInt64 AlignTo(UInt64 alignment) noexcept
        {
            const UInt64 position = AlignCursor(alignment);
            if (alignment > maximumAlignment_) { maximumAlignment_ = alignment; }
            return position;
        }

        /// <summary>当前游标。</summary>
        [[nodiscard]] UInt64 Offset() const noexcept { return cursor_; }

        /// <summary>结构体对齐。</summary>
        [[nodiscard]] UInt64 Alignment() const noexcept
        {
            return StructAlignment(maximumAlignment_, layout_);
        }

        /// <summary>按对齐收尾后的总大小。</summary>
        [[nodiscard]] UInt64 Size() const noexcept
        {
            return RoundUp(cursor_, Alignment());
        }

        /// <summary>剩余容量。</summary>
        [[nodiscard]] UInt64 Remaining() const noexcept
        {
            return (capacity_ > cursor_) ? (capacity_ - cursor_) : 0;
        }

        /// <summary>容量。</summary>
        [[nodiscard]] UInt64 Capacity() const noexcept { return capacity_; }
    };
}  // namespace ASL::Graphics::Compute
