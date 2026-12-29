#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Memory.h
//  虚拟内存：保留 / 提交 / 保护 / 查询 / 工作集
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. VirtualAlloc 家族是 Windows 上唯一能"先占地址空间、后按需提交"的接口，
//     malloc / new 拿不到这个能力。这里把它整理成两层：
//        VirtualMemory —— 静态门面，一对一映射 VirtualAlloc / VirtualFree /
//                         VirtualProtect / VirtualQuery
//        VirtualBuffer —— RAII 持有者，析构自动 MEM_RELEASE
//  2. 尺寸一律按系统粒度向上取整（保留按 64KB、提交按 4KB）：
//     VirtualAlloc 自己也会取整，但调用方往往拿"我要了 100 字节"去算偏移，
//     这里把真实尺寸记在对象里，避免差一页的越界。
//  3. 保护属性用强类型枚举 <c>PageProtection</c>，数值与 <c>PAGE_*</c> 一致，
//     所以需要和原生代码对接时直接强转即可。
//  4. 查询失败（地址不属于本进程）返回 false 而不是抛异常——
//     这是个探测接口，失败是正常结果。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

    #include <cstring>

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  页保护
    // ========================================================================

    /// <summary>页保护属性（数值与 <c>PAGE_*</c> 一致）。</summary>
    enum class PageProtection : UInt32
    {
        /// <summary>禁止任何访问。</summary>
        NoAccess = 0x01,
        /// <summary>只读。</summary>
        ReadOnly = 0x02,
        /// <summary>读写。</summary>
        ReadWrite = 0x04,
        /// <summary>写时复制。</summary>
        WriteCopy = 0x08,
        /// <summary>仅执行。</summary>
        Execute = 0x10,
        /// <summary>执行 + 读。</summary>
        ExecuteRead = 0x20,
        /// <summary>执行 + 读写。</summary>
        ExecuteReadWrite = 0x40,
        /// <summary>执行 + 写时复制。</summary>
        ExecuteWriteCopy = 0x80,
    };

    /// <summary>把保护属性转成稳定文本。</summary>
    /// <param name="protection">保护属性。</param>
    /// <returns>例如 <c>"ReadWrite"</c>。</returns>
    [[nodiscard]] inline const char* ToString(PageProtection protection) noexcept
    {
        switch (protection)
        {
            case PageProtection::NoAccess:         return "NoAccess";
            case PageProtection::ReadOnly:         return "ReadOnly";
            case PageProtection::ReadWrite:        return "ReadWrite";
            case PageProtection::WriteCopy:        return "WriteCopy";
            case PageProtection::Execute:          return "Execute";
            case PageProtection::ExecuteRead:      return "ExecuteRead";
            case PageProtection::ExecuteReadWrite: return "ExecuteReadWrite";
            case PageProtection::ExecuteWriteCopy: return "ExecuteWriteCopy";
            default:                                return "Unknown";
        }
    }

    // ========================================================================
    //  页状态
    // ========================================================================

    /// <summary>页状态（数值与 <c>MEM_*</c> 一致）。</summary>
    enum class PageState : UInt32
    {
        /// <summary>已提交（占用物理存储 / 页面文件）。</summary>
        Commit = 0x1000,
        /// <summary>已保留但未提交（只占地址空间）。</summary>
        Reserve = 0x2000,
        /// <summary>空闲。</summary>
        Free = 0x10000,
    };

    // ========================================================================
    //  区域信息
    // ========================================================================

    /// <summary>一段虚拟地址区域的描述（对应 <c>MEMORY_BASIC_INFORMATION</c>）。</summary>
    /// <remarks>
    /// 名字不能叫 <c>MemoryRegionInfo</c>：Windows SDK 从 Win10 起在**全局命名空间**
    /// 定义了同名类型（配合 <c>QueryVirtualMemoryInformation</c>），
    /// 用户一旦 <c>using namespace ASL::OSLibrary::Windows;</c> 就会歧义。
    /// </remarks>
    struct VirtualRegionInfo
    {
        /// <summary>区域起始地址（页对齐）。</summary>
        UInt64 BaseAddress = 0;
        /// <summary>所属分配块的起始地址（<c>VirtualAlloc</c> 返回的地址）。</summary>
        UInt64 AllocationBase = 0;
        /// <summary>分配时的保护属性。</summary>
        PageProtection AllocationProtect = PageProtection::NoAccess;
        /// <summary>区域大小（字节）。</summary>
        UInt64 RegionSize = 0;
        /// <summary>当前状态。</summary>
        PageState State = PageState::Free;
        /// <summary>当前保护属性。</summary>
        PageProtection Protection = PageProtection::NoAccess;
        /// <summary>区域类型（<c>MEM_IMAGE</c> / <c>MEM_MAPPED</c> / <c>MEM_PRIVATE</c>）。</summary>
        UInt32 Type = 0;
    };

    // ========================================================================
    //  VirtualMemory
    // ========================================================================

    /// <summary>虚拟内存静态门面。</summary>
    class VirtualMemory final
    {
    public:
        /// <summary>系统页大小（字节），通常是 4096。</summary>
        /// <returns>页大小。</returns>
        [[nodiscard]] static UInt32 PageSize() noexcept
        {
            SYSTEM_INFO info{};
            ::GetSystemInfo(&info);
            return static_cast<UInt32>(info.dwPageSize);
        }

        /// <summary>地址空间分配粒度（字节），通常是 64KB。</summary>
        /// <returns>分配粒度。</returns>
        [[nodiscard]] static UInt32 AllocationGranularity() noexcept
        {
            SYSTEM_INFO info{};
            ::GetSystemInfo(&info);
            return static_cast<UInt32>(info.dwAllocationGranularity);
        }

        /// <summary>按分配粒度向上取整。</summary>
        /// <param name="bytes">字节数。</param>
        /// <returns>取整后的字节数。</returns>
        [[nodiscard]] static SizeType RoundToGranularity(SizeType bytes) noexcept
        {
            const SizeType granularity = AllocationGranularity();
            if (granularity == 0)
            {
                return bytes;
            }
            return (bytes + granularity - 1) / granularity * granularity;
        }

        /// <summary>按页大小向上取整。</summary>
        /// <param name="bytes">字节数。</param>
        /// <returns>取整后的字节数。</returns>
        [[nodiscard]] static SizeType RoundToPage(SizeType bytes) noexcept
        {
            const SizeType page = PageSize();
            if (page == 0)
            {
                return bytes;
            }
            return (bytes + page - 1) / page * page;
        }

        /// <summary>保留并提交一块内存（<c>VirtualAlloc(MEM_RESERVE|MEM_COMMIT)</c>）。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="protection">保护属性。</param>
        /// <returns>起始地址；失败时返回 nullptr。</returns>
        [[nodiscard]] static void* Allocate(SizeType bytes,
                                            PageProtection protection = PageProtection::ReadWrite) noexcept
        {
            if (bytes == 0)
            {
                return nullptr;
            }
            return ::VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT,
                                  static_cast<DWORD>(protection));
        }

        /// <summary>只保留地址空间，不提交（<c>VirtualAlloc(MEM_RESERVE)</c>）。</summary>
        /// <param name="bytes">字节数。</param>
        /// <returns>起始地址；失败时返回 nullptr。</returns>
        [[nodiscard]] static void* Reserve(SizeType bytes) noexcept
        {
            if (bytes == 0)
            {
                return nullptr;
            }
            return ::VirtualAlloc(nullptr, RoundToGranularity(bytes), MEM_RESERVE,
                                  PAGE_NOACCESS);
        }

        /// <summary>提交已保留的地址空间。</summary>
        /// <param name="address">起始地址（必须落在已保留区域内）。</param>
        /// <param name="bytes">字节数。</param>
        /// <param name="protection">保护属性。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool Commit(void* address, SizeType bytes,
                                         PageProtection protection = PageProtection::ReadWrite) noexcept
        {
            if (address == nullptr || bytes == 0)
            {
                return false;
            }
            return ::VirtualAlloc(address, RoundToPage(bytes), MEM_COMMIT,
                                  static_cast<DWORD>(protection)) != nullptr;
        }

        /// <summary>撤销提交（保留地址空间，释放物理存储）。</summary>
        /// <param name="address">起始地址。</param>
        /// <param name="bytes">字节数；0 表示整块。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool Decommit(void* address, SizeType bytes = 0) noexcept
        {
            if (address == nullptr)
            {
                return false;
            }
            return ::VirtualFree(address, bytes, MEM_DECOMMIT) != 0;
        }

        /// <summary>释放整块（保留 + 提交一起归还）。</summary>
        /// <param name="address"><c>VirtualAlloc</c> 返回的地址。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>按 Win32 的规则，释放时 <c>dwSize</c> 必须是 0。</remarks>
        [[nodiscard]] static bool Release(void* address) noexcept
        {
            if (address == nullptr)
            {
                return false;
            }
            return ::VirtualFree(address, 0, MEM_RELEASE) != 0;
        }

        /// <summary>修改保护属性。</summary>
        /// <param name="address">起始地址。</param>
        /// <param name="bytes">字节数。</param>
        /// <param name="protection">新属性。</param>
        /// <param name="previous">可选输出：旧属性。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool Protect(void* address, SizeType bytes, PageProtection protection,
                                          PageProtection* previous = nullptr) noexcept
        {
            if (address == nullptr || bytes == 0)
            {
                return false;
            }
            DWORD oldProtect = 0;
            if (::VirtualProtect(address, bytes, static_cast<DWORD>(protection), &oldProtect) == 0)
            {
                return false;
            }
            if (previous != nullptr)
            {
                *previous = static_cast<PageProtection>(oldProtect);
            }
            return true;
        }

        /// <summary>刷新一段代码地址的指令缓存（<c>FlushInstructionCache</c>）。</summary>
        /// <param name="address">代码起始地址。</param>
        /// <param name="bytes">字节数。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// x86-64 的指令缓存与数据缓存硬件保持一致，但 Windows 仍要求 JIT
        /// 在写入代码或切换可执行保护之后调用本接口；ARM64 上它是必须的。
        /// </remarks>
        [[nodiscard]] static bool FlushInstructionCache(const void* address, SizeType bytes) noexcept
        {
            if (address == nullptr)
            {
                return false;
            }
            return ::FlushInstructionCache(::GetCurrentProcess(), address, bytes) != 0;
        }

        /// <summary>查询地址所在区域。</summary>
        /// <param name="address">任意地址。</param>
        /// <param name="info">输出结构。</param>
        /// <returns>地址属于本进程时为 true。</returns>
        [[nodiscard]] static bool Query(const void* address, VirtualRegionInfo& info) noexcept
        {
            info = VirtualRegionInfo{};
            if (address == nullptr)
            {
                return false;
            }
            MEMORY_BASIC_INFORMATION native{};
            if (::VirtualQuery(address, &native, sizeof(native)) == 0)
            {
                return false;
            }
            /// UIntPtr 现为 void*：地址数值必须先经 NativeUnsignedInteger 中转。
            info.BaseAddress = static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(native.BaseAddress));
            info.AllocationBase = static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(native.AllocationBase));
            info.AllocationProtect = static_cast<PageProtection>(native.AllocationProtect);
            info.RegionSize = static_cast<UInt64>(native.RegionSize);
            info.State = static_cast<PageState>(native.State);
            info.Protection = static_cast<PageProtection>(native.Protect);
            info.Type = static_cast<UInt32>(native.Type);
            return true;
        }

        /// <summary>当前进程的工作集大小（字节）。</summary>
        /// <returns>工作集字节数；查询失败时返回 0。</returns>
        [[nodiscard]] static UInt64 WorkingSetBytes() noexcept
        {
            PROCESS_MEMORY_COUNTERS_EX counters{};
            if (::GetProcessMemoryInfo(::GetCurrentProcess(),
                                       reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                                       static_cast<DWORD>(sizeof(counters))) == 0)
            {
                return 0;
            }
            return static_cast<UInt64>(counters.WorkingSetSize);
        }

        /// <summary>当前进程的私有提交大小（字节）。</summary>
        /// <returns>字节数；查询失败时返回 0。</returns>
        [[nodiscard]] static UInt64 PrivateBytes() noexcept
        {
            PROCESS_MEMORY_COUNTERS_EX counters{};
            if (::GetProcessMemoryInfo(::GetCurrentProcess(),
                                       reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                                       static_cast<DWORD>(sizeof(counters))) == 0)
            {
                return 0;
            }
            return static_cast<UInt64>(counters.PrivateUsage);
        }

        /// <summary>把工作集尽量换出（<c>SetProcessWorkingSetSize(-1, -1)</c>）。</summary>
        /// <returns>成功时为 true。</returns>
        /// <remarks>主要用于"空闲后释放物理内存"的场景，之后访问会再缺页换入。</remarks>
        [[nodiscard]] static bool TrimWorkingSet() noexcept
        {
            const SIZE_T empty = static_cast<SIZE_T>(-1);
            return ::SetProcessWorkingSetSize(::GetCurrentProcess(), empty, empty) != 0;
        }

        /// <summary>当前可用的用户态虚拟地址空间（字节）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] static UInt64 AvailableVirtualBytes() noexcept
        {
            MEMORYSTATUSEX status{};
            status.dwLength = static_cast<DWORD>(sizeof(status));
            if (::GlobalMemoryStatusEx(&status) == 0)
            {
                return 0;
            }
            return static_cast<UInt64>(status.ullAvailVirtual);
        }
    };

    // ========================================================================
    //  VirtualBuffer
    // ========================================================================

    /// <summary>
    /// 一块虚拟内存的 RAII 持有者。
    /// </summary>
    /// <remarks>
    /// 默认「保留 + 提交」一次性完成；需要按需提交时用
    /// <c>Reserve(预留量, 首段提交量)</c>，之后调用 <c>CommitMore</c>。
    /// 析构自动 <c>MEM_RELEASE</c>，不可拷贝、可移动。
    /// </remarks>
    class VirtualBuffer final
    {
    public:
        /// <summary>构造空对象。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        VirtualBuffer() = default;

        /// <summary>分配一块可读写的内存。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="protection">保护属性。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit VirtualBuffer(SizeType bytes,
                               PageProtection protection = PageProtection::ReadWrite) noexcept
        {
            if (bytes == 0)
            {
                return;
            }
            void* memory = VirtualMemory::Allocate(bytes, protection);
            if (memory == nullptr)
            {
                return;
            }
            data_ = memory;
            size_ = VirtualMemory::RoundToGranularity(bytes);
            committed_ = VirtualMemory::RoundToPage(bytes);
            protection_ = protection;
        }

        /// <summary>构造 <c>VirtualBuffer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const VirtualBuffer&amp;</c>。</param>
        VirtualBuffer(const VirtualBuffer&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        VirtualBuffer& operator=(const VirtualBuffer&) = delete;

        /// <summary>移动构造：接管所有权。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        VirtualBuffer(VirtualBuffer&& other) noexcept
            : data_(other.data_)
            , size_(other.size_)
            , committed_(other.committed_)
            , protection_(other.protection_)
        {
            other.data_ = nullptr;
            other.size_ = 0;
            other.committed_ = 0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        VirtualBuffer& operator=(VirtualBuffer&& other) noexcept
        {
            if (this != &other)
            {
                Free();
                data_ = other.data_;
                size_ = other.size_;
                committed_ = other.committed_;
                protection_ = other.protection_;
                other.data_ = nullptr;
                other.size_ = 0;
                other.committed_ = 0;
            }
            return *this;
        }

        /// <summary>析构时释放整块内存。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~VirtualBuffer()
        {
            Free();
        }

        /// <summary>保留地址空间，并只提交首段。</summary>
        /// <param name="reserveBytes">要保留的总字节数（按 64KB 取整）。</param>
        /// <param name="commitBytes">首段提交字节数（按 4KB 取整，可为 0）。</param>
        /// <param name="protection">保护属性。</param>
        /// <returns>保留成功时返回对象；失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static VirtualBuffer Reserve(SizeType reserveBytes, SizeType commitBytes = 0,
                                                   PageProtection protection = PageProtection::ReadWrite) noexcept
        {
            VirtualBuffer result;
            if (reserveBytes == 0)
            {
                return result;
            }
            void* memory = VirtualMemory::Reserve(reserveBytes);
            if (memory == nullptr)
            {
                return result;
            }
            result.data_ = memory;
            result.size_ = VirtualMemory::RoundToGranularity(reserveBytes);
            result.protection_ = protection;
            if (commitBytes > 0)
            {
                if (!result.CommitMore(commitBytes))
                {
                    (void)VirtualMemory::Release(memory);
                    result.data_ = nullptr;
                    result.size_ = 0;
                }
            }
            return result;
        }

        /// <summary>内存起始地址。</summary>
        /// <returns>地址；空对象返回 nullptr。</returns>
        [[nodiscard]] void* Data() const noexcept
        {
            return data_;
        }

        /// <summary>总保留大小（字节，已按分配粒度取整）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return size_;
        }

        /// <summary>已提交大小（字节）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType CommittedSize() const noexcept
        {
            return committed_;
        }

        /// <summary>当前保护属性。</summary>
        /// <returns>保护属性。</returns>
        [[nodiscard]] PageProtection Protection() const noexcept
        {
            return protection_;
        }

        /// <summary>是否持有内存。</summary>
        /// <returns>持有内存时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return data_ != nullptr;
        }

        /// <summary>在保留区内追加提交。</summary>
        /// <param name="bytes">追加的字节数（按页取整）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool CommitMore(SizeType bytes) noexcept
        {
            if (data_ == nullptr || bytes == 0)
            {
                return false;
            }
            const SizeType rounded = VirtualMemory::RoundToPage(bytes);
            if (committed_ + rounded > size_)
            {
                return false;
            }
            auto* target = static_cast<Byte*>(data_) + committed_;
            if (!VirtualMemory::Commit(target, rounded, protection_))
            {
                return false;
            }
            committed_ += rounded;
            return true;
        }

        /// <summary>撤销整块提交（保留地址空间）。</summary>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool DecommitAll() noexcept
        {
            if (data_ == nullptr || committed_ == 0)
            {
                return false;
            }
            if (!VirtualMemory::Decommit(data_, committed_))
            {
                return false;
            }
            committed_ = 0;
            return true;
        }

        /// <summary>修改保护属性（整块）。</summary>
        /// <param name="protection">新属性。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool Protect(PageProtection protection) noexcept
        {
            if (data_ == nullptr || committed_ == 0)
            {
                return false;
            }
            if (!VirtualMemory::Protect(data_, committed_, protection))
            {
                return false;
            }
            protection_ = protection;
            return true;
        }

        /// <summary>清零已提交部分。</summary>
        void Clear() noexcept
        {
            if (data_ != nullptr && committed_ != 0)
            {
                std::memset(data_, 0, committed_);
            }
        }

        /// <summary>释放整块内存。</summary>
        void Free() noexcept
        {
            if (data_ != nullptr)
            {
                (void)VirtualMemory::Release(data_);
            }
            data_ = nullptr;
            size_ = 0;
            committed_ = 0;
        }

        /// <summary>交出所有权（返回地址，自身变空）。</summary>
        /// <returns>内存地址。</returns>
        [[nodiscard]] void* Release() noexcept
        {
            void* memory = data_;
            data_ = nullptr;
            size_ = 0;
            committed_ = 0;
            return memory;
        }

    private:
        /// <summary>保存 <c>data_</c> 的状态；类型与取值范围见声明。</summary>
        void* data_ = nullptr;
        /// <summary>保存 <c>size_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType size_ = 0;
        /// <summary>保存 <c>committed_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType committed_ = 0;
        /// <summary>保存 <c>protection_</c> 的状态；类型与取值范围见声明。</summary>
        PageProtection protection_ = PageProtection::ReadWrite;
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
