#pragma once

// ============================================================================
//  ASL/Network/Socket.h
//  Socket —— 套接字的 RAII 封装
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 所有网络类都建立在 Socket 之上，Socket 自身只做四件事：
//     生命周期管理、地址转换、选项设置、阻塞 / 超时语义。
//  2. 不使用异常：失败通过 SocketError 返回，I/O 额外带回传输字节数。
//  3. 支持"连接超时"：内部临时切换到非阻塞模式 + select，
//     连接完成后再恢复阻塞，避免为超时引入线程。
//  4. 可移动不可拷贝，符合 RAII 语义。
// ============================================================================

#include "../String.h"
#include "IPAddress.h"
#include "SocketPlatform.h"

#include <cstring>

namespace ASL::Network
{
    namespace Implementation
    {
        /// <summary>IPEndPoint -&gt; sockaddr_storage；返回写入的字节数（0 表示失败）</summary>
        [[nodiscard]] inline int ToNativeAddress(const IPEndPoint& endPoint,
                                                 sockaddr_storage& storage) noexcept
        {
            std::memset(static_cast<void*>(&storage), 0, sizeof(storage));

            const IPAddress& address = endPoint.Address();
            if (address.IsIPv6())
            {
                sockaddr_in6* target = reinterpret_cast<sockaddr_in6*>(&storage);
                target->sin6_family = AF_INET6;
                target->sin6_port = htons(endPoint.Port());
                target->sin6_scope_id = address.ScopeId();
                std::memcpy(static_cast<void*>(target->sin6_addr.s6_addr),
                            static_cast<const void*>(address.GetBytes()), 16);
                return static_cast<int>(sizeof(sockaddr_in6));
            }

            sockaddr_in* target = reinterpret_cast<sockaddr_in*>(&storage);
            target->sin_family = AF_INET;
            target->sin_port = htons(endPoint.Port());
            std::memcpy(static_cast<void*>(&target->sin_addr),
                        static_cast<const void*>(address.GetBytes()), 4);
            return static_cast<int>(sizeof(sockaddr_in));
        }

        /// <summary>sockaddr_storage -&gt; IPEndPoint</summary>
        /// <param name="storage">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline IPEndPoint FromNativeAddress(const sockaddr_storage& storage) noexcept
        {
            if (storage.ss_family == AF_INET6)
            {
                const sockaddr_in6* source = reinterpret_cast<const sockaddr_in6*>(&storage);
                IPAddress address = IPAddress::FromIPv6(source->sin6_addr.s6_addr, source->sin6_scope_id);
                return IPEndPoint(address, ntohs(source->sin6_port));
            }

            const sockaddr_in* source = reinterpret_cast<const sockaddr_in*>(&storage);
            Byte raw[4];
            std::memcpy(static_cast<void*>(raw),
                        static_cast<const void*>(&source->sin_addr), 4);
            IPAddress address(AddressFamily::InterNetwork, raw, 4);
            return IPEndPoint(address, ntohs(source->sin_port));
        }
    }  // namespace Implementation

    // ========================================================================
    //  Socket
    // ========================================================================
    /// <summary>类型 <c>Socket</c>：职责与用法见下列公开成员。</summary>
    class Socket
    {
    private:
        /// <summary>保存 <c>handle</c> 的状态；类型与取值范围见声明。</summary>
        NativeSocket handle;
        /// <summary>保存 <c>family</c> 的状态；类型与取值范围见声明。</summary>
        AddressFamily family;
        /// <summary>保存 <c>type</c> 的状态；类型与取值范围见声明。</summary>
        SocketType type;

    public:
        /// <summary>提供 <c>Socket</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Socket() noexcept
            : handle(InvalidSocket)
            , family(AddressFamily::Unknown)
            , type(SocketType::Stream)
        {}

        /// <summary>提供 <c>Socket</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="addressFamily">其类型与用途由方法签名决定。</param>
        /// <param name="socketType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Socket(AddressFamily addressFamily, SocketType socketType) noexcept
            : handle(InvalidSocket)
            , family(addressFamily)
            , type(socketType)
        {
            handle = Implementation::CreateSocket(addressFamily, socketType);
        }

        /// <summary>提供 <c>~Socket</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Socket()
        {
            Close();
        }

        /// <summary>构造 <c>Socket</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Socket&amp;</c>。</param>
        Socket(const Socket&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Socket& operator=(const Socket&) = delete;

        /// <summary>提供 <c>Socket</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Socket(Socket&& other) noexcept
            : handle(other.handle)
            , family(other.family)
            , type(other.type)
        {
            other.handle = InvalidSocket;
            other.family = AddressFamily::Unknown;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Socket& operator=(Socket&& other) noexcept
        {
            if (this != &other)
            {
                Close();
                handle = other.handle;
                family = other.family;
                type = other.type;
                other.handle = InvalidSocket;
                other.family = AddressFamily::Unknown;
            }
            return *this;
        }

        // --------------------------------------------------------------------
        // 生命周期
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return handle != InvalidSocket;
        }

        /// <summary>提供 <c>Handle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] NativeSocket Handle() const noexcept
        {
            return handle;
        }

        /// <summary>提供 <c>Family</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] AddressFamily Family() const noexcept
        {
            return family;
        }

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SocketType Type() const noexcept
        {
            return type;
        }

        /// <summary>创建底层套接字（已在构造时自动完成，重复调用会先关闭旧的）</summary>
        /// <param name="addressFamily">其类型与用途由方法签名决定。</param>
        /// <param name="socketType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Open(AddressFamily addressFamily, SocketType socketType) noexcept
        {
            Close();
            family = addressFamily;
            type = socketType;
            handle = Implementation::CreateSocket(addressFamily, socketType);
            return IsValid() ? SocketError::None
                             : Implementation::TranslateError(Implementation::GetLastSystemError());
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() noexcept
        {
            if (handle != InvalidSocket)
            {
                Implementation::CloseSocket(handle);
                handle = InvalidSocket;
            }
            family = AddressFamily::Unknown;
        }

        /// <summary>交出所有权，之后本对象不再持有套接字</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] NativeSocket Release() noexcept
        {
            NativeSocket value = handle;
            handle = InvalidSocket;
            family = AddressFamily::Unknown;
            return value;
        }

        // --------------------------------------------------------------------
        // 地址绑定与连接
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Bind</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="localEndPoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Bind(const IPEndPoint& localEndPoint) noexcept
        {
            if (!IsValid())
            {
                return SocketError::NotConnected;
            }
            sockaddr_storage storage;
            int length = Implementation::ToNativeAddress(localEndPoint, storage);
            if (::bind(handle, reinterpret_cast<const sockaddr*>(&storage), length) != 0)
            {
                return Implementation::TranslateError(Implementation::GetLastSystemError());
            }
            return SocketError::None;
        }

        /// <summary>提供 <c>Listen</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="backlog">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Listen(int backlog = 128) noexcept
        {
            if (!IsValid())
            {
                return SocketError::NotConnected;
            }
            if (::listen(handle, backlog) != 0)
            {
                return Implementation::TranslateError(Implementation::GetLastSystemError());
            }
            return SocketError::None;
        }

        /// <summary>连接远端；timeoutMilliseconds &lt; 0 表示不限时</summary>
        /// <param name="remoteEndPoint">其类型与用途由方法签名决定。</param>
        /// <param name="timeoutMilliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Connect(const IPEndPoint& remoteEndPoint, Int32 timeoutMilliseconds = -1) noexcept
        {
            if (!IsValid())
            {
                return SocketError::NotConnected;
            }

            sockaddr_storage storage;
            int length = Implementation::ToNativeAddress(remoteEndPoint, storage);

            if (timeoutMilliseconds < 0)
            {
                if (::connect(handle, reinterpret_cast<const sockaddr*>(&storage), length) != 0)
                {
                    return Implementation::TranslateError(Implementation::GetLastSystemError());
                }
                return SocketError::None;
            }

            // 带超时的连接：非阻塞 connect -> 等待可写 -> 读 SO_ERROR
            SocketError error = Implementation::SetBlocking(handle, false);
            if (error != SocketError::None)
            {
                return error;
            }

            int result = ::connect(handle, reinterpret_cast<const sockaddr*>(&storage), length);
            if (result != 0)
            {
                error = Implementation::TranslateError(Implementation::GetLastSystemError());
                if (error != SocketError::WouldBlock)
                {
                    Implementation::SetBlocking(handle, true);
                    return error;
                }

                error = Implementation::WaitSocket(handle, false, true, timeoutMilliseconds);
                if (error != SocketError::None)
                {
                    Implementation::SetBlocking(handle, true);
                    return error;   // TimedOut 或真正的错误
                }

                Int32 socketError = 0;
                if (Implementation::GetIntOption(handle, SOL_SOCKET, SO_ERROR, socketError) != SocketError::None ||
                    socketError != 0)
                {
                    Implementation::SetBlocking(handle, true);
                    return Implementation::TranslateError(socketError);
                }
            }

            return Implementation::SetBlocking(handle, true);
        }

        /// <summary>接受连接（阻塞；配合 SetReceiveTimeout 可限时）</summary>
        /// <param name="accepted">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Accept(Socket& accepted) const noexcept
        {
            if (!IsValid())
            {
                return SocketError::NotConnected;
            }
            sockaddr_storage storage;
            std::memset(static_cast<void*>(&storage), 0, sizeof(storage));
#if defined(_WIN32)
            int length = static_cast<int>(sizeof(storage));
#else
            socklen_t length = static_cast<socklen_t>(sizeof(storage));
#endif
            NativeSocket client = ::accept(handle, reinterpret_cast<sockaddr*>(&storage), &length);
            if (client == InvalidSocket)
            {
                return Implementation::TranslateError(Implementation::GetLastSystemError());
            }
            accepted.Close();
            accepted.handle = client;
            accepted.family = (storage.ss_family == AF_INET6) ? AddressFamily::InterNetworkV6
                                                             : AddressFamily::InterNetwork;
            accepted.type = SocketType::Stream;
            return SocketError::None;
        }

        // --------------------------------------------------------------------
        // 数据传输
        // --------------------------------------------------------------------
        /// <summary>发送数据；Transferred 为本次实际发送的字节数</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus Send(const void* data, SizeType length) const noexcept
        {
            IoStatus status{ 0, SocketError::NotConnected };
            if (!IsValid())
            {
                return status;
            }
            if (length == 0)
            {
                status.Error = SocketError::None;
                return status;
            }
#if defined(_WIN32)
            int sent = ::send(handle, static_cast<const char*>(data), static_cast<int>(length), 0);
#else
            ssize_t sent = ::send(handle, data, length, 0);
#endif
            if (sent < 0)
            {
                status.Error = Implementation::TranslateError(Implementation::GetLastSystemError());
                return status;
            }
            status.Transferred = static_cast<SizeType>(sent);
            status.Error = SocketError::None;
            return status;
        }

        /// <summary>接收数据；返回 0 字节且 Error == Closed 表示对端已关闭</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus Receive(void* buffer, SizeType capacity) const noexcept
        {
            IoStatus status{ 0, SocketError::NotConnected };
            if (!IsValid())
            {
                return status;
            }
            if (capacity == 0)
            {
                status.Error = SocketError::None;
                return status;
            }
#if defined(_WIN32)
            int received = ::recv(handle, static_cast<char*>(buffer), static_cast<int>(capacity), 0);
#else
            ssize_t received = ::recv(handle, buffer, capacity, 0);
#endif
            if (received < 0)
            {
                status.Error = Implementation::TranslateError(Implementation::GetLastSystemError());
                return status;
            }
            if (received == 0)
            {
                status.Error = SocketError::Closed;
                return status;
            }
            status.Transferred = static_cast<SizeType>(received);
            status.Error = SocketError::None;
            return status;
        }

        /// <summary>提供 <c>SendTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus SendTo(const void* data, SizeType length, const IPEndPoint& destination) const noexcept
        {
            IoStatus status{ 0, SocketError::NotConnected };
            if (!IsValid())
            {
                return status;
            }
            sockaddr_storage storage;
            int addressLength = Implementation::ToNativeAddress(destination, storage);
#if defined(_WIN32)
            int sent = ::sendto(handle, static_cast<const char*>(data), static_cast<int>(length), 0,
                                reinterpret_cast<const sockaddr*>(&storage), addressLength);
#else
            ssize_t sent = ::sendto(handle, data, length, 0,
                                    reinterpret_cast<const sockaddr*>(&storage),
                                    static_cast<socklen_t>(addressLength));
#endif
            if (sent < 0)
            {
                status.Error = Implementation::TranslateError(Implementation::GetLastSystemError());
                return status;
            }
            status.Transferred = static_cast<SizeType>(sent);
            status.Error = SocketError::None;
            return status;
        }

        /// <summary>提供 <c>ReceiveFrom</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <param name="sender">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus ReceiveFrom(void* buffer, SizeType capacity, IPEndPoint& sender) const noexcept
        {
            IoStatus status{ 0, SocketError::NotConnected };
            if (!IsValid())
            {
                return status;
            }
            sockaddr_storage storage;
            std::memset(static_cast<void*>(&storage), 0, sizeof(storage));
#if defined(_WIN32)
            int addressLength = static_cast<int>(sizeof(storage));
            int received = ::recvfrom(handle, static_cast<char*>(buffer), static_cast<int>(capacity), 0,
                                      reinterpret_cast<sockaddr*>(&storage), &addressLength);
#else
            socklen_t addressLength = static_cast<socklen_t>(sizeof(storage));
            ssize_t received = ::recvfrom(handle, buffer, capacity, 0,
                                          reinterpret_cast<sockaddr*>(&storage), &addressLength);
#endif
            if (received < 0)
            {
                status.Error = Implementation::TranslateError(Implementation::GetLastSystemError());
                return status;
            }
            sender = Implementation::FromNativeAddress(storage);
            status.Transferred = static_cast<SizeType>(received);
            status.Error = SocketError::None;
            return status;
        }

        /// <summary>提供 <c>Shutdown</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="direction">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Shutdown(SocketShutdown direction) noexcept
        {
            if (!IsValid())
            {
                return SocketError::NotConnected;
            }
#if defined(_WIN32)
            if (::shutdown(handle, static_cast<int>(direction)) != 0)
#else
            int how = (direction == SocketShutdown::Receive) ? SHUT_RD
                    : (direction == SocketShutdown::Send) ? SHUT_WR : SHUT_RDWR;
            if (::shutdown(handle, how) != 0)
#endif
            {
                return Implementation::TranslateError(Implementation::GetLastSystemError());
            }
            return SocketError::None;
        }

        // --------------------------------------------------------------------
        // 选项
        // --------------------------------------------------------------------
        /// <summary>设置 <c>SetReceiveTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError SetReceiveTimeout(Int32 milliseconds) noexcept
        {
            return Implementation::SetSocketTimeout(handle, true, milliseconds);
        }

        /// <summary>设置 <c>SetSendTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError SetSendTimeout(Int32 milliseconds) noexcept
        {
            return Implementation::SetSocketTimeout(handle, false, milliseconds);
        }

        /// <summary>设置 <c>SetNonBlocking</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="enabled">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError SetNonBlocking(bool enabled) noexcept
        {
            return Implementation::SetBlocking(handle, !enabled);
        }

        /// <summary>设置 <c>SetReuseAddress</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="enabled">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError SetReuseAddress(bool enabled) noexcept
        {
            return Implementation::SetIntOption(handle, SOL_SOCKET, SO_REUSEADDR, enabled ? 1 : 0);
        }

        /// <summary>关闭 Nagle 算法（低延迟场景）</summary>
        /// <param name="enabled">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError SetNoDelay(bool enabled) noexcept
        {
#if defined(_WIN32)
            constexpr Int32 level = IPPROTO_TCP;
            constexpr Int32 option = TCP_NODELAY;
#else
            constexpr Int32 level = IPPROTO_TCP;
            constexpr Int32 option = TCP_NODELAY;
#endif
            return Implementation::SetIntOption(handle, level, option, enabled ? 1 : 0);
        }

        /// <summary>设置 <c>SetReceiveBufferSize</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError SetReceiveBufferSize(Int32 bytes) noexcept
        {
            return Implementation::SetIntOption(handle, SOL_SOCKET, SO_RCVBUF, bytes);
        }

        /// <summary>设置 <c>SetSendBufferSize</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError SetSendBufferSize(Int32 bytes) noexcept
        {
            return Implementation::SetIntOption(handle, SOL_SOCKET, SO_SNDBUF, bytes);
        }

        /// <summary>等待可读 / 可写</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <param name="forRead">其类型与用途由方法签名决定。</param>
        /// <param name="forWrite">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Wait(Int32 milliseconds, bool forRead = true, bool forWrite = false) const noexcept
        {
            return Implementation::WaitSocket(handle, forRead, forWrite, milliseconds);
        }

        // --------------------------------------------------------------------
        // 端点查询
        // --------------------------------------------------------------------
        /// <summary>提供 <c>LocalEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IPEndPoint LocalEndPoint() const noexcept
        {
            sockaddr_storage storage;
            std::memset(static_cast<void*>(&storage), 0, sizeof(storage));
#if defined(_WIN32)
            int length = static_cast<int>(sizeof(storage));
#else
            socklen_t length = static_cast<socklen_t>(sizeof(storage));
#endif
            if (::getsockname(handle, reinterpret_cast<sockaddr*>(&storage), &length) != 0)
            {
                return IPEndPoint();
            }
            return Implementation::FromNativeAddress(storage);
        }

        /// <summary>提供 <c>RemoteEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IPEndPoint RemoteEndPoint() const noexcept
        {
            sockaddr_storage storage;
            std::memset(static_cast<void*>(&storage), 0, sizeof(storage));
#if defined(_WIN32)
            int length = static_cast<int>(sizeof(storage));
#else
            socklen_t length = static_cast<socklen_t>(sizeof(storage));
#endif
            if (::getpeername(handle, reinterpret_cast<sockaddr*>(&storage), &length) != 0)
            {
                return IPEndPoint();
            }
            return Implementation::FromNativeAddress(storage);
        }
    };

    // ========================================================================
    //  便捷 I/O 辅助
    // ========================================================================
    namespace Implementation
    {
        /// <summary>循环发送直到全部写完</summary>
        /// <param name="socket">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline IoStatus SendAll(const Socket& socket, const void* data, SizeType length) noexcept
        {
            const Byte* cursor = static_cast<const Byte*>(data);
            SizeType remaining = length;
            IoStatus status{ 0, SocketError::None };
            while (remaining > 0)
            {
                status = socket.Send(cursor, remaining);
                if (!status.IsSuccess())
                {
                    return status;
                }
                if (status.Transferred == 0)
                {
                    status.Error = SocketError::ConnectionReset;
                    return status;
                }
                cursor += status.Transferred;
                remaining -= status.Transferred;
            }
            status.Transferred = length;
            status.Error = SocketError::None;
            return status;
        }

        /// <summary>读取恰好 length 字节；不足时返回已读字节数并带 Closed / 错误</summary>
        /// <param name="socket">其类型与用途由方法签名决定。</param>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline IoStatus ReceiveExact(const Socket& socket, void* buffer, SizeType length) noexcept
        {
            Byte* cursor = static_cast<Byte*>(buffer);
            SizeType remaining = length;
            IoStatus status{ 0, SocketError::None };
            while (remaining > 0)
            {
                status = socket.Receive(cursor, remaining);
                if (!status.IsSuccess())
                {
                    status.Transferred = length - remaining;
                    return status;
                }
                cursor += status.Transferred;
                remaining -= status.Transferred;
            }
            status.Transferred = length;
            status.Error = SocketError::None;
            return status;
        }
    }  // namespace Implementation
}  // namespace ASL::Network
