#pragma once

// ============================================================================
//  ASL/Memory/AlignedBuffer.h
//  对齐内存的 RAII 所有者
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 本模块只是 ASL::Memory::AlignedMemory 的 RAII 包装，不重新实现任何
//     对齐分配算法；分配/释放一律调用 AlignedMemory::Allocate / Deallocate，
//     并原样把 bytes 与 alignment 传给 Deallocate（sized delete 需要它们）。
//
//  2. 为什么需要自定义对齐
//     * SIMD：AVX / AVX-512 的 load/store 要求 32 / 64 字节边界，地址未
//       对齐会触发通用保护异常，或被拆成多次内存事务而丧失吞吐；
//     * 缓存行：x86 缓存行是 64 字节，把热数据对齐到缓存行可避免伪共享
//       ——多核写同一行里的不同变量会互相使对方缓存行失效；
//     * DMA / 设备：网卡、GPU、DMA 控制器常常要求 64 / 128 / 4096 字节
//       边界，首地址不对齐的缓冲会被硬件直接拒绝。
//     默认 alignment = 64 正好是一条 x86 缓存行，兼顾 SIMD 与伪共享规避。
//
//  3. 为什么必须 RAII
//     裸函数要求调用方在每一条返回路径（尤其是异常路径）手工配对 Allocate
//     与 Deallocate，漏一次就是泄漏，多一次就是 double-free。把资源交给
//     对象的析构函数管理后，"配对"由语言在栈展开时保证，异常安全不再依赖
//     程序员的记忆，这是 RAII 的核心价值。
//
//  4. 所有权：独占。拷贝是深拷贝（重新分配 + 逐字节复制），移动是窃取并把
//     源对象归零，因此任何时刻一块内存只有一个所有者负责释放。
//
//  5. 空状态统一为 data_ == nullptr && size_ == 0 && alignment_ == 0；
//     默认构造、Reset() 之后、以及被移动之后的源对象都处于该状态。空缓冲
//     没有需要校验的地址，所以 IsAligned() 对空缓冲返回 true。
// ============================================================================

#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Runtime/Exceptions.h"

#include <type_traits>
#include <utility>

namespace ASL::Memory
{
    // ------------------------------------------------------------------------
    // Implementation —— 仅供 AlignedBuffer 使用的无状态小工具
    // ------------------------------------------------------------------------
    namespace Implementation
    {
        /// <summary>判断 alignment 是否为不小于 alignof(void*) 的 2 的幂；alignof(void*) 是 malloc 所能保证的最小自然对齐。</summary>
        [[nodiscard]] inline bool IsValidAlignment(SizeType alignment) noexcept
        {
            return alignment >= alignof(void*)
                && (alignment & (alignment - 1)) == 0;
        }

        /// <summary>校验 alignment，非法时抛 ArgumentOutOfRangeException（参数名 alignment），避免在热路径里内联异常构造。</summary>
        inline void ValidateAlignment(SizeType alignment)
        {
            if (!IsValidAlignment(alignment))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("alignment");
            }
        }

        /// <summary>逐字节填充；用显式循环而非 memcpy，使本 header-only 模块无需引入 &lt;cstring&gt;。</summary>
        inline void FillBytes(void* destination, SizeType size, Byte fill) noexcept
        {
            auto* bytes = static_cast<Byte*>(destination);
            for (SizeType index = 0; index < size; ++index)
            {
                bytes[index] = fill;
            }
        }

        /// <summary>逐字节深拷贝，使副本与原件完全独立，互不影响。</summary>
        inline void CopyBytes(void* destination, const void* source, SizeType size) noexcept
        {
            auto* destinationBytes = static_cast<Byte*>(destination);
            const auto* sourceBytes = static_cast<const Byte*>(source);
            for (SizeType index = 0; index < size; ++index)
            {
                destinationBytes[index] = sourceBytes[index];
            }
        }
    } // namespace Implementation

    /// <summary>
    /// 一段按指定边界对齐的原始字节缓冲，独占所有权。
    /// alignment 默认 64（一条缓存行）：既满足 AVX-512 的 64 字节访存要求，
    /// 又让热数据独占缓存行以规避伪共享；DMA 场景可显式传入 128 / 256 / 4096。
    /// 分配与释放委托给 AlignedMemory，本类只负责生命周期（RAII）与值语义。
    /// </summary>
    class AlignedBuffer final
    {
    private:
        /// <summary>对齐内存首地址；nullptr 表示空缓冲。</summary>
        void* data_ = nullptr;
        /// <summary>缓冲字节数；0 与 data_ == nullptr 等价。</summary>
        SizeType size_ = 0;
        /// <summary>对齐边界（字节）；必须同时传给 Allocate 与 Deallocate，sized delete 依赖它。</summary>
        SizeType alignment_ = 0;

        /// <summary>从 other 窃取全部字段，并把 other 归零；只在移动语义中使用，绝不分配因此 noexcept。</summary>
        void TakeFrom(AlignedBuffer& other) noexcept
        {
            data_ = other.data_;
            size_ = other.size_;
            alignment_ = other.alignment_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.alignment_ = 0;
        }

    public:
        /// <summary>构造统一空状态；不分配内存，是移动后/Reset() 后的标准形态。</summary>
        AlignedBuffer() noexcept = default;

        /// <summary>
        /// 分配 size 字节并按 alignment 对齐。
        /// size == 0 表示空缓冲，此时不分配；alignment 必须是 2 的幂且不小于 alignof(void*)，
        /// 否则无法满足 malloc / aligned-new 的契约，直接抛 ArgumentOutOfRangeException。
        /// </summary>
        /// <param name="size">字节数；0 表示空。</param>
        /// <param name="alignment">对齐边界，默认 64（缓存行 / AVX-512 宽度）。</param>
        explicit AlignedBuffer(SizeType size, SizeType alignment = 64)
        {
            Implementation::ValidateAlignment(alignment);
            alignment_ = alignment;
            if (size == 0)
            {
                return;
            }
            data_ = AlignedMemory::Allocate(size, alignment);
            if (data_ == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            size_ = size;
        }

        /// <summary>分配并逐字节写入初值，便于把缓冲预置成 0x00 / 0xFF 等哨兵模式。</summary>
        /// <param name="size">字节数；0 表示空。</param>
        /// <param name="alignment">对齐边界，约束同上。</param>
        /// <param name="fill">按字节填充的值。</param>
        AlignedBuffer(SizeType size, SizeType alignment, Byte fill)
        {
            Implementation::ValidateAlignment(alignment);
            alignment_ = alignment;
            if (size == 0)
            {
                return;
            }
            void* memory = AlignedMemory::Allocate(size, alignment);
            if (memory == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            Implementation::FillBytes(memory, size, fill);
            data_ = memory;
            size_ = size;
        }

        /// <summary>析构时自动释放，这正是 RAII 的意义：异常路径也一定配对释放，不会泄漏。</summary>
        ~AlignedBuffer()
        {
            Reset();
        }

        /// <summary>深拷贝：重新分配同尺寸、同对齐的缓冲并逐字节复制，保留 alignment，副本与原件地址不同。</summary>
        AlignedBuffer(const AlignedBuffer& other)
        {
            if (other.size_ != 0)
            {
                void* memory = AlignedMemory::Allocate(other.size_, other.alignment_);
                if (memory == nullptr)
                {
                    Runtime::ThrowHelpers::ThrowOutOfMemory();
                }
                Implementation::CopyBytes(memory, other.data_, other.size_);
                data_ = memory;
                size_ = other.size_;
            }
            alignment_ = other.alignment_;
        }

        /// <summary>
        /// 深拷贝赋值，自赋值时直接返回以保证安全。
        /// 先在临时内存里完成分配与复制再释放旧缓冲：若分配失败，*this 保持原样（强异常保证）。
        /// </summary>
        AlignedBuffer& operator=(const AlignedBuffer& other)
        {
            if (this == &other)
            {
                return *this;
            }
            void* memory = nullptr;
            if (other.size_ != 0)
            {
                memory = AlignedMemory::Allocate(other.size_, other.alignment_);
                if (memory == nullptr)
                {
                    Runtime::ThrowHelpers::ThrowOutOfMemory();
                }
                Implementation::CopyBytes(memory, other.data_, other.size_);
            }
            Reset();
            data_ = memory;
            size_ = other.size_;
            alignment_ = other.alignment_;
            return *this;
        }

        /// <summary>移动构造：零成本窃取，源对象回到统一空状态（Data=nullptr, Size=0, Alignment=0）。</summary>
        AlignedBuffer(AlignedBuffer&& other) noexcept
        {
            TakeFrom(other);
        }

        /// <summary>移动赋值：先释放本对象旧缓冲（避免泄漏），再窃取源对象；自移动安全。</summary>
        AlignedBuffer& operator=(AlignedBuffer&& other) noexcept
        {
            if (this == &other)
            {
                return *this;
            }
            Reset();
            TakeFrom(other);
            return *this;
        }

        /// <summary>返回可写首地址；空缓冲返回 nullptr。</summary>
        [[nodiscard]] void* Data() noexcept
        {
            return data_;
        }

        /// <summary>返回只读首地址；空缓冲返回 nullptr。</summary>
        [[nodiscard]] const void* Data() const noexcept
        {
            return data_;
        }

        /// <summary>返回字节数。</summary>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return size_;
        }

        /// <summary>返回对齐边界（字节）。</summary>
        [[nodiscard]] SizeType Alignment() const noexcept
        {
            return alignment_;
        }

        /// <summary>是否为空（没有分配任何字节）。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return size_ == 0;
        }

        /// <summary>首地址是否真按 Alignment() 对齐；空缓冲没有地址需要校验，约定为 true。</summary>
        [[nodiscard]] bool IsAligned() const noexcept
        {
            if (data_ == nullptr || alignment_ == 0)
            {
                return true;
            }
            return (reinterpret_cast<NativeUnsignedInteger>(data_) % alignment_) == 0;
        }

        /// <summary>
        /// 以 T 视角访问缓冲，便于把对齐内存直接当作 UInt32 / SIMD 类型数组读写。
        /// 要求 alignment_ &gt;= alignof(T) 且 size_ 是 sizeof(T) 的整数倍：前者防止未对齐访存，
        /// 后者防止尾部的残余字节被误读成完整 T。检查失败抛 ArgumentException。
        /// 注意：本函数会抛异常，因此不能声明为 noexcept（否则失败会直接 terminate）。
        /// </summary>
        template <typename T>
        [[nodiscard]] T* As()
        {
            static_assert(std::is_trivially_copyable_v<T>,
                "AlignedBuffer::As<T> requires a trivially copyable T");
            if (data_ == nullptr)
            {
                return nullptr;
            }
            if (alignment_ < alignof(T))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "AlignedBuffer::As<T>: alignment is smaller than alignof(T)", "T");
            }
            if (size_ % sizeof(T) != 0)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "AlignedBuffer::As<T>: size is not a multiple of sizeof(T)", "T");
            }
            return static_cast<T*>(data_);
        }

        /// <summary>以 const T 视角只读访问；约束与可写版本一致。</summary>
        template <typename T>
        [[nodiscard]] const T* As() const
        {
            static_assert(std::is_trivially_copyable_v<T>,
                "AlignedBuffer::As<T> requires a trivially copyable T");
            if (data_ == nullptr)
            {
                return nullptr;
            }
            if (alignment_ < alignof(T))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "AlignedBuffer::As<T>: alignment is smaller than alignof(T)", "T");
            }
            if (size_ % sizeof(T) != 0)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "AlignedBuffer::As<T>: size is not a multiple of sizeof(T)", "T");
            }
            return static_cast<const T*>(data_);
        }

        /// <summary>释放缓冲并回到统一空状态；之后可再次被赋值 / 交换而继续使用。</summary>
        void Reset() noexcept
        {
            if (data_ != nullptr)
            {
                AlignedMemory::Deallocate(data_, size_, alignment_);
            }
            data_ = nullptr;
            size_ = 0;
            alignment_ = 0;
        }

        /// <summary>交换全部字段（含 alignment），失败不发生、因此 noexcept。</summary>
        void Swap(AlignedBuffer& other) noexcept
        {
            std::swap(data_, other.data_);
            std::swap(size_, other.size_);
            std::swap(alignment_, other.alignment_);
        }
    };
} // namespace ASL::Memory
