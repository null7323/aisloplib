#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/ProcessMemory.h
//  进程内存：跨进程读写（ReadProcessMemory / WriteProcessMemory）、
//  地址空间枚举（VirtualQueryEx）、保护属性修改（VirtualProtectEx）、
//  远端分配 / 释放（VirtualAllocEx / VirtualFreeEx）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 与 Processes.h 一致：公开 API 不出现 Win32 类型，句柄走 NativeHandle，
//     权限失败一律返回 bool / 空结果（权限是常态性失败，不是异常场景）；
//  2. 地址空间枚举从低地址向上走 VirtualQueryEx，只记录 MEM_COMMIT 区域，
//     上限 65536 个区域防御异常进程；
//  3. 保护属性用 MemoryProtection 枚举表达（NoAccess/ReadOnly/ReadWrite/
//     ExecuteRead/ExecuteReadWrite），不暴露 PAGE_* 原始值；
//  4. 典型用途：自身进程自检（测试）、调试器/注入器、游戏 modding、
//     崩溃转储分析。请仅用于你有权访问的进程。
//
//  用法
//  --------------------------------------------------------------------------
//      const UInt32 self = Processes::CurrentProcessId();
//      Collections::List<Byte> buffer;
//      if (ProcessMemory::TryRead(self, address, 64, buffer)) { ... }
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "Error.h"
#include "Handles.h"
#include "Processes.h"
#include "Internal/Api.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  枚举
    // ========================================================================

    /// <summary>内存页保护属性。</summary>
    enum class MemoryProtection : UInt8
    {
        /// <summary>PAGE_NOACCESS。</summary>
        NoAccess = 0,
        /// <summary>PAGE_READONLY。</summary>
        ReadOnly = 1,
        /// <summary>PAGE_READWRITE。</summary>
        ReadWrite = 2,
        /// <summary>PAGE_WRITECOPY。</summary>
        WriteCopy = 3,
        /// <summary>PAGE_EXECUTE。</summary>
        Execute = 4,
        /// <summary>PAGE_EXECUTE_READ。</summary>
        ExecuteRead = 5,
        /// <summary>PAGE_EXECUTE_READWRITE。</summary>
        ExecuteReadWrite = 6,
    };

    /// <summary>地址区域提交状态。</summary>
    enum class MemoryState : UInt8
    {
        /// <summary>未使用（MEM_FREE）。</summary>
        Free = 0,
        /// <summary>已保留未提交（MEM_RESERVE）。</summary>
        Reserved = 1,
        /// <summary>已提交可访问（MEM_COMMIT）。</summary>
        Committed = 2,
    };

    /// <summary>地址区域底层存储类型。</summary>
    enum class MemoryRegionType : UInt8
    {
        /// <summary>未定义（空闲区域）。</summary>
        Unknown = 0,
        /// <summary>私有页（堆 / 栈等）。</summary>
        Private = 1,
        /// <summary>映射文件（MEM_MAPPED）。</summary>
        Mapped = 2,
        /// <summary>映像（EXE / DLL，MEM_IMAGE）。</summary>
        Image = 3,
    };

    /// <summary>进程地址空间的一个区域（VirtualQueryEx 结果）。</summary>
    struct MemoryRegionInfo
    {
        /// <summary>区域起始地址。</summary>
        UInt64 BaseAddress = 0;
        /// <summary>区域大小（字节）。</summary>
        UInt64 Size = 0;
        /// <summary>提交状态。</summary>
        MemoryState State = MemoryState::Free;
        /// <summary>保护属性（Free 区域无意义）。</summary>
        MemoryProtection Protection = MemoryProtection::NoAccess;
        /// <summary>底层存储类型。</summary>
        MemoryRegionType Type = MemoryRegionType::Unknown;
    };

    namespace Implementation
    {
        /// <summary>MemoryProtection → PAGE_*。</summary>
        /// <param name="protection">枚举。</param>
        /// <returns>Win32 保护常量。</returns>
        [[nodiscard]] inline UInt32 ToNativeProtection(MemoryProtection protection) noexcept
        {
            switch (protection)
            {
                case MemoryProtection::NoAccess:         return 0x01u;  // PAGE_NOACCESS
                case MemoryProtection::ReadOnly:         return 0x02u;  // PAGE_READONLY
                case MemoryProtection::ReadWrite:        return 0x04u;  // PAGE_READWRITE
                case MemoryProtection::WriteCopy:        return 0x08u;  // PAGE_WRITECOPY
                case MemoryProtection::Execute:          return 0x10u;  // PAGE_EXECUTE
                case MemoryProtection::ExecuteRead:      return 0x20u;  // PAGE_EXECUTE_READ
                case MemoryProtection::ExecuteReadWrite: return 0x40u;  // PAGE_EXECUTE_READWRITE
                default:                                 return 0x04u;
            }
        }

        /// <summary>PAGE_* → MemoryProtection（忽略修饰位）。</summary>
        /// <param name="native">Win32 保护常量。</param>
        /// <returns>枚举。</returns>
        [[nodiscard]] inline MemoryProtection FromNativeProtection(UInt32 native) noexcept
        {
            const UInt32 base = native & 0xFFu;
            switch (base)
            {
                case 0x02u: return MemoryProtection::ReadOnly;
                case 0x04u: return MemoryProtection::ReadWrite;
                case 0x08u: return MemoryProtection::WriteCopy;
                case 0x10u: return MemoryProtection::Execute;
                case 0x20u: return MemoryProtection::ExecuteRead;
                case 0x40u: return MemoryProtection::ExecuteReadWrite;
                default:    return MemoryProtection::NoAccess;
            }
        }

        /// <summary>MemoryProtection → 可读性描述（调试用）。</summary>
        /// <param name="protection">枚举。</param>
        /// <returns>如 "RW"、"RX"。</returns>
        [[nodiscard]] inline String ProtectionName(MemoryProtection protection)
        {
            switch (protection)
            {
                case MemoryProtection::NoAccess:         return String("NA");
                case MemoryProtection::ReadOnly:         return String("R");
                case MemoryProtection::ReadWrite:        return String("RW");
                case MemoryProtection::WriteCopy:        return String("WC");
                case MemoryProtection::Execute:          return String("X");
                case MemoryProtection::ExecuteRead:      return String("RX");
                case MemoryProtection::ExecuteReadWrite: return String("RWX");
                default:                                 return String("?");
            }
        }
    }  // namespace Implementation

    /// <summary>进程内存操作门面。</summary>
    class ProcessMemory final
    {
    private:
        /// <summary>按内存访问权限打开目标进程。</summary>
        /// <param name="processId">进程 ID。</param>
        /// <param name="access">PROCESS_VM_* 权限组合。</param>
        /// <returns>RAII 句柄；失败时无效。</returns>
        [[nodiscard]] static UniqueHandle OpenForMemory(UInt32 processId, UInt32 access) noexcept
        {
            return UniqueHandle(reinterpret_cast<NativeHandle>(
                ::OpenProcess(static_cast<DWORD>(access), false,
                              static_cast<DWORD>(processId))));
        }

    public:
        /// <summary>构造 <c>ProcessMemory</c>：按参数初始化实例。</summary>
        ProcessMemory() = delete;

        /// <summary>读取目标进程的一段内存（ReadProcessMemory）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="size">读取字节数。</param>
        /// <param name="buffer">输出缓冲（成功时长度 = size）。</param>
        /// <returns>是否完全读取成功。</returns>
        [[nodiscard]] static bool TryRead(UInt32 processId, UInt64 address, SizeType size,
                                          Collections::List<Byte>& buffer)
        {
            if (size == 0)
            {
                buffer.Clear();
                return true;
            }
            UniqueHandle process = OpenForMemory(
                processId, 0x0008u /* PROCESS_VM_OPERATION */ |
                           0x0010u /* PROCESS_VM_READ */);
            if (!process.IsValid())
            {
                return false;
            }
            return TryRead(process, address, size, buffer);
        }

        /// <summary>用已有进程句柄读取一段内存（避免反复 OpenProcess）。</summary>
        /// <param name="process">进程句柄（需具备 PROCESS_VM_READ 权限）。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="size">读取字节数。</param>
        /// <param name="buffer">输出缓冲（成功时长度 = size）。</param>
        /// <returns>是否完全读取成功。</returns>
        [[nodiscard]] static bool TryRead(const UniqueHandle& process, UInt64 address,
                                          SizeType size, Collections::List<Byte>& buffer)
        {
            if (!process.IsValid())
            {
                return false;
            }
            if (size == 0)
            {
                buffer.Clear();
                return true;
            }
            buffer.Resize(size);
            SIZE_T transferred = 0;
            /// UInt64 地址先经 NativeUnsignedInteger 转成数值，再 reinterpret 成 LPCVOID。
            const BOOL ok = ::ReadProcessMemory(
                static_cast<HANDLE>(process.Get()), reinterpret_cast<LPCVOID>(
                    static_cast<NativeUnsignedInteger>(address)),
                buffer.Data(), static_cast<SIZE_T>(size), &transferred);
            if (ok == 0 || transferred != static_cast<SIZE_T>(size))
            {
                buffer.Clear();
                return false;
            }
            return true;
        }

        /// <summary>读取目标进程内存；失败抛异常（需要"必须成功"的场景）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="size">字节数。</param>
        /// <returns>读到的字节。</returns>
        [[nodiscard]] static Collections::List<Byte> Read(UInt32 processId, UInt64 address,
                                                          SizeType size)
        {
            Collections::List<Byte> buffer;
            if (!TryRead(processId, address, size, buffer))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "ProcessMemory::Read failed (OpenProcess / ReadProcessMemory).");
            }
            return buffer;
        }

        /// <summary>写入目标进程的一段内存（WriteProcessMemory）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="data">源数据。</param>
        /// <param name="size">写入字节数。</param>
        /// <returns>是否完全写入成功。</returns>
        [[nodiscard]] static bool TryWrite(UInt32 processId, UInt64 address, const void* data,
                                           SizeType size)
        {
            if (data == nullptr || size == 0)
            {
                return false;
            }
            UniqueHandle process = OpenForMemory(
                processId,
                0x0008u /* PROCESS_VM_OPERATION */ |
                0x0010u /* PROCESS_VM_READ */ |
                0x0020u /* PROCESS_VM_WRITE */);
            if (!process.IsValid())
            {
                return false;
            }
            return TryWrite(process, address, data, size);
        }

        /// <summary>用已有进程句柄写入一段内存（避免反复 OpenProcess）。</summary>
        /// <param name="process">进程句柄（需具备 PROCESS_VM_WRITE 权限）。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="data">源数据。</param>
        /// <param name="size">写入字节数。</param>
        /// <returns>是否完全写入成功。</returns>
        [[nodiscard]] static bool TryWrite(const UniqueHandle& process, UInt64 address,
                                           const void* data, SizeType size)
        {
            if (data == nullptr || size == 0 || !process.IsValid())
            {
                return false;
            }
            SIZE_T transferred = 0;
            /// UInt64 地址先经 NativeUnsignedInteger 转成数值，再 reinterpret 成 LPVOID。
            const BOOL ok = ::WriteProcessMemory(
                static_cast<HANDLE>(process.Get()), reinterpret_cast<LPVOID>(
                    static_cast<NativeUnsignedInteger>(address)),
                data, static_cast<SIZE_T>(size), &transferred);
            return ok != 0 && transferred == static_cast<SIZE_T>(size);
        }

        /// <summary>
        /// 枚举目标进程的已提交区域（VirtualQueryEx 自低地址向上扫描）。
        /// </summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="committedOnly">true = 只返回 MEM_COMMIT 区域。</param>
        /// <param name="maxRegions">区域数量上限（防异常进程）。</param>
        /// <returns>区域列表；打开失败返回空列表。</returns>
        [[nodiscard]] static Collections::List<MemoryRegionInfo> QueryRegions(
            UInt32 processId, bool committedOnly = true, SizeType maxRegions = 65536)
        {
            UniqueHandle process = OpenForMemory(
                processId, 0x0010u /* PROCESS_VM_READ */ |
                           0x0400u /* PROCESS_QUERY_INFORMATION */);
            if (!process.IsValid())
            {
                return Collections::List<MemoryRegionInfo>();
            }
            return QueryRegions(process, committedOnly, maxRegions);
        }

        /// <summary>用已有进程句柄枚举已提交区域（避免反复 OpenProcess）。</summary>
        /// <param name="process">进程句柄（需具备 PROCESS_VM_READ 权限）。</param>
        /// <param name="committedOnly">true = 只返回 MEM_COMMIT 区域。</param>
        /// <param name="maxRegions">区域数量上限（防异常进程）。</param>
        /// <returns>区域列表；句柄无效返回空列表。</returns>
        [[nodiscard]] static Collections::List<MemoryRegionInfo> QueryRegions(
            const UniqueHandle& process, bool committedOnly = true,
            SizeType maxRegions = 65536)
        {
            Collections::List<MemoryRegionInfo> result;
            if (!process.IsValid())
            {
                return result;
            }
            UInt64 address = 0;
            const UInt64 userSpaceLimit = 0x00007FFFFFFEFFFFull;   // x64 用户区上限
            while (address < userSpaceLimit && result.Count() < maxRegions)
            {
                MEMORY_BASIC_INFORMATION info{};
                /// UInt64 地址先经 NativeUnsignedInteger 转成数值，再 reinterpret 成 LPCVOID。
                const SIZE_T size = ::VirtualQueryEx(
                    static_cast<HANDLE>(process.Get()),
                    reinterpret_cast<LPCVOID>(static_cast<NativeUnsignedInteger>(address)),
                    &info, sizeof(info));
                if (size == 0)
                {
                    break;
                }
                const bool committed =
                    (info.State & MEM_COMMIT) != 0 && (info.State & MEM_FREE) == 0;
                if (!committedOnly || committed)
                {
                    MemoryRegionInfo region;
                    /// BaseAddress 是 PVOID：先经 NativeUnsignedInteger 转成地址数值。
                    region.BaseAddress = static_cast<UInt64>(
                        reinterpret_cast<NativeUnsignedInteger>(info.BaseAddress));
                    region.Size = static_cast<UInt64>(info.RegionSize);
                    region.State = committed ? MemoryState::Committed
                                             : ((info.State & MEM_RESERVE) != 0
                                                    ? MemoryState::Reserved
                                                    : MemoryState::Free);
                    region.Protection =
                        Implementation::FromNativeProtection(static_cast<UInt32>(info.Protect));
                    if ((info.Type & MEM_IMAGE) != 0)
                    {
                        region.Type = MemoryRegionType::Image;
                    }
                    else if ((info.Type & MEM_MAPPED) != 0)
                    {
                        region.Type = MemoryRegionType::Mapped;
                    }
                    else if (committed)
                    {
                        region.Type = MemoryRegionType::Private;
                    }
                    result.Add(region);
                }
                // 推进到下一区域；RegionSize==0 时防御性前进一页防死循环
                const UInt64 regionSize = static_cast<UInt64>(info.RegionSize);
                if (regionSize == 0)
                {
                    address += 0x1000u;
                }
                else
                {
                    address = static_cast<UInt64>(
                        reinterpret_cast<NativeUnsignedInteger>(info.BaseAddress)) + regionSize;
                }
            }
            return result;
        }

        /// <summary>修改一段内存的保护属性（VirtualProtectEx）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">页对齐的地址。</param>
        /// <param name="size">字节数（按页取整）。</param>
        /// <param name="newProtection">新保护属性。</param>
        /// <param name="oldProtection">输出：原保护属性。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryChangeProtect(UInt32 processId, UInt64 address,
                                                   SizeType size, MemoryProtection newProtection,
                                                   MemoryProtection& oldProtection)
        {
            if (size == 0)
            {
                return false;
            }
            UniqueHandle process = OpenForMemory(
                processId, 0x0008u /* PROCESS_VM_OPERATION */);
            if (!process.IsValid())
            {
                return false;
            }
            return TryChangeProtect(process, address, size, newProtection, &oldProtection);
        }

        /// <summary>用已有进程句柄修改一段内存的保护属性。</summary>
        /// <param name="process">进程句柄（需具备 PROCESS_VM_OPERATION 权限）。</param>
        /// <param name="address">页对齐的地址。</param>
        /// <param name="size">字节数（按页取整）。</param>
        /// <param name="protection">新保护属性。</param>
        /// <param name="oldProtection">可选输出：原保护属性（可为 nullptr）。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryChangeProtect(const UniqueHandle& process, UInt64 address,
                                                   SizeType size, MemoryProtection protection,
                                                   MemoryProtection* oldProtection = nullptr)
        {
            if (size == 0 || !process.IsValid())
            {
                return false;
            }
            DWORD previous = 0;
            /// UInt64 地址先经 NativeUnsignedInteger 转成数值，再 reinterpret 成 LPVOID。
            const BOOL ok = ::VirtualProtectEx(
                static_cast<HANDLE>(process.Get()), reinterpret_cast<LPVOID>(
                    static_cast<NativeUnsignedInteger>(address)),
                static_cast<SIZE_T>(size),
                static_cast<DWORD>(Implementation::ToNativeProtection(protection)),
                &previous);
            if (ok == 0)
            {
                return false;
            }
            if (oldProtection != nullptr)
            {
                *oldProtection =
                    Implementation::FromNativeProtection(static_cast<UInt32>(previous));
            }
            return true;
        }

        /// <summary>在目标进程里分配一块内存（VirtualAllocEx，MEM_RESERVE|COMMIT）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="size">字节数（系统按页取整）。</param>
        /// <param name="protection">保护属性。</param>
        /// <param name="address">输出：分配基址。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryAllocate(UInt32 processId, SizeType size,
                                              MemoryProtection protection, UInt64& address)
        {
            if (size == 0)
            {
                return false;
            }
            UniqueHandle process = OpenForMemory(
                processId, 0x0008u /* PROCESS_VM_OPERATION */);
            if (!process.IsValid())
            {
                return false;
            }
            return TryAllocate(process, size, protection, address);
        }

        /// <summary>用已有进程句柄分配一块内存（避免反复 OpenProcess）。</summary>
        /// <param name="process">进程句柄（需具备 PROCESS_VM_OPERATION 权限）。</param>
        /// <param name="size">字节数（系统按页取整）。</param>
        /// <param name="protection">保护属性。</param>
        /// <param name="address">输出：分配基址。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryAllocate(const UniqueHandle& process, SizeType size,
                                              MemoryProtection protection, UInt64& address)
        {
            if (size == 0 || !process.IsValid())
            {
                return false;
            }
            const LPVOID allocated = ::VirtualAllocEx(
                static_cast<HANDLE>(process.Get()), nullptr, static_cast<SIZE_T>(size),
                MEM_COMMIT | MEM_RESERVE,
                static_cast<DWORD>(Implementation::ToNativeProtection(protection)));
            if (allocated == nullptr)
            {
                return false;
            }
            /// allocated 是 LPVOID：先经 NativeUnsignedInteger 转成地址数值。
            address = static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(allocated));
            return true;
        }

        /// <summary>释放目标进程里由 TryAllocate 分配的内存（VirtualFreeEx）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">分配基址。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryFree(UInt32 processId, UInt64 address)
        {
            UniqueHandle process = OpenForMemory(processId, 0x0008u /* PROCESS_VM_OPERATION */);
            if (!process.IsValid())
            {
                return false;
            }
            return TryFree(process, address);
        }

        /// <summary>用已有进程句柄释放由 TryAllocate 分配的内存。</summary>
        /// <param name="process">进程句柄（需具备 PROCESS_VM_OPERATION 权限）。</param>
        /// <param name="address">分配基址。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryFree(const UniqueHandle& process, UInt64 address)
        {
            if (!process.IsValid())
            {
                return false;
            }
            /// UInt64 地址先经 NativeUnsignedInteger 转成数值，再 reinterpret 成 LPVOID。
            return ::VirtualFreeEx(static_cast<HANDLE>(process.Get()),
                                   reinterpret_cast<LPVOID>(static_cast<NativeUnsignedInteger>(address)),
                                   0, MEM_RELEASE) != 0;
        }

        /// <summary>读取当前进程的一段内存（等价 ReadProcessMemory(GetCurrentProcess)）。</summary>
        /// <param name="address">本进程内的地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="buffer">输出缓冲。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryReadCurrent(UInt64 address, SizeType size,
                                                 Collections::List<Byte>& buffer)
        {
            return TryRead(Processes::CurrentProcessId(), address, size, buffer);
        }

        /// <summary>写入当前进程的一段内存。</summary>
        /// <param name="address">本进程内的地址。</param>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryWriteCurrent(UInt64 address, const void* data,
                                                  SizeType size)
        {
            return TryWrite(Processes::CurrentProcessId(), address, data, size);
        }

        /// <summary>枚举当前进程的已提交区域。</summary>
        /// <param name="committedOnly">只返回已提交区域。</param>
        /// <returns>区域列表。</returns>
        [[nodiscard]] static Collections::List<MemoryRegionInfo> QueryCurrentRegions(
            bool committedOnly = true)
        {
            return QueryRegions(Processes::CurrentProcessId(), committedOnly);
        }

        // ====================================================================
        //  地址类型重载（IntPtr / UIntPtr，委托给 UInt64 版）
        // ====================================================================

        /// <summary>读取内存；地址用有符号指针宽度整数表示。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="size">读取字节数。</param>
        /// <param name="buffer">输出缓冲。</param>
        /// <returns>是否完全读取成功。</returns>
        [[nodiscard]] static bool TryRead(UInt32 processId, IntPtr address, SizeType size,
                                          Collections::List<Byte>& buffer)
        {
            /// IntPtr 现为 void*：取地址数值时先经 NativeInteger 中转。
            return TryRead(processId, static_cast<UInt64>(reinterpret_cast<NativeInteger>(address)),
                           size, buffer);
        }

        // 注：UIntPtr 现为 void*，与 UInt64 不再同型；数值地址由上面的 UInt64 版本承担。

        /// <summary>写入内存；地址用有符号指针宽度整数表示。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="data">源数据。</param>
        /// <param name="size">写入字节数。</param>
        /// <returns>是否完全写入成功。</returns>
        [[nodiscard]] static bool TryWrite(UInt32 processId, IntPtr address,
                                           const void* data, SizeType size)
        {
            /// IntPtr 现为 void*：取地址数值时先经 NativeInteger 中转。
            return TryWrite(processId, static_cast<UInt64>(reinterpret_cast<NativeInteger>(address)),
                            data, size);
        }

        // 同理，UIntPtr 已为 void*，数值地址的 TryWrite 由上面的 UInt64 版本承担。

        // ====================================================================
        //  Span 重载（Span 由 List.h 传递引入，Data()/Count() 直接可用）
        // ====================================================================

        /// <summary>读取内存到 Span 视图（先读入临时缓冲再按字节拷贝）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="destination">目标字节视图。</param>
        /// <returns>是否成功填满 destination。</returns>
        [[nodiscard]] static bool TryRead(UInt32 processId, UInt64 address,
                                          Collections::Span<Byte> destination)
        {
            Collections::List<Byte> buffer;
            if (!TryRead(processId, address, destination.Count(), buffer))
            {
                return false;
            }
            destination.CopyFrom(buffer.AsSpan());
            return true;
        }

        /// <summary>把 Span 视图写入内存。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="source">源字节视图。</param>
        /// <returns>是否完全写入成功。</returns>
        [[nodiscard]] static bool TryWrite(UInt32 processId, UInt64 address,
                                           Collections::Span<const Byte> source)
        {
            return TryWrite(processId, address, static_cast<const void*>(source.Data()),
                            source.Count());
        }

        // ====================================================================
        //  类型化读写（trivially copyable T；memcpy 规避未对齐 / 严格别名）
        // ====================================================================

        /// <summary>读取一个平凡可复制类型的值。</summary>
        /// <typeparam name="T">平凡可复制类型。</typeparam>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="value">输出值。</param>
        /// <returns>是否成功。</returns>
        template <typename T>
        [[nodiscard]] static bool TryRead(UInt32 processId, UInt64 address, T& value)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "ProcessMemory::TryRead<T> requires a trivially copyable T.");
            Collections::List<Byte> buffer;
            if (!TryRead(processId, address, sizeof(T), buffer))
            {
                return false;
            }
            std::memcpy(static_cast<void*>(&value),
                        static_cast<const void*>(buffer.Data()), sizeof(T));
            return true;
        }

        /// <summary>读取一个平凡可复制类型的值；失败抛异常。</summary>
        /// <typeparam name="T">平凡可复制类型。</typeparam>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <returns>读到的值。</returns>
        template <typename T>
        [[nodiscard]] static T Read(UInt32 processId, UInt64 address)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "ProcessMemory::Read<T> requires a trivially copyable T.");
            T value{};
            if (!TryRead(processId, address, value))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "ProcessMemory::Read<T> failed (OpenProcess / ReadProcessMemory).");
            }
            return value;
        }

        /// <summary>写入一个平凡可复制类型的值。</summary>
        /// <typeparam name="T">平凡可复制类型。</typeparam>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="value">源值。</param>
        /// <returns>是否成功。</returns>
        template <typename T>
        [[nodiscard]] static bool TryWrite(UInt32 processId, UInt64 address, const T& value)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "ProcessMemory::TryWrite<T> requires a trivially copyable T.");
            return TryWrite(processId, address, static_cast<const void*>(&value), sizeof(T));
        }

        /// <summary>读取当前进程里一个平凡可复制类型的值。</summary>
        /// <typeparam name="T">平凡可复制类型。</typeparam>
        /// <param name="address">本进程内的地址。</param>
        /// <param name="value">输出值。</param>
        /// <returns>是否成功。</returns>
        template <typename T>
        [[nodiscard]] static bool TryReadCurrent(UInt64 address, T& value)
        {
            return TryRead(Processes::CurrentProcessId(), address, value);
        }

        /// <summary>写入当前进程里一个平凡可复制类型的值。</summary>
        /// <typeparam name="T">平凡可复制类型。</typeparam>
        /// <param name="address">本进程内的地址。</param>
        /// <param name="value">源值。</param>
        /// <returns>是否成功。</returns>
        template <typename T>
        [[nodiscard]] static bool TryWriteCurrent(UInt64 address, const T& value)
        {
            return TryWrite(Processes::CurrentProcessId(), address, value);
        }

        // ====================================================================
        //  字符串读写（String 为 UTF-8；UTF-16 走 Internal::Widen / Narrow）
        // ====================================================================

        /// <summary>按字节长度读取 UTF-8 文本（不要求远端以 NUL 结尾）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="byteLength">读取字节数。</param>
        /// <param name="text">输出文本；失败时置空。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryReadUtf8(UInt32 processId, UInt64 address,
                                              SizeType byteLength, String& text)
        {
            Collections::List<Byte> buffer;
            if (!TryRead(processId, address, byteLength, buffer))
            {
                text = String();
                return false;
            }
            text = String(reinterpret_cast<const char*>(buffer.Data()), byteLength);
            return true;
        }

        /// <summary>按码元数读取 UTF-16 文本并转成 UTF-8 String。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="charCount">UTF-16 码元数。</param>
        /// <param name="text">输出文本；失败时置空。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryReadUtf16(UInt32 processId, UInt64 address,
                                               SizeType charCount, String& text)
        {
            if (charCount == 0)
            {
                text = String();
                return true;
            }
            Collections::List<Byte> buffer;
            if (!TryRead(processId, address, charCount * sizeof(wchar_t), buffer))
            {
                text = String();
                return false;
            }
            // Windows 上 wchar_t 为 16 位，UTF-16 码元与 wchar_t 一一对应。
            std::wstring wide(static_cast<SizeType>(charCount), L'\0');
            std::memcpy(static_cast<void*>(wide.data()),
                        static_cast<const void*>(buffer.Data()),
                        charCount * sizeof(wchar_t));
            text = Internal::Narrow(wide);
            return true;
        }

        /// <summary>扫描远端以 NUL 结尾的 UTF-8 字符串（最多扫描 maxBytes 字节）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="maxBytes">扫描上限（含 NUL）。</param>
        /// <param name="text">输出文本；失败时置空。</param>
        /// <returns>是否成功；若上限内未遇到 NUL，约定返回全部已读字节。</returns>
        [[nodiscard]] static bool TryReadCString(UInt32 processId, UInt64 address,
                                                 SizeType maxBytes, String& text)
        {
            if (maxBytes == 0)
            {
                text = String();
                return true;   // 约定：上限为 0 视为成功读到空串
            }
            Collections::List<Byte> buffer;
            if (!TryRead(processId, address, maxBytes, buffer))
            {
                text = String();
                return false;
            }
            SizeType length = 0;
            while (length < maxBytes && buffer[length] != 0)
            {
                ++length;
            }
            text = String(reinterpret_cast<const char*>(buffer.Data()), length);
            return true;
        }

        /// <summary>写入 UTF-8 文本（含结尾 NUL）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="text">源文本。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryWriteUtf8(UInt32 processId, UInt64 address, StringView text)
        {
            String owned(text);   // 取得恒以 '\0' 结尾的连续缓冲
            return TryWrite(processId, address, static_cast<const void*>(owned.CStr()),
                            owned.Length() + 1);
        }

        /// <summary>写入 UTF-16 文本（含结尾 NUL）。</summary>
        /// <param name="processId">目标进程 ID。</param>
        /// <param name="address">目标地址。</param>
        /// <param name="text">源文本（UTF-8）。</param>
        /// <returns>是否成功；UTF-8 转 UTF-16 失败时返回 false。</returns>
        [[nodiscard]] static bool TryWriteUtf16(UInt32 processId, UInt64 address, StringView text)
        {
            std::wstring wide = Internal::Widen(text.Data(), text.Length());
            if (text.Length() != 0 && wide.empty())
            {
                return false;
            }
            wide.push_back(L'\0');
            return TryWrite(processId, address, static_cast<const void*>(wide.data()),
                            wide.size() * sizeof(wchar_t));
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
