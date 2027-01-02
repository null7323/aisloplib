#pragma once

// ============================================================================
//  ASL/Memory/MemoryView.h
//  地址导向的非拥有内存视图
//
//  与 ASL::Collections::Span<T>、ASL::Runtime::InteropServices::MemoryMarshal
//  的分工
//  --------------------------------------------------------------------------
//  * Span<T> 以"指针 + 元素个数"为核心，表达的是一段连续的对象序列，下标按
//    元素步进，适合容器传参；
//  * MemoryMarshal 负责托管/非托管结构之间的布局转换；
//  * 本模块以 NativeUnsignedInteger 基址 + 字节长度为核心，表达的是"某个地址区间上的一扇
//    窗口"，按字节寻址、可任意偏移、可切子窗口。它服务于 interop、进程内存
//    读写、二进制协议解析这类"地址比指针更本质"的场景，不重复上面两者。
//
//  为什么用 NativeUnsignedInteger 而不是 T* 做地址运算
//  --------------------------------------------------------------------------
//  对 void* 做指针算术是标准未定义行为（GNU 的扩展不算可移植），而对
//  NativeUnsignedInteger（std::uintptr_t）做整数加减是完全定义良好的。把地址保存为整数，
//  切片/偏移就退化成整数加法，只在真正访问内存时 reinterpret_cast 回指针；
//  这样既能表达跨进程/句柄地址，也不会触碰指针算术的 UB。
//
//  为什么读写一律 std::memcpy
//  --------------------------------------------------------------------------
//  * 未对齐访问：把 UInt32* 指向偏移为 1 的地址再解引用，在 x86 上可能"碰巧"
//    能跑，在严格对齐平台上直接 UB；memcpy 按字节搬运，对任意偏移都正确；
//  * 严格别名：通过 T* 去读一块 Byte 缓冲违反 strict aliasing，编译器可能按
//    "这块内存不可能是 T" 做优化；memcpy 的语义是按字节复制，优化器不会做
//    这种假设。
//
//  生命周期与可访问性前提（调用方负责）
//  --------------------------------------------------------------------------
//  MemoryView 不拥有内存，也不延长被指向对象的生存期。FromObject / 指针构造
//  出的视图只在原对象仍存活、且地址在本进程可访问期间有效；跨进程地址只在对应
//  进程上下文里通过 ReadProcessMemory 之类的 API 使用。边界检测只保证"相对本
//  视图的偏移合法"，无法验证地址本身是否已映射——这是调用方的责任。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/Span.h"
#include "../Runtime/Exceptions.h"

#include <cstring>
#include <type_traits>

namespace ASL::Memory
{
    // ------------------------------------------------------------------------
    // Implementation —— 仅供 MemoryView 使用的无状态小工具
    // ------------------------------------------------------------------------
    namespace Implementation
    {
        /// <summary>有界区间判断：[offset, offset+size) 是否完整落在 [0, length) 内。先判 offset 再用减法，避免 offset+size 回绕后把越界区间"算成"合法。</summary>
        [[nodiscard]] inline bool IsBounded(SizeType offset, SizeType size, SizeType length) noexcept
        {
            return offset <= length && size <= length - offset;
        }

        /// <summary>判断 alignment 是否为非 0 的 2 的幂；0 与非 2 幂都不是合法对齐值。</summary>
        [[nodiscard]] inline bool IsPowerOfTwo(SizeType alignment) noexcept
        {
            return alignment != 0 && (alignment & (alignment - 1)) == 0;
        }

        /// <summary>判断整数地址是否按 2 的幂 alignment 对齐：低位掩码为 0 即对齐。</summary>
        [[nodiscard]] inline bool IsAddressAligned(NativeUnsignedInteger address, SizeType alignment) noexcept
        {
            return (address & (static_cast<NativeUnsignedInteger>(alignment) - 1)) == 0;
        }
    } // namespace Implementation

    /// <summary>
    /// 一段地址导向的、非拥有的字节视图：NativeUnsignedInteger 基址 + 字节长度。
    /// 可在该地址区间上做有界、类型化的读写与切片；不分配、不释放、不延长对象生存期。
    /// </summary>
    class MemoryView final
    {
    private:
        /// <summary>区间首地址；0 表示未提供有效地址（默认构造/空视图）。</summary>
        NativeUnsignedInteger address_ = 0;
        /// <summary>区间字节数；0 表示空区间。</summary>
        SizeType byteLength_ = 0;

    public:
        /// <summary>默认构造出地址 0、长度 0 的空视图。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MemoryView() noexcept = default;

        /// <summary>以整数地址与字节数构造视图；地址运算全程在 NativeUnsignedInteger 上进行，不做指针算术。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="byteLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryView(NativeUnsignedInteger address, SizeType byteLength) noexcept
            : address_(address)
            , byteLength_(byteLength)
        {}

        /// <summary>以指针与字节数构造视图；指针只用于取其整数值，之后一律用 NativeUnsignedInteger 运算。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="byteLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryView(void* address, SizeType byteLength) noexcept
            : address_(reinterpret_cast<NativeUnsignedInteger>(address))
            , byteLength_(byteLength)
        {}

        /// <summary>从对象取地址与 sizeof(T) 构造视图：对数组得到首元素地址与整个数组字节数，对单对象得到对象地址与大小。</summary>
        /// <remarks>调用方负责 object 的生命周期：本视图不延长其生存期，只在 object 存活且地址在本进程可访问期间有效。</remarks>
        /// <param name="object">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        template <typename T>
        [[nodiscard]] static MemoryView FromObject(T& object) noexcept
        {
            // &object 对数组得到指向首元素的地址，对单对象得到对象地址；
            // sizeof(T) 对数组得到整个数组的字节数。生命周期由调用方负责。
            return MemoryView(reinterpret_cast<NativeUnsignedInteger>(&object), sizeof(T));
        }

        /// <summary>返回区间首地址（整数形式）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] NativeUnsignedInteger Address() const noexcept
        {
            return address_;
        }

        /// <summary>返回区间字节数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ByteLength() const noexcept
        {
            return byteLength_;
        }

        /// <summary>区间长度为 0 即为空；与地址是否为 0 无关，保持与 Span::IsEmpty 一致的语义。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return byteLength_ == 0;
        }

        /// <summary>地址非 0 且长度大于 0 才算有效视图。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return address_ != 0 && byteLength_ > 0;
        }

        /// <summary>判断单个地址是否落在本视图内：左闭右开 [Address, Address+ByteLength)。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Contains(NativeUnsignedInteger address) const noexcept
        {
            if (byteLength_ == 0 || address < address_)
            {
                return false;
            }
            // 地址已保证不小于基址，减法不会回绕；用差值判断以避免 address+length 溢出。
            return (address - address_) < byteLength_;
        }

        /// <summary>判断 [address, address+length) 是否完整落在本视图内。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ContainsRange(NativeUnsignedInteger address, SizeType length) const noexcept
        {
            if (address < address_)
            {
                return false;
            }
            const NativeUnsignedInteger delta = address - address_;
            if (delta > static_cast<NativeUnsignedInteger>(byteLength_))
            {
                return false;
            }
            return Implementation::IsBounded(static_cast<SizeType>(delta), length, byteLength_);
        }

        /// <summary>判断两个视图的地址区间是否有非空交集；相邻（首尾相接）不算重叠。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Overlaps(const MemoryView& other) const noexcept
        {
            if (byteLength_ == 0 || other.byteLength_ == 0)
            {
                return false;
            }
            // 比较"起点之差"与"对方长度"，避免 address+length 溢出；
            // 差值严格小于对方长度才表示对方起点落在本视图内部（非空交集）。
            if (address_ <= other.address_)
            {
                return (other.address_ - address_) < byteLength_;
            }
            return (address_ - other.address_) < other.byteLength_;
        }

        /// <summary>按字节偏移切子视图；越界返回空视图。地址用整数加法推进，不做指针算术。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryView SubView(SizeType offset, SizeType length) const noexcept
        {
            if (!Implementation::IsBounded(offset, length, byteLength_))
            {
                return MemoryView();
            }
            return MemoryView(address_ + static_cast<NativeUnsignedInteger>(offset), length);
        }

        /// <summary>从 offset 一直切到视图末尾；offset 越界返回空视图。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MemoryView Slice(SizeType offset) const noexcept
        {
            if (offset > byteLength_)
            {
                return MemoryView();
            }
            return SubView(offset, byteLength_ - offset);
        }

        /// <summary>尝试读取一个平凡可复制的 T：越界时返回 false 且不改动 value；成功时用 memcpy 避免未对齐访问与严格别名问题。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        template <typename T>
        [[nodiscard]] bool TryRead(SizeType offset, T& value) const noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "MemoryView::TryRead requires a trivially copyable type.");
            if (!Implementation::IsBounded(offset, sizeof(T), byteLength_))
            {
                return false;
            }
            // 直接 memcpy 进 value：对平凡可复制类型等价于赋值，但不要求 T 可赋值，
            // 且按字节搬运对任意地址偏移都安全。
            std::memcpy(static_cast<void*>(&value),
                        reinterpret_cast<const void*>(address_ + static_cast<NativeUnsignedInteger>(offset)),
                        sizeof(T));
            return true;
        }

        /// <summary>尝试写入一个平凡可复制的 T：越界时返回 false 且不写入任何字节；成功时用 memcpy 避免未对齐访问与严格别名问题。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        template <typename T>
        [[nodiscard]] bool TryWrite(SizeType offset, const T& value) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "MemoryView::TryWrite requires a trivially copyable type.");
            if (!Implementation::IsBounded(offset, sizeof(T), byteLength_))
            {
                return false;
            }
            std::memcpy(reinterpret_cast<void*>(address_ + static_cast<NativeUnsignedInteger>(offset)),
                        static_cast<const void*>(&value),
                        sizeof(T));
            return true;
        }

        /// <summary>读取一个平凡可复制的 T；越界抛 ArgumentOutOfRangeException（参数名 offset）。先 memcpy 到局部对象再返回，规避未对齐访问。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        template <typename T>
        [[nodiscard]] T Read(SizeType offset) const
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "MemoryView::Read requires a trivially copyable type.");
            if (!Implementation::IsBounded(offset, sizeof(T), byteLength_))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("offset");
            }
            T value{};
            std::memcpy(static_cast<void*>(&value),
                        reinterpret_cast<const void*>(address_ + static_cast<NativeUnsignedInteger>(offset)),
                        sizeof(T));
            return value;
        }

        /// <summary>写入一个平凡可复制的 T；越界抛 ArgumentOutOfRangeException（参数名 offset）。用 memcpy 规避未对齐访问与严格别名问题。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        template <typename T>
        void Write(SizeType offset, const T& value)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "MemoryView::Write requires a trivially copyable type.");
            if (!Implementation::IsBounded(offset, sizeof(T), byteLength_))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("offset");
            }
            std::memcpy(reinterpret_cast<void*>(address_ + static_cast<NativeUnsignedInteger>(offset)),
                        static_cast<const void*>(&value),
                        sizeof(T));
        }

        /// <summary>判断 view 的首地址是否按 alignment 对齐；alignment 为 0 或非 2 的幂时返回 false。</summary>
        /// <param name="alignment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsAligned(SizeType alignment) const noexcept
        {
            if (!Implementation::IsPowerOfTwo(alignment))
            {
                return false;
            }
            return Implementation::IsAddressAligned(address_, alignment);
        }

        /// <summary>转成可写字节 Span；地址非 0 且长度非 0 时构造 Span，否则返回空 Span。</summary>
        /// <remarks>reinterpret_cast 回 Byte* 的前提：调用方保证该地址在本进程可访问（且与视图长度匹配）；视图本身不验证地址是否已映射。</remarks>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<Byte> AsBytes() noexcept
        {
            if (address_ == 0 || byteLength_ == 0)
            {
                return Collections::Span<Byte>();
            }
            return Collections::Span<Byte>(reinterpret_cast<Byte*>(address_), byteLength_);
        }

        /// <summary>转成只读字节 Span；地址非 0 且长度非 0 时构造 Span，否则返回空 Span。</summary>
        /// <remarks>reinterpret_cast 回 const Byte* 的前提：调用方保证该地址在本进程可访问（且与视图长度匹配）；视图本身不验证地址是否已映射。</remarks>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<const Byte> AsBytes() const noexcept
        {
            if (address_ == 0 || byteLength_ == 0)
            {
                return Collections::Span<const Byte>();
            }
            return Collections::Span<const Byte>(reinterpret_cast<const Byte*>(address_), byteLength_);
        }

        /// <summary>两个视图相等当且仅当基址与字节长度都相同。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator==(const MemoryView& other) const noexcept
        {
            return address_ == other.address_ && byteLength_ == other.byteLength_;
        }
    };
}  // namespace ASL::Memory
