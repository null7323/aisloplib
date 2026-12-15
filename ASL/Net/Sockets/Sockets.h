#pragma once

// ============================================================================
//  ASL/Net/Sockets/Sockets.h
//  套接字门面（对应 System.Net.Sockets）
//
//  本文件做两件事：
//    1. 把 Network 门类里的实现（Socket / TcpClient / TcpListener / UdpSocket）
//       以 .NET 的名字暴露到 ASL::Net::Sockets 下，方便按 .NET 文档对照；
//    2. 补齐 .NET 里有、底层还没有的几个类型：
//         NetworkStream  —— 把已连接的 Socket 当成 Stream 用（可直接接到
//                           IO::Compression / XmlReader / StreamReader）
//         UdpClient      —— 面向数据报的简单客户端
//         SocketException—— 带 SocketError 的异常类型
//
//  命名说明
//  --------------------------------------------------------------------------
//  ASL::Network          底层实现（平台/套接字原语，面向性能）
//  ASL::Net::Sockets     .NET 风格门面（别名 + 适配器）
//  ASL::Net              IPAddress / IPEndPoint 等地址类型
// ============================================================================

#include "../../IO/Stream.h"
#include "../../Network/IPAddress.h"
#include "../../Network/Socket.h"
#include "../../Network/SocketPlatform.h"
#include "../../Network/Tcp.h"
#include "../../Network/Udp.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

namespace ASL::Net
{
    // System.Net 下的地址类型
    /// <summary>别名 <c>ASL::Network::IPAddress</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::IPAddress;
    /// <summary>别名 <c>ASL::Network::IPEndPoint</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::IPEndPoint;
}  // namespace ASL::Net

namespace ASL::Net::Sockets
{
    // ------------------------------------------------------------------------
    //  与 .NET 同名的枚举 / 类型别名
    // ------------------------------------------------------------------------
    /// <summary>别名 <c>ASL::Network::AddressFamily</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::AddressFamily;
    /// <summary>别名 <c>ASL::Network::IoStatus</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::IoStatus;
    /// <summary>别名 <c>ASL::Network::IPEndPoint</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::IPEndPoint;
    /// <summary>别名 <c>ASL::Network::Socket</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::Socket;
    /// <summary>别名 <c>ASL::Network::SocketError</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::SocketError;
    /// <summary>别名 <c>ASL::Network::SocketShutdown</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::SocketShutdown;
    /// <summary>别名 <c>ASL::Network::SocketType</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::SocketType;
    /// <summary>别名 <c>ASL::Network::TcpClient</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::TcpClient;
    /// <summary>别名 <c>ASL::Network::TcpListener</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::TcpListener;
    /// <summary>别名 <c>ASL::Network::UdpSocket</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::UdpSocket;

    // ========================================================================
    //  SocketException
    // ========================================================================
    /// <summary>类型 <c>SocketException</c>：职责与用法见下列公开成员。</summary>
    class SocketException : public Runtime::Exception
    {
    private:
        /// <summary>保存 <c>errorCode</c> 的状态；类型与取值范围见声明。</summary>
        SocketError errorCode;

        /// <summary>构造并返回 <c>BuildMessage</c> 描述的新实例或结果。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String BuildMessage(SocketError error)
        {
            switch (error)
            {
            case SocketError::WouldBlock: return String("The socket operation would block");
            case SocketError::ConnectionReset: return String("The connection was reset by the peer");
            case SocketError::ConnectionRefused: return String("The connection was refused");
            case SocketError::TimedOut: return String("The socket operation timed out");
            case SocketError::Closed: return String("The socket has been closed");
            case SocketError::AddressInUse: return String("The address is already in use");
            case SocketError::NetworkUnreachable: return String("The network is unreachable");
            case SocketError::HostUnreachable: return String("The host is unreachable");
            default: return String("A socket error occurred");
            }
        }

    public:
        /// <summary>提供 <c>SocketException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="code">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SocketException(SocketError code)
            : Runtime::Exception(BuildMessage(code))
            , errorCode(code)
        {}

        /// <summary>输出 <c>ErrorCode</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SocketError ErrorCode() const noexcept
        {
            return errorCode;
        }
    };

    // ========================================================================
    //  NetworkStream —— 把 Socket 适配成 Stream
    // ========================================================================
    /// <summary>类型 <c>NetworkStream</c>：职责与用法见下列公开成员。</summary>
    class NetworkStream final : public IO::Stream
    {
    private:
        /// <summary>保存 <c>socket</c> 的状态；类型与取值范围见声明。</summary>
        Socket* socket;
        /// <summary>保存 <c>ownsSocket</c> 的状态；类型与取值范围见声明。</summary>
        bool ownsSocket;

    public:
        /// <summary>传入一个已连接（或已绑定）的 Socket；ownsSocket 为 true 时析构会关闭它</summary>
        /// <param name="connectedSocket">其类型与用途由方法签名决定。</param>
        /// <param name="owns">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit NetworkStream(Socket& connectedSocket, bool owns = false) noexcept
            : socket(&connectedSocket)
            , ownsSocket(owns)
        {}

        /// <summary>提供 <c>~NetworkStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~NetworkStream() override
        {
            if (ownsSocket && socket != nullptr)
            {
                socket->Close();
            }
        }

        /// <summary>构造 <c>NetworkStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const NetworkStream&amp;</c>。</param>
        NetworkStream(const NetworkStream&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        NetworkStream& operator=(const NetworkStream&) = delete;

        /// <summary>判断当前对象能否执行 <c>CanRead</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanRead() const noexcept override { return true; }
        /// <summary>判断当前对象能否执行 <c>CanWrite</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override { return true; }
        /// <summary>判断当前对象能否执行 <c>CanSeek</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override { return false; }
        /// <summary>判断当前对象能否执行 <c>CanTimeout</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool CanTimeout() const noexcept override { return true; }

        /// <summary>提供 <c>Position</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Position() const override { return -1; }
        /// <summary>函数 <c>SetPosition</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  position</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override { return false; }
        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int64 Length() const override { return -1; }

        /// <summary>执行 <c>Read</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            if (socket == nullptr || buffer == nullptr || capacity == 0)
            {
                return 0;
            }
            IoStatus status = socket->Receive(buffer, capacity);
            if (status.IsSuccess())
            {
                return static_cast<Int64>(status.Transferred);
            }
            if (status.IsClosed())
            {
                return 0;   // 对端关闭：按 Stream 约定返回 0
            }
            if (status.Error == SocketError::WouldBlock || status.Error == SocketError::TimedOut)
            {
                return 0;
            }
            return -1;
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (socket == nullptr || buffer == nullptr || length == 0)
            {
                return 0;
            }
            IoStatus status = ASL::Network::Implementation::SendAll(*socket, buffer, length);
            return status.IsSuccess() ? static_cast<Int64>(status.Transferred) : -1;
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Flush() override
        {
            return true;   // TCP 无用户态缓冲，写即发送
        }

        /// <summary>函数 <c>Seek</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Int64  offset</c>。</param>
        /// <param name="arg2">输入参数 <c>int  origin</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return -1;
        }

        // --------------------------------------------------------------------
        // 套接字专有操作
        // --------------------------------------------------------------------
        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Socket& GetSocket() noexcept { return *socket; }
        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Socket& GetSocket() const noexcept { return *socket; }

        /// <summary>设置 <c>SetReadTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetReadTimeout(Int32 milliseconds) noexcept
        {
            if (socket != nullptr)
            {
                socket->SetReceiveTimeout(milliseconds);
            }
        }

        /// <summary>设置 <c>SetWriteTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetWriteTimeout(Int32 milliseconds) noexcept
        {
            if (socket != nullptr)
            {
                socket->SetSendTimeout(milliseconds);
            }
        }

        /// <summary>关闭写端（对端会读到 EOF），继续读仍然可用</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ShutdownSend() noexcept
        {
            if (socket != nullptr)
            {
                socket->Shutdown(SocketShutdown::Send);
            }
        }

        /// <summary>直接读满 length 字节（解析定长协议头时更方便）</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ReadExact(void* buffer, SizeType length)
        {
            if (socket == nullptr)
            {
                return false;
            }
            IoStatus status = ASL::Network::Implementation::ReceiveExact(*socket, buffer, length);
            return status.IsSuccess() && status.Transferred == length;
        }
    };

    // ========================================================================
    //  UdpClient
    // ========================================================================
    /// <summary>类型 <c>UdpClient</c>：职责与用法见下列公开成员。</summary>
    class UdpClient
    {
    private:
        /// <summary>保存 <c>socket</c> 的状态；类型与取值范围见声明。</summary>
        UdpSocket socket;

    public:
        /// <summary>提供 <c>UdpClient</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UdpClient() noexcept = default;

        /// <summary>绑定本地端口（0 表示由系统分配）</summary>
        /// <param name="localPort">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit UdpClient(Int32 localPort)
        {
            (void)Bind(localPort);
        }

        /// <summary>构造 <c>UdpClient</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const UdpClient&amp;</c>。</param>
        UdpClient(const UdpClient&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        UdpClient& operator=(const UdpClient&) = delete;

        /// <summary>提供 <c>Bind</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="localPort">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SocketError Bind(Int32 localPort)
        {
            return Bind(IPEndPoint(ASL::Network::IPAddress::Any(), static_cast<UInt16>(localPort)));
        }

        /// <summary>提供 <c>Bind</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="localEndPoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SocketError Bind(const IPEndPoint& localEndPoint)
        {
            return socket.Bind(localEndPoint);
        }

        /// <summary>判断 <c>IsOpen</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return socket.IsOpen();
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() noexcept
        {
            socket.Close();
        }

        /// <summary>发送一个数据报</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus Send(const void* data, SizeType length, const IPEndPoint& destination) const noexcept
        {
            return socket.SendTo(data, length, destination);
        }

        /// <summary>接收一个数据报；sender 回填来源地址</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <param name="sender">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus Receive(void* buffer, SizeType capacity, IPEndPoint& sender) const noexcept
        {
            return socket.ReceiveFrom(buffer, capacity, sender);
        }

        /// <summary>提供 <c>LocalEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IPEndPoint LocalEndPoint() const noexcept
        {
            return socket.LocalEndPoint();
        }

        /// <summary>设置 <c>SetReceiveTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetReceiveTimeout(Int32 milliseconds) noexcept
        {
            socket.SetReceiveTimeout(milliseconds);
        }

        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UdpSocket& GetSocket() noexcept { return socket; }
        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const UdpSocket& GetSocket() const noexcept { return socket; }
    };
}  // namespace ASL::Net::Sockets
