// ASL/Formats/GeohashCode.h
// geohash 地理编码的编解码
#ifndef ASL_FORMATS_GEOHASHCODE_H
#define ASL_FORMATS_GEOHASHCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>geohash 解码得到的中心点。</summary>
    struct GeohashPoint
    {
        /// <summary>纬度（度），范围 -90 至 90。</summary>
        Float64 Latitude = 0.0;
        /// <summary>经度（度），范围 -180 至 180。</summary>
        Float64 Longitude = 0.0;
        /// <summary>编码长度，即精度（字符个数）。</summary>
        SizeType Precision = 0;
    };

    /// <summary>geohash 编解码器。</summary>
    /// <remarks>
    /// geohash 用 32 个字符（0-9 与除 a、i、l、o 外的 22 个小写字母）
    /// 表示一块矩形区域。编码时经度与纬度交替二分：经度先分，每个字符
    /// 携带 5 位，字符越多区域越小。解码只能得到格子中心点，精度由
    /// 字符个数决定。
    /// </remarks>
    class GeohashCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GeohashCode() = delete;
        /// <summary>把经纬度编码为 geohash。</summary>
        /// <param name="latitude">纬度，超出范围时按边界截断。</param>
        /// <param name="longitude">经度，超出范围时按边界截断。</param>
        /// <param name="precision">编码字符个数，1 至 12。</param>
        /// <param name="buffer">调用方提供的输出缓冲。</param>
        /// <param name="capacity">缓冲可容纳的字符数。</param>
        /// <returns>写入的字符个数；参数非法或空间不足返回 0。</returns>
        static SizeType Encode(Float64 latitude, Float64 longitude, SizeType precision,
                               char* buffer, SizeType capacity) noexcept
        {
            if (buffer == nullptr || precision == 0 || precision > 12 || capacity < precision)
            {
                return 0;
            }
            Float64 latLow = -90.0, latHigh = 90.0;
            Float64 lonLow = -180.0, lonHigh = 180.0;
            SizeType written = 0;
            int bits = 0;
            int value = 0;
            bool even = true;
            while (written < precision)
            {
                if (even)
                {
                    const Float64 middle = (lonLow + lonHigh) / 2.0;
                    if (longitude >= middle) { value = value * 2 + 1; lonLow = middle; }
                    else { value = value * 2; lonHigh = middle; }
                }
                else
                {
                    const Float64 middle = (latLow + latHigh) / 2.0;
                    if (latitude >= middle) { value = value * 2 + 1; latLow = middle; }
                    else { value = value * 2; latHigh = middle; }
                }
                even = !even;
                ++bits;
                if (bits == 5)
                {
                    buffer[written++] = Alphabet()[value];
                    bits = 0;
                    value = 0;
                }
            }
            return written;
        }
        /// <summary>把 geohash 解码成中心点。</summary>
        /// <param name="hash">geohash 文本。</param>
        /// <param name="point">输出中心点与精度。</param>
        /// <returns>编码合法时返回 true。</returns>
        static bool Decode(StringView hash, GeohashPoint& point) noexcept
        {
            if (!IsValid(hash)) { return false; }
            Float64 latLow = -90.0, latHigh = 90.0;
            Float64 lonLow = -180.0, lonHigh = 180.0;
            bool even = true;
            const SizeType hashLength = hash.Length();
            for (SizeType index = 0; index < hashLength; ++index)
            {
                const int code = IndexOf(hash.Data()[index]);
                for (int mask = 16; mask > 0; mask >>= 1)
                {
                    if (even)
                    {
                        const Float64 middle = (lonLow + lonHigh) / 2.0;
                        if ((code & mask) != 0) { lonLow = middle; } else { lonHigh = middle; }
                    }
                    else
                    {
                        const Float64 middle = (latLow + latHigh) / 2.0;
                        if ((code & mask) != 0) { latLow = middle; } else { latHigh = middle; }
                    }
                    even = !even;
                }
            }
            point.Latitude = (latLow + latHigh) / 2.0;
            point.Longitude = (lonLow + lonHigh) / 2.0;
            point.Precision = hash.Length();
            return true;
        }
        /// <summary>校验 geohash 文本。</summary>
        /// <param name="hash">待校验文本。</param>
        /// <returns>长度 1 至 12 且全部字符属于 base32 表时返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView hash) noexcept
        {
            if (hash.IsEmpty() || hash.Length() > 12) { return false; }
            const SizeType hashLength = hash.Length();
            for (SizeType index = 0; index < hashLength; ++index)
            {
                if (IndexOf(hash.Data()[index]) < 0) { return false; }
            }
            return true;
        }
    private:
        /// <summary>geohash 使用的 base32 字符表。</summary>
        /// <returns>长度 32 的常量字符表指针。</returns>
        static const char* Alphabet() noexcept
        {
            return "0123456789bcdefghjkmnpqrstuvwxyz";
        }
        /// <summary>查询字符在 base32 表中的下标。</summary>
        /// <param name="value">字符。</param>
        /// <returns>0 至 31；不在表中返回 -1。</returns>
        static int IndexOf(char value) noexcept
        {
            const char* table = Alphabet();
            for (int index = 0; index < 32; ++index)
            {
                if (table[index] == value) { return index; }
            }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_GEOHASHCODE_H
