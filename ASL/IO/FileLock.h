#pragma once

// ============================================================================
//  ASL/IO/FileLock.h
//  跨进程文件锁（RAII）
//
//  用途
//  --------------------------------------------------------------------------
//  同一份配置/日志/数据库文件被多个进程同时读写时，需要一把"进程间"的锁
//  （std::mutex 只在进程内有效）：
//
//      FileLock lock;
//      if (!FileLock::TryAcquire(path, FileLock::Mode::Exclusive, lock)) { ... }
//      // ... 独占访问 ...
//      // 离开作用域自动解锁并关闭句柄
//
//  平台语义
//  --------------------------------------------------------------------------
//  * Windows：LockFileEx，锁的是文件区间（整文件，0..MAXDWORD）；
//    Shared 对应无 LOCKFILE_EXCLUSIVE_LOCK，Exclusive 对应加该标志。
//  * POSIX：flock，LOCK_SH / LOCK_EX；网络文件系统上的语义取决于挂载选项。
//  * 同一进程内用两个句柄重复加独占锁同样会失败（锁挂在句柄/打开文件描述上），
//    因此可以直接用它做"单实例"保护。
//  * 锁随进程退出自动释放（操作系统保证），但崩溃前未落盘的数据仍需自行 flush。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "FileSystem.h"

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <cerrno>
    #include <fcntl.h>
    #include <sys/file.h>
    #include <unistd.h>
#endif

namespace ASL::IO
{
    /// <summary>进程间文件锁。</summary>
    class FileLock final
    {
    public:
        /// <summary>锁模式。</summary>
        enum class Mode : UInt8
        {
            /// <summary>共享锁（多个读者可同时持有）。</summary>
            Shared,
            /// <summary>独占锁（写者）。</summary>
            Exclusive
        };

    private:
#if defined(_WIN32)
        /// <summary>文件句柄。</summary>
        void* handle_ = nullptr;
#else
        /// <summary>文件描述符。</summary>
        int descriptor_ = -1;
#endif
        /// <summary>是否持有锁。</summary>
        bool held_ = false;

        /// <summary>打开底层文件。</summary>
        /// <param name="path">路径。</param>
        /// <param name="mode">锁模式。</param>
        /// <param name="createIfMissing">不存在时是否创建。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool Open(const String& path, Mode mode, bool createIfMissing) noexcept
        {
#if defined(_WIN32)
            const std::wstring wide = Implementation::ToNativePath(path);
            const DWORD access = GENERIC_READ |
                                 (mode == Mode::Exclusive ? GENERIC_WRITE : 0u);
            const DWORD share = FILE_SHARE_READ | FILE_SHARE_WRITE;
            const DWORD disposition = createIfMissing ? OPEN_ALWAYS : OPEN_EXISTING;
            HANDLE handle = ::CreateFileW(wide.c_str(), access, share, nullptr,
                                          disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (handle == INVALID_HANDLE_VALUE) { return false; }
            handle_ = handle;
            return true;
#else
            const Implementation::NativePath native = Implementation::ToNativePath(path);
            int flags = (mode == Mode::Exclusive ? O_RDWR : O_RDONLY);
            if (createIfMissing) { flags |= O_CREAT; }
            const int descriptor = ::open(native.c_str(), flags, 0666);
            if (descriptor < 0) { return false; }
            descriptor_ = descriptor;
            return true;
#endif
        }

        /// <summary>对已打开的文件尝试加锁。</summary>
        /// <param name="mode">锁模式。</param>
        /// <param name="blocking">是否阻塞等待。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool LockFile(Mode mode, bool blocking) noexcept
        {
            if (held_) { return true; }
#if defined(_WIN32)
            if (handle_ == nullptr) { return false; }
            OVERLAPPED overlapped{};
            DWORD flags = (mode == Mode::Exclusive ? LOCKFILE_EXCLUSIVE_LOCK : 0u) |
                          (blocking ? 0u : LOCKFILE_FAIL_IMMEDIATELY);
            if (::LockFileEx(static_cast<HANDLE>(handle_), flags, 0,
                             MAXDWORD, MAXDWORD, &overlapped) == 0)
            {
                return false;
            }
            held_ = true;
            return true;
#else
            if (descriptor_ < 0) { return false; }
            int operation = (mode == Mode::Exclusive ? LOCK_EX : LOCK_SH);
            if (!blocking) { operation |= LOCK_NB; }
            if (::flock(descriptor_, operation) != 0) { return false; }
            held_ = true;
            return true;
#endif
        }

    public:
        /// <summary>构造未持有的锁。</summary>
        FileLock() = default;

        /// <summary>析构时自动解锁并关闭。</summary>
        ~FileLock() { Release(); }

        /// <summary>禁止拷贝。</summary>
        FileLock(const FileLock&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        FileLock& operator=(const FileLock&) = delete;

        /// <summary>移动构造（转移持有权）。</summary>
        /// <param name="other">源对象。</param>
        FileLock(FileLock&& other) noexcept
        {
            Adopt(other);
        }

        /// <summary>移动赋值（先释放自身）。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        FileLock& operator=(FileLock&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                Adopt(other);
            }
            return *this;
        }

        /// <summary>尝试非阻塞加锁。</summary>
        /// <param name="path">路径。</param>
        /// <param name="mode">锁模式。</param>
        /// <param name="lock">输出锁对象。</param>
        /// <param name="createIfMissing">文件不存在时是否创建。</param>
        /// <returns>拿到锁时 true。</returns>
        [[nodiscard]] static bool TryAcquire(const String& path, Mode mode, FileLock& lock,
                                             bool createIfMissing = true) noexcept
        {
            lock.Release();
            if (!lock.Open(path, mode, createIfMissing)) { return false; }
            if (!lock.LockFile(mode, false))
            {
                lock.Release();
                return false;
            }
            return true;
        }

        /// <summary>阻塞加锁（可能长时间等待）。</summary>
        /// <param name="path">路径。</param>
        /// <param name="mode">锁模式。</param>
        /// <param name="lock">输出锁对象。</param>
        /// <param name="createIfMissing">文件不存在时是否创建。</param>
        /// <returns>拿到锁时 true（打开失败时为 false）。</returns>
        [[nodiscard]] static bool Acquire(const String& path, Mode mode, FileLock& lock,
                                          bool createIfMissing = true) noexcept
        {
            lock.Release();
            if (!lock.Open(path, mode, createIfMissing)) { return false; }
            if (!lock.LockFile(mode, true))
            {
                lock.Release();
                return false;
            }
            return true;
        }

        /// <summary>是否持有锁。</summary>
        /// <returns>持有时 true。</returns>
        [[nodiscard]] bool IsHeld() const noexcept { return held_; }

        /// <summary>释放锁并关闭文件（幂等）。</summary>
        /// <returns>原本持有锁并成功释放时 true。</returns>
        bool Release() noexcept
        {
            const bool wasHeld = held_;
            held_ = false;
#if defined(_WIN32)
            if (handle_ != nullptr)
            {
                if (wasHeld)
                {
                    OVERLAPPED overlapped{};
                    ::UnlockFileEx(static_cast<HANDLE>(handle_), 0, MAXDWORD, MAXDWORD,
                                   &overlapped);
                }
                ::CloseHandle(static_cast<HANDLE>(handle_));
                handle_ = nullptr;
            }
#else
            if (descriptor_ >= 0)
            {
                if (wasHeld) { ::flock(descriptor_, LOCK_UN); }
                ::close(descriptor_);
                descriptor_ = -1;
            }
#endif
            return wasHeld;
        }

    private:
        /// <summary>接管另一个锁对象的状态。</summary>
        /// <param name="other">源对象。</param>
        void Adopt(FileLock& other) noexcept
        {
#if defined(_WIN32)
            handle_ = other.handle_;
            other.handle_ = nullptr;
#else
            descriptor_ = other.descriptor_;
            other.descriptor_ = -1;
#endif
            held_ = other.held_;
            other.held_ = false;
        }
    };
}
