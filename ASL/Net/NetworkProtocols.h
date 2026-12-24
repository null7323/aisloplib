#pragma once

// ============================================================================
//  ASL/Net/NetworkProtocols.h
//  网络协议与流量控制：RttEstimator / CongestionControlAimd / RateLimiting / WebSocketFrame / IcmpPacket / Pop3Parser
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  六种都实现「报文/速率的状态机」：RTT 估计、AIMD 拥塞控制、令牌桶限速、WebSocket 帧、ICMP 报文、POP3 响应。
//  共享字节序读写与状态转移。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <vector>
#include <cstddef>
#include <string>

namespace ASL::Net
{
    // ========================================================================
    //  //  ASL/Net/RttEstimator.h
    //  //  RTT 估计器：RFC 6298 的 SRTT/RTTVAR 平滑算法
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  TCP 重传超时、拥塞控制、应用层健康检查都要估计 RTT。RFC 6298 的指数加权
    //  //  移动平均有明确公式（首次取值特殊、随后 1/8 与 1/4 权重）。本文件实现该
    //  //  算法，可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 首次样本：SRTT = R，RTTVAR = R/2；
    //  //  * 后续：RTTVAR = 3/4·RTTVAR + 1/4·|SRTT - R|，SRTT = 7/8·SRTT + 1/8·R；
    //  //  * 全部整数运算（右移代替除法，与公式的向下取整一致）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  负样本按 0 处理；未采样时 Srtt() 返回 0 且 HasSample()=false。
    // ========================================================================


    /// <summary>RTT 估计器。</summary>
    class RttEstimator final
    {
    private:
        /// <summary>平滑 RTT。</summary>
        Int64 srtt_ = 0;
        /// <summary>RTT 偏差。</summary>
        Int64 rttvar_ = 0;
        /// <summary>是否有样本。</summary>
        bool hasSample_ = false;

    public:
        /// <summary>构造空估计器。</summary>
        RttEstimator() = default;

        /// <summary>输入一个 RTT 样本（毫秒）。</summary>
        /// <param name="sample">样本。</param>
        void AddSample(Int64 sample)
        {
            if (sample < 0) { sample = 0; }
            if (!hasSample_)
            {
                srtt_ = sample;
                rttvar_ = sample / 2;
                hasSample_ = true;
                return;
            }
            const Int64 difference = (srtt_ > sample) ? (srtt_ - sample) : (sample - srtt_);
            rttvar_ = (3 * rttvar_ + difference) / 4;
            srtt_ = (7 * srtt_ + sample) / 8;
        }

        /// <summary>平滑 RTT。</summary>
        [[nodiscard]] Int64 Srtt() const noexcept { return srtt_; }
        /// <summary>RTT 偏差。</summary>
        [[nodiscard]] Int64 Rttvar() const noexcept { return rttvar_; }
        /// <summary>是否有样本。</summary>
        [[nodiscard]] bool HasSample() const noexcept { return hasSample_; }

        /// <summary>重传超时（SRTT + 4·RTTVAR）。</summary>
        /// <returns>RTO 毫秒；无样本返回 0。</returns>
        [[nodiscard]] Int64 RetransmissionTimeout() const noexcept
        {
            return hasSample_ ? (srtt_ + 4 * rttvar_) : 0;
        }
    };

    // ========================================================================
    //  //  ASL/Net/CongestionControlAimd.h
    //  //  AIMD 拥塞控制：慢启动/拥塞避免/乘性减（TCP Reno 简化模型）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Net/ 下有套接字与协议编解码，但没有拥塞控制的状态机。理解 cwnd/ssthresh
    //  //  的增长与回落是网络编程与协议模拟的基础。本文件实现确定性模型，可用
    //  //  Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * OnAck：cwnd < ssthresh 时慢启动（cwnd 翻倍，但不超过 ssthresh）；
    //  //    否则拥塞避免（cwnd +1）；
    //  //  * OnLoss：ssthresh = max(cwnd/2, 2)，cwnd = 1（超时回调）；
    //  //  * 不建模快速重传/快速恢复（那是另一组状态）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  cwnd 至少 1；ssthresh 至少 2。
    // ========================================================================


    /// <summary>AIMD 拥塞控制器。</summary>
    class CongestionControlAimd final
    {
    private:
        /// <summary>拥塞窗口。</summary>
        Int64 congestionWindow_ = 1;
        /// <summary>慢启动阈值。</summary>
        Int64 slowStartThreshold_ = 16;

    public:
        /// <summary>构造控制器。</summary>
        /// <param name="initialWindow">初始窗口。</param>
        /// <param name="initialThreshold">初始阈值。</param>
        CongestionControlAimd(Int64 initialWindow = 1, Int64 initialThreshold = 16)
            : congestionWindow_(initialWindow < 1 ? 1 : initialWindow)
            , slowStartThreshold_(initialThreshold < 2 ? 2 : initialThreshold)
        {
        }

        /// <summary>收到一个 ACK。</summary>
        /// <returns>更新后的 cwnd。</returns>
        Int64 OnAck()
        {
            if (congestionWindow_ < slowStartThreshold_)
            {
                congestionWindow_ *= 2;
                if (congestionWindow_ > slowStartThreshold_)
                {
                    congestionWindow_ = slowStartThreshold_;
                }
            }
            else
            {
                ++congestionWindow_;
            }
            return congestionWindow_;
        }

        /// <summary>检测到丢包（超时）。</summary>
        /// <returns>更新后的 cwnd。</returns>
        Int64 OnLoss()
        {
            slowStartThreshold_ = congestionWindow_ / 2;
            if (slowStartThreshold_ < 2) { slowStartThreshold_ = 2; }
            congestionWindow_ = 1;
            return congestionWindow_;
        }

        /// <summary>当前窗口。</summary>
        [[nodiscard]] Int64 CongestionWindow() const noexcept { return congestionWindow_; }
        /// <summary>当前阈值。</summary>
        [[nodiscard]] Int64 SlowStartThreshold() const noexcept { return slowStartThreshold_; }
        /// <summary>是否处于慢启动。</summary>
        [[nodiscard]] bool InSlowStart() const noexcept { return congestionWindow_ < slowStartThreshold_; }
    };

    // ========================================================================
    //  //  ASL/Net/RateLimiting.h
    //  //  限流三件套：令牌桶 / 滑动窗口 / 指数退避
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Net/ 有连接与协议，但没有"流量整形"。网关、客户端重试、API 配额都依赖
    //  //  令牌桶（允许突发）、滑动窗口（精确速率）、指数退避（友好重试）。
    //  //  本文件实现三者，可用 Python 模拟对拍。
    //  //
    //  //  实现要点
    //  //  * TokenBucket：按经过时间补充令牌，容量封顶，取令牌不足则拒绝；
    //  //  * SlidingWindow：记录窗口内事件时间，超限拒绝；
    //  //  * ExponentialBackoff：delay = min(base * 2^attempt, cap)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  时间单位毫秒；ratePerSecond 为每秒补充数。
    // ========================================================================


    /// <summary>令牌桶限流器。</summary>
    class TokenBucket final
    {
    private:
        /// <summary>容量。</summary>
        Int64 capacity_ = 1;
        /// <summary>每秒补充。</summary>
        Int64 ratePerSecond_ = 1;
        /// <summary>当前令牌（放大 1000 倍保留小数）。</summary>
        Int64 tokensMilli_ = 0;
        /// <summary>上次时间（毫秒）。</summary>
        Int64 lastTime_ = 0;
        /// <summary>是否已初始化时间。</summary>
        bool initialized_ = false;

    public:
        /// <summary>构造令牌桶（初始满桶）。</summary>
        /// <param name="capacity">容量。</param>
        /// <param name="ratePerSecond">每秒补充。</param>
        TokenBucket(Int64 capacity, Int64 ratePerSecond)
            : capacity_(capacity < 1 ? 1 : capacity)
            , ratePerSecond_(ratePerSecond)
            , tokensMilli_((capacity < 1 ? 1 : capacity) * 1000)
        {
        }

        /// <summary>尝试取令牌。</summary>
        /// <param name="nowMilliseconds">当前时间。</param>
        /// <param name="cost">消耗令牌数。</param>
        /// <returns>允许返回 true。</returns>
        bool TryAcquire(Int64 nowMilliseconds, Int64 cost = 1)
        {
            if (initialized_)
            {
                const Int64 elapsed = nowMilliseconds - lastTime_;
                if (elapsed > 0 && ratePerSecond_ > 0)
                {
                    tokensMilli_ += elapsed * ratePerSecond_;
                    const Int64 capMilli = capacity_ * 1000;
                    if (tokensMilli_ > capMilli) { tokensMilli_ = capMilli; }
                }
            }
            initialized_ = true;
            lastTime_ = nowMilliseconds;
            const Int64 need = cost * 1000;
            if (tokensMilli_ < need) { return false; }
            tokensMilli_ -= need;
            return true;
        }

        /// <summary>当前可用令牌（向下取整）。</summary>
        [[nodiscard]] Int64 Tokens() const noexcept { return tokensMilli_ / 1000; }
    };

    /// <summary>滑动窗口限流器。</summary>
    class SlidingWindowLimiter final
    {
    private:
        /// <summary>窗口长度（毫秒）。</summary>
        Int64 windowMilliseconds_ = 1000;
        /// <summary>窗口内上限。</summary>
        SizeType limit_ = 1;
        /// <summary>窗口内事件时间。</summary>
        std::vector<Int64> events_;

    public:
        /// <summary>构造限流器。</summary>
        /// <param name="windowMilliseconds">窗口长度。</param>
        /// <param name="limit">上限。</param>
        SlidingWindowLimiter(Int64 windowMilliseconds, SizeType limit)
            : windowMilliseconds_(windowMilliseconds < 1 ? 1 : windowMilliseconds)
            , limit_(limit < 1 ? 1 : limit)
        {
        }

        /// <summary>尝试通过。</summary>
        /// <param name="nowMilliseconds">当前时间。</param>
        /// <returns>允许返回 true。</returns>
        bool TryAcquire(Int64 nowMilliseconds)
        {
            // 移除窗口外事件
            SizeType write = 0;
            for (SizeType i = 0; i < events_.size(); ++i)
            {
                if (nowMilliseconds - events_[i] <= windowMilliseconds_)
                {
                    events_[write++] = events_[i];
                }
            }
            events_.resize(write);
            if (events_.size() >= limit_) { return false; }
            events_.push_back(nowMilliseconds);
            return true;
        }

        /// <summary>窗口内事件数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return events_.size(); }
    };

    /// <summary>指数退避。</summary>
    class ExponentialBackoff final
    {
    private:
        /// <summary>基准延迟。</summary>
        Int64 baseMilliseconds_ = 100;
        /// <summary>上限。</summary>
        Int64 capMilliseconds_ = 10000;

    public:
        /// <summary>构造退避器。</summary>
        /// <param name="baseMilliseconds">基准。</param>
        /// <param name="capMilliseconds">上限。</param>
        ExponentialBackoff(Int64 baseMilliseconds, Int64 capMilliseconds)
            : baseMilliseconds_(baseMilliseconds < 1 ? 1 : baseMilliseconds)
            , capMilliseconds_(capMilliseconds < 1 ? 1 : capMilliseconds)
        {
        }

        /// <summary>第 attempt 次重试的延迟（attempt 从 0 起）。</summary>
        /// <param name="attempt">重试序号。</param>
        /// <returns>延迟毫秒。</returns>
        [[nodiscard]] Int64 DelayFor(Int32 attempt) const noexcept
        {
            if (attempt < 0) { attempt = 0; }
            Int64 delay = baseMilliseconds_;
            for (Int32 i = 0; i < attempt; ++i)
            {
                if (delay > capMilliseconds_ / 2) { return capMilliseconds_; }
                delay *= 2;
            }
            return (delay > capMilliseconds_) ? capMilliseconds_ : delay;
        }
    };

    // ========================================================================
    //  //  ASL/Net/WebSocketFrame.h
    //  //  RFC 6455 WebSocket 帧：客户端->服务端掩码编解码
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Net/ 下有 HTTP/TCP 设施，但 WebSocket 帧层（掩码、长度扩展 126/127、
    //  //  payload 异或）尚未覆盖。手写掩码逻辑易在长度扩展与掩码偏移上出错。
    //  //  本文件提供 Encode/Decode 双向接口，可用 Python 独立帧实现逐字节对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 头字节：FIN(bit7) + RSV(6..4) + opcode(3..0)；
    //  //  * 第二字节：MASK(bit7) + payload 长度；客户端帧必须 MASK=1；
    //  //  * 长度 <=125 直接存；126/127 分别跟 2/8 字节扩展长度（大端）；
    //  //  * 4 字节掩码键之后是 payload XOR mask[i%4]。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  payload 最大 2^31-1（受 SizeType 与向量限制）；掩码键固定为测试向量
    //  //  给定的 0x12 0x34 0x56 0x78（可通过参数覆写）。
    // ========================================================================


    /// <summary>解码后的 WebSocket 帧。</summary>
    struct WebSocketFrame
    {
        /// <summary>FIN 标志。</summary>
        bool Fin = false;
        /// <summary>操作码。</summary>
        UInt8 Opcode = 0;
        /// <summary>载荷。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>WebSocket 帧编解码（客户端掩码帧）。</summary>
    class WebSocketFrameCodec final
    {
    private:
        /// <summary>默认掩码键（测试向量使用）。</summary>
        static constexpr UInt8 DefaultMask[4] = {0x12, 0x34, 0x56, 0x78};

    public:
        /// <summary>构造 <c>WebSocketFrameCodec</c>：按参数初始化实例。</summary>
        WebSocketFrameCodec() = delete;

        /// <summary>把载荷编码为带掩码的客户端帧。</summary>
        /// <param name="fin">FIN 标志。</param>
        /// <param name="opcode">操作码。</param>
        /// <param name="payload">载荷。</param>
        /// <param name="mask">4 字节掩码键。</param>
        /// <returns>完整帧字节。</returns>
        [[nodiscard]] static std::vector<UInt8> Encode(bool fin, UInt8 opcode,
                                                       const std::vector<UInt8>& payload,
                                                       const UInt8* mask = DefaultMask)
        {
            std::vector<UInt8> frame;
            frame.push_back(static_cast<UInt8>((fin ? 0x80 : 0) | (opcode & 0x0f)));
            const UInt64 length = payload.size();
            if (length <= 125)
            {
                frame.push_back(static_cast<UInt8>(0x80 | length));
            }
            else if (length <= 0xFFFF)
            {
                frame.push_back(0x80 | 126);
                frame.push_back(static_cast<UInt8>((length >> 8) & 0xff));
                frame.push_back(static_cast<UInt8>(length & 0xff));
            }
            else
            {
                frame.push_back(0x80 | 127);
                for (Int32 shift = 56; shift >= 0; shift -= 8)
                {
                    frame.push_back(static_cast<UInt8>((length >> shift) & 0xff));
                }
            }
            for (SizeType i = 0; i < 4; ++i)
            {
                frame.push_back(mask[i]);
            }
            const SizeType payloadSize = payload.size();
            for (SizeType i = 0; i < payloadSize; ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i] ^ mask[i % 4]));
            }
            return frame;
        }

        /// <summary>解析带掩码的客户端帧。</summary>
        /// <param name="frame">完整帧字节。</param>
        /// <param name="output">解码结果。</param>
        /// <returns>帧合法返回 true。</returns>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& frame, WebSocketFrame& output)
        {
            if (frame.size() < 6)
            {
                return false;   // 至少要 2 字节头 + 4 字节掩码
            }
            const UInt8 first = frame[0];
            const UInt8 second = frame[1];
            if ((second & 0x80) == 0)
            {
                return false;   // 客户端帧必须掩码
            }
            output.Fin = (first & 0x80) != 0;
            output.Opcode = first & 0x0f;

            UInt64 length = second & 0x7f;
            SizeType offset = 2;
            if (length == 126)
            {
                if (frame.size() < 4) { return false; }
                length = (static_cast<UInt64>(frame[2]) << 8) | frame[3];
                offset = 4;
            }
            else if (length == 127)
            {
                if (frame.size() < 10) { return false; }
                length = 0;
                for (SizeType i = 0; i < 8; ++i)
                {
                    length = (length << 8) | frame[2 + i];
                }
                offset = 10;
            }
            if (frame.size() < offset + 4)
            {
                return false;
            }
            const UInt8 mask[4] = {frame[offset], frame[offset + 1],
                                   frame[offset + 2], frame[offset + 3]};
            offset += 4;
            if (length > frame.size() - offset)
            {
                return false;   // 载荷不完整
            }
            output.Payload.clear();
            output.Payload.reserve(static_cast<SizeType>(length));
            for (UInt64 i = 0; i < length; ++i)
            {
                output.Payload.push_back(static_cast<UInt8>(
                    frame[offset + static_cast<SizeType>(i)] ^ mask[i % 4]));
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Net/IcmpPacket.h
    //  //  ICMPv4 回显报文（RFC 792）与反码校验和
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  ping 使用 ICMP 回显请求（Type 8）与回显应答（Type 0）。报文头 8 字节：
    //  //  Type、Code、16 位校验和、Identifier、Sequence，随后是任意长度数据。
    //  //  校验和是 16 位反码和：发送方把校验和字段置零计算、取反后填入；接收方
    //  //  对含校验和的整包求和，结果为 0xFFFF 即正确（奇数长度补一个零字节）。
    //  //  本模块只处理回显报文与校验和，不含套接字、IPv4 首部或 ICMPv6。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 只接受 Type 8（请求）与 Type 0（应答），Code 必须为 0；
    //  //  * 报文至少 8 字节；数据长度 = 报文长度 - 8；
    //  //  * 校验和不匹配、长度不足或类型不支持均返回 false；
    //  //  * 校验和按网络字节序（大端）读写。
    // ========================================================================


    /// <summary>ICMP 回显报文。</summary>
    struct IcmpEcho final
    {
        /// <summary>是否应答（Type 0）。</summary>
        bool Reply = false;
        /// <summary>标识符。</summary>
        UInt16 Identifier = 0;
        /// <summary>序号。</summary>
        UInt16 Sequence = 0;
        /// <summary>数据部分。</summary>
        std::vector<UInt8> Data;
    };

    /// <summary>ICMPv4 回显编解码与校验和。</summary>
    class IcmpCodec final
    {
    public:
        /// <summary>回显头长度。</summary>
        static constexpr SizeType EchoHeaderSize = 8;

        /// <summary>构造 <c>IcmpCodec</c>：按参数初始化实例。</summary>
        IcmpCodec() = delete;

        /// <summary>计算 16 位反码校验和。</summary>
        /// <param name="data">报文字节（校验和字段应为零或已填入）。</param>
        /// <param name="size">字节数。</param>
        /// <returns>网络字节序的校验和。</returns>
        [[nodiscard]] static UInt16 ComputeChecksum(const UInt8* data,
                                                    SizeType size) noexcept
        {
            if (data == nullptr)
            {
                return 0;
            }
            UInt32 sum = 0;
            SizeType index = 0;
            while (index + 1 < size)
            {
                sum += (static_cast<UInt32>(data[index]) << 8)
                       | static_cast<UInt32>(data[index + 1]);
                index += 2;
            }
            if (index < size)
            {
                sum += static_cast<UInt32>(data[index]) << 8;
            }
            while ((sum >> 16) != 0u)
            {
                sum = (sum & 0xFFFFu) + (sum >> 16);
            }
            return static_cast<UInt16>(~sum & 0xFFFFu);
        }

        /// <summary>校验报文（含校验和字段）。</summary>
        /// <param name="data">完整报文。</param>
        /// <param name="size">字节数。</param>
        /// <returns>校验和正确时返回 true。</returns>
        [[nodiscard]] static bool VerifyChecksum(const UInt8* data,
                                                 SizeType size) noexcept
        {
            if (data == nullptr)
            {
                return false;
            }
            return ComputeChecksum(data, size) == 0;
        }

        /// <summary>构造回显请求或应答。</summary>
        /// <param name="reply">true 生成应答（Type 0），false 生成请求。</param>
        /// <param name="identifier">标识符。</param>
        /// <param name="sequence">序号。</param>
        /// <param name="data">数据部分。</param>
        /// <param name="output">输出报文（覆盖旧内容）。</param>
        /// <returns>数据长度不导致总长溢出时返回 true。</returns>
        [[nodiscard]] static bool BuildEcho(bool reply, UInt16 identifier,
                                            UInt16 sequence,
                                            const std::vector<UInt8>& data,
                                            std::vector<UInt8>& output)
        {
            output.clear();
            if (data.size() > 0xFFFFu)
            {
                return false;
            }
            output.reserve(EchoHeaderSize + data.size());
            output.push_back(reply ? 0 : 8);
            output.push_back(0);
            output.push_back(0);
            output.push_back(0);
            output.push_back(static_cast<UInt8>(identifier >> 8));
            output.push_back(static_cast<UInt8>(identifier & 0xFF));
            output.push_back(static_cast<UInt8>(sequence >> 8));
            output.push_back(static_cast<UInt8>(sequence & 0xFF));
            output.insert(output.end(), data.begin(), data.end());
            const UInt16 checksum =
                ComputeChecksum(output.data(), output.size());
            output[2] = static_cast<UInt8>(checksum >> 8);
            output[3] = static_cast<UInt8>(checksum & 0xFF);
            return true;
        }

        /// <summary>解析回显报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="echo">输出；失败时保持原值。</param>
        /// <returns>类型、长度与校验和均合法时返回 true。</returns>
        [[nodiscard]] static bool ParseEcho(const UInt8* data, SizeType size,
                                            IcmpEcho& echo)
        {
            if (data == nullptr || size < EchoHeaderSize || size > 0xFFFFu)
            {
                return false;
            }
            if (data[0] != 8 && data[0] != 0)
            {
                return false;
            }
            if (data[1] != 0)
            {
                return false;
            }
            if (!VerifyChecksum(data, size))
            {
                return false;
            }
            IcmpEcho parsed;
            parsed.Reply = data[0] == 0;
            parsed.Identifier = static_cast<UInt16>(
                (static_cast<UInt16>(data[4]) << 8) | data[5]);
            parsed.Sequence = static_cast<UInt16>(
                (static_cast<UInt16>(data[6]) << 8) | data[7]);
            parsed.Data.assign(data + EchoHeaderSize, data + size);
            echo = std::move(parsed);
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Net/Pop3Parser.h
    //  //  POP3（RFC 1939）响应解析：单行状态与多行消息（dot-stuffing）
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  POP3 的交互是「+OK/-ERR 单行」与「+OK 后跟多行、以单独 . 结束」两种。
    //  //  多行正文里以 "." 开头的行会额外加一个点（dot-stuffing），解析时必须
    //  //  还原。本模块只做响应文本解析，不实现命令发送、认证或连接管理。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 所有行必须以 CRLF 结束；只有 LF 视为非法；
    //  //  * 单行响应必须恰好消耗到第一个 CRLF；
    //  //  * 多行响应的第一行必须是 +OK，随后行直到单独的 "."；
    //  //  * dot-stuffing：行首 ".." 还原为 "."；单独的 "." 是终止符；
    //  //  * consumed 包含终止行；超长（>1 MiB）或缺少终止符返回 false。
    // ========================================================================


    /// <summary>POP3 响应。</summary>
    struct Pop3Response final
    {
        /// <summary>是否 +OK。</summary>
        bool Ok = false;
        /// <summary>状态行 +OK/-ERR 之后的文本。</summary>
        std::string Status;
        /// <summary>多行正文（已还原 dot-stuffing；单行响应为空）。</summary>
        std::vector<std::string> Lines;
    };

    /// <summary>POP3 响应解析器。</summary>
    class Pop3Parser final
    {
    public:
        /// <summary>单条响应最大字节数。</summary>
        static constexpr SizeType MaximumSize = 1u << 20;

        /// <summary>构造 <c>Pop3Parser</c>：按参数初始化实例。</summary>
        Pop3Parser() = delete;

        /// <summary>解析单行响应。</summary>
        [[nodiscard]] static bool ParseLine(const UInt8* data, SizeType size,
                                            Pop3Response& response,
                                            SizeType& consumed)
        {
            response = Pop3Response{};
            consumed = 0;
            if (size > MaximumSize)
            {
                return false;
            }
            std::string line;
            if (!ReadLine(data, size, 0, line, consumed))
            {
                return false;
            }
            return ParseStatus(line, response);
        }

        /// <summary>解析多行响应（+OK + 正文 + 单独的 .）。</summary>
        [[nodiscard]] static bool ParseMultiLine(const UInt8* data, SizeType size,
                                                 Pop3Response& response,
                                                 SizeType& consumed)
        {
            response = Pop3Response{};
            consumed = 0;
            if (data == nullptr || size > MaximumSize)
            {
                return false;
            }
            std::string line;
            SizeType offset = 0;
            if (!ReadLine(data, size, offset, line, offset))
            {
                return false;
            }
            if (!ParseStatus(line, response) || !response.Ok)
            {
                return false;
            }
            for (;;)
            {
                SizeType next = 0;
                if (!ReadLine(data, size, offset, line, next))
                {
                    return false;
                }
                offset = next;
                if (line == ".")
                {
                    consumed = offset;
                    return true;
                }
                if (line.size() >= 2 && line[0] == '.' && line[1] == '.')
                {
                    line.erase(line.begin());
                }
                response.Lines.push_back(line);
            }
        }

        /// <summary>vector 版本。</summary>
        [[nodiscard]] static bool ParseLine(const std::vector<UInt8>& bytes,
                                            Pop3Response& response,
                                            SizeType& consumed)
        {
            return ParseLine(bytes.data(), bytes.size(), response, consumed);
        }

        /// <summary>vector 版本。</summary>
        [[nodiscard]] static bool ParseMultiLine(
            const std::vector<UInt8>& bytes, Pop3Response& response,
            SizeType& consumed)
        {
            return ParseMultiLine(bytes.data(), bytes.size(), response, consumed);
        }

    private:
        /// <summary>解析 +OK/-ERR 与状态文本。</summary>
        [[nodiscard]] static bool ParseStatus(const std::string& line,
                                              Pop3Response& response)
        {
            if (line.size() < 3)
            {
                return false;
            }
            if (line[0] == '+' && line[1] == 'O' && line[2] == 'K')
            {
                response.Ok = true;
            }
            else if (line.size() >= 4 && line[0] == '-'
                     && line[1] == 'E' && line[2] == 'R' && line[3] == 'R')
            {
                response.Ok = false;
            }
            else
            {
                return false;
            }
            const SizeType prefix = response.Ok ? 3 : 4;
            if (line.size() > prefix && line[prefix] == ' ')
            {
                response.Status = line.substr(prefix + 1);
            }
            else if (line.size() != prefix)
            {
                return false;
            }
            return true;
        }

        /// <summary>读取一行（到 CRLF）。</summary>
        [[nodiscard]] static bool ReadLine(const UInt8* data, SizeType size,
                                           SizeType offset, std::string& line,
                                           SizeType& next) noexcept
        {
            if (data == nullptr || offset >= size)
            {
                return false;
            }
            SizeType end = offset;
            while (end + 1 < size)
            {
                if (data[end] == '\r' && data[end + 1] == '\n')
                {
                    line.assign(reinterpret_cast<const char*>(data + offset),
                                end - offset);
                    next = end + 2;
                    return true;
                }
                if (data[end] == '\n')
                {
                    return false;
                }
                ++end;
            }
            return false;
        }
    };

}  // namespace ASL::Net
