#pragma once

// ============================================================================
//  ASL/Net/WebSockets/WebSockets.h
//  Net::WebSockets —— 对应 System.Net.WebSockets（RFC 6455）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 只实现客户端（ClientWebSocket）——服务端握手需要 HTTP 服务器，
//     本库的 Http 模块只有客户端，所以服务端留白，接口形状保持一致。
//  2. 帧层完整实现：
//       * 客户端必须掩码（随机 4 字节 XOR），服务端帧不掩码；
//       * 支持 7 / 16 / 64 位长度编码；
//       * 自动处理分片（continuation）与控制帧（ping / pong / close）；
//       * Receive 返回的逻辑消息永远是"已拼好的完整消息"。
//  3. 握手用 Sec-WebSocket-Key 随机 + SHA-1 + GUID 校验，
//     与 RFC 6455 §4.1 的示例一致。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../Buffers/Text/Base64.h"
#include "../../Cryptography/Hash.h"
#include "../../Cryptography/Operations.h"
#include "../../Network/Dns.h"
#include "../../Network/IPAddress.h"
#include "../../Network/Socket.h"
#include "../Uri.h"

namespace ASL::Net::WebSockets
{
    // ========================================================================
    //  枚举与结果类型
    // ========================================================================
    /// <summary>与 System.Net.WebSockets.WebSocketMessageType 对应</summary>
    enum class WebSocketMessageType : UInt8
    {
        /// <summary>枚举值 <c>Text</c>。</summary>
        Text = 0,
        /// <summary>枚举值 <c>Binary</c>。</summary>
        Binary = 1,
        /// <summary>枚举值 <c>Close</c>。</summary>
        Close = 2,
    };

    /// <summary>与 System.Net.WebSockets.WebSocketState 对应</summary>
    enum class WebSocketState : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Connecting</c>。</summary>
        Connecting = 1,
        /// <summary>枚举值 <c>Open</c>。</summary>
        Open = 2,
        /// <summary>枚举值 <c>CloseSent</c>。</summary>
        CloseSent = 3,
        /// <summary>枚举值 <c>CloseReceived</c>。</summary>
        CloseReceived = 4,
        /// <summary>枚举值 <c>Closed</c>。</summary>
        Closed = 5,
        /// <summary>枚举值 <c>Aborted</c>。</summary>
        Aborted = 6,
    };

    /// <summary>与 System.Net.WebSockets.WebSocketCloseStatus 对应（数值即 RFC 6455 状态码）</summary>
    enum class WebSocketCloseStatus : UInt16
    {
        /// <summary>枚举值 <c>NormalClosure</c>。</summary>
        NormalClosure = 1000,
        /// <summary>枚举值 <c>EndpointUnavailable</c>。</summary>
        EndpointUnavailable = 1001,
        /// <summary>枚举值 <c>ProtocolError</c>。</summary>
        ProtocolError = 1002,
        /// <summary>枚举值 <c>InvalidMessageType</c>。</summary>
        InvalidMessageType = 1003,
        /// <summary>枚举值 <c>InvalidPayloadData</c>。</summary>
        InvalidPayloadData = 1007,
        /// <summary>枚举值 <c>PolicyViolation</c>。</summary>
        PolicyViolation = 1008,
        /// <summary>枚举值 <c>MessageTooBig</c>。</summary>
        MessageTooBig = 1009,
        /// <summary>枚举值 <c>MandatoryExtension</c>。</summary>
        MandatoryExtension = 1010,
        /// <summary>枚举值 <c>InternalServerError</c>。</summary>
        InternalServerError = 1011,
    };

    /// <summary>与 System.Net.WebSockets.WebSocketReceiveResult 对应</summary>
    struct WebSocketReceiveResult
    {
        /// <summary>保存 <c>MessageType</c> 的状态；类型与取值范围见声明。</summary>
        WebSocketMessageType MessageType;
        /// <summary>保存 <c>Count</c> 的状态；类型与取值范围见声明。</summary>
        SizeType Count;
        /// <summary>保存 <c>EndOfMessage</c> 的状态；类型与取值范围见声明。</summary>
        bool EndOfMessage;

        /// <summary>提供 <c>WebSocketReceiveResult</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WebSocketReceiveResult() noexcept
            : MessageType(WebSocketMessageType::Text)
            , Count(0)
            , EndOfMessage(false)
        {}

        /// <summary>提供 <c>WebSocketReceiveResult</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="endOfMessage">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WebSocketReceiveResult(WebSocketMessageType type, SizeType count, bool endOfMessage) noexcept
            : MessageType(type)
            , Count(count)
            , EndOfMessage(endOfMessage)
        {}
    };

    // ========================================================================
    //  ClientWebSocket
    // ========================================================================
    /// <summary>类型 <c>ClientWebSocket</c>：职责与用法见下列公开成员。</summary>
    class ClientWebSocket
    {
    private:
        /// <summary>保存 <c>socket</c> 的状态；类型与取值范围见声明。</summary>
        Network::Socket socket;
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        WebSocketState state;
        /// <summary>保存 <c>subProtocol</c> 的状态；类型与取值范围见声明。</summary>
        String subProtocol;
        /// <summary>保存 <c>closeDescription</c> 的状态；类型与取值范围见声明。</summary>
        String closeDescription;
        /// <summary>保存 <c>closeStatus</c> 的状态；类型与取值范围见声明。</summary>
        WebSocketCloseStatus closeStatus;
        /// <summary>保存 <c>hasCloseStatus</c> 的状态；类型与取值范围见声明。</summary>
        bool hasCloseStatus;

        // 收到的分片缓冲（Receive 会一直拼到 FIN）
        /// <summary>保存 <c>fragments</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> fragments;
        /// <summary>保存 <c>fragmentType</c> 的状态；类型与取值范围见声明。</summary>
        WebSocketMessageType fragmentType;

        // --------------------------------------------------------------------
        //  底层读写
        // --------------------------------------------------------------------
        /// <summary>执行 <c>ReadExactly</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ReadExactly(void* buffer, SizeType length)
        {
            return Network::Implementation::ReceiveExact(socket, buffer, length).IsSuccess();
        }

        /// <summary>执行 <c>WriteAll</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool WriteAll(const void* data, SizeType length)
        {
            return Network::Implementation::SendAll(socket, data, length).IsSuccess();
        }

        /// <summary>发一个帧（客户端帧必须掩码）。</summary>
        /// <remarks>
        /// opcode 由 <see cref="OpcodeForType"/> 决定；控制帧（ping/pong）不经过
        /// <c>WebSocketMessageType</c>（它只对齐 .NET 的 Text/Binary/Close 三值），
        /// 由 <see cref="SendControlFrame"/> 直接指定 RFC 6455 控制码。
        /// </remarks>
        [[nodiscard]] bool SendFrame(WebSocketMessageType type, const Byte* payload, SizeType length,
                                     bool endOfMessage)
        {
            return SendControlFrame(OpcodeForType(type), payload, length, endOfMessage);
        }

        /// <summary>把消息类型映射到 RFC 6455 操作码。</summary>
        /// <param name="type">消息类型。</param>
        /// <returns>操作码。</returns>
        [[nodiscard]] static UInt8 OpcodeForType(WebSocketMessageType type) noexcept
        {
            switch (type)
            {
                case WebSocketMessageType::Text:
                    return 0x1;
                case WebSocketMessageType::Binary:
                    return 0x2;
                case WebSocketMessageType::Close:
                    return 0x8;
                default:
                    return 0x2;
            }
        }

        /// <summary>发一个指定操作码的帧（客户端帧必须掩码）。</summary>
        /// <param name="opcode">RFC 6455 操作码（如 0xA = pong）。</param>
        /// <param name="payload">载荷。</param>
        /// <param name="length">载荷字节数。</param>
        /// <param name="endOfMessage">是否消息末帧（本实现恒为单帧）。</param>
        /// <returns>是否发送成功。</returns>
        [[nodiscard]] bool SendControlFrame(UInt8 opcode, const Byte* payload, SizeType length,
                                            bool endOfMessage)
        {
            // 库内所有调用都以单帧结束消息（FIN 恒为 1）；参数保留以对齐 RFC 6455 的分帧语义
            (void)endOfMessage;

            Collections::List<Byte> frame;
            frame.Reserve(length + 14);
            frame.PushBack(static_cast<Byte>(0x80 | opcode));   // FIN = 1

            const UInt8 maskBit = 0x80;
            if (length < 126)
            {
                frame.PushBack(static_cast<Byte>(maskBit | static_cast<UInt8>(length)));
            }
            else if (length <= 0xFFFF)
            {
                frame.PushBack(static_cast<Byte>(maskBit | 126));
                frame.PushBack(static_cast<Byte>((length >> 8) & 0xFF));
                frame.PushBack(static_cast<Byte>(length & 0xFF));
            }
            else
            {
                frame.PushBack(static_cast<Byte>(maskBit | 127));
                for (int shift = 56; shift >= 0; shift -= 8)
                {
                    frame.PushBack(static_cast<Byte>((static_cast<UInt64>(length) >> shift) & 0xFF));
                }
            }

            Byte mask[4] = {};
            Cryptography::RandomNumberGenerator::Fill(mask, 4);
            for (SizeType i = 0; i < 4; ++i)
            {
                frame.PushBack(mask[i]);
            }
            for (SizeType i = 0; i < length; ++i)
            {
                frame.PushBack(static_cast<Byte>(payload[i] ^ mask[i % 4]));
            }

            return WriteAll(frame.Data(), frame.Count());
        }

        /// <summary>读一个帧头 + 载荷；返回 false 表示连接已断</summary>
        /// <param name="opcode">其类型与用途由方法签名决定。</param>
        /// <param name="finalFrame">其类型与用途由方法签名决定。</param>
        /// <param name="payload">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ReadFrame(UInt8& opcode, bool& finalFrame, Collections::List<Byte>& payload)
        {
            UInt8 header[2] = {};
            if (!ReadExactly(header, 2))
            {
                return false;
            }

            finalFrame = (header[0] & 0x80) != 0;
            opcode = static_cast<UInt8>(header[0] & 0x0F);
            bool masked = (header[1] & 0x80) != 0;
            UInt64 length = header[1] & 0x7F;

            if (length == 126)
            {
                UInt8 extended[2] = {};
                if (!ReadExactly(extended, 2))
                {
                    return false;
                }
                length = (static_cast<UInt64>(extended[0]) << 8) | extended[1];
            }
            else if (length == 127)
            {
                UInt8 extended[8] = {};
                if (!ReadExactly(extended, 8))
                {
                    return false;
                }
                length = 0;
                for (int i = 0; i < 8; ++i)
                {
                    length = (length << 8) | extended[i];
                }
            }

            Byte mask[4] = {};
            if (masked && !ReadExactly(mask, 4))
            {
                return false;
            }

            payload.Resize(static_cast<SizeType>(length));
            if (length != 0 && !ReadExactly(payload.Data(), static_cast<SizeType>(length)))
            {
                return false;
            }
            if (masked)
            {
                for (SizeType i = 0; i < payload.Count(); ++i)
                {
                    payload[i] = static_cast<Byte>(payload[i] ^ mask[i % 4]);
                }
            }
            return true;
        }

        // --------------------------------------------------------------------
        //  握手
        // --------------------------------------------------------------------
        /// <summary>提供 <c>PerformHandshake</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool PerformHandshake(const String& host, const String& path)
        {
            Collections::List<Byte> nonce = Cryptography::RandomNumberGenerator::GetBytes(16);
            Collections::List<Byte> encodedKey;
            Buffers::Text::Base64::Encode(
                Collections::Span<const Byte>(nonce.Data(), nonce.Count()), encodedKey);
            String key(encodedKey.Data() == nullptr ? "" : reinterpret_cast<const char*>(encodedKey.Data()),
                       encodedKey.Count());

            StringBuilder request;
            request.Append("GET ");
            request.Append(path.IsEmpty() ? String("/") : path);
            request.Append(" HTTP/1.1\r\nHost: ");
            request.Append(host);
            request.Append("\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ");
            request.Append(key);
            request.Append("\r\nSec-WebSocket-Version: 13\r\n\r\n");

            String requestText = request.ToString();
            if (!WriteAll(requestText.CStr(), requestText.Length()))
            {
                return false;
            }

            // 逐字节读到头部结束（\r\n\r\n）
            StringBuilder response;
            char previous[4] = {};
            while (true)
            {
                char character = 0;
                if (!ReadExactly(&character, 1))
                {
                    return false;
                }
                response.Append(character);
                previous[0] = previous[1];
                previous[1] = previous[2];
                previous[2] = previous[3];
                previous[3] = character;
                if (previous[0] == '\r' && previous[1] == '\n' &&
                    previous[2] == '\r' && previous[3] == '\n')
                {
                    break;
                }
                if (response.Length() > 16384)
                {
                    return false;   // 头部异常大
                }
            }

            String header = response.ToString();
            if (!header.StartsWith(String("HTTP/1.1 101")) && !header.StartsWith(String("HTTP/1.0 101")))
            {
                return false;   // 服务端拒绝升级
            }

            // 校验 Sec-WebSocket-Accept
            const char* expected = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
            String combined = key + String(expected);
            Collections::List<Byte> digest = Cryptography::Sha1::Compute(combined.CStr(), combined.Length());
            Collections::List<Byte> acceptBytes;
            Buffers::Text::Base64::Encode(
                Collections::Span<const Byte>(digest.Data(), digest.Count()), acceptBytes);
            String accept(reinterpret_cast<const char*>(acceptBytes.Data()), acceptBytes.Count());

            return header.Contains(accept);
        }

    public:
        /// <summary>提供 <c>ClientWebSocket</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ClientWebSocket()
            : state(WebSocketState::None)
            , closeStatus(WebSocketCloseStatus::NormalClosure)
            , hasCloseStatus(false)
            , fragmentType(WebSocketMessageType::Text)
        {}

        /// <summary>提供 <c>~ClientWebSocket</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ClientWebSocket()
        {
            Abort();
        }

        /// <summary>构造 <c>ClientWebSocket</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ClientWebSocket&amp;</c>。</param>
        ClientWebSocket(const ClientWebSocket&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ClientWebSocket& operator=(const ClientWebSocket&) = delete;

        // --------------------------------------------------------------------
        //  状态
        // --------------------------------------------------------------------
        /// <summary>提供 <c>State</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] WebSocketState State() const noexcept { return state; }
        /// <summary>提供 <c>SubProtocol</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& SubProtocol() const noexcept { return subProtocol; }
        /// <summary>执行 <c>CloseStatusDescription</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& CloseStatusDescription() const noexcept { return closeDescription; }
        /// <summary>判断当前对象是否具有 <c>HasCloseStatus</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasCloseStatus() const noexcept { return hasCloseStatus; }

        /// <summary>执行 <c>CloseStatus</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] WebSocketCloseStatus CloseStatus() const noexcept { return closeStatus; }

        // --------------------------------------------------------------------
        //  连接
        // --------------------------------------------------------------------
        /// <summary>连接 ws://host[:port][/path]（对应 ClientWebSocket.ConnectAsync(Uri, ...)）</summary>
        /// <param name="url">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Connect(const String& url)
        {
            if (state != WebSocketState::None && state != WebSocketState::Closed)
            {
                return false;
            }
            if (!url.StartsWith(String("ws://")))
            {
                return false;   // 只支持明文 ws://（TLS 需另接证书层）
            }

            String remainder = url.SubString(5);
            SizeType slash = remainder.IndexOf('/');
            String authority = (slash == InvalidIndex) ? remainder : remainder.SubString(0, slash);
            String path = (slash == InvalidIndex) ? String("/") : remainder.SubString(slash);

            String host = authority;
            UInt16 port = 80;
            SizeType colon = authority.LastIndexOf(':');
            if (colon != InvalidIndex)
            {
                host = authority.SubString(0, colon);
                Int32 parsedPort = 0;
                for (SizeType i = colon + 1; i < authority.Length(); ++i)
                {
                    char digit = authority[i];
                    if (digit < '0' || digit > '9')
                    {
                        return false;
                    }
                    parsedPort = parsedPort * 10 + (digit - '0');
                }
                port = static_cast<UInt16>(parsedPort);
            }

            return Connect(host, port, path);
        }

        /// <summary>提供 <c>Connect</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <param name="port">其类型与用途由方法签名决定。</param>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Connect(const String& host, UInt16 port, const String& path)
        {
            state = WebSocketState::Connecting;

            Network::IPEndPoint endpoint;
            if (!Network::Dns::TryResolve(host.CStr(), port, endpoint))
            {
                state = WebSocketState::Closed;
                return false;
            }

            if (socket.Open(endpoint.Address().Family(), Network::SocketType::Stream) != Network::SocketError::None)
            {
                state = WebSocketState::Closed;
                return false;
            }
            socket.SetNoDelay(true);
            if (socket.Connect(endpoint) != Network::SocketError::None)
            {
                socket.Close();
                state = WebSocketState::Closed;
                return false;
            }

            StringBuilder hostHeader;
            hostHeader.Append(host);
            if (port != 80)
            {
                hostHeader.Append(':');
                hostHeader.Append(static_cast<Int64>(port));
            }

            if (!PerformHandshake(hostHeader.ToString(), path))
            {
                socket.Close();
                state = WebSocketState::Closed;
                return false;
            }

            state = WebSocketState::Open;
            return true;
        }

        // --------------------------------------------------------------------
        //  发送
        // --------------------------------------------------------------------
        /// <summary>函数 <c>Send</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="type">输入参数 <c>type</c>。</param>
        /// <param name="endOfMessage">输入参数 <c>endOfMessage</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Send(const void* data, SizeType length, WebSocketMessageType type,
                                bool endOfMessage = true)
        {
            if (state != WebSocketState::Open)
            {
                return false;
            }
            return SendFrame(type, static_cast<const Byte*>(data), length, endOfMessage);
        }

        /// <summary>提供 <c>SendText</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SendText(const String& text)
        {
            return Send(text.CStr(), text.Length(), WebSocketMessageType::Text);
        }

        /// <summary>提供 <c>SendBinary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="payload">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SendBinary(const Collections::List<Byte>& payload)
        {
            return Send(payload.Data(), payload.Count(), WebSocketMessageType::Binary);
        }

        // --------------------------------------------------------------------
        //  接收
        // --------------------------------------------------------------------
        /// <summary>收一条完整逻辑消息（内部自动拼接分片、自动回 pong）</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Receive(Collections::List<Byte>& message, WebSocketMessageType& type)
        {
            message.Clear();
            if (state != WebSocketState::Open && state != WebSocketState::CloseSent)
            {
                return false;
            }

            while (true)
            {
                UInt8 opcode = 0;
                bool finalFrame = false;
                Collections::List<Byte> payload;
                if (!ReadFrame(opcode, finalFrame, payload))
                {
                    state = WebSocketState::Aborted;
                    return false;
                }

                if (opcode == 0x9)         // ping → pong（RFC 6455 §5.5.3：回 Pong 控制帧，不是二进制数据帧）
                {
                    (void)SendControlFrame(0xA, payload.Data(), payload.Count(), true);
                    continue;
                }
                if (opcode == 0xA)         // pong：忽略
                {
                    continue;
                }
                if (opcode == 0x8)         // close
                {
                    if (payload.Count() >= 2)
                    {
                        closeStatus = static_cast<WebSocketCloseStatus>(
                            (static_cast<UInt16>(payload[0]) << 8) | payload[1]);
                        hasCloseStatus = true;
                        if (payload.Count() > 2)
                        {
                            closeDescription = String(reinterpret_cast<const char*>(payload.Data() + 2),
                                                      payload.Count() - 2);
                        }
                    }
                    // RFC 6455 §5.5.1：收到 close 帧必须**回发 close 帧**完成双向
                    // 握手——只置 CloseReceived 不回发、不关 socket，会让对端
                    // 等待关闭确认直到超时（初版缺陷）。
                    (void)SendControlFrame(0x8, payload.Data(), payload.Count(), true);
                    state = WebSocketState::Closed;
                    socket.Close();
                    return false;
                }
                if ((opcode >= 0x3 && opcode <= 0x7) || opcode >= 0xB)
                {
                    // 保留操作码（RFC 6455 §5.2）：收到即必须失败连接，
                    // 不能当数据消息返回（初版会走 continuation 路径）。
                    state = WebSocketState::Aborted;
                    socket.Close();
                    return false;
                }

                if (opcode == 0x1)
                {
                    fragmentType = WebSocketMessageType::Text;
                    fragments.Clear();
                }
                else if (opcode == 0x2)
                {
                    fragmentType = WebSocketMessageType::Binary;
                    fragments.Clear();
                }
                // opcode == 0x0 是 continuation，沿用上次的类型

                for (SizeType i = 0; i < payload.Count(); ++i)
                {
                    fragments.PushBack(payload[i]);
                }

                if (finalFrame)
                {
                    message = fragments;
                    type = fragmentType;
                    fragments.Clear();
                    return true;
                }
            }
        }

        /// <summary>收一条文本消息</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ReceiveText(String& text)
        {
            Collections::List<Byte> message;
            WebSocketMessageType type = WebSocketMessageType::Text;
            if (!Receive(message, type))
            {
                return false;
            }
            if (type != WebSocketMessageType::Text)
            {
                return false;
            }
            text = String(reinterpret_cast<const char*>(message.Data()), message.Count());
            return true;
        }

        // --------------------------------------------------------------------
        //  关闭
        // --------------------------------------------------------------------
        /// <summary>函数 <c>Close</c>：按参数完成对应操作。</summary>
        /// <param name="status">输入参数 <c>status</c>。</param>
        /// <param name="description">输入参数 <c>description</c>。</param>
        /// <returns>操作结果。</returns>
        void Close(WebSocketCloseStatus status = WebSocketCloseStatus::NormalClosure,
                   const String& description = String())
        {
            if (state == WebSocketState::CloseReceived)
            {
                // 对端已请求关闭：回发 close 帧（RFC 6455 §5.5.1 关闭握手）
                // 后断开——Abort() 会跳过握手，对端只能等超时。
                Collections::List<Byte> payload;
                payload.PushBack(static_cast<Byte>((static_cast<UInt16>(status) >> 8) & 0xFF));
                payload.PushBack(static_cast<Byte>(static_cast<UInt16>(status) & 0xFF));
                const SizeType descriptionLength = description.Length();
                for (SizeType i = 0; i < descriptionLength; ++i)
                {
                    payload.PushBack(static_cast<Byte>(description[i]));
                }
                (void)SendControlFrame(0x8, payload.Data(), payload.Count(), true);
                socket.Close();
                state = WebSocketState::Closed;
                return;
            }
            if (state != WebSocketState::Open)
            {
                Abort();
                return;
            }

            Collections::List<Byte> payload;
            payload.PushBack(static_cast<Byte>((static_cast<UInt16>(status) >> 8) & 0xFF));
            payload.PushBack(static_cast<Byte>(static_cast<UInt16>(status) & 0xFF));
            const SizeType descriptionLength = description.Length();
            for (SizeType i = 0; i < descriptionLength; ++i)
            {
                payload.PushBack(static_cast<Byte>(description[i]));
            }

            (void)SendFrame(WebSocketMessageType::Close, payload.Data(), payload.Count(), true);
            state = WebSocketState::CloseSent;
            socket.Close();
            state = WebSocketState::Closed;
        }

        /// <summary>对应 ClientWebSocket.Abort：立刻断开，不发关闭帧</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Abort()
        {
            if (socket.IsValid())
            {
                socket.Close();
            }
            if (state != WebSocketState::Closed)
            {
                state = WebSocketState::Aborted;
            }
        }

        /// <summary>提供 <c>UnderlyingSocket</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Network::Socket& UnderlyingSocket() noexcept { return socket; }
    };
}  // namespace ASL::Net::WebSockets
