#pragma once

// ============================================================================
//  ASL/OSLibrary/ExecutableMemory.h
//  可执行内存：分配 / W^X 保护切换 / 指令缓存刷新
//
//  为什么单独放在 OSLibrary
//  --------------------------------------------------------------------------
//  Scripting 的局部 JIT 需要把生成好的 x86-64 机器码放进内存并执行，而
//  「可写 -> 可执行」的页保护切换依赖操作系统的虚拟内存接口：
//      Windows   VirtualAlloc / VirtualProtect / FlushInstructionCache（直接声明
//                kernel32 入口，不在此引入 <windows.h>，避免包含顺序冲突）
//      POSIX     mmap / mprotect / 编译器指令缓存栅栏
//  把这些调用收进 OSLibrary，Scripting 侧只面对 ExecutableBuffer，不再
//  关心平台差异；关闭平台绑定（ASL_ENABLE_PLATFORM_BINDINGS=0）时，
//  本模块退化为安全的空实现，所有分配都失败，不会产生可执行页。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. W^X：分配出来的页初始为可读写、**不可执行**；写入代码后调用
//     MakeExecutable() 切到可执行只读，同时刷新指令缓存。需要改写时先
//     MakeWritable() 再写，写完后重新 MakeExecutable()。默认不创建
//     RWX 页，避免被安全策略（如 Windows 的 ACG）直接拒绝。
//  2. 边界检查：Write() 拒绝越界写入，也拒绝在可执行状态下写入；
//     所有尺寸校验都带溢出保护，分配失败返回 nullptr / 无效对象。
//  3. 线程约定：保护切换是进程级操作，调用方需保证同一缓冲在切换期间
//     没有其他线程正在执行其中的代码（JIT 编译阶段天然满足）。
//  4. 宏：ASL_EXECUTABLE_MEMORY_AVAILABLE 为 1 表示当前平台具备真实实现。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
    #include <cstring>
    // 只声明用到的 5 个 kernel32 入口，不在这里引入 <windows.h>：
    // Scripting 的 JIT 头会被较早包含，若这里带进 windows.h，之后包含
    // winsock2.h 的 TU 会因顺序冲突而编译失败（Windows 要求 winsock2.h
    // 在 windows.h 之前）。声明与 SDK 完全一致，之后再包含 <windows.h>
    // 也是兼容的重声明。
    extern "C"
    {
        /// <summary>Win32 VirtualAlloc 声明（参数类型与 SDK 一致）。</summary>
        __declspec(dllimport) void* __stdcall VirtualAlloc(void* address, decltype(sizeof(0)) size,
                                                          unsigned long allocationType,
                                                          unsigned long protect);
        /// <summary>Win32 VirtualFree 声明。</summary>
        __declspec(dllimport) int __stdcall VirtualFree(void* address, decltype(sizeof(0)) size,
                                                       unsigned long freeType);
        /// <summary>Win32 VirtualProtect 声明。</summary>
        __declspec(dllimport) int __stdcall VirtualProtect(void* address, decltype(sizeof(0)) size,
                                                          unsigned long newProtect,
                                                          unsigned long* oldProtect);
        /// <summary>Win32 FlushInstructionCache 声明。</summary>
        __declspec(dllimport) int __stdcall FlushInstructionCache(void* process, const void* address,
                                                                 decltype(sizeof(0)) size);
        /// <summary>Win32 GetCurrentProcess 声明。</summary>
        __declspec(dllimport) void* __stdcall GetCurrentProcess();
    }
    #define ASL_EXECUTABLE_MEMORY_AVAILABLE 1
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
    #include <sys/mman.h>
    #include <unistd.h>
    #include <cstring>
    #ifndef MAP_ANONYMOUS
        #define MAP_ANONYMOUS MAP_ANON
    #endif
    #define ASL_EXECUTABLE_MEMORY_AVAILABLE 1
#else
    #include <cstring>
    #define ASL_EXECUTABLE_MEMORY_AVAILABLE 0
#endif

namespace ASL::OSLibrary
{
    /// <summary>
    /// 可执行内存的底层操作系统门面：分配、释放、W^X 保护切换与指令缓存刷新。
    /// </summary>
    /// <remarks>
    /// 分配返回的内存按页对齐、初始为可读写且不可执行；MakeExecutable 之后
    /// 变为可执行只读，MakeWritable 再切回可读写。Windows 使用
    /// VirtualAlloc/VirtualProtect/FlushInstructionCache，POSIX 使用
    /// mmap/mprotect 与编译器指令缓存栅栏。
    /// </remarks>
    class ExecutableMemory final
    {
    public:
        /// <summary>静态门面，禁止实例化。</summary>
        ExecutableMemory() = delete;

        /// <summary>系统页大小（字节）。</summary>
        /// <returns>页大小；无法查询时返回 4096。</returns>
        [[nodiscard]] static UInt32 PageSize() noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            // Windows x86/x64 的页大小固定为 4KB（大页是额外的分配选项）。
            return 4096u;
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            const long value = ::sysconf(_SC_PAGESIZE);
            return value > 0 ? static_cast<UInt32>(value) : 4096u;
#else
            return 4096u;
#endif
        }

        /// <summary>按系统页大小向上取整（带溢出保护）。</summary>
        /// <param name="bytes">字节数。</param>
        /// <returns>取整后的字节数；溢出或页大小无效时返回 0。</returns>
        [[nodiscard]] static SizeType RoundToPage(SizeType bytes) noexcept
        {
            const SizeType page = static_cast<SizeType>(PageSize());
            if (page == 0 || bytes == 0 || bytes > static_cast<SizeType>(-1) - (page - 1))
            {
                return 0;
            }
            return (bytes + page - 1) / page * page;
        }

        /// <summary>分配一块可读写、尚不可执行的内存。</summary>
        /// <param name="bytes">请求字节数（按页向上取整）。</param>
        /// <returns>内存起始地址；失败或平台不支持时返回 nullptr。</returns>
        [[nodiscard]] static void* Allocate(SizeType bytes) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            const SizeType rounded = RoundToPage(bytes);
            if (rounded == 0)
            {
                return nullptr;
            }
            return ::VirtualAlloc(nullptr, rounded, 0x1000u | 0x2000u, 0x04u);
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            const SizeType rounded = RoundToPage(bytes);
            if (rounded == 0)
            {
                return nullptr;
            }
            void* memory = ::mmap(nullptr, rounded, PROT_READ | PROT_WRITE,
                                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            return memory == MAP_FAILED ? nullptr : memory;
#else
            (void)bytes;
            return nullptr;
#endif
        }

        /// <summary>释放由 Allocate 返回的内存。</summary>
        /// <param name="address">起始地址。</param>
        /// <param name="bytes">申请时的页对齐字节数（POSIX 的 munmap 需要）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool Free(void* address, SizeType bytes) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            (void)bytes;
            if (address == nullptr)
            {
                return false;
            }
            return ::VirtualFree(address, 0, 0x8000u) != 0;
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            const SizeType rounded = RoundToPage(bytes);
            if (address == nullptr || rounded == 0)
            {
                return false;
            }
            return ::munmap(address, rounded) == 0;
#else
            (void)address;
            (void)bytes;
            return false;
#endif
        }

        /// <summary>把一段内存切到可执行只读（W^X 的 X 侧），并刷新指令缓存。</summary>
        /// <param name="address">起始地址。</param>
        /// <param name="bytes">字节数（按页处理）。</param>
        /// <returns>保护切换与指令缓存刷新均成功时为 true。</returns>
        [[nodiscard]] static bool MakeExecutable(void* address, SizeType bytes) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (address == nullptr || bytes == 0)
            {
                return false;
            }
            unsigned long oldProtect = 0;
            if (::VirtualProtect(address, bytes, 0x20u, &oldProtect) == 0)
            {
                return false;
            }
            return ::FlushInstructionCache(::GetCurrentProcess(), address, bytes) != 0;
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            if (address == nullptr || bytes == 0)
            {
                return false;
            }
            if (::mprotect(address, RoundToPage(bytes), PROT_READ | PROT_EXEC) != 0)
            {
                return false;
            }
            FlushInstructionCache(address, bytes);
            return true;
#else
            (void)address;
            (void)bytes;
            return false;
#endif
        }

        /// <summary>把一段内存切回可读写（W^X 的 W 侧）。</summary>
        /// <param name="address">起始地址。</param>
        /// <param name="bytes">字节数（按页处理）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool MakeWritable(void* address, SizeType bytes) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (address == nullptr || bytes == 0)
            {
                return false;
            }
            unsigned long oldProtect = 0;
            return ::VirtualProtect(address, bytes, 0x04u, &oldProtect) != 0;
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            if (address == nullptr || bytes == 0)
            {
                return false;
            }
            return ::mprotect(address, RoundToPage(bytes), PROT_READ | PROT_WRITE) == 0;
#else
            (void)address;
            (void)bytes;
            return false;
#endif
        }

        /// <summary>刷新指定地址范围的指令缓存。</summary>
        /// <param name="address">代码起始地址。</param>
        /// <param name="bytes">字节数。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool FlushInstructionCache(const void* address, SizeType bytes) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (address == nullptr)
            {
                return false;
            }
            return ::FlushInstructionCache(::GetCurrentProcess(), address, bytes) != 0;
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            if (address == nullptr)
            {
                return false;
            }
    #if defined(__clang__) || defined(__GNUC__)
            const char* begin = static_cast<const char*>(address);
            __builtin___clear_cache(const_cast<char*>(begin),
                                    const_cast<char*>(begin) + bytes);
            return true;
    #else
            (void)bytes;
            return true;
    #endif
#else
            (void)address;
            (void)bytes;
            return false;
#endif
        }
    };

    /// <summary>
    /// 一块可执行内存的 RAII 持有者：写入代码、切换 W^X、刷新指令缓存。
    /// </summary>
    /// <remarks>
    /// 构造后处于可读写状态，用 Write() 写入机器码，MakeExecutable() 切到
    /// 可执行只读；需要改写时 MakeWritable()，改完再 MakeExecutable()。
    /// 不可拷贝、可移动，析构自动释放。
    /// </remarks>
    class ExecutableBuffer final
    {
    public:
        /// <summary>构造空对象。</summary>
        ExecutableBuffer() noexcept = default;

        /// <summary>按字节数分配一块可读写内存（失败时对象无效）。</summary>
        /// <param name="bytes">请求字节数。</param>
        explicit ExecutableBuffer(SizeType bytes) noexcept
        {
            (void)Allocate(bytes);
        }

        /// <summary>禁止拷贝构造。</summary>
        ExecutableBuffer(const ExecutableBuffer&) = delete;

        /// <summary>禁止拷贝赋值。</summary>
        ExecutableBuffer& operator=(const ExecutableBuffer&) = delete;

        /// <summary>移动构造：接管内存，源对象变为空。</summary>
        /// <param name="other">源对象。</param>
        ExecutableBuffer(ExecutableBuffer&& other) noexcept
            : data_(other.data_), capacity_(other.capacity_), executable_(other.executable_)
        {
            other.data_ = nullptr;
            other.capacity_ = 0;
            other.executable_ = false;
        }

        /// <summary>移动赋值：释放自身后接管内存。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        ExecutableBuffer& operator=(ExecutableBuffer&& other) noexcept
        {
            if (this != &other)
            {
                Free();
                data_ = other.data_;
                capacity_ = other.capacity_;
                executable_ = other.executable_;
                other.data_ = nullptr;
                other.capacity_ = 0;
                other.executable_ = false;
            }
            return *this;
        }

        /// <summary>析构：释放内存。</summary>
        ~ExecutableBuffer()
        {
            Free();
        }

        /// <summary>重新分配一块可读写内存，原有内容被释放。</summary>
        /// <param name="bytes">请求字节数（按页向上取整）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool Allocate(SizeType bytes) noexcept
        {
            Free();
            const SizeType capacity = ExecutableMemory::RoundToPage(bytes);
            if (capacity == 0)
            {
                return false;
            }
            void* memory = ExecutableMemory::Allocate(capacity);
            if (memory == nullptr)
            {
                return false;
            }
            data_ = static_cast<Byte*>(memory);
            capacity_ = capacity;
            executable_ = false;
            return true;
        }

        /// <summary>释放内存并回到空对象状态。</summary>
        void Free() noexcept
        {
            if (data_ != nullptr)
            {
                (void)ExecutableMemory::Free(data_, capacity_);
            }
            data_ = nullptr;
            capacity_ = 0;
            executable_ = false;
        }

        /// <summary>是否持有内存。</summary>
        /// <returns>持有内存时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return data_ != nullptr;
        }

        /// <summary>当前是否处于可执行只读状态。</summary>
        /// <returns>可执行时为 true。</returns>
        [[nodiscard]] bool IsExecutable() const noexcept
        {
            return executable_;
        }

        /// <summary>可写数据指针（仅可读写状态下有效）；只读用途应改用只读重载。</summary>
        /// <returns>内存起始地址；无效时返回 nullptr。</returns>
        [[nodiscard]] Byte* Data() noexcept
        {
            return data_;
        }

        /// <summary>只读数据指针（可执行状态下也可读取）。</summary>
        /// <returns>内存起始地址；无效时返回 nullptr。</returns>
        [[nodiscard]] const Byte* Data() const noexcept
        {
            return data_;
        }

        /// <summary>已映射的字节数（页对齐容量）。</summary>
        /// <returns>字节数；无效时返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity_;
        }

        /// <summary>判断某个地址是否落在本缓冲区内。</summary>
        /// <param name="address">待判断地址。</param>
        /// <returns>落在内部时为 true。</returns>
        [[nodiscard]] bool Contains(const void* address) const noexcept
        {
            if (data_ == nullptr || address == nullptr)
            {
                return false;
            }
            const NativeUnsignedInteger begin =
                reinterpret_cast<NativeUnsignedInteger>(data_);
            const NativeUnsignedInteger value =
                reinterpret_cast<NativeUnsignedInteger>(address);
            return value >= begin && value - begin < static_cast<NativeUnsignedInteger>(capacity_);
        }

        /// <summary>在可读写状态下向指定偏移写入字节。</summary>
        /// <param name="offset">相对起始地址的偏移。</param>
        /// <param name="source">源数据。</param>
        /// <param name="bytes">字节数。</param>
        /// <returns>写入成功时为 true；越界、可执行状态或空指针返回 false。</returns>
        [[nodiscard]] bool Write(SizeType offset, const void* source, SizeType bytes) noexcept
        {
            if (data_ == nullptr || executable_ || offset > capacity_ ||
                bytes > capacity_ - offset)
            {
                return false;
            }
            if (bytes == 0)
            {
                return true;
            }
            if (source == nullptr)
            {
                return false;
            }
            std::memcpy(data_ + offset, source, bytes);
            return true;
        }

        /// <summary>切换到可执行只读状态并刷新指令缓存。</summary>
        /// <returns>成功时为 true（已经可执行时直接返回 true）。</returns>
        [[nodiscard]] bool MakeExecutable() noexcept
        {
            if (data_ == nullptr)
            {
                return false;
            }
            if (executable_)
            {
                return true;
            }
            if (!ExecutableMemory::MakeExecutable(data_, capacity_))
            {
                return false;
            }
            executable_ = true;
            return true;
        }

        /// <summary>切回可读写状态，以便改写代码。</summary>
        /// <returns>成功时为 true（已经可写时直接返回 true）。</returns>
        [[nodiscard]] bool MakeWritable() noexcept
        {
            if (data_ == nullptr)
            {
                return false;
            }
            if (!executable_)
            {
                return true;
            }
            if (!ExecutableMemory::MakeWritable(data_, capacity_))
            {
                return false;
            }
            executable_ = false;
            return true;
        }

        /// <summary>刷新本缓冲区覆盖地址的指令缓存。</summary>
        /// <returns>成功时为 true；空对象返回 false。</returns>
        [[nodiscard]] bool FlushInstructionCache() const noexcept
        {
            return data_ != nullptr &&
                   ExecutableMemory::FlushInstructionCache(data_, capacity_);
        }

    private:
        /// <summary>内存起始地址。</summary>
        Byte* data_ = nullptr;
        /// <summary>页对齐容量（字节）。</summary>
        SizeType capacity_ = 0;
        /// <summary>当前是否处于可执行状态。</summary>
        bool executable_ = false;
    };
}  // namespace ASL::OSLibrary
