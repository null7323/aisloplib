#pragma once

// ============================================================================
//  ASL/Network/SocketPlatform.h
//  套接字平台层：屏蔽 Winsock / POSIX 的差异
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 本文件是整个网络模块唯一直接接触系统头文件的地方，
//     上层（IPAddress / Socket / Tcp* / Udp* / Dns）只依赖这里的抽象。
//  2. Windows 上 Winsock 需要一次性初始化（WSAStartup），这里用
//     函数内静态对象完成，天然线程安全且不产生初始化顺序问题。
//  3. 错误码统一翻译为 SocketError 枚举，避免上层到处写
//     WSAGetLastError / errno 的条件编译。
// ============================================================================

#include "../Core/Types.h"

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <arpa/inet.h>
    #include <cerrno>
    #include <fcntl.h>
    #include <netdb.h>
    #include <netinet/in.h>
    #include <netinet/tcp.h>
    #include <sys/select.h>
    #include <sys/socket.h>
    #include <sys/types.h>
    #include <unistd.h>
#endif

namespace ASL::Network
{
    // ------------------------------------------------------------------------
    // 套接字错误码
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>SocketError</c>：职责与用法见下列公开成员。</summary>
    enum class SocketError : Int32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,               // 成功
        /// <summary>枚举值 <c>WouldBlock</c>。</summary>
        WouldBlock = 1,         // 非阻塞模式下暂时不可读写
        /// <summary>枚举值 <c>TimedOut</c>。</summary>
        TimedOut = 2,           // 超时
        /// <summary>枚举值 <c>ConnectionReset</c>。</summary>
        ConnectionReset = 3,    // 连接被对端重置
        /// <summary>枚举值 <c>ConnectionAborted</c>。</summary>
        ConnectionAborted = 4,  // 本地中止
        /// <summary>枚举值 <c>ConnectionRefused</c>。</summary>
        ConnectionRefused = 5,  // 对端拒绝（端口未监听）
        /// <summary>枚举值 <c>NotConnected</c>。</summary>
        NotConnected = 6,       // 套接字未连接
        /// <summary>枚举值 <c>AddressInUse</c>。</summary>
        AddressInUse = 7,       // 地址 / 端口已被占用
        /// <summary>枚举值 <c>AddressNotAvailable</c>。</summary>
        AddressNotAvailable = 8,
        /// <summary>枚举值 <c>NetworkUnreachable</c>。</summary>
        NetworkUnreachable = 9,
        /// <summary>枚举值 <c>HostUnreachable</c>。</summary>
        HostUnreachable = 10,
        /// <summary>枚举值 <c>InvalidArgument</c>。</summary>
        InvalidArgument = 11,
        /// <summary>枚举值 <c>NotSupported</c>。</summary>
        NotSupported = 12,
        /// <summary>枚举值 <c>OutOfMemory</c>。</summary>
        OutOfMemory = 13,
        /// <summary>枚举值 <c>PermissionDenied</c>。</summary>
        PermissionDenied = 14,
        /// <summary>枚举值 <c>Interrupted</c>。</summary>
        Interrupted = 15,       // 被信号打断，可重试
        /// <summary>枚举值 <c>Closed</c>。</summary>
        Closed = 16,            // 连接正常关闭
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 99
    };

    /// <summary>地址族（数值与系统保持一致，便于直接转换）</summary>
    enum class AddressFamily : Int32
    {
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = -1,
        /// <summary>枚举值 <c>Unspecified</c>。</summary>
        Unspecified = 0,       // DnsEndPoint 默认族（.NET AddressFamily.Unspecified）
        /// <summary>枚举值 <c>InterNetwork</c>。</summary>
        InterNetwork = 2,      // IPv4
        /// <summary>枚举值 <c>InterNetworkV6</c>。</summary>
        InterNetworkV6 = 23    // IPv6
    };

    /// <summary>套接字类型</summary>
    enum class SocketType : Int32
    {
        /// <summary>枚举值 <c>Stream</c>。</summary>
        Stream = 1,   // TCP
        /// <summary>枚举值 <c>Datagram</c>。</summary>
        Datagram = 2  // UDP
    };

    /// <summary>关闭方向</summary>
    enum class SocketShutdown : Int32
    {
        /// <summary>枚举值 <c>Receive</c>。</summary>
        Receive = 0,
        /// <summary>枚举值 <c>Send</c>。</summary>
        Send = 1,
        /// <summary>枚举值 <c>Both</c>。</summary>
        Both = 2
    };

    /// <summary>原生套接字句柄类型</summary>
#if defined(_WIN32)
    /// <summary>别名 <c>NativeSocket</c>：等价于声明中的目标类型。</summary>
    using NativeSocket = SOCKET;
    /// <summary>保存 <c>InvalidSocket</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr NativeSocket InvalidSocket = INVALID_SOCKET;
#else
    /// <summary>别名 <c>NativeSocket</c>：等价于声明中的目标类型。</summary>
    using NativeSocket = int;
    /// <summary>保存 <c>InvalidSocket</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr NativeSocket InvalidSocket = -1;
#endif

    /// <summary>一次 I/O 的结果：成功时 Error == None，Transferred 为字节数</summary>
    struct IoStatus
    {
        /// <summary>保存 <c>Transferred</c> 的状态；类型与取值范围见声明。</summary>
        SizeType Transferred;
        /// <summary>保存 <c>Error</c> 的状态；类型与取值范围见声明。</summary>
        SocketError Error;

        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return Error == SocketError::None;
        }

        /// <summary>判断 <c>IsSuccess</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSuccess() const noexcept
        {
            return Error == SocketError::None;
        }

        /// <summary>判断 <c>IsClosed</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsClosed() const noexcept
        {
            return Error == SocketError::Closed;
        }
    };

    // ========================================================================
    //  平台原语
    // ========================================================================
    namespace Implementation
    {
        /// <summary>Winsock 启动器：仅在 Windows 上有实际动作</summary>
        struct SocketRuntime
        {
            /// <summary>提供 <c>SocketRuntime</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            SocketRuntime() noexcept
            {
#if defined(_WIN32)
                WSADATA data;
                if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
                {
                    started = false;
                }
#endif
            }

            /// <summary>提供 <c>~SocketRuntime</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~SocketRuntime()
            {
#if defined(_WIN32)
                if (started)
                {
                    WSACleanup();
                }
#endif
            }

            /// <summary>保存 <c>started</c> 的状态；类型与取值范围见声明。</summary>
            bool started = true;
        };

        /// <summary>保证网络子系统已初始化（进程内只执行一次）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void EnsureInitialized() noexcept
        {
            static SocketRuntime runtime;
            (void)runtime;
        }

        /// <summary>取最近一次系统错误码</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int32 GetLastSystemError() noexcept
        {
#if defined(_WIN32)
            return static_cast<Int32>(WSAGetLastError());
#else
            return errno;
#endif
        }

        /// <summary>系统错误码 -&gt; SocketError</summary>
        /// <param name="code">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline SocketError TranslateError(Int32 code) noexcept
        {
            switch (code)
            {
            case 0:
                return SocketError::None;
#if defined(_WIN32)
            case WSAEWOULDBLOCK:
                return SocketError::WouldBlock;
            case WSAETIMEDOUT:
                return SocketError::TimedOut;
            case WSAECONNRESET:
                return SocketError::ConnectionReset;
            case WSAECONNABORTED:
                return SocketError::ConnectionAborted;
            case WSAECONNREFUSED:
                return SocketError::ConnectionRefused;
            case WSAENOTCONN:
                return SocketError::NotConnected;
            case WSAEADDRINUSE:
                return SocketError::AddressInUse;
            case WSAEADDRNOTAVAIL:
                return SocketError::AddressNotAvailable;
            case WSAENETUNREACH:
                return SocketError::NetworkUnreachable;
            case WSAEHOSTUNREACH:
                return SocketError::HostUnreachable;
            case WSAEINVAL:
                return SocketError::InvalidArgument;
            case WSAEAFNOSUPPORT:
            case WSAEPROTONOSUPPORT:
            case WSAESOCKTNOSUPPORT:
                return SocketError::NotSupported;
            case WSAENOBUFS:
                return SocketError::OutOfMemory;
            case WSAEACCES:
                return SocketError::PermissionDenied;
            case WSAEINTR:
                return SocketError::Interrupted;
#else
            case EWOULDBLOCK:
            case EAGAIN:
                return SocketError::WouldBlock;
            case ETIMEDOUT:
                return SocketError::TimedOut;
            case ECONNRESET:
                return SocketError::ConnectionReset;
            case ECONNABORTED:
                return SocketError::ConnectionAborted;
            case ECONNREFUSED:
                return SocketError::ConnectionRefused;
            case ENOTCONN:
                return SocketError::NotConnected;
            case EADDRINUSE:
                return SocketError::AddressInUse;
            case EADDRNOTAVAIL:
                return SocketError::AddressNotAvailable;
            case ENETUNREACH:
                return SocketError::NetworkUnreachable;
            case EHOSTUNREACH:
                return SocketError::HostUnreachable;
            case EINVAL:
                return SocketError::InvalidArgument;
            case EAFNOSUPPORT:
            case EPROTONOSUPPORT:
                return SocketError::NotSupported;
            case ENOBUFS:
            case ENOMEM:
                return SocketError::OutOfMemory;
            case EACCES:
            case EPERM:
                return SocketError::PermissionDenied;
            case EINTR:
                return SocketError::Interrupted;
#endif
            default:
                return SocketError::Unknown;
            }
        }

        /// <summary>关闭套接字</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void CloseSocket(NativeSocket handle) noexcept
        {
            if (handle == InvalidSocket)
            {
                return;
            }
#if defined(_WIN32)
            ::closesocket(handle);
#else
            ::close(handle);
#endif
        }

        /// <summary>创建套接字</summary>
        [[nodiscard]] inline NativeSocket CreateSocket(AddressFamily family, SocketType type,
                                                       Int32 protocol = 0) noexcept
        {
            EnsureInitialized();
            int nativeFamily = static_cast<int>(family);
            int nativeType = static_cast<int>(type);
#if defined(_WIN32)
            return ::socket(nativeFamily, nativeType, protocol);
#else
            // POSIX 上 SOCK_STREAM / SOCK_DGRAM 的数值与这里一致，但仍显式映射以免依赖 ABI
            int posixType = (type == SocketType::Stream) ? SOCK_STREAM : SOCK_DGRAM;
            return ::socket(nativeFamily, posixType, protocol);
#endif
        }

        /// <summary>设置阻塞 / 非阻塞</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <param name="blocking">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline SocketError SetBlocking(NativeSocket handle, bool blocking) noexcept
        {
#if defined(_WIN32)
            u_long mode = blocking ? 0UL : 1UL;
            if (::ioctlsocket(handle, FIONBIO, &mode) != 0)
            {
                return TranslateError(GetLastSystemError());
            }
            return SocketError::None;
#else
            int flags = ::fcntl(handle, F_GETFL, 0);
            if (flags < 0)
            {
                return TranslateError(GetLastSystemError());
            }
            flags = blocking ? (flags & ~O_NONBLOCK) : (flags | O_NONBLOCK);
            if (::fcntl(handle, F_SETFL, flags) < 0)
            {
                return TranslateError(GetLastSystemError());
            }
            return SocketError::None;
#endif
        }

        /// <summary>设置收发超时（毫秒；负数表示无限等待）</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <param name="receive">其类型与用途由方法签名决定。</param>
        /// <param name="timeoutMilliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline SocketError SetSocketTimeout(NativeSocket handle, bool receive, Int32 timeoutMilliseconds) noexcept
        {
#if defined(_WIN32)
            DWORD value = (timeoutMilliseconds < 0) ? 0UL : static_cast<DWORD>(timeoutMilliseconds);
            int option = receive ? SO_RCVTIMEO : SO_SNDTIMEO;
            if (::setsockopt(handle, SOL_SOCKET, option,
                             reinterpret_cast<const char*>(&value), sizeof(value)) != 0)
            {
                return TranslateError(GetLastSystemError());
            }
            return SocketError::None;
#else
            timeval value{};
            if (timeoutMilliseconds >= 0)
            {
                value.tv_sec = timeoutMilliseconds / 1000;
                value.tv_usec = (timeoutMilliseconds % 1000) * 1000;
            }
            int option = receive ? SO_RCVTIMEO : SO_SNDTIMEO;
            if (::setsockopt(handle, SOL_SOCKET, option, &value, sizeof(value)) != 0)
            {
                return TranslateError(GetLastSystemError());
            }
            return SocketError::None;
#endif
        }

        /// <summary>设置整型套接字选项</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <param name="option">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline SocketError SetIntOption(NativeSocket handle, Int32 level, Int32 option, Int32 value) noexcept
        {
#if defined(_WIN32)
            if (::setsockopt(handle, level, option,
                             reinterpret_cast<const char*>(&value), sizeof(value)) != 0)
            {
                return TranslateError(GetLastSystemError());
            }
#else
            if (::setsockopt(handle, level, option, &value, sizeof(value)) != 0)
            {
                return TranslateError(GetLastSystemError());
            }
#endif
            return SocketError::None;
        }

        /// <summary>读取整型套接字选项</summary>
        [[nodiscard]] inline SocketError GetIntOption(NativeSocket handle, Int32 level, Int32 option,
                                                      Int32& value) noexcept
        {
#if defined(_WIN32)
            int length = static_cast<int>(sizeof(value));
            if (::getsockopt(handle, level, option, reinterpret_cast<char*>(&value), &length) != 0)
            {
                return TranslateError(GetLastSystemError());
            }
#else
            socklen_t length = static_cast<socklen_t>(sizeof(value));
            if (::getsockopt(handle, level, option, &value, &length) != 0)
            {
                return TranslateError(GetLastSystemError());
            }
#endif
            return SocketError::None;
        }

        /// <summary>
        /// 等待套接字可读 / 可写（select 封装）
        /// 返回 None 表示就绪，TimedOut 表示超时
        /// </summary>
        [[nodiscard]] inline SocketError WaitSocket(NativeSocket handle, bool forRead,
                                                    bool forWrite, Int32 timeoutMilliseconds) noexcept
        {
            fd_set readSet;
            fd_set writeSet;
            FD_ZERO(&readSet);
            FD_ZERO(&writeSet);
            if (forRead)
            {
                FD_SET(handle, &readSet);
            }
            if (forWrite)
            {
                FD_SET(handle, &writeSet);
            }

            timeval timeout{};
            timeval* timeoutPointer = nullptr;
            if (timeoutMilliseconds >= 0)
            {
                timeout.tv_sec = timeoutMilliseconds / 1000;
                timeout.tv_usec = (timeoutMilliseconds % 1000) * 1000;
                timeoutPointer = &timeout;
            }

#if defined(_WIN32)
            int ready = ::select(0, forRead ? &readSet : nullptr, forWrite ? &writeSet : nullptr,
                                 nullptr, timeoutPointer);
#else
            int ready = ::select(handle + 1, forRead ? &readSet : nullptr,
                                 forWrite ? &writeSet : nullptr, nullptr, timeoutPointer);
#endif
            if (ready > 0)
            {
                return SocketError::None;
            }
            if (ready == 0)
            {
                return SocketError::TimedOut;
            }
            SocketError error = TranslateError(GetLastSystemError());
            return error == SocketError::Interrupted ? SocketError::Interrupted : error;
        }
    }  // namespace Implementation
}  // namespace ASL::Network
