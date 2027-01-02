#pragma once

// ============================================================================
//  ASL/Network/Udp.h
//  UdpSocket —— 无连接数据报
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 保持无连接语义：SendTo / ReceiveFrom 显式给出对端，
//     不提供 Connect，避免"伪连接"带来的隐式状态。
//  2. 单次 ReceiveFrom 返回恰好一个数据报（UDP 保证边界），
//     若缓冲不足，多出的部分被内核丢弃——这与 UDP 语义一致。
// ============================================================================

#include "../Collections/List.h"
#include "IPAddress.h"
#include "Socket.h"

namespace ASL::Network
{
    /// <summary>类型 <c>UdpSocket</c>：职责与用法见下列公开成员。</summary>
    class UdpSocket
    {
    private:
        /// <summary>保存 <c>socket</c> 的状态；类型与取值范围见声明。</summary>
        Socket socket;

    public:
        /// <summary>提供 <c>UdpSocket</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UdpSocket() noexcept = default;

        /// <summary>绑定本地端点；端口为 0 时由系统分配</summary>
        /// <param name="localEndPoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SocketError Bind(const IPEndPoint& localEndPoint)
        {
            AddressFamily addressFamily = localEndPoint.Address().Family();
            if (addressFamily == AddressFamily::Unknown)
            {
                addressFamily = AddressFamily::InterNetwork;
            }

            SocketError error = socket.Open(addressFamily, SocketType::Datagram);
            if (error != SocketError::None)
            {
                return error;
            }

            socket.SetReuseAddress(true);
            error = socket.Bind(localEndPoint);
            if (error != SocketError::None)
            {
                socket.Close();
                return error;
            }
            return SocketError::None;
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() noexcept
        {
            socket.Close();
        }

        /// <summary>判断 <c>IsOpen</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return socket.IsValid();
        }

        /// <summary>单次发送（数据报不可拆分）</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] IoStatus SendTo(const void* data, SizeType length, const IPEndPoint& destination) const noexcept
        {
            return socket.SendTo(data, length, destination);
        }

        /// <summary>提供 <c>SendTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus SendTo(const Collections::List<Byte>& data, const IPEndPoint& destination) const noexcept
        {
            return socket.SendTo(data.Data(), data.Count(), destination);
        }

        /// <summary>单次接收；sender 回填来源地址</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">容量上限。</param>
        /// <param name="sender">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IoStatus ReceiveFrom(void* buffer, SizeType capacity, IPEndPoint& sender) const noexcept
        {
            return socket.ReceiveFrom(buffer, capacity, sender);
        }

        /// <summary>接收并追加到 List</summary>
        [[nodiscard]] IoStatus ReceiveFrom(Collections::List<Byte>& output, SizeType capacity,
                                           IPEndPoint& sender) const
        {
            output.ResizeUninitialized(capacity);
            IoStatus status = socket.ReceiveFrom(output.Data(), capacity, sender);
            output.Resize(status.IsSuccess() ? status.Transferred : 0);
            return status;
        }

        /// <summary>设置 <c>SetReceiveTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetReceiveTimeout(Int32 milliseconds) noexcept
        {
            socket.SetReceiveTimeout(milliseconds);
        }

        /// <summary>设置 <c>SetSendTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSendTimeout(Int32 milliseconds) noexcept
        {
            socket.SetSendTimeout(milliseconds);
        }

        /// <summary>提供 <c>LocalEndPoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IPEndPoint LocalEndPoint() const noexcept
        {
            return socket.LocalEndPoint();
        }

        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Socket& GetSocket() noexcept
        {
            return socket;
        }

        /// <summary>获取 <c>GetSocket</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Socket& GetSocket() const noexcept
        {
            return socket;
        }
    };
}  // namespace ASL::Network
