#pragma once

// ============================================================================
//  ASL/Net/NtpPacket.h
//  NTPv4（RFC 5905）报文解析、编码与时间戳换算
//
//  背景
//  --------------------------------------------------------------------------
//  NTP 报文固定 48 字节：首字节拆为闰秒指示（LI）、版本（VN）与模式（Mode），
//  随后是 stratum/poll/precision、16.16 定点根延迟与根离散、参考标识，最后
//  是四个 64 位短格式时间戳（32 位秒 + 32 位 2^-32 秒）。本模块只处理报文
//  与时间表示，不实现客户端状态机、加密认证或套接字收发。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 版本只接受 1..4，模式只接受 1..6（0 与 7 保留），长度不足 48 拒绝；
//  * 时间戳纪元为 1900-01-01，与 Unix 纪元相差 2208988800 秒；
//  * 全零时间戳表示「未定义」，IsZero 可判定；
//  * 秒字段 32 位，2036-02-07 之后回绕，本模块不做时代推断；
//  * 根延迟按有符号 16.16 解释，根离散按无符号 16.16 解释。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <cstddef>

namespace ASL::Net
{
    /// <summary>NTP 短格式时间戳（32 位秒 + 32 位小数）。</summary>
    struct NtpTimestamp final
    {
        /// <summary>自 1900-01-01 起的秒数。</summary>
        UInt32 Seconds = 0;
        /// <summary>秒的小数部分，单位 2^-32 秒。</summary>
        UInt32 Fraction = 0;

        /// <summary>是否为「未定义」时间戳（全零）。</summary>
        /// <returns>秒与小数均为零时返回 true。</returns>
        [[nodiscard]] bool IsZero() const noexcept
        {
            return Seconds == 0 && Fraction == 0;
        }
    };

    /// <summary>NTP 报文。</summary>
    class NtpPacket final
    {
    public:
        /// <summary>报文固定长度（字节）。</summary>
        static constexpr SizeType Size = 48;
        /// <summary>NTP 纪元与 Unix 纪元之差（秒）。</summary>
        static constexpr UInt32 UnixEpochOffset = 2208988800u;

        /// <summary>闰秒指示（0..3）。</summary>
        UInt8 LeapIndicator = 0;
        /// <summary>协议版本（1..4）。</summary>
        UInt8 Version = 4;
        /// <summary>模式（1..6，3 为客户端）。</summary>
        UInt8 Mode = 3;
        /// <summary>层级（0 未同步，1 一级源）。</summary>
        UInt8 Stratum = 0;
        /// <summary>轮询间隔指数（有符号）。</summary>
        Int8 Poll = 0;
        /// <summary>时钟精度指数（有符号）。</summary>
        Int8 Precision = 0;
        /// <summary>根延迟原始值（有符号 16.16 秒）。</summary>
        UInt32 RootDelayRaw = 0;
        /// <summary>根离散原始值（无符号 16.16 秒）。</summary>
        UInt32 RootDispersionRaw = 0;
        /// <summary>参考标识（stratum 0/1 为四字符码，否则为 IPv4）。</summary>
        UInt32 ReferenceId = 0;
        /// <summary>参考时间戳。</summary>
        NtpTimestamp ReferenceTime;
        /// <summary>发起时间戳（请求到达客户端时）。</summary>
        NtpTimestamp OriginTime;
        /// <summary>接收时间戳（服务端收到请求时）。</summary>
        NtpTimestamp ReceiveTime;
        /// <summary>发送时间戳（服务端发出响应时）。</summary>
        NtpTimestamp TransmitTime;

        /// <summary>根延迟（秒），按有符号 16.16 解释。</summary>
        /// <returns>可为负的秒数。</returns>
        [[nodiscard]] double RootDelaySeconds() const noexcept
        {
            return static_cast<double>(static_cast<Int32>(RootDelayRaw))
                   / 65536.0;
        }

        /// <summary>设置根延迟（秒），四舍五入到 16.16。</summary>
        /// <param name="seconds">秒数；超出 16.16 可表示范围时饱和。</param>
        void SetRootDelaySeconds(double seconds) noexcept
        {
            const double scaled = seconds * 65536.0;
            // 16.16 的整数部分是 16 位补码，raw 范围即 Int32。
            const double limit = 2147483647.0;
            double clipped = scaled;
            if (clipped > limit)
            {
                clipped = limit;
            }
            if (clipped < -2147483648.0)
            {
                clipped = -2147483648.0;
            }
            const Int32 rounded = static_cast<Int32>(
                clipped >= 0.0 ? clipped + 0.5 : clipped - 0.5);
            RootDelayRaw = static_cast<UInt32>(rounded);
        }

        /// <summary>根离散（秒），按无符号 16.16 解释。</summary>
        /// <returns>非负秒数。</returns>
        [[nodiscard]] double RootDispersionSeconds() const noexcept
        {
            return static_cast<double>(RootDispersionRaw) / 65536.0;
        }

        /// <summary>设置根离散（秒），四舍五入到 16.16。</summary>
        /// <param name="seconds">秒数；负数按零处理，超出上限时饱和。</param>
        void SetRootDispersionSeconds(double seconds) noexcept
        {
            if (seconds <= 0.0)
            {
                RootDispersionRaw = 0;
                return;
            }
            const double scaled = seconds * 65536.0;
            const double limit = 65535.0;
            const double clipped = scaled > limit ? limit : scaled;
            RootDispersionRaw = static_cast<UInt32>(clipped + 0.5);
        }

        /// <summary>解析一个 NTP 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">可用字节数，至少 48。</param>
        /// <param name="packet">输出；失败时保持原值。</param>
        /// <returns>版本、模式与长度均合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        NtpPacket& packet) noexcept
        {
            if (data == nullptr || size < Size)
            {
                return false;
            }
            const UInt8 flags = data[0];
            const UInt8 leap = static_cast<UInt8>(flags >> 6);
            const UInt8 version = static_cast<UInt8>((flags >> 3) & 0x07);
            const UInt8 mode = static_cast<UInt8>(flags & 0x07);
            if (version < 1 || version > 4 || mode < 1 || mode > 6)
            {
                return false;
            }
            NtpPacket parsed;
            parsed.LeapIndicator = leap;
            parsed.Version = version;
            parsed.Mode = mode;
            parsed.Stratum = data[1];
            parsed.Poll = static_cast<Int8>(data[2]);
            parsed.Precision = static_cast<Int8>(data[3]);
            parsed.RootDelayRaw = ReadUInt32BigEndian(data + 4);
            parsed.RootDispersionRaw = ReadUInt32BigEndian(data + 8);
            parsed.ReferenceId = ReadUInt32BigEndian(data + 12);
            parsed.ReferenceTime = ReadTimestamp(data + 16);
            parsed.OriginTime = ReadTimestamp(data + 24);
            parsed.ReceiveTime = ReadTimestamp(data + 32);
            parsed.TransmitTime = ReadTimestamp(data + 40);
            packet = parsed;
            return true;
        }

        /// <summary>写出 48 字节报文。</summary>
        /// <param name="data">输出缓冲区，至少 48 字节。</param>
        void Write(UInt8* data) const noexcept
        {
            if (data == nullptr)
            {
                return;
            }
            data[0] = static_cast<UInt8>(((LeapIndicator & 0x03) << 6)
                                         | ((Version & 0x07) << 3)
                                         | (Mode & 0x07));
            data[1] = Stratum;
            data[2] = static_cast<UInt8>(Poll);
            data[3] = static_cast<UInt8>(Precision);
            WriteUInt32BigEndian(data + 4, RootDelayRaw);
            WriteUInt32BigEndian(data + 8, RootDispersionRaw);
            WriteUInt32BigEndian(data + 12, ReferenceId);
            WriteTimestamp(data + 16, ReferenceTime);
            WriteTimestamp(data + 24, OriginTime);
            WriteTimestamp(data + 32, ReceiveTime);
            WriteTimestamp(data + 40, TransmitTime);
        }

        /// <summary>NTP 时间戳转 Unix 秒（双精度）。</summary>
        /// <param name="stamp">NTP 时间戳。</param>
        /// <returns>可为负的 Unix 秒数。</returns>
        [[nodiscard]] static double ToUnixSeconds(const NtpTimestamp& stamp) noexcept
        {
            return (static_cast<double>(stamp.Seconds)
                    - static_cast<double>(UnixEpochOffset))
                   + static_cast<double>(stamp.Fraction) / 4294967296.0;
        }

        /// <summary>Unix 秒（双精度）转 NTP 时间戳。</summary>
        /// <param name="seconds">Unix 秒数，可为负。</param>
        /// <returns>按 2^-32 秒四舍五入的时间戳；秒按 32 位回绕。</returns>
        [[nodiscard]] static NtpTimestamp FromUnixSeconds(double seconds) noexcept
        {
            const double ntp = seconds + static_cast<double>(UnixEpochOffset);
            double whole = std::floor(ntp);
            double fraction = ntp - whole;
            UInt64 frac = static_cast<UInt64>(fraction * 4294967296.0 + 0.5);
            if (frac >= (static_cast<UInt64>(1) << 32))
            {
                frac = 0;
                whole += 1.0;
            }
            NtpTimestamp stamp;
            stamp.Seconds = static_cast<UInt32>(
                static_cast<UInt64>(static_cast<Int64>(whole)) & 0xFFFFFFFFu);
            stamp.Fraction = static_cast<UInt32>(frac);
            return stamp;
        }

        /// <summary>Unix 秒 + 纳秒转 NTP 时间戳。</summary>
        /// <param name="seconds">Unix 秒数，可为负。</param>
        /// <param name="nanoseconds">0..999999999。</param>
        /// <param name="stamp">输出时间戳。</param>
        /// <returns>纳秒越界时返回 false。</returns>
        [[nodiscard]] static bool FromUnixTime(Int64 seconds, UInt32 nanoseconds,
                                               NtpTimestamp& stamp) noexcept
        {
            if (nanoseconds >= 1000000000u)
            {
                return false;
            }
            const UInt64 whole = static_cast<UInt64>(seconds
                + static_cast<Int64>(UnixEpochOffset));
            const UInt64 fraction = (static_cast<UInt64>(nanoseconds) << 32)
                                    / 1000000000u;
            stamp.Seconds = static_cast<UInt32>(whole & 0xFFFFFFFFu);
            stamp.Fraction = static_cast<UInt32>(fraction);
            return true;
        }

    private:
        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32BigEndian(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }

        /// <summary>写大端 32 位。</summary>
        static void WriteUInt32BigEndian(UInt8* data, UInt32 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 24);
            data[1] = static_cast<UInt8>(value >> 16);
            data[2] = static_cast<UInt8>(value >> 8);
            data[3] = static_cast<UInt8>(value);
        }

        /// <summary>读 64 位短格式时间戳。</summary>
        [[nodiscard]] static NtpTimestamp ReadTimestamp(const UInt8* data) noexcept
        {
            NtpTimestamp stamp;
            stamp.Seconds = ReadUInt32BigEndian(data);
            stamp.Fraction = ReadUInt32BigEndian(data + 4);
            return stamp;
        }

        /// <summary>写 64 位短格式时间戳。</summary>
        static void WriteTimestamp(UInt8* data, const NtpTimestamp& stamp) noexcept
        {
            WriteUInt32BigEndian(data, stamp.Seconds);
            WriteUInt32BigEndian(data + 4, stamp.Fraction);
        }
    };
}  // namespace ASL::Net
