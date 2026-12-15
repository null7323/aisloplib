#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Volumes.h
//  驱动器 / 卷信息
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 枚举走 GetLogicalDriveStringsW，容量走 GetDiskFreeSpaceExW；
//     后者对超过 2GB 的卷也正确（GetDiskFreeSpaceW 的两个 32 位返回值
//     相乘会在 4GB 处溢出，是个常见 bug）。
//  2. 卷可能没有介质（空的光驱、断开的网络盘），此时除 <c>RootPath</c> / <c>Type</c>
//     之外的信息全部留空，并置 <c>IsReady = false</c>——不抛异常，
//     因为"枚举到空光驱"是正常状态而不是错误。
//  3. 路径参数统一收 UTF-8 的 <c>String</c>，内部转 UTF-16。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"
#include "../../Collections/List.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  驱动器类型（数值与 <c>DRIVE_*</c> 一致）
    // ========================================================================

    /// <summary>卷类型。</summary>
    /// <remarks>
    /// 名字不能叫 <c>DriveType</c>：<c>shlobj_core.h</c> 在全局命名空间里声明了
    /// 同名函数 <c>DriveType(int)</c>，函数名会遮蔽类型名，
    /// 用户一旦 <c>using namespace</c> 就没法再写 <c>DriveType::Fixed</c>。
    /// 跨平台的等价物也已相应改名为 <c>ASL::IO::DriveKind</c>。
    /// </remarks>
    enum class VolumeType : UInt32
    {
        /// <summary>无法确定。</summary>
        Unknown = 0,
        /// <summary>根目录无效。</summary>
        NoRootDirectory = 1,
        /// <summary>可移动驱动器（U 盘、软驱）。</summary>
        Removable = 2,
        /// <summary>固定驱动器（硬盘、SSD）。</summary>
        Fixed = 3,
        /// <summary>网络驱动器。</summary>
        Network = 4,
        /// <summary>光盘驱动器。</summary>
        CdRom = 5,
        /// <summary>RAM 磁盘。</summary>
        RamDisk = 6,
    };

    /// <summary>把驱动器类型转成稳定文本。</summary>
    /// <param name="type">驱动器类型。</param>
    /// <returns>例如 <c>"Fixed"</c>。</returns>
    [[nodiscard]] inline const char* ToString(VolumeType type) noexcept
    {
        switch (type)
        {
            case VolumeType::NoRootDirectory: return "NoRootDirectory";
            case VolumeType::Removable:       return "Removable";
            case VolumeType::Fixed:           return "Fixed";
            case VolumeType::Network:         return "Network";
            case VolumeType::CdRom:           return "CdRom";
            case VolumeType::RamDisk:         return "RamDisk";
            default:                         return "Unknown";
        }
    }

    // ========================================================================
    //  VolumeInfo
    // ========================================================================

    /// <summary>单个卷的信息。</summary>
    struct VolumeInfo
    {
        /// <summary>根路径，形如 <c>"C:\\"</c>（不含结尾反斜杠时为 <c>"C:"</c>）。</summary>
        String RootPath;
        /// <summary>卷标；无卷标时为空串。</summary>
        String Label;
        /// <summary>文件系统名，例如 <c>"NTFS"</c> / <c>"exFAT"</c>。</summary>
        String FileSystemName;
        /// <summary>卷类型。</summary>
    /// <remarks>
    /// 名字不能叫 <c>DriveType</c>：<c>shlobj_core.h</c> 在全局命名空间里声明了
    /// 同名函数 <c>DriveType(int)</c>，函数名会遮蔽类型名，
    /// 用户一旦 <c>using namespace</c> 就没法再写 <c>DriveType::Fixed</c>。
    /// 跨平台的等价物也已相应改名为 <c>ASL::IO::DriveKind</c>。
    /// </remarks>
        VolumeType Type = VolumeType::Unknown;
        /// <summary>卷总容量（字节）。</summary>
        UInt64 TotalBytes = 0;
        /// <summary>可用空间（字节，按当前用户配额计算）。</summary>
        UInt64 FreeBytes = 0;
        /// <summary>可用空间（字节，不按配额计算，等于 <c>FreeBytes</c> 时表示无配额）。</summary>
        UInt64 AvailableFreeBytes = 0;
        /// <summary>卷序列号（格式化时生成，非硬件序列号）。</summary>
        UInt32 SerialNumber = 0;
        /// <summary>文件名最大长度（字符）。</summary>
        UInt32 MaxComponentLength = 0;
        /// <summary>文件系统标志（<c>FILE_*</c> 位组合：大小写敏感、支持压缩等）。</summary>
        UInt32 FileSystemFlags = 0;
        /// <summary>卷是否已就绪（有介质且可访问）。</summary>
        bool IsReady = false;

        /// <summary>已用容量（字节）。</summary>
        /// <returns>总容量减去可用容量。</returns>
        [[nodiscard]] UInt64 UsedBytes() const noexcept
        {
            return TotalBytes > AvailableFreeBytes ? TotalBytes - AvailableFreeBytes : 0;
        }

        /// <summary>已用比例（0..1）。</summary>
        /// <returns>比例；总容量为 0 时返回 0。</returns>
        [[nodiscard]] double UsageRatio() const noexcept
        {
            if (TotalBytes == 0)
            {
                return 0.0;
            }
            return static_cast<double>(UsedBytes()) / static_cast<double>(TotalBytes);
        }
    };

    // ========================================================================
    //  Volumes
    // ========================================================================

    /// <summary>驱动器 / 卷查询门面。</summary>
    class Volumes final
    {
    private:
        /// <summary>去掉根路径结尾的反斜杠（"C:\\" → "C:"）。</summary>
        /// <param name="root">根路径。</param>
        /// <returns>去掉结尾反斜杠的路径。</returns>
        [[nodiscard]] static String TrimRoot(const String& root)
        {
            SizeType length = root.Length();
            while (length > 0 && (root[length - 1] == '\\' || root[length - 1] == '/'))
            {
                --length;
            }
            if (length == root.Length())
            {
                return root;
            }
            return String(root.CStr(), length);
        }

    public:
        /// <summary>查询指定根路径的卷信息。</summary>
        /// <param name="root">根路径，例如 <c>"C:\\"</c> 或 <c>"C:"</c>。</param>
        /// <returns>卷信息；路径无效时 <c>Type</c> 为 <c>Unknown</c>、<c>IsReady</c> 为 false。</returns>
        [[nodiscard]] static VolumeInfo GetVolume(const String& root)
        {
            VolumeInfo result;
            result.RootPath = TrimRoot(root);
            if (result.RootPath.IsEmpty())
            {
                return result;
            }

            const std::wstring native = Internal::Widen(result.RootPath);
            const UINT type = ::GetDriveTypeW(native.c_str());
            result.Type = static_cast<VolumeType>(type);

            // GetVolumeInformationW / GetDiskFreeSpaceExW 都要求"根目录"，
            // 也就是必须以反斜杠结尾（"D:\"），只给 "D:" 会失败。
            const std::wstring directory = native + L"\\";

            // 卷标 / 文件系统 / 序列号
            wchar_t label[MAX_PATH + 1] = {};
            wchar_t fileSystem[MAX_PATH + 1] = {};
            DWORD serial = 0;
            DWORD maxComponent = 0;
            DWORD flags = 0;
            if (::GetVolumeInformationW(directory.c_str(), label,
                                        static_cast<DWORD>(sizeof(label) / sizeof(label[0])),
                                        &serial, &maxComponent, &flags, fileSystem,
                                        static_cast<DWORD>(sizeof(fileSystem) / sizeof(fileSystem[0]))) != 0)
            {
                result.Label = Internal::Narrow(label);
                result.FileSystemName = Internal::Narrow(fileSystem);
                result.SerialNumber = static_cast<UInt32>(serial);
                result.MaxComponentLength = static_cast<UInt32>(maxComponent);
                result.FileSystemFlags = static_cast<UInt32>(flags);
                result.IsReady = true;
            }

            ULARGE_INTEGER freeForCaller{};
            ULARGE_INTEGER total{};
            ULARGE_INTEGER totalFree{};
            if (::GetDiskFreeSpaceExW(directory.c_str(), &freeForCaller, &total, &totalFree) != 0)
            {
                result.TotalBytes = static_cast<UInt64>(total.QuadPart);
                result.FreeBytes = static_cast<UInt64>(freeForCaller.QuadPart);
                result.AvailableFreeBytes = static_cast<UInt64>(totalFree.QuadPart);
                result.IsReady = true;
            }

            return result;
        }

        /// <summary>枚举本机所有逻辑驱动器。</summary>
        /// <returns>卷列表；顺序与系统返回一致（通常是盘符顺序）。</returns>
        [[nodiscard]] static Collections::List<VolumeInfo> GetVolumes()
        {
            Collections::List<VolumeInfo> result;

            const DWORD needed = ::GetLogicalDriveStringsW(0, nullptr);
            if (needed == 0)
            {
                return result;
            }
            std::wstring buffer(static_cast<SizeType>(needed) + 1, L'\0');
            const DWORD written = ::GetLogicalDriveStringsW(static_cast<DWORD>(buffer.size()),
                                                            buffer.data());
            if (written == 0)
            {
                return result;
            }

            // 返回值是若干个以 '\0' 结尾的串，最后再用一个 '\0' 收尾（双空结尾）
            for (SizeType offset = 0; offset < buffer.size();)
            {
                const wchar_t* entry = buffer.c_str() + offset;
                const SizeType length = std::wcslen(entry);
                if (length == 0)
                {
                    break;
                }
                result.Add(GetVolume(Internal::Narrow(entry, static_cast<int>(length))));
                offset += length + 1;
            }
            return result;
        }

        /// <summary>卷是否就绪。</summary>
        /// <param name="root">根路径。</param>
        /// <returns>就绪时为 true。</returns>
        [[nodiscard]] static bool IsReady(const String& root)
        {
            return GetVolume(root).IsReady;
        }

        /// <summary>卷的总容量（字节）。</summary>
        /// <param name="root">根路径。</param>
        /// <returns>容量；卷不可用时返回 0。</returns>
        [[nodiscard]] static UInt64 GetTotalBytes(const String& root)
        {
            return GetVolume(root).TotalBytes;
        }

        /// <summary>卷的可用容量（字节）。</summary>
        /// <param name="root">根路径。</param>
        /// <returns>可用容量；卷不可用时返回 0。</returns>
        [[nodiscard]] static UInt64 GetFreeBytes(const String& root)
        {
            return GetVolume(root).AvailableFreeBytes;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
