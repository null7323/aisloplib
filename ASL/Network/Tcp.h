#pragma once

// ============================================================================
//  ASL/Network/Tcp.h
//  TcpListener / TcpClient —— 面向连接的同步 TCP
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. TcpListener::Start 默认开启 SO_REUSEADDR，避免测试里反复绑定同一端口失败，
//     并允许端口传 0（由系统分配），随后用 LocalEndPoint 取回真实端口。
//  2. 所有阻塞调用都可以通过 Set*Timeout 设置时限，底层用 SO_RCVTIMEO/SO_SNDTIMEO，
//     不引入线程或事件循环。
//  3. SendAll / ReceiveExact 处理了"部分发送 / 部分接收"，这是 TCP 的常态，
//     直接调用 Send 很容易漏数据。
// ============================================================================

#include "../Collections/List.h"
#include "../String.h"
#include "IPAddress.h"
#include "Socket.h"

namespace ASL::Network
{
    // ========================================================================
    //  TcpListener
    // ========================================================================
    /// <summary>类型 <c>TcpListener</c>：职责与用法见下列公开成员。</summary>
    class TcpListener
    {
    private:
        /// <summary>保存 <c>listenerSocket</c> 的状态；类型与取值范围见声明。</summary>
        Socket listenerSocket;

    public:
        /// <summary>提供 <c>TcpListener</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TcpListener() noexcept = default;

        /// <summary>提供 <c>TcpListener</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="localEndPoint">其类型与用途由方法签名决定。</param>
        /// <param name="backlog">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TcpListener(const IPEndPoint& localEndPoint, int backlog = 128)
        {
            Start(localEndPoint, backlog);
        }

        /// <summary>绑定并开始监听；端口为 0 时由系统分配</summary>
        /// <param name="localEndPoint">其类型与用途由方法签名决定。</param>
        /// <param name="backlog">其类型与用途由方法签名决定。</param>
        /// <param name="reuseAddress">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Start(const IPEndPoint& localEndPoint, int backlog = 128, bool reuseAddress = true)
        {
            Stop();

            AddressFamily addressFamily = localEndPoint.Address().Family();
            if (addressFamily == AddressFamily::Unknown)
            {
                addressFamily = AddressFamily::InterNetwork;
            }

            SocketError error = listenerSocket.Open(addressFamily, SocketType::Stream);
            if (error != SocketError::None)
            {
                return error;
            }

            if (reuseAddress)
            {
                listenerSocket.SetReuseAddress(true);
            }

            // 监听套接字不需要超时语义，Accept 的等待由调用方决定
            error = listenerSocket.Bind(localEndPoint);
            if (error != SocketError::None)
            {
                Stop();
                return error;
            }

            error = listenerSocket.Listen(backlog);
            if (error != SocketError::None)
            {
                Stop();
                return error;
            }
            return SocketError::None;
        }

        /// <summary>接受一个连接（阻塞；可先调用 SetAcceptTimeout 限时）</summary>
        /// <param name="clientSocket">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Accept(Socket& clientSocket) const noexcept
        {
            return listenerSocket.Accept(clientSocket);
        }

        /// <summary>提供 <c>Stop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Stop() noexcept
        {
            listenerSocket.Close();
        }

        /// <summary>判断 <c>IsListening</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsListening() const noexcept
        {
            return listenerSocket.IsValid();
        }

        /// <summary>提供 <c>LocalEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IPEndPoint LocalEndPoint() const noexcept
        {
            return listenerSocket.LocalEndPoint();
        }

        /// <summary>监听套接字本身（用于设置 SO_RCVTIMEO 等选项）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Socket& GetSocket() noexcept
        {
            return listenerSocket;
        }

        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Socket& GetSocket() const noexcept
        {
            return listenerSocket;
        }
    };

    // ========================================================================
    //  TcpClient
    // ========================================================================
    /// <summary>类型 <c>TcpClient</c>：职责与用法见下列公开成员。</summary>
    class TcpClient
    {
    private:
        /// <summary>保存 <c>clientSocket</c> 的状态；类型与取值范围见声明。</summary>
        Socket clientSocket;
        /// <summary>保存 <c>noDelay</c> 的状态；类型与取值范围见声明。</summary>
        bool noDelay;

    public:
        /// <summary>提供 <c>TcpClient</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TcpClient() noexcept
            : noDelay(false)
        {}

        /// <summary>提供 <c>TcpClient</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="addressFamily">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TcpClient(AddressFamily addressFamily) noexcept
            : clientSocket(addressFamily, SocketType::Stream)
            , noDelay(false)
        {}

        /// <summary>接管一个已建立的连接（例如 TcpListener::Accept 的结果）</summary>
        /// <param name="acceptedSocket">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TcpClient(Socket&& acceptedSocket) noexcept
            : clientSocket(std::move(acceptedSocket))
            , noDelay(false)
        {}

        // --------------------------------------------------------------------
        // 连接
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Connect</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="remoteEndPoint">其类型与用途由方法签名决定。</param>
        /// <param name="timeoutMilliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Connect(const IPEndPoint& remoteEndPoint, Int32 timeoutMilliseconds = -1)
        {
            AddressFamily addressFamily = remoteEndPoint.Address().Family();
            if (addressFamily == AddressFamily::Unknown)
            {
                addressFamily = AddressFamily::InterNetwork;
            }
            if (!clientSocket.IsValid())
            {
                SocketError error = clientSocket.Open(addressFamily, SocketType::Stream);
                if (error != SocketError::None)
                {
                    return error;
                }
            }

            SocketError result = clientSocket.Connect(remoteEndPoint, timeoutMilliseconds);
            if (result != SocketError::None)
            {
                Close();
                return result;
            }
            if (noDelay)
            {
                clientSocket.SetNoDelay(true);
            }
            return SocketError::None;
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() noexcept
        {
            clientSocket.Close();
        }

        /// <summary>判断 <c>IsConnected</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsConnected() const noexcept
        {
            return clientSocket.IsValid();
        }

        // --------------------------------------------------------------------
        // I/O
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Send</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus Send(const void* data, SizeType length) const noexcept
        {
            return Implementation::SendAll(clientSocket, data, length);
        }

        /// <summary>提供 <c>Send</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus Send(const String& text) const noexcept
        {
            return Implementation::SendAll(clientSocket, text.Data(), text.Length());
        }

        /// <summary>提供 <c>Receive</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus Receive(void* buffer, SizeType capacity) const noexcept
        {
            return clientSocket.Receive(buffer, capacity);
        }

        /// <summary>提供 <c>ReceiveExact</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus ReceiveExact(void* buffer, SizeType length) const noexcept
        {
            return Implementation::ReceiveExact(clientSocket, buffer, length);
        }

        /// <summary>读取直到对端关闭或缓冲写满，结果写入 List（返回时 Count 为已读字节数）</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="chunkSize">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SocketError ReceiveToEnd(Collections::List<Byte>& output, SizeType chunkSize = 4096) const
        {
            output.Clear();
            Byte buffer[4096];
            SizeType step = (chunkSize < sizeof(buffer)) ? chunkSize : sizeof(buffer);

            while (true)
            {
                IoStatus status = clientSocket.Receive(buffer, step);
                if (status.IsClosed())
                {
                    return SocketError::None;
                }
                if (!status.IsSuccess())
                {
                    return status.Error;
                }
                output.PushRange(buffer, status.Transferred);
            }
        }

        // --------------------------------------------------------------------
        // 选项与端点
        // --------------------------------------------------------------------
        /// <summary>设置 <c>SetReceiveTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetReceiveTimeout(Int32 milliseconds) noexcept
        {
            clientSocket.SetReceiveTimeout(milliseconds);
        }

        /// <summary>设置 <c>SetSendTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSendTimeout(Int32 milliseconds) noexcept
        {
            clientSocket.SetSendTimeout(milliseconds);
        }

        /// <summary>设置 <c>SetNoDelay</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="enabled">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetNoDelay(bool enabled) noexcept
        {
            noDelay = enabled;
            if (clientSocket.IsValid())
            {
                clientSocket.SetNoDelay(enabled);
            }
        }

        /// <summary>提供 <c>Shutdown</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="direction">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Shutdown(SocketShutdown direction) noexcept
        {
            return clientSocket.Shutdown(direction);
        }

        /// <summary>提供 <c>LocalEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IPEndPoint LocalEndPoint() const noexcept
        {
            return clientSocket.LocalEndPoint();
        }

        /// <summary>提供 <c>RemoteEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IPEndPoint RemoteEndPoint() const noexcept
        {
            return clientSocket.RemoteEndPoint();
        }

        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Socket& GetSocket() noexcept
        {
            return clientSocket;
        }

        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Socket& GetSocket() const noexcept
        {
            return clientSocket;
        }
    };
}  // namespace ASL::Network
