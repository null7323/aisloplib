// ASL/Net/NetTransportTools.h
// 分帧、WebSocket、限流、熔断与负载均衡工具（由 8 个单类小头合并）
#ifndef ASL_NET_NETTRANSPORTTOOLS_H
#define ASL_NET_NETTRANSPORTTOOLS_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>长度前缀 TCP 帧编解码工具。</summary>
    class TcpFrameFraming final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        TcpFrameFraming() = delete;

        /// <summary>将负载编码为 4 字节大端长度前缀加负载的帧。</summary>
        /// <param name="payload">帧负载。</param>
        /// <returns>完整帧字节串。</returns>
        [[nodiscard]] static String Encode(StringView payload) noexcept
        {
            String frame;
            const UInt32 len = static_cast<UInt32>(payload.Length());
            frame.PushBack(static_cast<char>((len >> 24) & 0xFFu));
            frame.PushBack(static_cast<char>((len >> 16) & 0xFFu));
            frame.PushBack(static_cast<char>((len >> 8) & 0xFFu));
            frame.PushBack(static_cast<char>(len & 0xFFu));
            frame.Append(payload);
            return frame;
        }

        /// <summary>从接收缓冲尝试解析一帧。</summary>
        /// <param name="buffer">累计接收字节。</param>
        /// <param name="payload">输出负载视图。</param>
        /// <param name="consumed">输出已消费字节数。</param>
        /// <returns>完整帧可用返回 true；数据不足返回 false。</returns>
        [[nodiscard]] static bool TryDecode(StringView buffer, StringView& payload, SizeType& consumed) noexcept
        {
            payload = StringView(); consumed = 0;
            if (buffer.Length() < 4) { return false; }
            UInt32 len = 0;
            for (SizeType i = 0; i < 4; ++i) { len = (len << 8) | static_cast<UInt32>(static_cast<unsigned char>(buffer[i])); }
            if (buffer.Length() < 4 + static_cast<SizeType>(len)) { return false; }
            payload = buffer.SubView(4, len);
            consumed = 4 + static_cast<SizeType>(len);
            return true;
        }

        /// <summary>读取帧头中声明的负载长度。</summary>
        /// <param name="buffer">至少含 4 字节帧头的缓冲。</param>
        /// <returns>负载长度；不足 4 字节返回 0。</returns>
        [[nodiscard]] static UInt32 ReadLength(StringView buffer) noexcept
        {
            if (buffer.Length() < 4) { return 0; }
            UInt32 len = 0;
            for (SizeType i = 0; i < 4; ++i) { len = (len << 8) | static_cast<UInt32>(static_cast<unsigned char>(buffer[i])); }
            return len;
        }

        /// <summary>判断帧长度是否低于最大帧限制。</summary>
        /// <param name="length">声明的帧负载长度。</param>
        /// <param name="maxFrameBytes">允许的最大字节数。</param>
        /// <returns>未超限返回 true。</returns>
        [[nodiscard]] static bool IsWithinLimit(UInt32 length, UInt32 maxFrameBytes) noexcept
        {
            return length <= maxFrameBytes;
        }

        /// <summary>统计缓冲中可立即解析的完整帧数（不越界）。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <returns>完整帧数量。</returns>
        [[nodiscard]] static SizeType CountCompleteFrames(StringView buffer) noexcept
        {
            SizeType offset = 0, count = 0;
            while (offset + 4 <= buffer.Length())
            {
                const UInt32 len = ReadLength(buffer.SubView(offset));
                const SizeType need = 4 + static_cast<SizeType>(len);
                if (need < 4 || offset + need > buffer.Length()) { break; }
                offset += need;
                ++count;
            }
            return count;
        }

    };

    /// <summary>行分隔协议帧提取工具。</summary>
    class LineDelimiterFraming final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        LineDelimiterFraming() = delete;

        /// <summary>查找以 CRLF 或 LF 终止的第一行。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <param name="lineEnd">输出行内容结束下标。</param>
        /// <param name="next">输出下一行起始下标。</param>
        /// <returns>存在完整行返回 true。</returns>
        [[nodiscard]] static bool FindLine(StringView buffer, SizeType& lineEnd, SizeType& next) noexcept
        {
            for (SizeType i = 0; i < buffer.Length(); ++i)
            {
                if (buffer[i] == '\n')
                {
                    lineEnd = i;
                    if (lineEnd > 0 && buffer[lineEnd - 1] == '\r') { --lineEnd; }
                    next = i + 1;
                    return true;
                }
            }
            lineEnd = 0; next = 0;
            return false;
        }

        /// <summary>返回第一行内容视图（剔除 CRLF）。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <param name="next">输出下一行起始下标。</param>
        /// <returns>第一行视图；无完整行返回空视图。</returns>
        [[nodiscard]] static StringView FirstLine(StringView buffer, SizeType& next) noexcept
        {
            SizeType end = 0;
            if (!FindLine(buffer, end, next)) { return StringView(); }
            return buffer.SubView(0, end);
        }

        /// <summary>统计完整行数。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <returns>完整行数。</returns>
        [[nodiscard]] static SizeType CountLines(StringView buffer) noexcept
        {
            SizeType count = 0, offset = 0;
            for (;;)
            {
                SizeType end = 0, next = 0;
                if (!FindLine(buffer.SubView(offset), end, next)) { break; }
                offset += next;
                ++count;
            }
            return count;
        }

        /// <summary>查找行分隔协议中的空行终止符。</summary>
        /// <param name="buffer">接收缓冲。</param>
        /// <param name="consumed">输出含空行在内的消费字节数。</param>
        /// <returns>存在空行终止返回 true。</returns>
        [[nodiscard]] static bool HasEmptyTerminator(StringView buffer, SizeType& consumed) noexcept
        {
            SizeType offset = 0;
            for (;;)
            {
                SizeType end = 0, localNext = 0;
                if (!FindLine(buffer.SubView(offset), end, localNext)) { return false; }
                offset += localNext;
                if (end == 0) { consumed = offset; return true; }
            }
        }

        /// <summary>判断一行是否为空白行（仅含可选空白字符）。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>空白行返回 true。</returns>
        [[nodiscard]] static bool IsBlankLine(StringView line) noexcept
        {
            for (SizeType i = 0; i < line.Length(); ++i)
            {
                const char ch = line[i];
                if (ch != ' ' && ch != '\t') { return false; }
            }
            return true;
        }

    };

    /// <summary>WebSocket 帧编解码与掩码工具。</summary>
    class WebSocketFrameLite final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        WebSocketFrameLite() = delete;

        /// <summary>编码 WebSocket 帧头为 64 位小端整数（含 2-8 字节扩展长度）。</summary>
        /// <param name="fin">是否最后一帧。</param>
        /// <param name="opcode">4 位操作码。</param>
        /// <param name="masked">是否带掩码。</param>
        /// <param name="length">负载长度。</param>
        /// <returns>按内存字节序排布的帧头整数。</returns>
        [[nodiscard]] static UInt64 EncodeHeader(bool fin, UInt8 opcode, bool masked, SizeType length) noexcept
        {
            UInt64 head = (fin ? 0x80ull : 0ull) | (static_cast<UInt64>(opcode & 0x0Fu) << 4) |
                             (masked ? 0x80ull : 0ull);
            if (length < 126) { head |= static_cast<UInt64>(length) << 8; }
            else if (length <= 65535) { head |= 126ull << 8; head |= static_cast<UInt64>(length) << 16; }
            else { head |= 127ull << 8; head |= static_cast<UInt64>(length) << 16; }
            return head;
        }

        /// <summary>解析 WebSocket 帧头。</summary>
        /// <param name="data">帧起始字节。</param>
        /// <param name="fin">输出 FIN 标志。</param>
        /// <param name="opcode">输出操作码。</param>
        /// <param name="masked">输出掩码标志。</param>
        /// <param name="length">输出负载长度。</param>
        /// <param name="headerSize">输出帧头字节数（不含掩码键）。</param>
        /// <returns>帧头足够返回 true。</returns>
        [[nodiscard]] static bool ParseHeader(StringView data, bool& fin, UInt8& opcode, bool& masked, UInt64& length, SizeType& headerSize) noexcept
        {
            fin = false; opcode = 0; masked = false; length = 0; headerSize = 0;
            if (data.Length() < 2) { return false; }
            const UInt8 b0 = static_cast<UInt8>(data[0]), b1 = static_cast<UInt8>(data[1]);
            fin = (b0 & 0x80u) != 0;
            opcode = b0 & 0x0Fu;
            masked = (b1 & 0x80u) != 0;
            const UInt8 len7 = b1 & 0x7Fu;
            if (len7 < 126) { length = len7; headerSize = 2; return true; }
            if (len7 == 126)
            {
                if (data.Length() < 4) { return false; }
                length = (static_cast<UInt64>(static_cast<UInt8>(data[2])) << 8) | static_cast<UInt8>(data[3]);
                headerSize = 4;
                return true;
            }
            if (data.Length() < 10) { return false; }
            length = 0;
            for (SizeType i = 2; i < 10; ++i) { length = (length << 8) | static_cast<UInt64>(static_cast<UInt8>(data[i])); }
            headerSize = 10;
            return true;
        }

        /// <summary>判断是否为 WebSocket 控制帧操作码。</summary>
        /// <param name="opcode">4 位操作码。</param>
        /// <returns>控制帧返回 true。</returns>
        [[nodiscard]] static bool IsControlOpcode(UInt8 opcode) noexcept
        {
            return opcode >= 8 && opcode <= 15;
        }

        /// <summary>对负载原地应用或解除 WebSocket 4 字节掩码。</summary>
        /// <param name="payload">负载起始指针。</param>
        /// <param name="length">负载字节数。</param>
        /// <param name="key">4 字节掩码键。</param>
        /// <returns>无返回值。</returns>
        static void ApplyMask(UInt8* payload, SizeType length, const UInt8 key[4]) noexcept
        {
            if (payload == nullptr) { return; }
            for (SizeType i = 0; i < length; ++i) { payload[i] ^= key[i & 3u]; }
        }

        /// <summary>校验客户端发送帧的基本协议约束。</summary>
        /// <param name="fin">FIN 标志。</param>
        /// <param name="opcode">操作码。</param>
        /// <param name="masked">掩码标志。</param>
        /// <param name="length">负载长度。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidClientFrame(bool fin, UInt8 opcode, bool masked, UInt64 length) noexcept
        {
            if (!masked || opcode > 15) { return false; }
            if (IsControlOpcode(opcode) && (!fin || length > 125)) { return false; }
            return true;
        }

    };

    /// <summary>连接池容量与空闲回收策略工具。</summary>
    class ConnectionPoolPolicy final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ConnectionPoolPolicy() = delete;

        /// <summary>把请求连接数钳制到池容量上下界。</summary>
        /// <param name="requested">期望容量。</param>
        /// <param name="minSize">最小容量。</param>
        /// <param name="maxSize">最大容量。</param>
        /// <returns>有效容量。</returns>
        [[nodiscard]] static SizeType EffectiveSize(SizeType requested, SizeType minSize, SizeType maxSize) noexcept
        {
            if (maxSize < minSize) { return minSize; }
            if (requested < minSize) { return minSize; }
            return requested > maxSize ? maxSize : requested;
        }

        /// <summary>判断空闲连接是否应被回收。</summary>
        /// <param name="idleMs">已空闲毫秒。</param>
        /// <param name="maxIdleMs">最大空闲毫秒。</param>
        /// <param name="current">当前连接数。</param>
        /// <param name="minSize">最小保活连接数。</param>
        /// <returns>应回收返回 true。</returns>
        [[nodiscard]] static bool ShouldEvict(Int64 idleMs, Int64 maxIdleMs, SizeType current, SizeType minSize) noexcept
        {
            return current > minSize && idleMs > maxIdleMs;
        }

        /// <summary>按等待请求数计算需要扩容的连接数。</summary>
        /// <param name="current">当前连接数。</param>
        /// <param name="pending">等待请求数。</param>
        /// <param name="maxSize">最大容量。</param>
        /// <returns>目标连接数。</returns>
        [[nodiscard]] static SizeType ScaleUp(SizeType current, SizeType pending, SizeType maxSize) noexcept
        {
            if (current >= maxSize) { return maxSize; }
            const SizeType target = current + pending;
            return target > maxSize ? maxSize : target;
        }

        /// <summary>计算连接池使用率。</summary>
        /// <param name="active">活跃连接数。</param>
        /// <param name="capacity">总容量。</param>
        /// <returns>0 到 1 的使用率；容量为 0 返回 0。</returns>
        [[nodiscard]] static double Utilization(SizeType active, SizeType capacity) noexcept
        {
            return capacity == 0 ? 0.0 : static_cast<double>(active) / static_cast<double>(capacity);
        }

        /// <summary>判断连接池是否已满载。</summary>
        /// <param name="active">活跃连接数。</param>
        /// <param name="capacity">总容量。</param>
        /// <returns>满载返回 true。</returns>
        [[nodiscard]] static bool IsSaturated(SizeType active, SizeType capacity) noexcept
        {
            return capacity > 0 && active >= capacity;
        }

    };

    /// <summary>令牌桶限流器数学工具。</summary>
    class RateLimiterTokenBucket final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        RateLimiterTokenBucket() = delete;

        /// <summary>按经过时间补充令牌并钳制到桶容量。</summary>
        /// <param name="tokens">当前令牌数。</param>
        /// <param name="elapsedMs">经过毫秒数。</param>
        /// <param name="ratePerSec">每秒补充速率。</param>
        /// <param name="capacity">桶容量。</param>
        /// <returns>补充后的令牌数。</returns>
        [[nodiscard]] static double Refill(double tokens, Int64 elapsedMs, double ratePerSec, double capacity) noexcept
        {
            if (elapsedMs <= 0 || ratePerSec <= 0) { return tokens > capacity ? capacity : tokens; }
            const double added = static_cast<double>(elapsedMs) / 1000.0 * ratePerSec;
            const double result = tokens + added;
            return result > capacity ? capacity : result;
        }

        /// <summary>尝试从桶中扣减令牌。</summary>
        /// <param name="tokens">令牌数（充足时原地扣减）。</param>
        /// <param name="cost">本次消耗。</param>
        /// <param name="capacity">桶容量。</param>
        /// <returns>扣减成功返回 true。</returns>
        [[nodiscard]] static bool TryConsume(double& tokens, double cost, double capacity) noexcept
        {
            if (cost < 0 || tokens < cost || cost > capacity) { return false; }
            tokens -= cost;
            return true;
        }

        /// <summary>计算等到可扣减指定令牌数所需毫秒。</summary>
        /// <param name="tokens">当前令牌数。</param>
        /// <param name="cost">需要令牌数。</param>
        /// <param name="ratePerSec">补充速率。</param>
        /// <returns>等待毫秒数；无需等待返回 0。</returns>
        [[nodiscard]] static Int64 WaitMs(double tokens, double cost, double ratePerSec) noexcept
        {
            if (tokens >= cost || ratePerSec <= 0) { return 0; }
            return static_cast<Int64>(std::ceil((cost - tokens) * 1000.0 / ratePerSec));
        }

        /// <summary>按速率与突发时长计算桶容量。</summary>
        /// <param name="ratePerSec">持续速率。</param>
        /// <param name="burstSeconds">允许突发秒数。</param>
        /// <returns>桶容量。</returns>
        [[nodiscard]] static double BurstAllowance(double ratePerSec, double burstSeconds) noexcept
        {
            return ratePerSec > 0 && burstSeconds > 0 ? ratePerSec * burstSeconds : 0.0;
        }

        /// <summary>判断当前令牌是否不足以支付成本。</summary>
        /// <param name="tokens">当前令牌数。</param>
        /// <param name="cost">请求成本。</param>
        /// <returns>应限流返回 true。</returns>
        [[nodiscard]] static bool IsLimited(double tokens, double cost) noexcept
        {
            return tokens < cost;
        }

    };

    /// <summary>滑动窗口计数器工具。</summary>
    class RateLimiterSlidingWindow final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        RateLimiterSlidingWindow() = delete;

        /// <summary>按时间窗口内事件数判断是否放行新请求。</summary>
        /// <param name="timestamps">窗口内历史事件时间戳（毫秒，升序或乱序）。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <param name="limit">窗口内最大请求数。</param>
        /// <returns>未超限返回 true。</returns>
        [[nodiscard]] static bool ShouldAllow(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs, SizeType limit) noexcept
        {
            if (limit == 0) { return false; }
            SizeType active = 0;
            for (SizeType i = 0; i < timestamps.Count(); ++i)
            {
                if (timestamps[i] > now - windowMs && timestamps[i] <= now) { ++active; }
            }
            return active < limit;
        }

        /// <summary>移除窗口外的过期时间戳。</summary>
        /// <param name="timestamps">时间戳列表。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <returns>被移除的条目数。</returns>
        [[nodiscard]] static SizeType Prune(Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
        {
            SizeType removed = 0;
            for (SizeType i = 0; i < timestamps.Count();)
            {
                if (timestamps[i] <= now - windowMs) { timestamps.RemoveAt(static_cast<Int32>(i)); ++removed; }
                else { ++i; }
            }
            return removed;
        }

        /// <summary>统计窗口内活跃事件数。</summary>
        /// <param name="timestamps">时间戳列表。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <returns>活跃事件数量。</returns>
        [[nodiscard]] static SizeType CountActive(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i < timestamps.Count(); ++i)
            {
                if (timestamps[i] > now - windowMs && timestamps[i] <= now) { ++count; }
            }
            return count;
        }

        /// <summary>计算最早一个事件过期的时间戳。</summary>
        /// <param name="timestamps">时间戳列表。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <returns>过期时间戳；无活跃事件返回 now。</returns>
        [[nodiscard]] static Int64 EarliestExpiry(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
        {
            Int64 earliest = -1;
            for (SizeType i = 0; i < timestamps.Count(); ++i)
            {
                const Int64 e = timestamps[i] + windowMs;
                if (timestamps[i] > now - windowMs && (earliest < 0 || e < earliest)) { earliest = e; }
            }
            return earliest < 0 ? now : earliest;
        }

        /// <summary>校验窗口参数是否有效。</summary>
        /// <param name="windowMs">窗口长度。</param>
        /// <param name="limit">请求上限。</param>
        /// <returns>窗口为正且上限为正返回 true。</returns>
        [[nodiscard]] static bool IsWindowValid(Int64 windowMs, SizeType limit) noexcept
        {
            return windowMs > 0 && limit > 0;
        }

    };

    /// <summary>熔断器状态转换工具。</summary>
    class CircuitBreakerState final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        CircuitBreakerState() = delete;

        /// <summary>判断连续失败数是否达到熔断阈值。</summary>
        /// <param name="consecutiveFailures">连续失败次数。</param>
        /// <param name="threshold">熔断阈值。</param>
        /// <returns>应打开熔断返回 true。</returns>
        [[nodiscard]] static bool ShouldOpen(SizeType consecutiveFailures, SizeType threshold) noexcept
        {
            return threshold > 0 && consecutiveFailures >= threshold;
        }

        /// <summary>判断冷却期是否已结束可进入半开探测。</summary>
        /// <param name="openedAtMs">熔断打开时间戳。</param>
        /// <param name="nowMs">当前时间戳。</param>
        /// <param name="coolDownMs">冷却毫秒数。</param>
        /// <returns>允许半开返回 true。</returns>
        [[nodiscard]] static bool ShouldHalfOpen(Int64 openedAtMs, Int64 nowMs, Int64 coolDownMs) noexcept
        {
            return nowMs - openedAtMs >= coolDownMs;
        }

        /// <summary>判断半开探测成功数是否足以闭合熔断器。</summary>
        /// <param name="halfOpenSuccesses">半开成功次数。</param>
        /// <param name="requiredSuccesses">所需成功次数。</param>
        /// <returns>应闭合返回 true。</returns>
        [[nodiscard]] static bool ShouldClose(SizeType halfOpenSuccesses, SizeType requiredSuccesses) noexcept
        {
            return requiredSuccesses > 0 && halfOpenSuccesses >= requiredSuccesses;
        }

        /// <summary>按请求结果更新连续失败计数。</summary>
        /// <param name="current">当前连续失败数。</param>
        /// <param name="succeeded">本次是否成功。</param>
        /// <param name="cap">计数上限。</param>
        /// <returns>更新后的失败计数。</returns>
        [[nodiscard]] static SizeType NextFailureCount(SizeType current, bool succeeded, SizeType cap) noexcept
        {
            if (succeeded) { return 0; }
            const SizeType next = current + 1;
            return next > cap ? cap : next;
        }

        /// <summary>判断当前状态下是否允许请求通过。</summary>
        /// <param name="open">是否处于熔断打开状态。</param>
        /// <param name="openedAtMs">打开时间戳。</param>
        /// <param name="nowMs">当前时间戳。</param>
        /// <param name="coolDownMs">冷却毫秒数。</param>
        /// <returns>允许返回 true。</returns>
        [[nodiscard]] static bool AllowsRequest(bool open, Int64 openedAtMs, Int64 nowMs, Int64 coolDownMs) noexcept
        {
            return !open || ShouldHalfOpen(openedAtMs, nowMs, coolDownMs);
        }

    };

    /// <summary>负载均衡选择策略工具。</summary>
    class LoadBalancerPick final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        LoadBalancerPick() = delete;

        /// <summary>按自增计数执行简单轮询选择。</summary>
        /// <param name="counter">自增请求计数。</param>
        /// <param name="count">后端数量。</param>
        /// <returns>选中的零基下标；count 为 0 返回 0。</returns>
        [[nodiscard]] static SizeType RoundRobin(UInt64 counter, SizeType count) noexcept
        {
            return count == 0 ? 0 : static_cast<SizeType>(counter % static_cast<UInt64>(count));
        }

        /// <summary>按权重比例选择后端（平滑加权轮询的最大权重法）。</summary>
        /// <param name="weights">各后端权重。</param>
        /// <param name="counter">自增轮次计数。</param>
        /// <returns>选中的后端下标；列表为空返回 0。</returns>
        [[nodiscard]] static SizeType WeightedRoundRobin(const Collections::List<SizeType>& weights, UInt64 counter) noexcept
        {
            if (weights.IsEmpty()) { return 0; }
            Collections::List<Int64> current;
            for (SizeType i = 0; i < weights.Count(); ++i) { current.Add(0); }
            SizeType best = 0;
            for (UInt64 step = 0; step <= counter; ++step)
            {
                Int64 total = 0;
                for (SizeType i = 0; i < weights.Count(); ++i)
                {
                    current[static_cast<Int32>(i)] += static_cast<Int64>(weights[i]);
                    total += static_cast<Int64>(weights[i]);
                }
                best = 0;
                for (SizeType i = 1; i < weights.Count(); ++i)
                {
                    if (current[static_cast<Int32>(i)] > current[static_cast<Int32>(best)]) { best = i; }
                }
                current[static_cast<Int32>(best)] -= total;
            }
            return best;
        }

        /// <summary>计算一致性哈希环上的键哈希。</summary>
        /// <param name="key">路由键文本。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashKey(StringView key) noexcept
        {
            UInt64 h = 0xcbf29ce484222325ull;
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                h ^= static_cast<UInt64>(static_cast<unsigned char>(key[i]));
                h *= 0x100000001B3ull;
            }
            return h;
        }

        /// <summary>在有序哈希环上顺时针查找首个不小于键哈希的节点。</summary>
        /// <param name="ring">按升序排列的节点哈希。</param>
        /// <param name="keyHash">键哈希。</param>
        /// <returns>节点下标；环为空返回 0。</returns>
        [[nodiscard]] static SizeType ConsistentPick(const Collections::List<UInt64>& ring, UInt64 keyHash) noexcept
        {
            if (ring.IsEmpty()) { return 0; }
            for (SizeType i = 0; i < ring.Count(); ++i) { if (ring[i] >= keyHash) { return i; } }
            return ring.Count() - 1;
        }

        /// <summary>选择当前活跃连接数最少的后端。</summary>
        /// <param name="active">各后端活跃连接数。</param>
        /// <returns>最小负载下标；空列表返回 0。</returns>
        [[nodiscard]] static SizeType LeastConnections(const Collections::List<SizeType>& active) noexcept
        {
            if (active.IsEmpty()) { return 0; }
            SizeType best = 0;
            for (SizeType i = 1; i < active.Count(); ++i) { if (active[i] < active[best]) { best = i; } }
            return best;
        }

    };
}
#endif  // ASL_NET_NETTRANSPORTTOOLS_H
