#pragma once

/// <summary>
/// ASL/Net/Http/Http2Connection.h —— HTTP/2 连接 / 流状态机、设置协商与流量控制。
/// </summary>
/// <remarks>
/// <para>
/// 为什么存在本模块：Http2Framing.h 只做"9 字节头 + 不透明载荷"的无状态成帧，
/// Hpack.h 只做"头部块 &lt;-&gt; 头部列表"的压缩 / 解压。两者都不持有连接状态，
/// 而 RFC 9113 第六节的全部语义（流生命周期、SETTINGS 协商、基于窗口的流量控制、
/// PING/GOAWAY 保活与关闭）都天然属于"一条连接一份状态"的实体。本类就是这层实体：
/// 它不做任何网络 I/O，调用方把收到的字节喂进来，它把需要发出的帧吐出去。
/// </para>
/// <para>
/// 为什么这样切分职责：状态机需要"记住"上一帧发生了什么（例如 INITIAL_WINDOW_SIZE
/// 变化要 retroactive 调整所有已存在流的窗口），这无法用静态函数表达；同时又不能把
/// socket 读写塞进来，否则无法在测试里用纯字节数组驱动。因此采用"被动 Receive +
/// 主动 SendXxx(output)"的接口形状，与库内 MqttCodec / Chunked 等编解码模块一致。
/// </para>
/// <para>
/// 复用边界：本文件不重写任何帧编解码或 HPACK 算法。所有输出帧经
/// <see cref="ASL::Net::Http::Http2::EncodeFrame"/> 生成；SETTINGS / PING /
/// WINDOW_UPDATE 载荷经对应的 Http2 静态函数生成；收到的头部块经
/// <see cref="ASL::Net::Http::Hpack::Decoder"/> 解码。
/// </para>
/// <para>
/// 明确的留白（不实现，见文件末尾说明）：PRIORITY 树、PUSH_PROMISE 主动推送、
/// ALTSVC / ORIGIN、服务器推送相关保留状态、连接迁移、自动化的接收窗口补充。
/// </para>
/// </remarks>

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "Hpack.h"
#include "Http2Framing.h"

#include <unordered_map>
#include <utility>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>
    /// Http2Connection 的内部实现细节：常量、POD 记录与无状态小工具。
    /// </summary>
    /// <remarks>
    /// 为什么放在 Implementation 命名空间：这些符号只服务于连接状态机的内部记账，
    /// 不该污染 ASL::Net::Http 的公共名字空间，也不该成为用户 API 的一部分。
    /// </remarks>
    namespace Implementation
    {
        /// <summary>SETTINGS_MAX_FRAME_SIZE 的下限 2^14（RFC 9113 §6.5.2）。</summary>
        inline constexpr UInt32 H2MinFrameSize = 16384;

        /// <summary>SETTINGS_MAX_FRAME_SIZE 的上限 2^24-1（RFC 9113 §6.5.2）。</summary>
        inline constexpr UInt32 H2MaxFrameSize = 16777215;

        /// <summary>流量控制窗口与单次增量的上限 2^31-1（RFC 9113 §6.9.2）。</summary>
        inline constexpr UInt32 H2MaxFlowControlWindow = 0x7FFFFFFFu;

        /// <summary>SETTINGS_INITIAL_WINDOW_SIZE 的默认值 65535（RFC 9113 §6.5.2 / §6.9.2）。</summary>
        inline constexpr UInt32 H2DefaultInitialWindow = 65535;

        /// <summary>
        /// 一条流的内部记录。State 存 StreamState 的原始字节值，以便本结构能在
        /// Http2Connection 类定义之前完整定义（嵌套枚举在类外不可见）。
        /// </summary>
        struct H2StreamRecord final
        {
            /// <summary>流状态，按 Http2Connection::StreamState 枚举值存放。</summary>
            UInt8 State = 0;

            /// <summary>本端还能发送多少字节（受对端 INITIAL_WINDOW_SIZE 与 WINDOW_UPDATE 控制）。</summary>
            Int64 SendWindow = static_cast<Int64>(H2DefaultInitialWindow);

            /// <summary>本端还能接收多少字节（受本端 INITIAL_WINDOW_SIZE 与发出的 WINDOW_UPDATE 控制）。</summary>
            Int64 ReceiveWindow = static_cast<Int64>(H2DefaultInitialWindow);

            /// <summary>本端是否已在某帧上设置了 END_STREAM（RFC 9113 §5.1）。</summary>
            bool LocalEndStream = false;

            /// <summary>对端是否已在某帧上设置了 END_STREAM（RFC 9113 §5.1）。</summary>
            bool PeerEndStream = false;
        };

        /// <summary>去掉可选填充后的载荷视图（RFC 9113 §6.1 / §6.2 的 Padded 标志）。</summary>
        struct H2PayloadView final
        {
            /// <summary>载荷起点；Valid=false 时无意义。</summary>
            const Byte* Data = nullptr;
            /// <summary>载荷有效字节数。</summary>
            SizeType Length = 0;
            /// <summary>填充字段是否合法。</summary>
            bool Valid = true;
        };

        /// <summary>从 4 字节大端缓冲读取 UInt32（RFC 9113 §4.1 网络字节序）。</summary>
        inline UInt32 H2ReadUInt32BE(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }

        /// <summary>向 4 字节缓冲写入大端 UInt32（RFC 9113 §4.1）。</summary>
        inline void H2WriteUInt32BE(Byte* data, UInt32 value) noexcept
        {
            data[0] = static_cast<Byte>((value >> 24) & 0xFFu);
            data[1] = static_cast<Byte>((value >> 16) & 0xFFu);
            data[2] = static_cast<Byte>((value >> 8) & 0xFFu);
            data[3] = static_cast<Byte>(value & 0xFFu);
        }

        /// <summary>测试原始标志字节是否含指定 Flag。</summary>
        inline bool H2HasFlag(UInt8 flags, Flag flag) noexcept
        {
            return (flags & static_cast<UInt8>(flag)) != 0u;
        }

        /// <summary>两数取小；避免为了一个 std::min 引入 &lt;algorithm&gt;。</summary>
        template <typename T>
        constexpr const T& H2Min(const T& left, const T& right) noexcept
        {
            return left < right ? left : right;
        }

        /// <summary>
        /// 按 Padded 标志剥掉载荷首字节表示的填充（RFC 9113 §6.1 DATA / §6.2 HEADERS）。
        /// </summary>
        /// <remarks>填充长度若越界，返回的 Valid=false，调用方应报 PROTOCOL_ERROR。</remarks>
        inline H2PayloadView H2StripPadding(const Byte* payload, SizeType length, UInt8 flags) noexcept
        {
            H2PayloadView view;
            if (!H2HasFlag(flags, Flag::Padded))
            {
                view.Data = payload;
                view.Length = length;
                return view;
            }
            if (payload == nullptr || length < 1)
            {
                view.Valid = false;
                return view;
            }
            const SizeType padLength = static_cast<SizeType>(payload[0]);
            if (padLength >= length)
            {
                view.Valid = false;
                return view;
            }
            view.Data = payload + 1;
            view.Length = length - 1 - padLength;
            return view;
        }
    }

    /// <summary>
    /// HTTP/2 连接状态机：接收帧、维护流与窗口、产出应答帧，完全不碰网络 I/O。
    /// </summary>
    /// <remarks>
    /// <para>
    /// 为什么用"一类一连接"：HPACK 的动态表是单向且跨头部块累积的（RFC 7541 §2.3.2），
    /// 流表与窗口也是连接级状态，因此一条连接必须有一个独立实例；本类故意不可拷贝，
    /// 以免状态被意外复制成两份却只驱动其中一份。
    /// </para>
    /// <para>
    /// 输入约定：<see cref="Receive"/> 假定传入的缓冲包含一个或多个**完整**帧；字节流
    /// 成帧（半帧缓存）由调用方负责，这与"不做网络 I/O"的边界一致。遇到半帧时本类
    /// 停止解析且不报错，等待调用方下次把完整帧一起喂进来。
    /// </para>
    /// </remarks>
    class Http2Connection final
    {
    public:
        /// <summary>本端在连接中的角色，决定本地流 ID 的奇偶性（RFC 9113 §5.1.1）。</summary>
        enum class Role : UInt8
        {
            /// <summary>客户端：主动流使用奇数 ID 1,3,5…。</summary>
            Client,
            /// <summary>服务端：主动流（PUSH_PROMISE）使用偶数 ID 2,4,6…。</summary>
            Server
        };

        /// <summary>流状态机（RFC 9113 §5.1）。</summary>
        enum class StreamState : UInt8
        {
            /// <summary>空闲：尚未发送或接收 HEADERS；收到 PRIORITY 可停留在此态。</summary>
            Idle,
            /// <summary>本地保留：已发 PUSH_PROMISE 承诺但该流尚未打开。</summary>
            ReservedLocal,
            /// <summary>对端保留：收到 PUSH_PROMISE 承诺但该流尚未打开。</summary>
            ReservedRemote,
            /// <summary>打开：两端都可发送任意帧。</summary>
            Open,
            /// <summary>本地半关闭：本端已发 END_STREAM，只能接收。</summary>
            HalfClosedLocal,
            /// <summary>对端半关闭：对端已发 END_STREAM，只能发送。</summary>
            HalfClosedRemote,
            /// <summary>关闭：终态，后续帧按 §5.1 忽略或报错。</summary>
            Closed
        };

        /// <summary>本端首帧 SETTINGS 中要宣告的参数（RFC 9113 §6.5.2）。</summary>
        /// <remarks>默认值即 RFC 规定的默认值；MaxHeaderListSize=0 表示不限制。</remarks>
        struct Settings final
        {
            /// <summary>SETTINGS_HEADER_TABLE_SIZE，默认 4096（RFC 9113 §6.5.2 / RFC 7541 §4.2）。</summary>
            UInt32 HeaderTableSize = 4096;

            /// <summary>SETTINGS_ENABLE_PUSH，默认 1 表示允许服务端推送（RFC 9113 §6.5.2）。</summary>
            UInt32 EnablePush = 1;

            /// <summary>SETTINGS_MAX_CONCURRENT_STREAMS，本实现默认 100（RFC 9113 §6.5.2）。</summary>
            UInt32 MaxConcurrentStreams = 100;

            /// <summary>SETTINGS_INITIAL_WINDOW_SIZE，默认 65535（RFC 9113 §6.5.2）。</summary>
            UInt32 InitialWindowSize = 65535;

            /// <summary>SETTINGS_MAX_FRAME_SIZE，必须在 16384..16777215（RFC 9113 §6.5.2）。</summary>
            UInt32 MaxFrameSize = 16384;

            /// <summary>SETTINGS_MAX_HEADER_LIST_SIZE，0 表示无限制（RFC 9113 §6.5.2）。</summary>
            UInt32 MaxHeaderListSize = 0;
        };

        /// <summary>一次 <see cref="Receive"/> 的产出。</summary>
        struct Events final
        {
            /// <summary>本轮需要发出的帧字节，可串联多个完整帧（SETTINGS ACK / PING ACK 等）。</summary>
            Collections::List<Byte> OutputFrames;

            /// <summary>是否发生连接级错误；一旦为真，后续 Receive / SendXxx 不再产出帧。</summary>
            bool ConnectionError = false;

            /// <summary>连接级错误的说明文本，含错误码与 RFC 9113 节号，便于定位。</summary>
            String ErrorMessage;
        };

        /// <summary>用默认 SETTINGS 构造一条连接（RFC 9113 §6.5）。</summary>
        /// <param name="role">本端角色，决定主动流 ID 的奇偶（RFC 9113 §5.1.1）。</param>
        /// <remarks>
        /// 为什么拆成两个重载而不是写默认实参 <c>= {}</c>：Settings 带 NSDMI，
        /// Clang 在"类定义内、成员函数外的默认实参"这一位置求值会触发
        /// "default member initializer needed ... outside of member functions"；
        /// 委派构造函数把 Settings{} 放到构造函数初始化列表（成员函数内）即可规避。
        /// </remarks>
        explicit Http2Connection(Role role)
            : Http2Connection(role, Settings{})
        {
        }

        /// <summary>构造一条连接，并显式指定本端 SETTINGS（RFC 9113 §6.5）。</summary>
        /// <param name="role">本端角色，决定主动流 ID 的奇偶（RFC 9113 §5.1.1）。</param>
        /// <param name="localSettings">本端 SETTINGS；其 InitialWindowSize 用作接收窗口初值。</param>
        /// <remarks>
        /// 为什么解码器用本端 HeaderTableSize 而编码器用对端 HeaderTableSize：
        /// 一端发布的 SETTINGS_HEADER_TABLE_SIZE 约束的是**对端编码器**的表中上限，
        /// 所以本端解码器按本端发布值建表、本端编码器按对端发布值建表（RFC 9113 §6.5.2）。
        /// </remarks>
        explicit Http2Connection(Role role, const Settings& localSettings)
            : roleValue(role),
              localSettingsValue(localSettings),
              peerSettingsValue(),
              nextLocalStreamId(role == Role::Client ? 1u : 2u),
              lastPeerStreamIdValue(0),
              connectionSendWindow(static_cast<Int64>(localSettings.InitialWindowSize)),
              connectionReceiveWindow(static_cast<Int64>(localSettings.InitialWindowSize)),
              goAwaySent(false),
              goAwayReceived(false),
              goAwayLastStreamId(0),
              connectionError(false),
              continuationPending(false),
              continuationStreamId(0),
              decoder(static_cast<SizeType>(localSettings.HeaderTableSize)),
              encoder(true)
        {
            encoder.SetMaxDynamicTableSize(static_cast<SizeType>(peerSettingsValue.HeaderTableSize));
        }

        /// <summary>构造 <c>Http2Connection</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Http2Connection&amp;</c>。</param>
        Http2Connection(const Http2Connection&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Http2Connection&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Http2Connection& operator=(const Http2Connection&) = delete;
        /// <summary>构造 <c>Http2Connection</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Http2Connection&amp;&amp;</c>。</param>
        Http2Connection(Http2Connection&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Http2Connection&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Http2Connection& operator=(Http2Connection&&) = delete;

        /// <summary>转发 Http2::ClientConnectionPreface，方便调用方只 include 本头。</summary>
        /// <returns>24 字节客户端前言的文本视图（RFC 9113 §3.4）。</returns>
        [[nodiscard]] static StringView ClientConnectionPreface() noexcept
        {
            return Http2::ClientConnectionPreface();
        }

        /// <summary>按角色返回本端应在 TCP 连接上首先写出的前言。</summary>
        /// <returns>客户端返回 24 字节前言；服务端返回空视图（服务端不发言）。</returns>
        [[nodiscard]] StringView GetPreface() const noexcept
        {
            return roleValue == Role::Client ? Http2::ClientConnectionPreface() : StringView("", 0);
        }

        /// <summary>喂入一段连接字节（可能含多个完整帧），返回本轮产出。</summary>
        /// <param name="data">缓冲起点；可为 nullptr（此时视为无输入）。</param>
        /// <param name="length">可读字节数。</param>
        /// <returns>需要发出的帧、以及是否发生连接级错误。</returns>
        /// <remarks>
        /// 为什么一次喂多帧也支持：TCP 是字节流，一次 read 常包含多个帧；循环解析能避免
        /// 调用方自己拆帧。半帧被留在缓冲里等下次（不缓存、不报错），见类级备注。
        /// </remarks>
        Events Receive(const Byte* data, SizeType length)
        {
            Events events;
            if (connectionError)
            {
                events.ConnectionError = true;
                events.ErrorMessage = connectionErrorMessage;
                return events;
            }
            if (data == nullptr || length < 9)
            {
                return events;
            }

            SizeType offset = 0;
            while (length - offset >= 9)
            {
                FrameHeader header;
                SizeType payloadOffset = 0;
                if (!Http2::TryDecodeHeader(data + offset, length - offset, header, payloadOffset))
                {
                    break;
                }
                const SizeType remaining = length - offset - payloadOffset;
                if (header.Length > remaining)
                {
                    // 半帧：不在本类缓存，交由调用方重喂（RFC 9113 §4.1 的成帧边界）。
                    break;
                }

                const Byte* payload = data + offset + payloadOffset;
                ProcessFrame(header, payload, events);
                if (events.ConnectionError)
                {
                    break;
                }
                offset += payloadOffset + static_cast<SizeType>(header.Length);
            }
            return events;
        }

        /// <summary>本地发起一条新流，返回分配到的 streamId；失败返回 0。</summary>
        /// <returns>客户端为 1,3,5…，服务端为 2,4,6…（RFC 9113 §5.1.1）。</returns>
        /// <remarks>
        /// 为什么在 GOAWAY 之后拒绝：收到或发出 GOAWAY 后不再建立新流（RFC 9113 §6.8）；
        /// 为什么检查对端 MAX_CONCURRENT_STREAMS：该值限制本端可同时发起的流数（§6.5.2）。
        /// 此时流仍为 Idle，要等 <see cref="SendHeaders"/> 才转成 Open（§5.1）。
        /// </remarks>
        UInt32 BeginStream()
        {
            if (connectionError || goAwaySent || goAwayReceived)
            {
                return 0;
            }
            if (CountActiveLocalStreams() >= peerSettingsValue.MaxConcurrentStreams)
            {
                return 0;
            }
            const UInt32 streamId = nextLocalStreamId;
            if (streamId == 0 || streamId > Implementation::H2MaxFlowControlWindow)
            {
                return 0;
            }
            nextLocalStreamId += 2;

            Implementation::H2StreamRecord record;
            record.State = static_cast<UInt8>(StreamState::Idle);
            record.SendWindow = static_cast<Int64>(peerSettingsValue.InitialWindowSize);
            record.ReceiveWindow = static_cast<Int64>(localSettingsValue.InitialWindowSize);
            streams.emplace(streamId, record);
            return streamId;
        }

        /// <summary>
        /// 本地发送 HEADERS（调用方已用 Hpack::Encoder 编好 header block）。
        /// </summary>
        /// <param name="streamId">本端已发起的流 ID。</param>
        /// <param name="block">HPACK 头部块字节。</param>
        /// <param name="blockLength">头部块长度。</param>
        /// <param name="endStream">是否同时设置 END_STREAM（RFC 9113 §4.1）。</param>
        /// <param name="output">产出帧追加到此处（不清空原有内容）。</param>
        /// <returns>流合法且已产出帧时为 true。</returns>
        /// <remarks>
        /// 为什么会自动分片：HEADERS 与 CONTINUATION 都受对端 SETTINGS_MAX_FRAME_SIZE
        /// 限制（RFC 9113 §4.2 / §6.5.2），END_HEADERS 只出现在最后一片（§6.10）。
        /// </remarks>
        bool SendHeaders(UInt32 streamId, const Byte* block, SizeType blockLength,
                         bool endStream, Collections::List<Byte>& output)
        {
            if (connectionError || goAwaySent || streamId == 0 ||
                IsPeerInitiated(streamId) || (blockLength > 0 && block == nullptr))
            {
                return false;
            }
            const auto found = streams.find(streamId);
            if (found == streams.end())
            {
                return false;
            }
            const StreamState state = static_cast<StreamState>(found->second.State);
            if (state == StreamState::Closed || state == StreamState::HalfClosedLocal ||
                state == StreamState::HalfClosedRemote)
            {
                return false;
            }

            const UInt32 maxFrame = peerSettingsValue.MaxFrameSize;
            UInt8 firstFlags = endStream ? static_cast<UInt8>(Flag::EndStream) : 0u;
            SizeType offset = 0;
            bool first = true;
            while (true)
            {
                SizeType chunk = blockLength - offset;
                if (chunk > static_cast<SizeType>(maxFrame))
                {
                    chunk = static_cast<SizeType>(maxFrame);
                }
                const bool last = (offset + chunk >= blockLength);
                UInt8 flags = first ? firstFlags : 0u;
                if (last)
                {
                    flags = static_cast<UInt8>(flags | static_cast<UInt8>(Flag::EndHeaders));
                }
                const FrameType type = first ? FrameType::Headers : FrameType::Continuation;
                output.AddRange(Http2::EncodeFrame(
                    type, flags, streamId,
                    chunk == 0 ? nullptr : block + offset, chunk));
                offset += chunk;
                first = false;
                if (last)
                {
                    break;
                }
            }

            // 状态迁移遵循 RFC 9113 §5.1：Idle->Open，END_STREAM 落到 HalfClosedLocal。
            if (state == StreamState::Idle)
            {
                found->second.State = static_cast<UInt8>(StreamState::Open);
            }
            if (endStream)
            {
                found->second.LocalEndStream = true;
                found->second.State = static_cast<UInt8>(StreamState::HalfClosedLocal);
            }
            return true;
        }

        /// <summary>用本类内部的 Hpack::Encoder 编码一组头部并发送（便捷重载）。</summary>
        /// <param name="streamId">本端已发起的流 ID。</param>
        /// <param name="headers">头部列表，由内部编码器按当前对端表大小上限压缩。</param>
        /// <param name="endStream">是否设置 END_STREAM。</param>
        /// <param name="output">产出帧追加到此处。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 为什么提供该重载：本类已经持有与对端 SETTINGS_HEADER_TABLE_SIZE 同步的编码器
        /// （RFC 9113 §6.5.2），调用方直接用它可避免"自己建的编码器没跟随 SETTINGS"的坑。
        /// </remarks>
        bool SendHeaders(UInt32 streamId, const Hpack::HeaderList& headers,
                         bool endStream, Collections::List<Byte>& output)
        {
            Collections::List<Byte> block;
            encoder.Encode(headers, block);
            return SendHeaders(streamId, block.Count() == 0 ? nullptr : block.Data(),
                               block.Count(), endStream, output);
        }

        /// <summary>
        /// 本地发送 DATA，受连接级与流级窗口双重限制；返回实际可发送字节数。
        /// </summary>
        /// <param name="streamId">目标流 ID。</param>
        /// <param name="data">应用数据。</param>
        /// <param name="length">请求发送的字节数。</param>
        /// <param name="endStream">是否在本批数据全部发出后置 END_STREAM。</param>
        /// <param name="output">产出帧追加到此处。</param>
        /// <returns>实际发出的字节数；0 表示被窗口阻塞或流非法（RFC 9113 §6.9）。</returns>
        /// <remarks>
        /// 为什么取两个窗口的较小值并同时扣减：RFC 9113 §6.9.3 规定 DATA 发送方必须同时
        /// 受连接窗口与流窗口约束，发送后两个窗口都要相应减少。为什么自动分片：每帧载荷
        /// 不得超过对端 SETTINGS_MAX_FRAME_SIZE（§4.2）。END_STREAM 只在请求的数据全部
        /// 发出时才置位，绝不因窗口截断而提前结束流。
        /// </remarks>
        SizeType SendData(UInt32 streamId, const Byte* data, SizeType length,
                          bool endStream, Collections::List<Byte>& output)
        {
            if (connectionError || goAwaySent || streamId == 0 ||
                (length > 0 && data == nullptr))
            {
                return 0;
            }
            const auto found = streams.find(streamId);
            if (found == streams.end())
            {
                return 0;
            }
            const StreamState state = static_cast<StreamState>(found->second.State);
            if (state != StreamState::Open && state != StreamState::HalfClosedRemote)
            {
                return 0;
            }

            const Int64 available = Implementation::H2Min<Int64>(
                connectionSendWindow, found->second.SendWindow);
            if (available <= 0)
            {
                return 0;
            }
            const SizeType sendable = static_cast<SizeType>(
                Implementation::H2Min<Int64>(available, static_cast<Int64>(length)));
            if (sendable == 0)
            {
                return 0;
            }

            UInt32 maxFrame = peerSettingsValue.MaxFrameSize;
            if (maxFrame > 0xFFFFFFu)
            {
                maxFrame = 0xFFFFFFu;
            }
            SizeType sent = 0;
            while (sent < sendable)
            {
                SizeType chunk = sendable - sent;
                if (chunk > static_cast<SizeType>(maxFrame))
                {
                    chunk = static_cast<SizeType>(maxFrame);
                }
                UInt8 flags = 0u;
                if (endStream && sent + chunk == sendable && sendable == length)
                {
                    flags = static_cast<UInt8>(Flag::EndStream);
                }
                output.AddRange(Http2::EncodeFrame(
                    FrameType::Data, flags, streamId, data + sent, chunk));
                sent += chunk;
            }

            connectionSendWindow -= static_cast<Int64>(sent);
            found->second.SendWindow -= static_cast<Int64>(sent);
            if (endStream && sendable == length)
            {
                found->second.LocalEndStream = true;
                found->second.State = state == StreamState::Open
                    ? static_cast<UInt8>(StreamState::HalfClosedLocal)
                    : static_cast<UInt8>(StreamState::Closed);
            }
            return sent;
        }

        /// <summary>发送 WINDOW_UPDATE，告知对端扩大本端接收窗口。</summary>
        /// <param name="streamId">0 表示连接级，否则为流级（RFC 9113 §6.9）。</param>
        /// <param name="increment">增量，合法范围 1..2^31-1。</param>
        /// <param name="output">产出帧追加到此处。</param>
        /// <returns>增量合法且帧已产出返回 true。</returns>
        /// <remarks>
        /// 为什么把 0 与 &gt;2^31-1 都判非法：RFC 9113 §6.9 规定保留位（第 31 位）必须为 0，
        /// 且增量为 0 是错误；Http2::EncodeWindowUpdate 也会对越界值返回空载荷。
        /// </remarks>
        bool SendWindowUpdate(UInt32 streamId, UInt32 increment, Collections::List<Byte>& output)
        {
            if (connectionError || increment == 0 ||
                increment > Implementation::H2MaxFlowControlWindow)
            {
                return false;
            }
            const Collections::List<Byte> payload = Http2::EncodeWindowUpdate(streamId, increment);
            if (payload.Count() == 0)
            {
                return false;
            }
            output.AddRange(Http2::EncodeFrame(
                FrameType::WindowUpdate, 0u, streamId, payload.Data(), payload.Count()));

            // 本端已告知对端扩大窗口，同步增加本端记录的接收额度（RFC 9113 §6.9.2）。
            if (streamId == 0)
            {
                connectionReceiveWindow += static_cast<Int64>(increment);
            }
            else
            {
                const auto found = streams.find(streamId);
                if (found != streams.end())
                {
                    found->second.ReceiveWindow += static_cast<Int64>(increment);
                }
            }
            return true;
        }

        /// <summary>发送 RST_STREAM 立即终止一条流（RFC 9113 §6.4）。</summary>
        /// <param name="streamId">目标流（不能为 0）。</param>
        /// <param name="errorCode">错误码，按 RFC 9113 §7 的 Error Code  registries。</param>
        /// <param name="output">产出帧追加到此处。</param>
        /// <returns>成功返回 true。</returns>
        bool SendRstStream(UInt32 streamId, UInt32 errorCode, Collections::List<Byte>& output)
        {
            if (connectionError || streamId == 0)
            {
                return false;
            }
            Byte payload[4] = {};
            Implementation::H2WriteUInt32BE(payload, errorCode);
            output.AddRange(Http2::EncodeFrame(FrameType::RstStream, 0u, streamId, payload, 4));
            const auto found = streams.find(streamId);
            if (found != streams.end())
            {
                found->second.State = static_cast<UInt8>(StreamState::Closed);
            }
            return true;
        }

        /// <summary>发送 GOAWAY，声明本端不再处理新流（RFC 9113 §6.8）。</summary>
        /// <param name="lastStreamId">本端成功处理的最后一个流 ID。</param>
        /// <param name="errorCode">关闭原因的错误码。</param>
        /// <param name="output">产出帧追加到此处。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>之后 <see cref="BeginStream"/> 一律返回 0；这是 §6.8 的直接要求。</remarks>
        bool SendGoAway(UInt32 lastStreamId, UInt32 errorCode, Collections::List<Byte>& output)
        {
            if (connectionError)
            {
                return false;
            }
            Byte payload[8] = {};
            Implementation::H2WriteUInt32BE(payload, lastStreamId);
            Implementation::H2WriteUInt32BE(payload + 4, errorCode);
            output.AddRange(Http2::EncodeFrame(FrameType::GoAway, 0u, 0, payload, 8));
            goAwaySent = true;
            goAwayLastStreamId = lastStreamId;
            return true;
        }

        /// <summary>查询流状态；不存在的流视为 Closed（RFC 9113 §5.1 的终态语义）。</summary>
        [[nodiscard]] StreamState GetStreamState(UInt32 streamId) const
        {
            const auto found = streams.find(streamId);
            if (found == streams.end())
            {
                return StreamState::Closed;
            }
            return static_cast<StreamState>(found->second.State);
        }

        /// <summary>查询当前可发送窗口；streamId=0 返回连接级窗口（RFC 9113 §6.9）。</summary>
        /// <remarks>内部用 Int64 记账以容忍 SETTINGS 调整时的差值，对外永远钳到 0..2^31-1。</remarks>
        [[nodiscard]] UInt32 LocalWindowSize(UInt32 streamId) const
        {
            Int64 window = 0;
            if (streamId == 0)
            {
                window = connectionSendWindow;
            }
            else
            {
                const auto found = streams.find(streamId);
                if (found != streams.end())
                {
                    window = found->second.SendWindow;
                }
            }
            if (window <= 0)
            {
                return 0;
            }
            return static_cast<UInt32>(Implementation::H2Min<Int64>(
                window, static_cast<Int64>(Implementation::H2MaxFlowControlWindow)));
        }

        /// <summary>返回构造时设定的本端 SETTINGS（不可变，RFC 9113 §6.5）。</summary>
        [[nodiscard]] const Settings& LocalSettings() const noexcept
        {
            return localSettingsValue;
        }

        /// <summary>返回当前生效的对端 SETTINGS 快照（RFC 9113 §6.5）。</summary>
        [[nodiscard]] Settings PeerSettings() const noexcept
        {
            return peerSettingsValue;
        }

        /// <summary>返回迄今收到的最大流 ID，用于 GOAWAY 的 lastStreamId（RFC 9113 §6.8）。</summary>
        [[nodiscard]] UInt32 LastPeerStreamId() const noexcept
        {
            return lastPeerStreamIdValue;
        }

        /// <summary>返回本类解码器最近一次成功解出的头部列表（RFC 9113 §4.3 / RFC 7541）。</summary>
        /// <remarks>供调用方取用收到的 HEADERS 内容；本类不解释任何具体头部字段。</remarks>
        [[nodiscard]] const Hpack::HeaderList& LastDecodedHeaders() const noexcept
        {
            return lastDecodedHeaders;
        }

    private:
        /// <summary>记录连接级错误并写入说明，后续所有操作都不再产出帧。</summary>
        void RaiseConnectionError(Events& events, const char* message)
        {
            if (!connectionError)
            {
                connectionError = true;
                connectionErrorMessage = message;
            }
            events.ConnectionError = true;
            events.ErrorMessage = connectionErrorMessage;
        }

        /// <summary>流 ID 是否应由对端发起（RFC 9113 §5.1.1：客户端奇、服务端偶）。</summary>
        [[nodiscard]] bool IsPeerInitiated(UInt32 streamId) const noexcept
        {
            const UInt32 localParity = roleValue == Role::Client ? 1u : 0u;
            return (streamId & 1u) != localParity;
        }

        /// <summary>统计本端发起且尚未结束的流数，用于 MAX_CONCURRENT_STREAMS（§6.5.2）。</summary>
        [[nodiscard]] UInt32 CountActiveLocalStreams() const noexcept
        {
            UInt32 count = 0;
            for (const auto& entry : streams)
            {
                if (IsPeerInitiated(entry.first))
                {
                    continue;
                }
                const StreamState state = static_cast<StreamState>(entry.second.State);
                if (state == StreamState::Open || state == StreamState::HalfClosedLocal ||
                    state == StreamState::HalfClosedRemote || state == StreamState::ReservedLocal)
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>
        /// 校验收到的流 ID 单调性：新流 ID 不得小于已见过的最大 ID（RFC 9113 §5.1.1）。
        /// </summary>
        bool CheckReceivedStreamId(UInt32 streamId, Events& events)
        {
            if (streamId == 0)
            {
                return true;
            }
            const bool known = streams.find(streamId) != streams.end();
            if (!known && streamId < lastPeerStreamIdValue)
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §5.1.1): received stream identifier went backwards");
                return false;
            }
            if (streamId > lastPeerStreamIdValue)
            {
                lastPeerStreamIdValue = streamId;
            }
            return true;
        }

        /// <summary>为收到的帧取得或创建流记录（新流以 Idle 起步，RFC 9113 §5.1）。</summary>
        Implementation::H2StreamRecord& EnsureStream(UInt32 streamId)
        {
            const auto found = streams.find(streamId);
            if (found != streams.end())
            {
                return found->second;
            }
            Implementation::H2StreamRecord record;
            record.State = static_cast<UInt8>(StreamState::Idle);
            record.SendWindow = static_cast<Int64>(peerSettingsValue.InitialWindowSize);
            record.ReceiveWindow = static_cast<Int64>(localSettingsValue.InitialWindowSize);
            return streams.emplace(streamId, record).first->second;
        }

        /// <summary>用 HPACK 解码器解一个完整头部块，并校验本端 MAX_HEADER_LIST_SIZE。</summary>
        void DecodeHeaderBlock(Events& events, const Byte* block, SizeType length)
        {
            lastDecodedHeaders.Clear();
            if (!decoder.Decode(block, length, lastDecodedHeaders))
            {
                RaiseConnectionError(events,
                    "COMPRESSION_ERROR (RFC 9113 §4.3): HPACK header block decode failed");
                return;
            }
            if (localSettingsValue.MaxHeaderListSize != 0)
            {
                UInt64 total = 0;
                for (const auto& header : lastDecodedHeaders)
                {
                    // RFC 9113 §6.5.2：头部列表大小按 name+value+32 字节开销计。
                    total += static_cast<UInt64>(header.first.Length()) +
                             static_cast<UInt64>(header.second.Length()) + 32u;
                }
                if (total > static_cast<UInt64>(localSettingsValue.MaxHeaderListSize))
                {
                    RaiseConnectionError(events,
                        "ENHANCE_YOUR_CALM (RFC 9113 §6.5.2): header list exceeds local max size");
                }
            }
        }

        /// <summary>按帧类型分派到具体处理逻辑（RFC 9113 §4.1）。</summary>
        void ProcessFrame(const FrameHeader& header, const Byte* payload, Events& events)
        {
            switch (header.Type)
            {
                case FrameType::Data:          HandleData(header, payload, events); break;
                case FrameType::Headers:       HandleHeaders(header, payload, events); break;
                case FrameType::Priority:      break;  // 不实现优先级树，按 §6.3 忽略。
                case FrameType::RstStream:     HandleRstStream(header, events); break;
                case FrameType::Settings:      HandleSettings(header, payload, events); break;
                case FrameType::PushPromise:   break;  // 不实现服务器推送，按 §6.6 忽略。
                case FrameType::Ping:          HandlePing(header, payload, events); break;
                case FrameType::GoAway:        HandleGoAway(header, payload, events); break;
                case FrameType::WindowUpdate:  HandleWindowUpdate(header, payload, events); break;
                case FrameType::Continuation:  HandleContinuation(header, payload, events); break;
                default:                       break;  // 未知类型按 §4.1 忽略。
            }
        }

        /// <summary>处理收到的 DATA：扣减接收窗口并推进 END_STREAM（RFC 9113 §6.1 / §6.9）。</summary>
        void HandleData(const FrameHeader& header, const Byte* payload, Events& events)
        {
            if (header.StreamId == 0)
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.1): DATA with stream id 0");
                return;
            }
            if (!CheckReceivedStreamId(header.StreamId, events))
            {
                return;
            }
            const auto found = streams.find(header.StreamId);
            if (found == streams.end())
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.1): DATA on unknown stream");
                return;
            }
            const StreamState state = static_cast<StreamState>(found->second.State);
            if (state == StreamState::Closed)
            {
                return;  // §5.1：对 Closed 流的帧忽略。
            }
            if (state == StreamState::Idle || state == StreamState::ReservedRemote ||
                state == StreamState::ReservedLocal)
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.1): DATA on idle/reserved stream");
                return;
            }

            const Implementation::H2PayloadView view =
                Implementation::H2StripPadding(payload, static_cast<SizeType>(header.Length), header.Flags);
            if (!view.Valid)
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.1): invalid DATA padding");
                return;
            }
            const Int64 size = static_cast<Int64>(view.Length);
            if (size > connectionReceiveWindow || size > found->second.ReceiveWindow)
            {
                RaiseConnectionError(events, "FLOW_CONTROL_ERROR (RFC 9113 §6.9): received DATA exceeds window");
                return;
            }
            connectionReceiveWindow -= size;
            found->second.ReceiveWindow -= size;

            if (Implementation::H2HasFlag(header.Flags, Flag::EndStream))
            {
                found->second.PeerEndStream = true;
                if (state == StreamState::Open)
                {
                    found->second.State = static_cast<UInt8>(StreamState::HalfClosedRemote);
                }
                else if (state == StreamState::HalfClosedLocal)
                {
                    found->second.State = static_cast<UInt8>(StreamState::Closed);
                }
            }
        }

        /// <summary>处理收到的 HEADERS：推进流状态并用 HPACK 解码头部块（§6.2 / §5.1）。</summary>
        void HandleHeaders(const FrameHeader& header, const Byte* payload, Events& events)
        {
            if (header.StreamId == 0)
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.2): HEADERS with stream id 0");
                return;
            }
            if (!CheckReceivedStreamId(header.StreamId, events))
            {
                return;
            }
            const bool known = streams.find(header.StreamId) != streams.end();
            if (!known && !IsPeerInitiated(header.StreamId))
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §5.1.1): peer opened stream with local parity");
                return;
            }

            Implementation::H2StreamRecord& record = EnsureStream(header.StreamId);
            const StreamState state = static_cast<StreamState>(record.State);
            if (state == StreamState::Closed)
            {
                return;
            }
            if (state == StreamState::HalfClosedRemote)
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §5.1): HEADERS after peer END_STREAM");
                return;
            }
            if (state == StreamState::Idle)
            {
                record.State = static_cast<UInt8>(StreamState::Open);
            }
            else if (state == StreamState::ReservedRemote)
            {
                record.State = static_cast<UInt8>(StreamState::HalfClosedLocal);
            }

            Implementation::H2PayloadView view =
                Implementation::H2StripPadding(payload, static_cast<SizeType>(header.Length), header.Flags);
            if (!view.Valid)
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.2): invalid HEADERS padding");
                return;
            }
            if (Implementation::H2HasFlag(header.Flags, Flag::Priority))
            {
                if (view.Length < 5)
                {
                    RaiseConnectionError(events,
                        "PROTOCOL_ERROR (RFC 9113 §6.2): HEADERS priority field truncated");
                    return;
                }
                view.Data += 5;
                view.Length -= 5;
            }

            if (!Implementation::H2HasFlag(header.Flags, Flag::EndHeaders))
            {
                // RFC 9113 §6.10：HEADERS（无 END_HEADERS）与 CONTINUATION 之间
                // 出现任何其他帧都是连接错误——静默覆盖会让前一条流的头部块
                // 无声丢失、流卡在 Open 状态。
                if (continuationPending)
                {
                    RaiseConnectionError(events,
                        "PROTOCOL_ERROR (RFC 9113 §6.10): interlaced header block");
                    return;
                }
                // 头部块跨 CONTINUATION 分片，先攒着，END_HEADERS 到齐再解码（§6.10）。
                continuationPending = true;
                continuationStreamId = header.StreamId;
                continuationBuffer.Clear();
                if (view.Length != 0)
                {
                    continuationBuffer.AddRange(view.Data, view.Length);
                }
            }
            else
            {
                if (continuationPending)
                {
                    RaiseConnectionError(events,
                        "PROTOCOL_ERROR (RFC 9113 §6.10): HEADERS arrived before CONTINUATION ended");
                    return;
                }
                DecodeHeaderBlock(events, view.Data, view.Length);
                if (events.ConnectionError)
                {
                    return;
                }
            }

            if (Implementation::H2HasFlag(header.Flags, Flag::EndStream))
            {
                record.PeerEndStream = true;
                const StreamState current = static_cast<StreamState>(record.State);
                if (current == StreamState::Open || current == StreamState::Idle)
                {
                    record.State = static_cast<UInt8>(StreamState::HalfClosedRemote);
                }
                else if (current == StreamState::HalfClosedLocal)
                {
                    record.State = static_cast<UInt8>(StreamState::Closed);
                }
            }
        }

        /// <summary>处理 RST_STREAM：把流置为 Closed（RFC 9113 §6.4）。</summary>
        void HandleRstStream(const FrameHeader& header, Events& events)
        {
            if (header.Length != 4)
            {
                RaiseConnectionError(events,
                    "FRAME_SIZE_ERROR (RFC 9113 §6.4): RST_STREAM length must be 4");
                return;
            }
            if (header.StreamId == 0 || !CheckReceivedStreamId(header.StreamId, events))
            {
                return;
            }
            const auto found = streams.find(header.StreamId);
            if (found == streams.end())
            {
                return;
            }
            const StreamState state = static_cast<StreamState>(found->second.State);
            if (state == StreamState::Idle)
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §6.4): RST_STREAM on idle stream");
                return;
            }
            found->second.State = static_cast<UInt8>(StreamState::Closed);
        }

        /// <summary>处理 SETTINGS：协商参数、回 ACK、按差值调整所有流窗口（§6.5 / §6.9.2）。</summary>
        void HandleSettings(const FrameHeader& header, const Byte* payload, Events& events)
        {
            if (header.StreamId != 0)
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §6.5): SETTINGS with non-zero stream id");
                return;
            }
            if (Implementation::H2HasFlag(header.Flags, Flag::Ack))
            {
                if (header.Length != 0)
                {
                    RaiseConnectionError(events,
                        "FRAME_SIZE_ERROR (RFC 9113 §6.5): SETTINGS ACK with non-empty payload");
                }
                return;  // 对端确认了我的 SETTINGS，本端状态无需变化。
            }

            std::vector<std::pair<UInt16, UInt32>> params;
            if (!Http2::TryDecodeSettings(payload, static_cast<SizeType>(header.Length), params))
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §6.5): malformed SETTINGS payload");
                return;
            }

            // 先在副本上校验，全部合法才提交，避免"半协商"状态（RFC 9113 §6.5.2）。
            Settings updated = peerSettingsValue;
            for (const auto& param : params)
            {
                switch (param.first)
                {
                    case 1:  // SETTINGS_HEADER_TABLE_SIZE
                        updated.HeaderTableSize = param.second;
                        break;
                    case 2:  // SETTINGS_ENABLE_PUSH，只能是 0 或 1
                        if (param.second > 1)
                        {
                            RaiseConnectionError(events,
                                "PROTOCOL_ERROR (RFC 9113 §6.5.2): ENABLE_PUSH must be 0 or 1");
                            return;
                        }
                        updated.EnablePush = param.second;
                        break;
                    case 3:  // SETTINGS_MAX_CONCURRENT_STREAMS
                        updated.MaxConcurrentStreams = param.second;
                        break;
                    case 4:  // SETTINGS_INITIAL_WINDOW_SIZE
                        if (param.second > Implementation::H2MaxFlowControlWindow)
                        {
                            RaiseConnectionError(events,
                                "FLOW_CONTROL_ERROR (RFC 9113 §6.5.2): INITIAL_WINDOW_SIZE exceeds 2^31-1");
                            return;
                        }
                        updated.InitialWindowSize = param.second;
                        break;
                    case 5:  // SETTINGS_MAX_FRAME_SIZE
                        if (param.second < Implementation::H2MinFrameSize ||
                            param.second > Implementation::H2MaxFrameSize)
                        {
                            RaiseConnectionError(events,
                                "PROTOCOL_ERROR (RFC 9113 §6.5.2): MAX_FRAME_SIZE out of range");
                            return;
                        }
                        updated.MaxFrameSize = param.second;
                        break;
                    case 6:  // SETTINGS_MAX_HEADER_LIST_SIZE
                        updated.MaxHeaderListSize = param.second;
                        break;
                    default:
                        break;  // 未知 ID 按 §6.5.2 忽略。
                }
            }

            if (updated.InitialWindowSize != peerSettingsValue.InitialWindowSize)
            {
                const Int64 delta = static_cast<Int64>(updated.InitialWindowSize) -
                                    static_cast<Int64>(peerSettingsValue.InitialWindowSize);
                // RFC 9113 §6.9.2：变化必须对每条已存在流 retroactive 生效；
                // 任一窗口被减成负值即 FLOW_CONTROL_ERROR，且不提交任何变更。
                for (const auto& entry : streams)
                {
                    if (entry.second.SendWindow + delta < 0)
                    {
                        RaiseConnectionError(events,
                            "FLOW_CONTROL_ERROR (RFC 9113 §6.9.2): INITIAL_WINDOW_SIZE delta makes window negative");
                        return;
                    }
                }
                for (auto& entry : streams)
                {
                    entry.second.SendWindow += delta;
                }
            }

            peerSettingsValue = updated;
            encoder.SetMaxDynamicTableSize(static_cast<SizeType>(peerSettingsValue.HeaderTableSize));

            // 无 ACK 的 SETTINGS 必须回一个 9 字节 ACK 帧（RFC 9113 §6.5）。
            events.OutputFrames.AddRange(Http2::EncodeFrame(
                FrameType::Settings, static_cast<UInt8>(Flag::Ack), 0, nullptr, 0));
        }

        /// <summary>处理 PING：无 ACK 时原样回 8 字节载荷（RFC 9113 §6.7）。</summary>
        void HandlePing(const FrameHeader& header, const Byte* payload, Events& events)
        {
            if (header.StreamId != 0 || header.Length != 8)
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.7): malformed PING frame");
                return;
            }
            if (Implementation::H2HasFlag(header.Flags, Flag::Ack))
            {
                return;
            }
            events.OutputFrames.AddRange(Http2::EncodeFrame(
                FrameType::Ping, static_cast<UInt8>(Flag::Ack), 0, payload, 8));
        }

        /// <summary>处理 GOAWAY：记录 lastStreamId，之后拒绝建新流（RFC 9113 §6.8）。</summary>
        void HandleGoAway(const FrameHeader& header, const Byte* payload, Events& events)
        {
            if (header.StreamId != 0 || header.Length < 8)
            {
                RaiseConnectionError(events, "PROTOCOL_ERROR (RFC 9113 §6.8): malformed GOAWAY frame");
                return;
            }
            const UInt32 lastStreamId = Implementation::H2ReadUInt32BE(payload);
            // 后续 GOAWAY 的 lastStreamId 不得增大（§6.8），只记录更大的那个。
            if (!goAwayReceived || lastStreamId > goAwayLastStreamId)
            {
                goAwayLastStreamId = lastStreamId;
            }
            goAwayReceived = true;
            (void)Implementation::H2ReadUInt32BE(payload + 4);  // errorCode：本类不解释。
        }

        /// <summary>处理 WINDOW_UPDATE：扩大发送窗口并检查 2^31-1 上限（§6.9 / §6.9.2）。</summary>
        void HandleWindowUpdate(const FrameHeader& header, const Byte* payload, Events& events)
        {
            if (header.Length != 4 || payload == nullptr)
            {
                RaiseConnectionError(events,
                    "FRAME_SIZE_ERROR (RFC 9113 §6.9): WINDOW_UPDATE length must be 4");
                return;
            }
            const UInt32 raw = Implementation::H2ReadUInt32BE(payload);
            if ((raw & 0x80000000u) != 0u || raw > Implementation::H2MaxFlowControlWindow)
            {
                RaiseConnectionError(events,
                    "FLOW_CONTROL_ERROR (RFC 9113 §6.9): WINDOW_UPDATE increment exceeds 2^31-1");
                return;
            }
            if (raw == 0)
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §6.9): WINDOW_UPDATE increment is zero");
                return;
            }
            const Int64 increment = static_cast<Int64>(raw);

            if (header.StreamId == 0)
            {
                const Int64 updated = connectionSendWindow + increment;
                if (updated > static_cast<Int64>(Implementation::H2MaxFlowControlWindow))
                {
                    RaiseConnectionError(events,
                        "FLOW_CONTROL_ERROR (RFC 9113 §6.9.2): connection window exceeds 2^31-1");
                    return;
                }
                connectionSendWindow = updated;
                return;
            }

            if (!CheckReceivedStreamId(header.StreamId, events))
            {
                return;
            }
            const auto found = streams.find(header.StreamId);
            if (found == streams.end())
            {
                return;  // §6.9：对未知/已关闭流的 WINDOW_UPDATE 可忽略。
            }
            const StreamState state = static_cast<StreamState>(found->second.State);
            if (state == StreamState::Closed)
            {
                return;
            }
            const Int64 updated = found->second.SendWindow + increment;
            if (updated > static_cast<Int64>(Implementation::H2MaxFlowControlWindow))
            {
                RaiseConnectionError(events,
                    "FLOW_CONTROL_ERROR (RFC 9113 §6.9.2): stream window exceeds 2^31-1");
                return;
            }
            found->second.SendWindow = updated;
        }

        /// <summary>处理 CONTINUATION：拼齐头部块后解码（RFC 9113 §6.10）。</summary>
        void HandleContinuation(const FrameHeader& header, const Byte* payload, Events& events)
        {
            if (!continuationPending || header.StreamId != continuationStreamId)
            {
                RaiseConnectionError(events,
                    "PROTOCOL_ERROR (RFC 9113 §6.10): unexpected CONTINUATION frame");
                return;
            }
            if (!CheckReceivedStreamId(header.StreamId, events))
            {
                return;
            }
            if (header.Length != 0 && payload != nullptr)
            {
                continuationBuffer.AddRange(payload, static_cast<SizeType>(header.Length));
            }
            if (Implementation::H2HasFlag(header.Flags, Flag::EndHeaders))
            {
                DecodeHeaderBlock(events,
                    continuationBuffer.Count() == 0 ? nullptr : continuationBuffer.Data(),
                    continuationBuffer.Count());
                continuationPending = false;
                continuationStreamId = 0;
                continuationBuffer.Clear();
            }
        }

    private:
        Role roleValue;
        Settings localSettingsValue;
        Settings peerSettingsValue;
        UInt32 nextLocalStreamId;
        UInt32 lastPeerStreamIdValue;

        Int64 connectionSendWindow;
        Int64 connectionReceiveWindow;

        bool goAwaySent;
        bool goAwayReceived;
        UInt32 goAwayLastStreamId;

        bool connectionError;
        String connectionErrorMessage;

        bool continuationPending;
        UInt32 continuationStreamId;
        Collections::List<Byte> continuationBuffer;

        Hpack::Decoder decoder;
        Hpack::Encoder encoder;
        Hpack::HeaderList lastDecodedHeaders;

        std::unordered_map<UInt32, Implementation::H2StreamRecord> streams;
    };

    // 明确未实现的 RFC 9113 特性（诚实清单）：
    //  - PRIORITY（§6.3）与依赖树/权重调度：收到 PRIORITY 帧按 §4.1 忽略；不输出 PRIORITY。
    //  - PUSH_PROMISE / 服务器推送（§6.6）与 Reserved(Local|Remote) 的实际进入：
    //    仅定义状态枚举，服务端"主动流"的承诺流程未实现；收到 PUSH_PROMISE 帧被忽略。
    //  - ALTSVC / ORIGIN 等扩展帧：未定义、收到按未知帧忽略（§4.1）。
    //  - 接收侧 WINDOW_UPDATE 的自动补充：本类只记账接收窗口，调用方需显式调用
    //    SendWindowUpdate 告知对端扩大窗口；不做基于阈值的自动发送。
    //  - CONTINUATION 之外的头部块错误恢复（如超时丢弃半块）与 MORE 标志细节：
    //    只实现"攒齐后解码"的基本路径。
    //  - 连接级流控 WINDOW_UPDATE 与流级窗口在 GOAWAY 后的精细清理、连接迁移（§9）：
    //    均未实现。
}
