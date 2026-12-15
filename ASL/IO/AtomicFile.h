#pragma once

// ============================================================================
//  ASL/IO/AtomicFile.h
//  原子写文件与 RAII 临时文件
//
//  解决的现实问题
//  --------------------------------------------------------------------------
//  直接 File::WriteAllText 覆盖配置/存档时，如果写到一半断电、进程被杀、
//  磁盘写满，留下的就是半截文件——下次启动直接读不出来。正确做法是
//  「同目录临时文件 → 写满 → 刷盘 → 原子替换」：
//
//      * 临时文件与目标同目录，保证 rename 在同一卷上（跨卷 rename 会退化成
//        拷贝，就不是原子的了）；
//      * 写入后 fflush + fsync/_commit，把数据真正落到磁盘再替换；
//      * 替换用 MoveFileEx(MOVEFILE_REPLACE_EXISTING) / rename()，
//        读者要么看到旧内容，要么看到完整新内容，不会看到半截。
//
//  内容
//  --------------------------------------------------------------------------
//    TempFile         —— RAII 临时文件：构造即独占创建，析构未提交即删除；
//                        Write/WriteText 全量写，Commit 原子替换到目标路径。
//    AtomicFile       —— 静态便捷入口：WriteAllBytes / WriteAllText。
//
//  约定
//  --------------------------------------------------------------------------
//  * 失败返回 false（不抛异常），具体原因仍可用 Implementation::GetLastSystemError()；
//  * 临时文件用 CREATE_NEW / O_EASL 独占创建，重名会换名字重试，不会覆盖别人的文件；
//  * 目标目录必须已存在（本模块不递归建目录）；目录不存在时直接失败。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Text/Encoding.h"
#include "File.h"
#include "FileSystem.h"
#include "Path.h"

#include <atomic>
#include <utility>
#include <cstdio>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <fcntl.h>
    #include <io.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <fcntl.h>
    #include <unistd.h>
#endif

namespace ASL::IO
{
    /// <summary>RAII 临时文件：构造即创建，析构未提交即删除。</summary>
    class TempFile final
    {
    private:
        /// <summary>文件路径。</summary>
        String path_;
        /// <summary>是否成功创建。</summary>
        bool valid_ = false;
        /// <summary>是否已提交（提交后析构不再删除）。</summary>
        bool committed_ = false;

        /// <summary>进程内单调递增计数，配合时钟构成唯一后缀。</summary>
        [[nodiscard]] static UInt32 NextSequence() noexcept
        {
            static std::atomic<UInt32> counter{0};
            return counter.fetch_add(1, std::memory_order_relaxed) + 1;
        }

        /// <summary>独占创建文件并返回 C 流；重名时返回 nullptr。</summary>
        /// <param name="path">目标路径。</param>
        /// <param name="stream">输出：文件流。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool CreateExclusive(const String& path, std::FILE*& stream)
        {
            stream = nullptr;
#if defined(_WIN32)
            const std::wstring wide = Implementation::ToNativePath(path);
            HANDLE handle = ::CreateFileW(wide.c_str(), GENERIC_WRITE, 0, nullptr,
                                          CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (handle == INVALID_HANDLE_VALUE) { return false; }
            const int descriptor = ::_open_osfhandle(
                reinterpret_cast<intptr_t>(handle), _O_BINARY | _O_WRONLY);
            if (descriptor == -1)
            {
                ::CloseHandle(handle);
                return false;
            }
            stream = ::_fdopen(descriptor, "wb");
            if (stream == nullptr)
            {
                ::_close(descriptor);
                return false;
            }
            return true;
#else
            const Implementation::NativePath native = Implementation::ToNativePath(path);
            const int descriptor = ::open(native.c_str(), O_CREAT | O_EASL | O_WRONLY, 0600);
            if (descriptor < 0) { return false; }
            stream = ::fdopen(descriptor, "wb");
            if (stream == nullptr)
            {
                ::close(descriptor);
                return false;
            }
            return true;
#endif
        }

        /// <summary>以覆盖方式打开已占位的临时文件。</summary>
        /// <param name="path">路径。</param>
        /// <returns>文件流；失败为 nullptr。</returns>
        [[nodiscard]] static std::FILE* OpenForWrite(const String& path) noexcept
        {
#if defined(_WIN32)
            std::FILE* stream = nullptr;
            if (::_wfopen_s(&stream, Implementation::ToNativePath(path).c_str(), L"wb") != 0)
            {
                return nullptr;
            }
            return stream;
#else
            return std::fopen(Implementation::ToNativePath(path).c_str(), "wb");
#endif
        }

        /// <summary>把流刷到磁盘并关闭。</summary>
        /// <param name="stream">文件流。</param>
        /// <returns>全部成功时 true。</returns>
        [[nodiscard]] static bool FlushAndClose(std::FILE* stream) noexcept
        {
            if (stream == nullptr) { return false; }
            bool ok = std::fflush(stream) == 0;
#if defined(_WIN32)
            if (ok) { ok = ::_commit(::_fileno(stream)) == 0; }
#else
            if (ok) { ok = ::fsync(::fileno(stream)) == 0; }
#endif
            if (std::fclose(stream) != 0) { ok = false; }
            return ok;
        }

        /// <summary>原子替换（调用前临时文件必须已关闭）。</summary>
        /// <param name="destination">目标路径。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool Replace(const String& source, const String& destination) noexcept
        {
#if defined(_WIN32)
            const std::wstring wideSource = Implementation::ToNativePath(source);
            const std::wstring wideDestination = Implementation::ToNativePath(destination);
            return ::MoveFileExW(wideSource.c_str(), wideDestination.c_str(),
                                 MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
            const Implementation::NativePath nativeSource = Implementation::ToNativePath(source);
            const Implementation::NativePath nativeDestination = Implementation::ToNativePath(destination);
            return ::rename(nativeSource.c_str(), nativeDestination.c_str()) == 0;
#endif
        }

        /// <summary>删除文件（忽略失败）。</summary>
        /// <param name="path">路径。</param>
        static void RemoveQuiet(const String& path) noexcept
        {
            if (path.IsEmpty()) { return; }
#if defined(_WIN32)
            ::DeleteFileW(Implementation::ToNativePath(path).c_str());
#else
            ::unlink(Implementation::ToNativePath(path).c_str());
#endif
        }

    public:
        /// <summary>在系统临时目录创建一个临时文件。</summary>
        TempFile()
            : TempFile(Path::GetTempPath(), String("xcl-"), String(".tmp"))
        {}

        /// <summary>在指定目录创建临时文件（目录必须存在）。</summary>
        /// <param name="directory">目录。</param>
        /// <param name="prefix">文件名前缀。</param>
        /// <param name="suffix">文件名后缀。</param>
        TempFile(const String& directory, const String& prefix = String("xcl-"),
                 const String& suffix = String(".tmp"))
        {
            for (UInt32 attempt = 0; attempt < 64; ++attempt)
            {
                char buffer[48] = {0};
                std::snprintf(buffer, sizeof(buffer), "%08x%08x",
                              static_cast<unsigned>(NextSequence()),
                              static_cast<unsigned>(attempt * 2654435761u + 1u));
                const String name = prefix + String(buffer) + suffix;
                const String candidate = directory.IsEmpty()
                                       ? name : Path::Combine(directory, name);
                std::FILE* stream = nullptr;
                if (!CreateExclusive(candidate, stream)) { continue; }
                // 创建即关闭：文件已占位，后续 Write 会重开覆盖
                (void)FlushAndClose(stream);
                path_ = candidate;
                valid_ = true;
                return;
            }
        }

        /// <summary>析构：未提交则删除临时文件。</summary>
        ~TempFile() { Discard(); }

        /// <summary>禁止拷贝（唯一所有权）。</summary>
        TempFile(const TempFile&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        TempFile& operator=(const TempFile&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源对象。</param>
        TempFile(TempFile&& other) noexcept
            : path_(std::move(other.path_))
            , valid_(other.valid_)
            , committed_(other.committed_)
        {
            other.valid_ = false;
            other.committed_ = true;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        TempFile& operator=(TempFile&& other) noexcept
        {
            if (this != &other)
            {
                Discard();
                path_ = std::move(other.path_);
                valid_ = other.valid_;
                committed_ = other.committed_;
                other.valid_ = false;
                other.committed_ = true;
            }
            return *this;
        }

        /// <summary>临时文件路径。</summary>
        /// <returns>路径（无效时为空）。</returns>
        [[nodiscard]] const String& PathText() const noexcept { return path_; }

        /// <summary>是否成功创建且未提交。</summary>
        /// <returns>可用时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid_ && !committed_; }

        /// <summary>全量写入字节（覆盖已有内容）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool Write(const void* data, SizeType length)
        {
            if (!IsValid()) { return false; }
            std::FILE* stream = OpenForWrite(path_);
            if (stream == nullptr) { return false; }
            bool ok = true;
            if (length > 0 && data != nullptr)
            {
                ok = std::fwrite(data, 1, length, stream) == length;
            }
            return FlushAndClose(stream) && ok;
        }

        /// <summary>全量写入文本（UTF-8，可选 BOM）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="withBom">是否写入 UTF-8 BOM。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool WriteText(const String& text, bool withBom = false)
        {
            if (!IsValid()) { return false; }
            std::FILE* stream = OpenForWrite(path_);
            if (stream == nullptr) { return false; }
            bool ok = true;
            if (withBom)
            {
                const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
                ok = std::fwrite(bom, 1, 3, stream) == 3;
            }
            if (ok && text.Length() > 0)
            {
                ok = std::fwrite(text.Data(), 1, text.Length(), stream) == text.Length();
            }
            return FlushAndClose(stream) && ok;
        }

        /// <summary>把临时文件原子替换到目标路径（目标可已存在）。</summary>
        /// <param name="destination">目标路径。</param>
        /// <returns>成功时 true；失败时临时文件保留，可继续重试或析构删除。</returns>
        [[nodiscard]] bool Commit(const String& destination)
        {
            if (!IsValid() || destination.IsEmpty()) { return false; }
            if (!Replace(path_, destination)) { return false; }
            committed_ = true;
            valid_ = false;
            return true;
        }

        /// <summary>显式删除临时文件（幂等）。</summary>
        void Discard() noexcept
        {
            if (valid_ && !committed_) { RemoveQuiet(path_); }
            valid_ = false;
        }
    };

    /// <summary>原子写文件静态入口。</summary>
    class AtomicFile final
    {
    public:
        /// <summary>原子写入字节数组。</summary>
        /// <param name="path">目标路径（目录须存在）。</param>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool WriteAllBytes(const String& path, const void* data,
                                                SizeType length)
        {
            String directory = Path::GetDirectoryName(path);
            if (directory.IsEmpty()) { directory = String("."); }
            TempFile temporary(directory, String(".xcl-"), String(".tmp"));
            if (!temporary.IsValid()) { return false; }
            if (!temporary.Write(data, length)) { return false; }
            return temporary.Commit(path);
        }

        /// <summary>原子写入文本（UTF-8，可选 BOM）。</summary>
        /// <param name="path">目标路径。</param>
        /// <param name="text">文本。</param>
        /// <param name="withBom">是否写 UTF-8 BOM。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool WriteAllText(const String& path, const String& text,
                                               bool withBom = false)
        {
            String directory = Path::GetDirectoryName(path);
            if (directory.IsEmpty()) { directory = String("."); }
            TempFile temporary(directory, String(".xcl-"), String(".tmp"));
            if (!temporary.IsValid()) { return false; }
            if (!temporary.WriteText(text, withBom)) { return false; }
            return temporary.Commit(path);
        }
    };
}
