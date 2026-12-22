// ASL/Formats/PtpTimestamp.h
// IEEE 1588 精密时间协议时间戳
#ifndef ASL_FORMATS_PTPTIMESTAMP_H
#define ASL_FORMATS_PTPTIMESTAMP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PTP 时间戳字段。</summary>
    struct PtpTimestampInfo
    {
        /// <summary>自 PTP 纪元起算的整秒数（48 位无符号）。</summary>
        UInt64 Seconds = 0;
        /// <summary>秒内偏移的纳秒数，取值范围 0 至 999999999。</summary>
        UInt32 Nanoseconds = 0;
    };

    /// <summary>PTP 时间戳编解码器。</summary>
    /// <remarks>
    /// IEEE 1588 时间戳固定 10 字节，全部按大端：前 6 字节是 48 位秒计数，
    /// 后 4 字节是 32 位纳秒。纳秒字段超过 999999999 属于非法时间戳，
    /// 换算成统一纳秒数便于与系统时间或硬件时间戳比较。
    /// </remarks>
    class PtpTimestamp final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PtpTimestamp() = delete;
        /// <summary>解析 10 字节时间戳。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>缓冲不小于 10 字节且纳秒字段合法时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, PtpTimestampInfo& info) noexcept
        {
            if (data == nullptr || length < 10) { return false; }
            PtpTimestampInfo result;
            for (SizeType index = 0; index < 6; ++index)
            {
                result.Seconds = (result.Seconds << 8) | data[index];
            }
            for (SizeType index = 6; index < 10; ++index)
            {
                result.Nanoseconds = (result.Nanoseconds << 8) | data[index];
            }
            if (result.Nanoseconds > 999999999u) { return false; }
            info = std::move(result);
            return true;
        }
        /// <summary>换算成自纪元起的总纳秒数。</summary>
        /// <param name="info">时间戳。</param>
        /// <returns>总纳秒数。</returns>
        [[nodiscard]] static UInt64 ToNanoseconds(const PtpTimestampInfo& info) noexcept
        {
            return info.Seconds * 1000000000ull + info.Nanoseconds;
        }
        /// <summary>构造给定总纳秒数对应的时间戳。</summary>
        /// <param name="totalNanoseconds">自纪元起的总纳秒数。</param>
        /// <returns>拆分后的时间戳；秒数超出 48 位时按 48 位截断。</returns>
        [[nodiscard]] static PtpTimestampInfo FromNanoseconds(UInt64 totalNanoseconds) noexcept
        {
            PtpTimestampInfo result;
            result.Seconds = (totalNanoseconds / 1000000000ull) & 0xFFFFFFFFFFFFull;
            result.Nanoseconds = static_cast<UInt32>(totalNanoseconds % 1000000000ull);
            return result;
        }
        /// <summary>判断纳秒字段是否在合法范围。</summary>
        /// <param name="info">时间戳。</param>
        /// <returns>纳秒小于 10 亿时返回 true。</returns>
        [[nodiscard]] static bool Validate(const PtpTimestampInfo& info) noexcept
        {
            return info.Nanoseconds < 1000000000u;
        }
    };
}
#endif  // ASL_FORMATS_PTPTIMESTAMP_H
