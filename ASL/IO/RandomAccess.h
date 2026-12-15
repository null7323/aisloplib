#pragma once

// ============================================================================
//  ASL/IO/RandomAccess.h
//  无文件位置指针的偏移读写（对应 System.IO.RandomAccess + SafeFileHandle）
//
//    SafeFileHandle —— 原生文件句柄的 RAII 包装（Windows HANDLE / POSIX fd）
//    RandomAccess   —— Read / Write / GetLength / SetLength / FlushToDisk
//
//  设计要点
//  --------------------------------------------------------------------------
//  * .NET 的 RandomAccess 全部是静态方法，读写都显式给出 fileOffset，
//    不改动（也不依赖）文件当前位置，天然适合多线程并发访问同一文件；
//    Windows 用带 OVERLAPPED 偏移的 ReadFile/WriteFile，POSIX 用 pread/pwrite。
//  * 只实现**同步**族；ReadAsync / WriteAsync 不在本库范围内。
//  * 失败用返回值表达：-1 / false，不抛异常；GetLastSystemError() 可查原因。
//  * 分散/聚集版本接收 Span<Span<Byte>>，语义对齐 .NET 的
//    IReadOnlyList<Memory<byte>> 重载，按序连续处理各段。
// ============================================================================

#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"
#include "FileEnums.h"
#include "Path.h"

#if !defined(_WIN32)
    #include <fcntl.h>
#endif

#include <utility>

namespace ASL::IO
{
    class RandomAccess;

    // ========================================================================
    //  SafeFileHandle —— 对应 Microsoft.Win32.SafeHandles.SafeFileHandle
    // ========================================================================
    class SafeFileHandle
    {
    private:
        /// <summary>字段 <c>handle</c>（Windows 下为 HANDLE，POSIX 下为文件描述符）。</summary>
#if defined(_WIN32)
        /// <summary>字段 <c>handle</c>：保存所属类型的状态。</summary>
        void* handle = nullptr;
#else
        /// <summary>字段 <c>handle</c>：保存所属类型的状态。</summary>
        int handle = -1;
#endif

        /// <summary>字段 <c>RandomAccess</c>：保存所属类型的状态。</summary>
        friend class RandomAccess;

        /// <summary>提供 <c>SafeFileHandle</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="native">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
#if defined(_WIN32)
        /// <summary>函数 <c>SafeFileHandle</c>：按参数完成对应操作。</summary>
        /// <param name="native">输入参数 <c>native</c>。</param>
        /// <returns>操作结果。</returns>
        explicit SafeFileHandle(void* native) noexcept
            : handle(native)
        {}
#else
        /// <summary>函数 <c>SafeFileHandle</c>：按参数完成对应操作。</summary>
        /// <param name="native">输入参数 <c>native</c>。</param>
        /// <returns>操作结果。</returns>
        explicit SafeFileHandle(int native) noexcept
            : handle(native)
        {}
#endif

    public:
        /// <summary>提供 <c>SafeFileHandle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SafeFileHandle() noexcept = default;

        /// <summary>析构时关闭句柄</summary>
        ~SafeFileHandle()
        {
            Close();
        }

        /// <summary>提供 <c>SafeFileHandle</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SafeFileHandle(SafeFileHandle&& other) noexcept
            : handle(other.handle)
        {
#if defined(_WIN32)
            other.handle = nullptr;
#else
            other.handle = -1;
#endif
        }

        /// <summary>提供 <c>operator=</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SafeFileHandle& operator=(SafeFileHandle&& other) noexcept
        {
            if (this != &other)
            {
                Close();
                handle = other.handle;
#if defined(_WIN32)
                other.handle = nullptr;
#else
                other.handle = -1;
#endif
            }
            return *this;
        }

        /// <summary>禁用拷贝构造：句柄所有权唯一，避免重复关闭。</summary>
        SafeFileHandle(const SafeFileHandle&) = delete;
        /// <summary>禁用拷贝赋值：句柄所有权唯一，避免重复关闭。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SafeFileHandle& operator=(const SafeFileHandle&) = delete;

        /// <summary>句柄是否无效（对应 SafeFileHandle.IsInvalid）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInvalid() const noexcept
        {
#if defined(_WIN32)
            return handle == nullptr || handle == reinterpret_cast<IntPtr>(static_cast<NativeInteger>(-1));
#else
            return handle < 0;
#endif
        }

        /// <summary>句柄是否已关闭（对应 SafeFileHandle.IsClosed）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsClosed() const noexcept
        {
#if defined(_WIN32)
            return handle == nullptr;
#else
            return handle < 0;
#endif
        }

        /// <summary>句柄是否可用</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return !IsInvalid();
        }

        /// <summary>关闭句柄（幂等）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() noexcept
        {
#if defined(_WIN32)
            if (handle != nullptr && !IsInvalid())
            {
                ::CloseHandle(handle);
            }
            handle = nullptr;
#else
            if (handle >= 0)
            {
                ::close(handle);
            }
            handle = -1;
#endif
        }

        /// <summary>按路径打开句柄（对应 File.OpenHandle）</summary>
        /// <param name="path">文件路径（UTF-8）。</param>
        /// <param name="mode">打开方式。</param>
        /// <param name="access">读写权限。</param>
        /// <param name="share">共享模式。</param>
        /// <returns>失败时返回无效句柄，可用 IsInvalid() 判定。</returns>
        [[nodiscard]] static SafeFileHandle Open(StringView path, FileMode mode = FileMode::OpenOrCreate,
                                                 FileAccess access = FileAccess::ReadWrite,
                                                 FileShare share = FileShare::Read)
        {
            const Implementation::NativePath native = Implementation::ToNativePath(
                String(path.Data(), path.Length()));
#if defined(_WIN32)
            DWORD desiredAccess = 0;
            if (access == FileAccess::Read || access == FileAccess::ReadWrite) { desiredAccess |= GENERIC_READ; }
            if (access == FileAccess::Write || access == FileAccess::ReadWrite) { desiredAccess |= GENERIC_WRITE; }
            DWORD shareMode = 0;
            const UInt8 shareValue = static_cast<UInt8>(share);
            if ((shareValue & static_cast<UInt8>(FileShare::Read)) != 0) { shareMode |= FILE_SHARE_READ; }
            if ((shareValue & static_cast<UInt8>(FileShare::Write)) != 0) { shareMode |= FILE_SHARE_WRITE; }
            if ((shareValue & static_cast<UInt8>(FileShare::Delete)) != 0) { shareMode |= FILE_SHARE_DELETE; }
            DWORD disposition = OPEN_ALWAYS;
            switch (mode)
            {
            case FileMode::CreateNew: disposition = CREATE_NEW; break;
            case FileMode::Create: disposition = CREATE_ALWAYS; break;
            case FileMode::Open: disposition = OPEN_EXISTING; break;
            case FileMode::Truncate: disposition = TRUNCATE_EXISTING; break;
            case FileMode::Append:
            case FileMode::OpenOrCreate:
            default: disposition = OPEN_ALWAYS; break;
            }
            HANDLE opened = ::CreateFileW(native.c_str(), desiredAccess, shareMode, nullptr,
                                          disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
            return SafeFileHandle(static_cast<void*>(opened));
#else
            int flags = 0;
            switch (access)
            {
            case FileAccess::Read: flags |= O_RDONLY; break;
            case FileAccess::Write: flags |= O_WRONLY; break;
            default: flags |= O_RDWR; break;
            }
            switch (mode)
            {
            case FileMode::CreateNew: flags |= O_CREAT | O_EASL; break;
            case FileMode::Create: flags |= O_CREAT | O_TRUNC; break;
            case FileMode::Truncate: flags |= O_TRUNC; break;
            case FileMode::Append: flags |= O_APPEND | O_CREAT; break;
            case FileMode::OpenOrCreate: flags |= O_CREAT; break;
            case FileMode::Open:
            default: break;
            }
            int opened = ::open(native.c_str(), flags, 0666);
            return SafeFileHandle(opened);
#endif
        }
    };

    // ========================================================================
    //  RandomAccess —— 对应 System.IO.RandomAccess（同步部分）
    // ========================================================================
    /// <summary>类型 <c>RandomAccess</c>：职责与用法见下列公开成员。</summary>
    class RandomAccess
    {
    public:
        /// <summary>提供 <c>RandomAccess</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RandomAccess() = delete;

        /// <summary>按路径打开句柄（对应 File.OpenHandle）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <param name="access">其类型与用途由方法签名决定。</param>
        /// <param name="share">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SafeFileHandle OpenHandle(StringView path,
                                                       FileMode mode = FileMode::OpenOrCreate,
                                                       FileAccess access = FileAccess::ReadWrite,
                                                       FileShare share = FileShare::Read)
        {
            return SafeFileHandle::Open(path, mode, access, share);
        }

        /// <summary>从指定偏移读取到缓冲区，返回实际读取字节数</summary>
        /// <param name="file">文件句柄。</param>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="fileOffset">文件内字节偏移。</param>
        /// <returns>失败返回 -1，到达文件尾返回 0。</returns>
        [[nodiscard]] static Int64 Read(SafeFileHandle& file, Collections::Span<Byte> destination,
                                        Int64 fileOffset)
        {
            if (file.IsInvalid() || fileOffset < 0) { return -1; }
            if (destination.IsEmpty()) { return 0; }
#if defined(_WIN32)
            OVERLAPPED position{};
            position.Offset = static_cast<DWORD>(static_cast<UInt64>(fileOffset) & 0xFFFFFFFFull);
            position.OffsetHigh = static_cast<DWORD>(static_cast<UInt64>(fileOffset) >> 32);
            DWORD transferred = 0;
            const BOOL ok = ::ReadFile(file.handle, destination.Data(),
                                       static_cast<DWORD>(destination.Count()), &transferred, &position);
            if (ok) { return static_cast<Int64>(transferred); }
            // 同步句柄越过 EOF 时 Windows 会以 ERROR_HANDLE_EOF 报失败，
            // .NET 的 RandomAccess.Read 把它归一化成「读到 0 字节」。
            return ::GetLastError() == ERROR_HANDLE_EOF ? 0 : -1;
#else
            const ssize_t transferred = ::pread(file.handle, destination.Data(),
                                                destination.Count(), static_cast<off_t>(fileOffset));
            return transferred < 0 ? -1 : static_cast<Int64>(transferred);
#endif
        }

        /// <summary>从指定偏移读取到裸缓冲区</summary>
        /// <param name="file">其类型与用途由方法签名决定。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <param name="fileOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 Read(SafeFileHandle& file, void* destination,
                                        SizeType capacity, Int64 fileOffset)
        {
            return Read(file, Collections::Span<Byte>(static_cast<Byte*>(destination), capacity), fileOffset);
        }

        /// <summary>分散读取：按序填满多个缓冲区（对应 IReadOnlyList&lt;Memory&lt;byte&gt;&gt; 重载）</summary>
        /// <param name="file">其类型与用途由方法签名决定。</param>
        /// <param name="buffers">其类型与用途由方法签名决定。</param>
        /// <param name="fileOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 Read(SafeFileHandle& file,
                                        Collections::Span<Collections::Span<Byte>> buffers,
                                        Int64 fileOffset)
        {
            Int64 total = 0;
            for (SizeType i = 0; i < buffers.Count(); ++i)
            {
                const Int64 current = Read(file, buffers[i], fileOffset + total);
                if (current <= 0) { break; }
                total += current;
                if (current < static_cast<Int64>(buffers[i].Count())) { break; }
            }
            return total;
        }

        /// <summary>从指定偏移写入数据，返回实际写入字节数</summary>
        /// <param name="file">文件句柄。</param>
        /// <param name="source">源数据。</param>
        /// <param name="fileOffset">文件内字节偏移。</param>
        /// <returns>失败返回 -1。</returns>
        [[nodiscard]] static Int64 Write(SafeFileHandle& file, Collections::Span<const Byte> source,
                                         Int64 fileOffset)
        {
            if (file.IsInvalid() || fileOffset < 0) { return -1; }
            if (source.IsEmpty()) { return 0; }
#if defined(_WIN32)
            OVERLAPPED position{};
            position.Offset = static_cast<DWORD>(static_cast<UInt64>(fileOffset) & 0xFFFFFFFFull);
            position.OffsetHigh = static_cast<DWORD>(static_cast<UInt64>(fileOffset) >> 32);
            DWORD transferred = 0;
            const BOOL ok = ::WriteFile(file.handle, source.Data(),
                                        static_cast<DWORD>(source.Count()), &transferred, &position);
            return ok ? static_cast<Int64>(transferred) : -1;
#else
            const ssize_t transferred = ::pwrite(file.handle, source.Data(),
                                                 source.Count(), static_cast<off_t>(fileOffset));
            return transferred < 0 ? -1 : static_cast<Int64>(transferred);
#endif
        }

        /// <summary>从指定偏移写入裸缓冲区</summary>
        /// <param name="file">其类型与用途由方法签名决定。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="fileOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 Write(SafeFileHandle& file, const void* source,
                                         SizeType length, Int64 fileOffset)
        {
            return Write(file, Collections::Span<const Byte>(static_cast<const Byte*>(source), length), fileOffset);
        }

        /// <summary>聚集写入：按序写出多个缓冲区</summary>
        /// <param name="file">其类型与用途由方法签名决定。</param>
        /// <param name="buffers">其类型与用途由方法签名决定。</param>
        /// <param name="fileOffset">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 Write(SafeFileHandle& file,
                                         Collections::Span<Collections::Span<const Byte>> buffers,
                                         Int64 fileOffset)
        {
            Int64 total = 0;
            for (SizeType i = 0; i < buffers.Count(); ++i)
            {
                const Int64 current = Write(file, buffers[i], fileOffset + total);
                if (current <= 0) { break; }
                total += current;
                if (current < static_cast<Int64>(buffers[i].Count())) { break; }
            }
            return total;
        }

        /// <summary>获取文件长度（对应 RandomAccess.GetLength）</summary>
        /// <param name="file">其类型与用途由方法签名决定。</param>
        /// <returns>失败返回 -1。</returns>
        [[nodiscard]] static Int64 GetLength(SafeFileHandle& file)
        {
            if (file.IsInvalid()) { return -1; }
#if defined(_WIN32)
            LARGE_INTEGER size{};
            return ::GetFileSizeEx(file.handle, &size) ? static_cast<Int64>(size.QuadPart) : -1;
#else
            struct stat status{};
            return ::fstat(file.handle, &status) == 0 ? static_cast<Int64>(status.st_size) : -1;
#endif
        }

        /// <summary>设置文件长度（对应 RandomAccess.SetLength）</summary>
        /// <param name="file">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool SetLength(SafeFileHandle& file, Int64 length)
        {
            if (file.IsInvalid() || length < 0) { return false; }
#if defined(_WIN32)
            // 与 .NET 一致用 FileEndOfFileInfo：不移动文件指针，
            // 避免影响其它正在使用同一句柄的顺序读写。
            FILE_END_OF_FILE_INFO info{};
            info.EndOfFile.QuadPart = static_cast<LONGLONG>(length);
            return ::SetFileInformationByHandle(file.handle, FileEndOfFileInfo,
                                                &info, static_cast<DWORD>(sizeof(info))) != 0;
#else
            return ::ftruncate(file.handle, static_cast<off_t>(length)) == 0;
#endif
        }

        /// <summary>把文件缓冲刷到磁盘（对应 RandomAccess.FlushToDisk）</summary>
        /// <param name="file">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FlushToDisk(SafeFileHandle& file)
        {
            if (file.IsInvalid()) { return false; }
#if defined(_WIN32)
            return ::FlushFileBuffers(file.handle) != 0;
#else
            return ::fsync(file.handle) == 0;
#endif
        }
    };
}  // namespace ASL::IO
