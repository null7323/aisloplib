#pragma once

// ============================================================================
//  ASL/IO/Pipes/PipeStream.h
//  管道（对应 System.IO.Pipes 命名空间）
//
//  提供的类型
//  --------------------------------------------------------------------------
//    PipeDirection          In / Out / InOut
//    PipeTransmissionMode   Byte / Message
//    PipeOptions            None / Asynchronous / WriteThrough
//    PipeStream             抽象管道流（Read / Write / Flush / IsConnected）
//    AnonymousPipeServerStream / AnonymousPipeClientStream
//    NamedPipeServerStream / NamedPipeClientStream
//
//  平台实现
//  --------------------------------------------------------------------------
//    Windows : CreatePipe / CreateNamedPipeW / ConnectNamedPipe / CreateFileW
//    POSIX   : pipe() / mkfifo() + open()
//
//  使用注意
//  --------------------------------------------------------------------------
//  * 匿名管道跨进程使用时，服务端必须让客户端句柄可继承，并在 CreateProcess
//    时传 InheritHandles = true（ProcessStartInfo 已提供该开关）；
//  * 命名管道在 POSIX 上用 FIFO 实现，名字会被映射到系统临时目录下的文件，
//    两端必须使用相同的名字；
//  * 所有管道都不支持定位（CanSeek == false）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Time/TimeSpan.h"
#include "../FileSystem.h"
#include "../Path.h"
#include "../Stream.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../../Internal/WindowsAnsiMapping.h"
#else
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <sys/types.h>
    #include <unistd.h>
#endif

namespace ASL::IO::Pipes
{
    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>类型 <c>PipeDirection</c>：职责与用法见下列公开成员。</summary>
    enum class PipeDirection : UInt8
    {
        /// <summary>枚举值 <c>In</c>。</summary>
        In = 1,
        /// <summary>枚举值 <c>Out</c>。</summary>
        Out = 2,
        /// <summary>枚举值 <c>InOut</c>。</summary>
        InOut = 3
    };

    /// <summary>类型 <c>PipeTransmissionMode</c>：职责与用法见下列公开成员。</summary>
    enum class PipeTransmissionMode : UInt8
    {
        /// <summary>枚举值 <c>Byte</c>。</summary>
        Byte = 0,
        /// <summary>枚举值 <c>Message</c>。</summary>
        Message = 1
    };

    /// <summary>类型 <c>PipeOptions</c>：职责与用法见下列公开成员。</summary>
    enum class PipeOptions : Int32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Asynchronous</c>。</summary>
        Asynchronous = 1,
        /// <summary>枚举值 <c>WriteThrough</c>。</summary>
        WriteThrough = 2
    };

    // ---- PipeDirectionExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>PipeDirectionExtensions</c>：职责与用法见下列公开成员。</summary>
    class PipeDirectionExtensions
    {
    public:
    /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
    /// <param name="direction">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] static inline bool CanRead(PipeDirection direction) noexcept
    {
        return direction == PipeDirection::In || direction == PipeDirection::InOut;
    }

    /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
    /// <param name="direction">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] static inline bool CanWrite(PipeDirection direction) noexcept
    {
        return direction == PipeDirection::Out || direction == PipeDirection::InOut;
    }
    };

    // ========================================================================
    //  PipeStream
    // ========================================================================
    /// <summary>类型 <c>PipeStream</c>：职责与用法见下列公开成员。</summary>
    class PipeStream : public Stream
    {
    protected:
        IntPtr nativeHandle;     ///< Windows: HANDLE，POSIX: fd
        /// <summary>保存 <c>pipeDirection</c> 的状态；类型与取值范围见声明。</summary>
        PipeDirection pipeDirection;
        /// <summary>保存 <c>connected</c> 的状态；类型与取值范围见声明。</summary>
        bool connected;

        /// <summary>提供 <c>HandleValid</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HandleValid() const noexcept
        {
#if defined(_WIN32)
            return nativeHandle != 0 && nativeHandle != reinterpret_cast<IntPtr>(INVALID_HANDLE_VALUE);
#else
            return nativeHandle >= 0;
#endif
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ResetHandle() noexcept
        {
#if defined(_WIN32)
            nativeHandle = 0;
#else
            nativeHandle = -1;
#endif
            connected = false;
        }

    public:
        /// <summary>提供 <c>PipeStream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="direction">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PipeStream(PipeDirection direction) noexcept
            : nativeHandle(0)
            , pipeDirection(direction)
            , connected(false)
        {
#if !defined(_WIN32)
            nativeHandle = -1;
#endif
        }

        /// <summary>提供 <c>~PipeStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~PipeStream() override
        {
            CloseHandle();
        }

        /// <summary>构造 <c>PipeStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const PipeStream&amp;</c>。</param>
        PipeStream(const PipeStream&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        PipeStream& operator=(const PipeStream&) = delete;

        // --------------------------------------------------------------------
        // 状态
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Direction</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] PipeDirection Direction() const noexcept
        {
            return pipeDirection;
        }

        /// <summary>判断 <c>IsConnected</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsConnected() const noexcept
        {
            return connected;
        }

        /// <summary>提供 <c>NativeHandle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IntPtr NativeHandle() const noexcept
        {
            return nativeHandle;
        }

        /// <summary>阻塞直到对端把缓冲区读空（Windows 语义；POSIX 上等同于 Flush）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WaitForPipeDrain()
        {
#if defined(_WIN32)
            if (HandleValid())
            {
                (void)::FlushFileBuffers(reinterpret_cast<HANDLE>(nativeHandle));
            }
#else
            Flush();
#endif
        }

        /// <summary>执行 <c>CloseHandle</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CloseHandle() noexcept
        {
            if (HandleValid())
            {
#if defined(_WIN32)
                ::CloseHandle(reinterpret_cast<HANDLE>(nativeHandle));
#else
                ::close(static_cast<int>(nativeHandle));
#endif
            }
            ResetHandle();
        }

        // --------------------------------------------------------------------
        //  Stream 覆写
        // --------------------------------------------------------------------
        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return HandleValid() && Pipes::PipeDirectionExtensions::CanRead(pipeDirection);
        }

        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return HandleValid() && Pipes::PipeDirectionExtensions::CanWrite(pipeDirection);
        }

        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return false;
        }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return -1;
        }

        /// <summary>函数 <c>SetPosition</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override
        {
            return false;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return -1;
        }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            if (!CanRead())
            {
                return StreamError;
            }
#if defined(_WIN32)
            DWORD read = 0;
            if (::ReadFile(reinterpret_cast<HANDLE>(nativeHandle), buffer,
                           static_cast<DWORD>(capacity), &read, nullptr) == 0)
            {
                // 对端关闭管道：视为到达末尾，而不是硬错误
                if (::GetLastError() == ERROR_BROKEN_PIPE)
                {
                    return StreamEnd;
                }
                return StreamError;
            }
            return static_cast<Int64>(read);
#else
            ssize_t read = ::read(static_cast<int>(nativeHandle), buffer, capacity);
            if (read < 0)
            {
                return StreamError;
            }
            return static_cast<Int64>(read);
#endif
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (!CanWrite())
            {
                return StreamError;
            }
#if defined(_WIN32)
            DWORD written = 0;
            if (::WriteFile(reinterpret_cast<HANDLE>(nativeHandle), buffer,
                            static_cast<DWORD>(length), &written, nullptr) == 0)
            {
                return StreamError;
            }
            return static_cast<Int64>(written);
#else
            ssize_t written = ::write(static_cast<int>(nativeHandle), buffer, length);
            if (written < 0)
            {
                return StreamError;
            }
            return static_cast<Int64>(written);
#endif
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            if (!HandleValid())
            {
                return false;
            }
#if defined(_WIN32)
            return ::FlushFileBuffers(reinterpret_cast<HANDLE>(nativeHandle)) != 0;
#else
            return true;
#endif
        }

        /// <summary>函数 <c>Seek</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  offset</c>。</param>
        /// <param name="arg2">输入参数 <c>int  origin</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return StreamError;
        }

        /// <summary>读满 length 字节或对端关闭；返回实际读取数</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 ReadBlock(void* buffer, SizeType length)
        {
            Byte* cursor = static_cast<Byte*>(buffer);
            SizeType remaining = length;
            while (remaining > 0)
            {
                Int64 read = Read(cursor, remaining);
                if (read <= 0)
                {
                    break;
                }
                cursor += read;
                remaining -= static_cast<SizeType>(read);
            }
            return static_cast<Int64>(length - remaining);
        }
    };

    // ========================================================================
    //  AnonymousPipeServerStream
    // ========================================================================
    /// <summary>类型 <c>AnonymousPipeServerStream</c>：职责与用法见下列公开成员。</summary>
    class AnonymousPipeServerStream final : public PipeStream
    {
    private:
        /// <summary>保存 <c>clientHandle</c> 的状态；类型与取值范围见声明。</summary>
        IntPtr clientHandle;
        /// <summary>保存 <c>clientHandleOwned</c> 的状态；类型与取值范围见声明。</summary>
        bool clientHandleOwned;

    public:
        /// <summary>direction 表示"服务端的方向"：Out = 服务端写、客户端读</summary>
        explicit AnonymousPipeServerStream(PipeDirection direction,
                                           SizeType bufferSize = 4096)
            : PipeStream(direction)
            , clientHandle(0)
            , clientHandleOwned(false)
        {
#if defined(_WIN32)
            SECURITY_ATTRIBUTES attributes{};
            attributes.nLength = sizeof(attributes);
            attributes.bInheritHandle = 1;
            attributes.lpSecurityDescriptor = nullptr;

            HANDLE readPipe = nullptr;
            HANDLE writePipe = nullptr;
            if (::CreatePipe(&readPipe, &writePipe, &attributes, static_cast<DWORD>(bufferSize)) == 0)
            {
                Runtime::ThrowHelpers::ThrowIo("CreatePipe failed");
            }
            if (direction == PipeDirection::Out)
            {
                nativeHandle = reinterpret_cast<IntPtr>(writePipe);
                clientHandle = reinterpret_cast<IntPtr>(readPipe);
            }
            else
            {
                nativeHandle = reinterpret_cast<IntPtr>(readPipe);
                clientHandle = reinterpret_cast<IntPtr>(writePipe);
            }
            clientHandleOwned = true;
            connected = true;
#else
            (void)bufferSize;
            int descriptors[2] = { -1, -1 };
            if (::pipe(descriptors) != 0)
            {
                Runtime::ThrowHelpers::ThrowIo("pipe() failed");
            }
            if (direction == PipeDirection::Out)
            {
                nativeHandle = descriptors[1];
                clientHandle = descriptors[0];
            }
            else
            {
                nativeHandle = descriptors[0];
                clientHandle = descriptors[1];
            }
            clientHandleOwned = true;
            connected = true;
#endif
        }

        /// <summary>提供 <c>~AnonymousPipeServerStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~AnonymousPipeServerStream() override
        {
            DisposeLocalCopyOfClientHandle();
        }

        /// <summary>客户端句柄的字符串形式（可传给子进程）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetClientHandleAsString() const
        {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%lld",
                          static_cast<long long>(reinterpret_cast<NativeInteger>(clientHandle)));
            return String(buffer);
        }

        /// <summary>关闭服务端持有的客户端句柄副本；关掉之后管道只由客户端持有</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DisposeLocalCopyOfClientHandle() noexcept
        {
            if (!clientHandleOwned)
            {
                return;
            }
#if defined(_WIN32)
            if (clientHandle != 0)
            {
                ::CloseHandle(reinterpret_cast<HANDLE>(clientHandle));
            }
#else
            if (clientHandle >= 0)
            {
                ::close(static_cast<int>(clientHandle));
            }
#endif
            clientHandle = 0;
            clientHandleOwned = false;
        }
    };

    // ========================================================================
    //  AnonymousPipeClientStream
    // ========================================================================
    /// <summary>类型 <c>AnonymousPipeClientStream</c>：职责与用法见下列公开成员。</summary>
    class AnonymousPipeClientStream final : public PipeStream
    {
    public:
        /// <summary>提供 <c>AnonymousPipeClientStream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="direction">其类型与用途由方法签名决定。</param>
        /// <param name="handleString">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        AnonymousPipeClientStream(PipeDirection direction, const String& handleString)
            : PipeStream(direction)
        {
            if (handleString.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgument("Empty pipe handle", "handleString");
            }
            IntPtr handle = reinterpret_cast<IntPtr>(static_cast<NativeInteger>(std::strtoll(handleString.CStr(), nullptr, 10)));
#if defined(_WIN32)
            if (handle == 0)
            {
                Runtime::ThrowHelpers::ThrowIo("Invalid pipe handle");
            }
            nativeHandle = handle;
#else
            if (handle < 0)
            {
                Runtime::ThrowHelpers::ThrowIo("Invalid pipe handle");
            }
            nativeHandle = handle;
#endif
            connected = true;
        }
    };

    // ========================================================================
    //  NamedPipeServerStream
    // ========================================================================
    /// <summary>类型 <c>NamedPipeServerStream</c>：职责与用法见下列公开成员。</summary>
    class NamedPipeServerStream final : public PipeStream
    {
    private:
        /// <summary>保存 <c>pipeName</c> 的状态；类型与取值范围见声明。</summary>
        String pipeName;
        /// <summary>保存 <c>transmissionMode</c> 的状态；类型与取值范围见声明。</summary>
        PipeTransmissionMode transmissionMode;
        [[maybe_unused]] bool asyncMode;
#if !defined(_WIN32)
        String fifoPath;

        /// <summary>POSIX：把管道名映射到临时目录下的 FIFO 文件</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String BuildFifoPath(const String& name)
        {
            String directory = Path::Combine(Path::GetTempPath(), String("xcl-pipes"));
            (void)Directory::CreateDirectory(directory);
            return Path::Combine(directory, name);
        }
#endif

    public:
        /// <summary>maxInstances = -1 表示系统上限（255）</summary>
        NamedPipeServerStream(const String& name, PipeDirection direction,
                              Int32 maxInstances = 1,
                              PipeTransmissionMode mode = PipeTransmissionMode::Byte,
                              PipeOptions options = PipeOptions::None,
                              SizeType inBufferSize = 4096,
                              SizeType outBufferSize = 4096)
            : PipeStream(direction)
            , pipeName(name)
            , transmissionMode(mode)
            , asyncMode((static_cast<Int32>(options) & static_cast<Int32>(PipeOptions::Asynchronous)) != 0)
        {
            if (name.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgument("Pipe name must not be empty", "name");
            }
#if defined(_WIN32)
            String fullName = String("\\\\.\\pipe\\") + name;
            DWORD openMode = 0;
            switch (direction)
            {
            case PipeDirection::In:
                openMode = PIPE_ACCESS_INBOUND;
                break;
            case PipeDirection::Out:
                openMode = PIPE_ACCESS_OUTBOUND;
                break;
            default:
                openMode = PIPE_ACCESS_DUPLEX;
                break;
            }
            if (asyncMode)
            {
                openMode |= FILE_FLAG_OVERLAPPED;
            }
            DWORD pipeMode = (mode == PipeTransmissionMode::Message) ? PIPE_TYPE_MESSAGE : PIPE_TYPE_BYTE;
            pipeMode |= PIPE_READMODE_BYTE | PIPE_WAIT;

            std::wstring nativeName = Implementation::ToNativePath(fullName);
            HANDLE handle = ::CreateNamedPipeW(
                nativeName.c_str(), openMode, pipeMode,
                maxInstances <= 0 ? PIPE_UNLIMITED_INSTANCES : static_cast<DWORD>(maxInstances),
                static_cast<DWORD>(outBufferSize), static_cast<DWORD>(inBufferSize), 0, nullptr);
            if (handle == INVALID_HANDLE_VALUE)
            {
                Runtime::ThrowHelpers::ThrowIo("CreateNamedPipe failed");
            }
            nativeHandle = reinterpret_cast<IntPtr>(handle);
#else
            (void)maxInstances;
            (void)inBufferSize;
            (void)outBufferSize;
            fifoPath = BuildFifoPath(name);
            ::unlink(fifoPath.CStr());
            if (::mkfifo(fifoPath.CStr(), 0600) != 0)
            {
                Runtime::ThrowHelpers::ThrowIo("mkfifo failed");
            }
#endif
        }

        /// <summary>提供 <c>~NamedPipeServerStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~NamedPipeServerStream() override
        {
            CloseHandle();
#if !defined(_WIN32)
            if (!fifoPath.IsEmpty())
            {
                ::unlink(fifoPath.CStr());
            }
#endif
        }

        /// <summary>提供 <c>PipeName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& PipeName() const noexcept
        {
            return pipeName;
        }

        /// <summary>提供 <c>TransmissionMode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] PipeTransmissionMode TransmissionMode() const noexcept
        {
            return transmissionMode;
        }

        /// <summary>阻塞等待客户端连接</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WaitForConnection()
        {
#if defined(_WIN32)
            if (::ConnectNamedPipe(reinterpret_cast<HANDLE>(nativeHandle), nullptr) == 0)
            {
                DWORD error = ::GetLastError();
                if (error != ERROR_PIPE_CONNECTED)
                {
                    Runtime::ThrowHelpers::ThrowIo("ConnectNamedPipe failed");
                }
            }
            connected = true;
#else
            int flags = PipeDirectionExtensions::CanRead(pipeDirection) ? O_RDONLY : O_WRONLY;
            int descriptor = ::open(fifoPath.CStr(), flags);
            if (descriptor < 0)
            {
                Runtime::ThrowHelpers::ThrowIo("open(fifo) failed");
            }
            nativeHandle = descriptor;
            connected = true;
#endif
        }

        /// <summary>带超时的等待；超时返回 false</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool WaitForConnection(Time::TimeSpan timeout)
        {
#if defined(_WIN32)
            if (!asyncMode)
            {
                // 非异步模式无法在同一个 API 里做超时，退化为轮询
                Int64 waited = 0;
                Int64 step = 10;
                while (waited <= timeout.TotalMilliseconds())
                {
                    if (::ConnectNamedPipe(reinterpret_cast<HANDLE>(nativeHandle), nullptr) != 0 ||
                        ::GetLastError() == ERROR_PIPE_CONNECTED)
                    {
                        connected = true;
                        return true;
                    }
                    ::Sleep(static_cast<DWORD>(step));
                    waited += step;
                }
                return false;
            }

            OVERLAPPED overlapped{};
            overlapped.hEvent = ::CreateEventW(nullptr, 1, 0, nullptr);
            BOOL started = ::ConnectNamedPipe(reinterpret_cast<HANDLE>(nativeHandle), &overlapped);
            DWORD error = started ? ERROR_SUCCESS : ::GetLastError();
            if (error == ERROR_PIPE_CONNECTED)
            {
                ::CloseHandle(overlapped.hEvent);
                connected = true;
                return true;
            }
            if (error != ERROR_IO_PENDING && error != ERROR_SUCCESS)
            {
                ::CloseHandle(overlapped.hEvent);
                return false;
            }
            DWORD wait = ::WaitForSingleObject(overlapped.hEvent,
                                               timeout.Ticks() < 0 ? INFINITE
                                                                   : static_cast<DWORD>(timeout.TotalMilliseconds()));
            ::CloseHandle(overlapped.hEvent);
            if (wait == WAIT_OBJECT_0)
            {
                connected = true;
                return true;
            }
            ::CancelIo(reinterpret_cast<HANDLE>(nativeHandle));
            return false;
#else
            (void)timeout;
            WaitForConnection();
            return true;
#endif
        }

        /// <summary>提供 <c>Disconnect</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Disconnect()
        {
#if defined(_WIN32)
            if (HandleValid())
            {
                (void)::DisconnectNamedPipe(reinterpret_cast<HANDLE>(nativeHandle));
            }
            connected = false;
#else
            CloseHandle();
#endif
        }
    };

    // ========================================================================
    //  NamedPipeClientStream
    // ========================================================================
    /// <summary>类型 <c>NamedPipeClientStream</c>：职责与用法见下列公开成员。</summary>
    class NamedPipeClientStream final : public PipeStream
    {
    private:
        /// <summary>保存 <c>serverName</c> 的状态；类型与取值范围见声明。</summary>
        String serverName;
        /// <summary>保存 <c>pipeName</c> 的状态；类型与取值范围见声明。</summary>
        String pipeName;
#if !defined(_WIN32)
        String fifoPath;
#endif

    public:
        /// <summary>serverName 为空或 "." 表示本机</summary>
        NamedPipeClientStream(const String& serverName, const String& name,
                              PipeDirection direction)
            : PipeStream(direction)
            , serverName(serverName.IsEmpty() ? String(".") : serverName)
            , pipeName(name)
        {
#if !defined(_WIN32)
            String directory = Path::Combine(Path::GetTempPath(), String("xcl-pipes"));
            fifoPath = Path::Combine(directory, name);
#endif
        }

        /// <summary>提供 <c>NamedPipeClientStream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="direction">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NamedPipeClientStream(const String& name, PipeDirection direction)
            : NamedPipeClientStream(String("."), name, direction)
        {}

        /// <summary>连接服务端；timeoutMilliseconds &lt; 0 表示无限等待</summary>
        /// <param name="timeoutMilliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Connect(Int64 timeoutMilliseconds = -1)
        {
#if defined(_WIN32)
            String fullName = (serverName == String("."))
                                  ? String("\\\\.") + String("\\pipe\\") + pipeName
                                  : String("\\\\") + serverName + String("\\pipe\\") + pipeName;
            std::wstring nativeName = Implementation::ToNativePath(fullName);

            DWORD access = 0;
            switch (pipeDirection)
            {
            case PipeDirection::In:
                access = GENERIC_READ;
                break;
            case PipeDirection::Out:
                access = GENERIC_WRITE;
                break;
            default:
                access = GENERIC_READ | GENERIC_WRITE;
                break;
            }

            Int64 waited = 0;
            while (true)
            {
                HANDLE handle = ::CreateFileW(nativeName.c_str(), access, 0, nullptr,
                                              OPEN_EXISTING, 0, nullptr);
                if (handle != INVALID_HANDLE_VALUE)
                {
                    nativeHandle = reinterpret_cast<IntPtr>(handle);
                    connected = true;
                    return;
                }
                if (::GetLastError() != ERROR_PIPE_BUSY)
                {
                    Runtime::ThrowHelpers::ThrowIo("Could not open named pipe");
                }
                if (timeoutMilliseconds >= 0 && waited >= timeoutMilliseconds)
                {
                    Runtime::ThrowHelper::Throw<Runtime::TimeoutException>(
                        String("Timed out connecting to pipe"));
                }
                if (::WaitNamedPipeW(nativeName.c_str(), 50) == 0)
                {
                    ::Sleep(10);
                }
                waited += 50;
            }
#else
            (void)timeoutMilliseconds;
            int flags = PipeDirectionExtensions::CanRead(pipeDirection) ? O_RDONLY : O_WRONLY;
            int descriptor = ::open(fifoPath.CStr(), flags);
            if (descriptor < 0)
            {
                Runtime::ThrowHelpers::ThrowIo("Could not open named pipe (FIFO)");
            }
            nativeHandle = descriptor;
            connected = true;
#endif
        }
    };
}  // namespace ASL::IO::Pipes
