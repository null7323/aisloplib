// ASL/Net/SntpTimestamp.h
// SNTP/NTP 时间戳换算工具
#ifndef ASL_NET_SNTPTIMESTAMP_H
#define ASL_NET_SNTPTIMESTAMP_H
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
    /// <summary>SNTP/NTP 时间戳换算工具。</summary>
    class SntpTimestamp final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SntpTimestamp() = delete;

        /// <summary>将 Unix 秒与小数部分转换为 NTP 64 位时间戳。</summary>
        /// <param name="unixSeconds">Unix 秒。</param>
        /// <param name="fraction">小数部分（0-4294967295）。</param>
        /// <returns>NTP 64 位时间戳。</returns>
        [[nodiscard]] static UInt64 ToNtp(Int64 unixSeconds, UInt32 fraction) noexcept
        {
            return (static_cast<UInt64>(unixSeconds + 2208988800ll) << 32) | static_cast<UInt64>(fraction);
        }

        /// <summary>从 NTP 64 位时间戳提取 Unix 秒。</summary>
        /// <param name="ntp">NTP 时间戳。</param>
        /// <returns>Unix 秒。</returns>
        [[nodiscard]] static Int64 ToUnixSeconds(UInt64 ntp) noexcept
        {
            return static_cast<Int64>(ntp >> 32) - 2208988800ll;
        }

        /// <summary>提取 NTP 时间戳的小数部分。</summary>
        /// <param name="ntp">NTP 时间戳。</param>
        /// <returns>32 位小数。</returns>
        [[nodiscard]] static UInt32 FractionOf(UInt64 ntp) noexcept
        {
            return static_cast<UInt32>(ntp & 0xFFFFFFFFull);
        }

        /// <summary>将 NTP 时间戳转为双精度 Unix 秒。</summary>
        /// <param name="ntp">NTP 时间戳。</param>
        /// <returns>Unix 秒（含小数）。</returns>
        [[nodiscard]] static double ToUnixDouble(UInt64 ntp) noexcept
        {
            return static_cast<double>(ToUnixSeconds(ntp)) +
                   static_cast<double>(FractionOf(ntp)) / 4294967296.0;
        }

        /// <summary>判断 NTP stratum 是否处于合法范围。</summary>
        /// <param name="stratum">层数值。</param>
        /// <returns>0-15 返回 true。</returns>
        [[nodiscard]] static bool IsValidStratum(UInt8 stratum) noexcept
        {
            return stratum <= 15;
        }

    };
}
#endif  // ASL_NET_SNTPTIMESTAMP_H
