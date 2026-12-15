#pragma once

// ============================================================================
//  ASL/IO/FileSystemInfo.h
//  文件系统对象（对应 System.IO.FileSystemInfo / FileInfo / DirectoryInfo /
//  DriveInfo）
//
//    FileSystemInfo  —— 公共基类：FullName / Name / Extension / Exists /
//                       时间戳 / Attributes / Delete
//    FileInfo        —— 文件：Length / CopyTo / MoveTo / DirectoryName
//    DirectoryInfo   —— 目录：Create / Delete / GetFiles / GetDirectories /
//                       CreateSubdirectory / MoveTo / Parent
//    DriveInfo       —— 卷：GetDrives / TotalSize / FreeSpace / DriveKind
//    DriveKind       —— 卷类型枚举
//
//  与 File / Directory 静态类的分工
//  --------------------------------------------------------------------------
//  * File / Directory 是"一次性操作"的静态门面（.NET 同名类型）；
//  * FileInfo / DirectoryInfo 是"绑定到某个路径"的对象，缓存了元数据，
//    用 Refresh() 重新读取；适合需要反复查询同一路径的场景；
//  * 所有写操作失败都返回 false（与 File / Directory 一致），不抛异常。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Directory.h"
#include "Enumeration/Enumeration.h"
#include "File.h"
#include "FileSystem.h"
#include "Path.h"

#include <utility>

namespace ASL::IO
{
    // 属性枚举与文件枚举门类共用同一套定义
    /// <summary>别名 <c>Enumeration::FileAttributes</c>：等价于声明中的目标类型。</summary>
    using Enumeration::FileAttributes;

    // ========================================================================
    //  DriveKind
    // ========================================================================
    //  名字不能叫 DriveType：<shlobj_core.h> 在**全局命名空间**里声明了
    //  SHSTDAPI_(int) DriveType(int)。函数名会遮蔽类型名，用户一旦
    //  using namespace ASL::IO 就会得到 "reference to DriveType is
    //  ambiguous"。Windows 侧的对应类型同样避开了，叫 VolumeType。
    /// <summary>类型 <c>DriveKind</c>：职责与用法见下列公开成员。</summary>
    enum class DriveKind : UInt8
    {
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 0,
        /// <summary>枚举值 <c>NoRootDirectory</c>。</summary>
        NoRootDirectory = 1,
        /// <summary>枚举值 <c>Removable</c>。</summary>
        Removable = 2,
        /// <summary>枚举值 <c>Fixed</c>。</summary>
        Fixed = 3,
        /// <summary>枚举值 <c>Network</c>。</summary>
        Network = 4,
        /// <summary>枚举值 <c>CdRom</c>。</summary>
        CdRom = 5,
        /// <summary>枚举值 <c>Ram</c>。</summary>
        Ram = 6
    };

    // ========================================================================
    //  FileSystemInfo
    // ========================================================================
    /// <summary>类型 <c>FileSystemInfo</c>：职责与用法见下列公开成员。</summary>
    class FileSystemInfo
    {
    protected:
        /// <summary>保存 <c>fullPath</c> 的状态；类型与取值范围见声明。</summary>
        String fullPath;

        /// <summary>提供 <c>FileSystemInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FileSystemInfo(String path)
            : fullPath(std::move(path))
        {}

    public:
        /// <summary>提供 <c>~FileSystemInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~FileSystemInfo() = default;

        // 值语义：只持有一个路径字符串，拷贝/移动都很廉价
        /// <summary>构造 <c>FileSystemInfo</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const FileSystemInfo&amp;</c>。</param>
        FileSystemInfo(const FileSystemInfo&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FileSystemInfo& operator=(const FileSystemInfo&) = default;
        /// <summary>构造 <c>FileSystemInfo</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>FileSystemInfo&amp;&amp;</c>。</param>
        FileSystemInfo(FileSystemInfo&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FileSystemInfo& operator=(FileSystemInfo&&) noexcept = default;

        /// <summary>提供 <c>FullName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& FullName() const noexcept
        {
            return fullPath;
        }

        /// <summary>最后一段名字（文件含扩展名，目录不含）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Name() const
        {
            return Path::GetFileName(fullPath);
        }

        /// <summary>扩展名（含点）；目录返回空串</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Extension() const
        {
            if (IsDirectory())
            {
                return String();
            }
            String name = Name();
            for (SizeType i = name.Length(); i > 0; --i)
            {
                if (name[i - 1] == '.')
                {
                    return name.SubString(i - 1);
                }
            }
            return String();
        }

        /// <summary>判断 <c>IsDirectory</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool IsDirectory() const = 0;

        /// <summary>提供 <c>Exists</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Exists() const noexcept
        {
            return Implementation::QueryEntry(fullPath).exists;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const noexcept
        {
            return Implementation::QueryEntry(fullPath).size;
        }

        /// <summary>提供 <c>CreationTimeUtc</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::DateTime CreationTimeUtc() const noexcept
        {
            return Implementation::QueryEntry(fullPath).creationTimeUtc;
        }

        /// <summary>提供 <c>LastWriteTimeUtc</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::DateTime LastWriteTimeUtc() const noexcept
        {
            return Implementation::QueryEntry(fullPath).lastWriteTimeUtc;
        }

        /// <summary>提供 <c>Attributes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FileAttributes Attributes() const noexcept
        {
#if defined(_WIN32)
            DWORD value = ::GetFileAttributesW(Implementation::ToNativePath(fullPath).c_str());
            if (value == INVALID_FILE_ATTRIBUTES)
            {
                return FileAttributes::None;
            }
            return static_cast<FileAttributes>(static_cast<Int32>(value));
#else
            struct stat status{};
            if (::lstat(fullPath.CStr(), &status) != 0)
            {
                return FileAttributes::None;
            }
            FileAttributes attributes = FileAttributes::Normal;
            if (S_ISDIR(status.st_mode))
            {
                attributes = attributes | FileAttributes::Directory;
            }
            if ((status.st_mode & S_IWUSR) == 0)
            {
                attributes = attributes | FileAttributes::ReadOnly;
            }
            if (!fullPath.IsEmpty() && fullPath[0] == '.')
            {
                attributes = attributes | FileAttributes::Hidden;
            }
            return attributes;
#endif
        }

        /// <summary>删除自身（目录必须为空，等价于 .NET 的 FileSystemInfo.Delete）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Delete()
        {
            if (IsDirectory())
            {
                return Directory::Delete(fullPath, false);
            }
            return File::Delete(fullPath);
        }

        /// <summary>元数据是即时查询的，Refresh 保留给 .NET 语义对齐</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Refresh() noexcept
        {
        }
    };

    // ========================================================================
    //  FileInfo
    // ========================================================================
    /// <summary>类型 <c>FileInfo</c>：职责与用法见下列公开成员。</summary>
    class FileInfo final : public FileSystemInfo
    {
    public:
        /// <summary>提供 <c>FileInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FileInfo(const String& path)
            : FileSystemInfo(path)
        {}

        /// <summary>判断 <c>IsDirectory</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDirectory() const override
        {
            return false;
        }

        /// <summary>所在目录（不存在的路径返回空串）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String DirectoryName() const
        {
            return Path::GetDirectoryName(fullPath);
        }

        /// <summary>提供 <c>CopyTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="overwrite">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FileInfo CopyTo(const String& destination, bool overwrite = false) const
        {
            (void)File::Copy(fullPath, destination, overwrite);
            return FileInfo(destination);
        }

        /// <summary>提供 <c>MoveTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FileInfo MoveTo(const String& destination)
        {
            (void)File::Move(fullPath, destination, true);
            fullPath = destination;
            return FileInfo(destination);
        }

        /// <summary>执行 <c>ReadAllText</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadAllText() const
        {
            return File::ReadAllText(fullPath);
        }

        /// <summary>执行 <c>WriteAllText</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool WriteAllText(const String& text) const
        {
            return File::WriteAllText(fullPath, text);
        }

        /// <summary>执行 <c>ReadAllBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadAllBytes() const
        {
            return File::ReadAllBytes(fullPath);
        }

        /// <summary>执行 <c>WriteAllBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool WriteAllBytes(const Collections::List<Byte>& data) const
        {
            return File::WriteAllBytes(fullPath, data);
        }
    };

    // ========================================================================
    //  DirectoryInfo
    // ========================================================================
    /// <summary>类型 <c>DirectoryInfo</c>：职责与用法见下列公开成员。</summary>
    class DirectoryInfo final : public FileSystemInfo
    {
    public:
        /// <summary>提供 <c>DirectoryInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DirectoryInfo(const String& path)
            : FileSystemInfo(path)
        {}

        /// <summary>判断 <c>IsDirectory</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDirectory() const override
        {
            return true;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Create() const
        {
            return Directory::CreateDirectory(fullPath);
        }

        /// <summary>移除 <c>Delete</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="recursive">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Delete(bool recursive = false) const
        {
            return Directory::Delete(fullPath, recursive);
        }

        /// <summary>父目录；已经是根目录时返回空路径的 DirectoryInfo</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DirectoryInfo Parent() const
        {
            return DirectoryInfo(Path::GetDirectoryName(fullPath));
        }

        /// <summary>获取 <c>GetFiles</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<FileInfo> GetFiles(const String& pattern = String("*")) const
        {
            Collections::List<FileInfo> results;
            Collections::List<String> fullPaths;
            if (Directory::GetFiles(fullPath, pattern, fullPaths))
            {
                for (SizeType i = 0; i < fullPaths.Count(); ++i)
                {
                    results.PushBack(FileInfo(fullPaths[i]));
                }
            }
            return results;
        }

        /// <summary>函数 <c>GetDirectories</c>：按参数完成对应操作。</summary>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<DirectoryInfo> GetDirectories(
            const String& pattern = String("*")) const
        {
            Collections::List<DirectoryInfo> results;
            Collections::List<String> fullPaths;
            if (Directory::GetDirectories(fullPath, pattern, fullPaths))
            {
                for (SizeType i = 0; i < fullPaths.Count(); ++i)
                {
                    results.PushBack(DirectoryInfo(fullPaths[i]));
                }
            }
            return results;
        }

        /// <summary>构造并返回 <c>CreateSubdirectory</c> 描述的新实例或结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DirectoryInfo CreateSubdirectory(const String& name) const
        {
            String combined = Path::Combine(fullPath, name);
            (void)Directory::CreateDirectory(combined);
            return DirectoryInfo(combined);
        }

        /// <summary>提供 <c>MoveTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DirectoryInfo MoveTo(const String& destination)
        {
            // 目录移动：底层 MoveFile / rename 对目录同样有效
            (void)File::Move(fullPath, destination, false);
            fullPath = destination;
            return DirectoryInfo(destination);
        }
    };

    // ========================================================================
    //  DriveInfo
    // ========================================================================
    /// <summary>类型 <c>DriveInfo</c>：职责与用法见下列公开成员。</summary>
    class DriveInfo
    {
    private:
        /// <summary>保存 <c>driveName</c> 的状态；类型与取值范围见声明。</summary>
        String driveName;

    public:
        /// <summary>提供 <c>DriveInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DriveInfo(String name)
            : driveName(std::move(name))
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return driveName;
        }

        /// <summary>卷是否就绪（未插卡的可移动盘为 false）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsReady() const noexcept
        {
#if defined(_WIN32)
            UInt64 freeBytes = 0;
            return ::GetDiskFreeSpaceExW(Implementation::ToNativePath(driveName).c_str(),
                                         nullptr, nullptr,
                                         reinterpret_cast<PULARGE_INTEGER>(&freeBytes)) != 0;
#else
            return true;
#endif
        }

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DriveKind Type() const noexcept
        {
#if defined(_WIN32)
            switch (::GetDriveTypeW(Implementation::ToNativePath(driveName).c_str()))
            {
            case DRIVE_REMOVABLE: return DriveKind::Removable;
            case DRIVE_FIXED: return DriveKind::Fixed;
            case DRIVE_REMOTE: return DriveKind::Network;
            case DRIVE_CDROM: return DriveKind::CdRom;
            case DRIVE_RAMDISK: return DriveKind::Ram;
            case DRIVE_NO_ROOT_DIR: return DriveKind::NoRootDirectory;
            default: return DriveKind::Unknown;
            }
#else
            return DriveKind::Fixed;
#endif
        }

        /// <summary>提供 <c>TotalSize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Int64 TotalSize() const noexcept
        {
#if defined(_WIN32)
            ULARGE_INTEGER total{};
            if (!::GetDiskFreeSpaceExW(Implementation::ToNativePath(driveName).c_str(),
                                       nullptr, &total, nullptr))
            {
                return 0;
            }
            return static_cast<Int64>(total.QuadPart);
#else
            struct statvfs info{};
            if (::statvfs(driveName.CStr(), &info) != 0)
            {
                return 0;
            }
            return static_cast<Int64>(info.f_blocks) * static_cast<Int64>(info.f_frsize);
#endif
        }

        /// <summary>提供 <c>AvailableFreeSpace</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 AvailableFreeSpace() const noexcept
        {
#if defined(_WIN32)
            ULARGE_INTEGER available{};
            if (!::GetDiskFreeSpaceExW(Implementation::ToNativePath(driveName).c_str(),
                                       &available, nullptr, nullptr))
            {
                return 0;
            }
            return static_cast<Int64>(available.QuadPart);
#else
            struct statvfs info{};
            if (::statvfs(driveName.CStr(), &info) != 0)
            {
                return 0;
            }
            return static_cast<Int64>(info.f_bavail) * static_cast<Int64>(info.f_frsize);
#endif
        }

        /// <summary>文件系统格式（NTFS / ext4 …）；取不到返回空串</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String DriveFormat() const
        {
#if defined(_WIN32)
            wchar_t format[MAX_PATH + 1] = {};
            if (!::GetVolumeInformationW(Implementation::ToNativePath(driveName).c_str(), nullptr, 0,
                                         nullptr, nullptr, nullptr, format, MAX_PATH + 1))
            {
                return String();
            }
            return Implementation::FromNativePath(std::wstring(format));
#else
            return String("unknown");
#endif
        }

        /// <summary>枚举本机所有卷</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<DriveInfo> GetDrives()
        {
            Collections::List<DriveInfo> drives;
#if defined(_WIN32)
            wchar_t buffer[512] = {};
            DWORD length = ::GetLogicalDriveStringsW(511, buffer);
            if (length == 0)
            {
                return drives;
            }
            for (DWORD i = 0; i < length;)
            {
                const wchar_t* current = buffer + i;
                SizeType count = 0;
                while (current[count] != L'\0')
                {
                    ++count;
                }
                if (count > 0)
                {
                    drives.PushBack(DriveInfo(Implementation::FromNativePath(std::wstring(current, count))));
                }
                i += static_cast<DWORD>(count + 1);
            }
#else
            drives.PushBack(DriveInfo(String("/")));
#endif
            return drives;
        }
    };
}  // namespace ASL::IO
