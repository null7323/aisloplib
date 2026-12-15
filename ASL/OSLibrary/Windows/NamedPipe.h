#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/NamedPipe.h
//  命名管道（跨进程字节流 / 消息流）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 命名管道是 Windows 上最轻的跨进程通道：不需要 socket、不需要注册表，
//     名字挂在 \\.\pipe\ 命名空间里。这里封装成两个对象：
//        NamedPipeServer  —— CreateNamedPipe + ConnectNamedPipe
//        NamedPipeClient  —— CreateFile + WaitNamedPipe
//     句柄仍然走 UniqueHandle，析构即关闭。
//  2. 名字自动补前缀：传 "xcl-demo" 和传 "\\\\.\\pipe\\xcl-demo" 等价。
//  3. 读写是**同步阻塞**的（PIPE_WAIT）：Read 在没有数据时挂起，
//     直到对端写入或断开。这是管道最常用的语义；需要超时请自己在调用方
//     用线程 / 取消令牌控制，或者在传输层之上加长度前缀协议。
//  4. Read 返回 0 表示对端已关闭（ReadFile 成功但读到 0 字节），
//     返回 -1 表示真失败（用 LastError 查询原因）——这两种情况的处理方式
//     完全不同，所以不用 bool 糊在一起。
//  5. 消息模式（<c>PipeTransmissionMode::Message</c>）下每次 Read 对应
//     对端的一次 Write，边界不会粘在一起；字节模式下则是纯流。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Error.h"
    #include "Handles.h"
    #include "Internal/Api.h"

namespace ASL::OSLibrary::Windows
{
    /// <summary>管道方向。</summary>
    enum class PipeDirection : UInt32
    {
        /// <summary>只允许客户端写入、服务端读取。</summary>
        In = 0,
        /// <summary>只允许服务端写入、客户端读取。</summary>
        Out = 1,
        /// <summary>双向。</summary>
        InOut = 2,
    };

    /// <summary>传输模式。</summary>
    enum class PipeTransmissionMode : UInt32
    {
        /// <summary>字节流：没有消息边界。</summary>
        Byte = 0,
        /// <summary>消息流：每次写入对应一次读取。</summary>
        Message = 1,
    };

    /// <summary>管道创建参数。</summary>
    struct NamedPipeOptions
    {
        /// <summary>方向。</summary>
        PipeDirection Direction = PipeDirection::InOut;
        /// <summary>传输模式。</summary>
        PipeTransmissionMode Mode = PipeTransmissionMode::Byte;
        /// <summary>输入缓冲区字节数（0 表示用系统默认值）。</summary>
        UInt32 InBufferSize = 0;
        /// <summary>输出缓冲区字节数（0 表示用系统默认值）。</summary>
        UInt32 OutBufferSize = 0;
        /// <summary>默认超时（毫秒）；0 表示 50ms 的系统默认值。</summary>
        UInt32 DefaultTimeoutMilliseconds = 0;
    };

    namespace Internal
    {
        /// <summary>把用户给的名字规范成 <c>\\.\pipe\name</c>。</summary>
        /// <param name="name">管道名。</param>
        /// <returns>规范化后的名字。</returns>
        [[nodiscard]] inline std::wstring NormalizePipeName(const String& name)
        {
            std::wstring native = Widen(name);
            const std::wstring prefix = L"\\\\?\\pipe\\";
            const std::wstring shortPrefix = L"\\\\.\\pipe\\";
            if (native.compare(0, prefix.size(), prefix) == 0 ||
                native.compare(0, shortPrefix.size(), shortPrefix) == 0)
            {
                return native;
            }
            return shortPrefix + native;
        }
    }  // namespace Internal

    // ========================================================================
    //  NamedPipeServer
    // ========================================================================

    /// <summary>命名管道服务端。</summary>
    /// <remarks>
    /// 一个实例对应一次连接。要并发服务多个客户端，需要创建多个实例
    /// （<c>Create</c> 的 <c>maxInstances</c> &gt; 1）并各自调用 <c>Connect</c>。
    /// </remarks>
    class NamedPipeServer final
    {
    public:
        /// <summary>实例数上限（<c>PIPE_UNLIMITED_INSTANCES</c>）。</summary>
        static constexpr UInt32 UnlimitedInstances = 255;

        /// <summary>构造空对象。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NamedPipeServer() = default;

        /// <summary>创建命名管道实例。</summary>
        /// <param name="name">管道名（可省略 <c>\\.\pipe\</c> 前缀）。</param>
        /// <param name="options">创建参数。</param>
        /// <param name="maxInstances">最大实例数（1..255）。</param>
        /// <param name="firstInstance">是否独占名字（已存在同名管道时创建失败）。</param>
        /// <returns>服务端对象；失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedPipeServer Create(const String& name,
                                                    const NamedPipeOptions& options = NamedPipeOptions(),
                                                    UInt32 maxInstances = 1,
                                                    bool firstInstance = false)
        {
            NamedPipeServer result;
            if (name.IsEmpty())
            {
                return result;
            }

            DWORD openMode = 0;
            switch (options.Direction)
            {
                case PipeDirection::In:    openMode = PIPE_ACCESS_INBOUND; break;
                case PipeDirection::Out:   openMode = PIPE_ACCESS_OUTBOUND; break;
                default:                   openMode = PIPE_ACCESS_DUPLEX; break;
            }
            if (firstInstance)
            {
                openMode |= FILE_FLAG_FIRST_PIPE_INSTANCE;
            }

            DWORD pipeMode = (options.Mode == PipeTransmissionMode::Message)
                                 ? (PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE)
                                 : (PIPE_TYPE_BYTE | PIPE_READMODE_BYTE);
            pipeMode |= PIPE_WAIT;

            // 0 不是合法值，Win32 要求至少 1
            DWORD instances = (maxInstances == 0) ? 1u : (maxInstances > UnlimitedInstances
                                                              ? UnlimitedInstances
                                                              : maxInstances);

            const std::wstring native = Internal::NormalizePipeName(name);
            const HANDLE handle = ::CreateNamedPipeW(native.c_str(), openMode, pipeMode, instances,
                                                     options.OutBufferSize, options.InBufferSize,
                                                     options.DefaultTimeoutMilliseconds, nullptr);
            if (handle == nullptr || handle == INVALID_HANDLE_VALUE)
            {
                return result;
            }
            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return handle_.IsValid();
        }

        /// <summary>管道名。</summary>
        /// <returns>创建时传入的名字。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return name_;
        }

        /// <summary>取原始句柄。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] NativeHandle Get() const noexcept
        {
            return handle_.Get();
        }

        /// <summary>等待客户端连接（阻塞）。</summary>
        /// <returns>连接成功（或客户端早已连上）时为 true。</returns>
        /// <remarks>
        /// 没有客户端时会一直阻塞。需要可控等待请先在客户端侧连上来，
        /// 或者把本调用放到工作线程里。
        /// </remarks>
        [[nodiscard]] bool Connect() noexcept
        {
            if (!handle_.IsValid())
            {
                return false;
            }
            if (::ConnectNamedPipe(static_cast<HANDLE>(handle_.Get()), nullptr) != 0)
            {
                return true;
            }
            // 客户端在 ConnectNamedPipe 之前就完成了 CreateFile，此时返回
            // ERROR_PIPE_CONNECTED，语义上同样是"已连接"
            return Internal::LastError() == ERROR_PIPE_CONNECTED;
        }

        /// <summary>读取数据（阻塞，直到有数据或对端关闭）。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="size">最多读取的字节数。</param>
        /// <returns>读到的字节数；0 表示对端已关闭；-1 表示失败。</returns>
        [[nodiscard]] Int32 Read(void* buffer, SizeType size) noexcept
        {
            if (!handle_.IsValid() || buffer == nullptr || size == 0)
            {
                return -1;
            }
            DWORD read = 0;
            if (::ReadFile(static_cast<HANDLE>(handle_.Get()), buffer,
                           static_cast<DWORD>(size), &read, nullptr) == 0)
            {
                const UInt32 code = Internal::LastError();
                // 对端关闭：ERROR_BROKEN_PIPE / ERROR_PIPE_NOT_CONNECTED
                if (code == 109u || code == 233u)
                {
                    return 0;
                }
                return -1;
            }
            return static_cast<Int32>(read);
        }

        /// <summary>读取文本。</summary>
        /// <param name="maxBytes">最多读取的字节数。</param>
        /// <returns>读到的 UTF-8 文本；对端关闭或失败时返回空串。</returns>
        [[nodiscard]] String ReadText(SizeType maxBytes = 4096)
        {
            if (maxBytes == 0)
            {
                return String();
            }
            std::string buffer(maxBytes, '\0');
            const Int32 read = Read(buffer.data(), maxBytes);
            if (read <= 0)
            {
                return String();
            }
            return String(buffer.c_str(), static_cast<SizeType>(read));
        }

        /// <summary>写入数据。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <returns>写入的字节数；-1 表示失败。</returns>
        [[nodiscard]] Int32 Write(const void* data, SizeType size) noexcept
        {
            if (!handle_.IsValid() || data == nullptr || size == 0)
            {
                return -1;
            }
            DWORD written = 0;
            if (::WriteFile(static_cast<HANDLE>(handle_.Get()), data,
                            static_cast<DWORD>(size), &written, nullptr) == 0)
            {
                return -1;
            }
            return static_cast<Int32>(written);
        }

        /// <summary>写入文本。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>写入的字节数；-1 表示失败。</returns>
        [[nodiscard]] Int32 WriteText(const String& text) noexcept
        {
            return Write(text.CStr(), text.Length());
        }

        /// <summary>刷出缓冲区，确保对端能立刻收到。</summary>
        /// <returns>成功时为 true。</returns>
        bool Flush() noexcept
        {
            return handle_.IsValid() &&
                   ::FlushFileBuffers(static_cast<HANDLE>(handle_.Get())) != 0;
        }

        /// <summary>断开当前客户端，准备下一次 <c>Connect</c>。</summary>
        /// <returns>成功时为 true。</returns>
        bool Disconnect() noexcept
        {
            return handle_.IsValid() &&
                   ::DisconnectNamedPipe(static_cast<HANDLE>(handle_.Get())) != 0;
        }

        /// <summary>关闭管道。</summary>
        void Close() noexcept
        {
            handle_.Reset();
        }

    private:
        /// <summary>保存 <c>handle_</c> 的状态；类型与取值范围见声明。</summary>
        UniqueHandle handle_;
        /// <summary>保存 <c>name_</c> 的状态；类型与取值范围见声明。</summary>
        String name_;
    };

    // ========================================================================
    //  NamedPipeClient
    // ========================================================================

    /// <summary>命名管道客户端。</summary>
    class NamedPipeClient final
    {
    public:
        /// <summary>构造空对象。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NamedPipeClient() = default;

        /// <summary>连接命名管道服务端。</summary>
        /// <param name="name">管道名（可省略 <c>\\.\pipe\</c> 前缀）。</param>
        /// <param name="mode">期望的读取模式（消息模式下每次读对应一次写）。</param>
        /// <param name="timeoutMilliseconds">等待服务端出现的最长时间。</param>
        /// <returns>客户端对象；失败时 <c>IsValid</c> 为 false。</returns>
        [[nodiscard]] static NamedPipeClient Connect(const String& name,
                                                     PipeTransmissionMode mode = PipeTransmissionMode::Byte,
                                                     UInt32 timeoutMilliseconds = 5000)
        {
            NamedPipeClient result;
            if (name.IsEmpty())
            {
                return result;
            }

            const std::wstring native = Internal::NormalizePipeName(name);
            if (::WaitNamedPipeW(native.c_str(),
                                 static_cast<DWORD>(timeoutMilliseconds)) == 0)
            {
                return result;
            }

            const HANDLE handle = ::CreateFileW(native.c_str(),
                                                GENERIC_READ | GENERIC_WRITE,
                                                0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (handle == nullptr || handle == INVALID_HANDLE_VALUE)
            {
                return result;
            }

            if (mode == PipeTransmissionMode::Message)
            {
                DWORD readMode = PIPE_READMODE_MESSAGE;
                ::SetNamedPipeHandleState(handle, &readMode, nullptr, nullptr);
            }

            result.handle_.Reset(reinterpret_cast<NativeHandle>(handle));
            result.name_ = name;
            return result;
        }

        /// <summary>是否持有有效句柄。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return handle_.IsValid();
        }

        /// <summary>管道名。</summary>
        /// <returns>连接时传入的名字。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return name_;
        }

        /// <summary>取原始句柄。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] NativeHandle Get() const noexcept
        {
            return handle_.Get();
        }

        /// <summary>读取数据（阻塞）。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="size">最多读取的字节数。</param>
        /// <returns>读到的字节数；0 表示服务端已关闭；-1 表示失败。</returns>
        [[nodiscard]] Int32 Read(void* buffer, SizeType size) noexcept
        {
            if (!handle_.IsValid() || buffer == nullptr || size == 0)
            {
                return -1;
            }
            DWORD read = 0;
            if (::ReadFile(static_cast<HANDLE>(handle_.Get()), buffer,
                           static_cast<DWORD>(size), &read, nullptr) == 0)
            {
                const UInt32 code = Internal::LastError();
                if (code == 109u || code == 233u)
                {
                    return 0;
                }
                return -1;
            }
            return static_cast<Int32>(read);
        }

        /// <summary>读取文本。</summary>
        /// <param name="maxBytes">最多读取的字节数。</param>
        /// <returns>读到的 UTF-8 文本。</returns>
        [[nodiscard]] String ReadText(SizeType maxBytes = 4096)
        {
            if (maxBytes == 0)
            {
                return String();
            }
            std::string buffer(maxBytes, '\0');
            const Int32 read = Read(buffer.data(), maxBytes);
            if (read <= 0)
            {
                return String();
            }
            return String(buffer.c_str(), static_cast<SizeType>(read));
        }

        /// <summary>写入数据。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <returns>写入的字节数；-1 表示失败。</returns>
        [[nodiscard]] Int32 Write(const void* data, SizeType size) noexcept
        {
            if (!handle_.IsValid() || data == nullptr || size == 0)
            {
                return -1;
            }
            DWORD written = 0;
            if (::WriteFile(static_cast<HANDLE>(handle_.Get()), data,
                            static_cast<DWORD>(size), &written, nullptr) == 0)
            {
                return -1;
            }
            return static_cast<Int32>(written);
        }

        /// <summary>写入文本。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>写入的字节数；-1 表示失败。</returns>
        [[nodiscard]] Int32 WriteText(const String& text) noexcept
        {
            return Write(text.CStr(), text.Length());
        }

        /// <summary>关闭连接。</summary>
        void Close() noexcept
        {
            handle_.Reset();
        }

    private:
        /// <summary>保存 <c>handle_</c> 的状态；类型与取值范围见声明。</summary>
        UniqueHandle handle_;
        /// <summary>保存 <c>name_</c> 的状态；类型与取值范围见声明。</summary>
        String name_;
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
