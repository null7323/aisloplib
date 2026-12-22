// ASL/Formats/UuidV7Extract.h
// UUIDv7 时间戳提取
#ifndef ASL_FORMATS_UUIDV7EXTRACT_H
#define ASL_FORMATS_UUIDV7EXTRACT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>UUIDv7 字段。</summary>
    struct UuidV7ExtractInfo
    {
        /// <summary>前 48 位毫秒时间戳（Unix 纪元）。</summary>
        UInt64 Millis = 0;
        /// <summary>版本号（第 7 字节高 4 位，RFC 9562 要求 7）。</summary>
        UInt8 Version = 0;
        /// <summary>变体位（第 9 字节高 2 位，RFC 要求 2 即二进制 10）。</summary>
        UInt8 Variant = 0;
        /// <summary>是否同时满足版本 7 与变体 2。</summary>
        bool IsV7 = false;
    };

    /// <summary>UUIDv7 解析器。</summary>
    /// <remarks>
    /// UUIDv7 的 16 字节大端布局为 48 位毫秒时间戳、4 位版本、12 位随机、2 位变体、
    /// 62 位随机。时间戳即前 6 字节按大端拼成的整数，可无损还原为生成时刻。
    /// </remarks>
    class UuidV7Extract final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UuidV7Extract() = delete;

        /// <summary>解析 16 字节 UUID。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>字节数不少于 16 返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, UuidV7ExtractInfo& info) noexcept
        {
            info = UuidV7ExtractInfo();
            if (data == nullptr || length < 16) { return false; }
            info.Millis = ExtractMillis(data, length);
            info.Version = static_cast<UInt8>(data[6] >> 4);
            info.Variant = static_cast<UInt8>(data[8] >> 6);
            info.IsV7 = info.Version == 7 && info.Variant == 2;
            return true;
        }

        /// <summary>提取毫秒时间戳。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>毫秒数；不足 16 字节返回 0。</returns>
        [[nodiscard]] static UInt64 ExtractMillis(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 16) { return 0; }
            UInt64 millis = 0;
            for (SizeType index = 0; index < 6; ++index)
            {
                millis = (millis << 8) | data[index];
            }
            return millis;
        }

        /// <summary>判断是否为 RFC 9562 的 UUIDv7。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>版本 7 且变体 2 返回 true。</returns>
        [[nodiscard]] static bool IsV7(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 16) { return false; }
            return (data[6] >> 4) == 7 && (data[8] >> 6) == 2;
        }
    };
}
#endif  // ASL_FORMATS_UUIDV7EXTRACT_H
