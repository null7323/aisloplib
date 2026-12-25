// ASL/Formats/AcceptHeader.h
// HTTP Accept 请求头
#ifndef ASL_FORMATS_ACCEPTHEADER_H
#define ASL_FORMATS_ACCEPTHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Accept 头字段。</summary>
    struct AcceptHeaderInfo
    {
        /// <summary>媒体类型列表（按出现顺序，已去参数）。</summary>
        Collections::List<String> MediaTypes;
        /// <summary>与 MediaTypes 一一对应的 q 值。</summary>
        Collections::List<Float64> Qualities;
        /// <summary>q 值最高的媒体类型。</summary>
        String Best;
        /// <summary>最高 q 值；没有候选时为 0。</summary>
        Float64 BestQuality = 0.0;
    };

    /// <summary>Accept 头解析器。</summary>
    /// <remarks>
    /// 头值形如 text/html;q=0.9, application/json。q 缺省视为 1.0，
    /// 解析时只累加整数部分与小数点后的十分位、百分位，够用且不引入浮点库。
    /// </remarks>
    class AcceptHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AcceptHeader() = delete;

        /// <summary>解析 Accept 头。</summary>
        /// <param name="header">头值。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解析出的媒体类型条数。</returns>
        static SizeType Parse(StringView header, AcceptHeaderInfo& info)
        {
            AcceptHeaderInfo result;
            SizeType count = 0;
            const Collections::List<StringView> items = header.Split(',');
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                const StringView item = items[index].Trim();
                if (item.IsEmpty()) { continue; }
                const SizeType semicolon = item.IndexOf(';');
                const StringView type = (semicolon == StringView::NPos
                    ? item : item.SubString(0, semicolon)).Trim();
                if (type.IsEmpty()) { continue; }
                const Float64 quality = QualityOf(item);
                result.MediaTypes.PushBack(String(type));
                result.Qualities.PushBack(quality);
                if (count == 0 || quality > result.BestQuality)
                {
                    result.BestQuality = quality;
                    result.Best = String(type);
                }
                ++count;
            }
            info = std::move(result);
            return count;
        }

        /// <summary>取单个候选的 q 值。</summary>
        /// <param name="item">形如 text/html;q=0.9 的候选。</param>
        /// <returns>q 值；缺省返回 1.0。</returns>
        static Float64 QualityOf(StringView item) noexcept
        {
            const SizeType semicolon = item.IndexOf(';');
            if (semicolon == StringView::NPos) { return 1.0; }
            const StringView parameters = item.SubString(semicolon + 1);
            const SizeType position = parameters.IndexOf(StringView("q="));
            if (position == StringView::NPos) { return 1.0; }
            const StringView text = parameters.SubString(position + 2).Trim();
            Float64 value = 0.0;
            Float64 scale = 0.1;
            bool afterPoint = false;
            bool any = false;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char ch = text.Data()[index];
                if (ch == '.') { afterPoint = true; continue; }
                if (ch < '0' || ch > '9') { break; }
                any = true;
                if (afterPoint)
                {
                    value += static_cast<Float64>(ch - '0') * scale;
                    scale *= 0.1;
                }
                else
                {
                    value = value * 10.0 + static_cast<Float64>(ch - '0');
                }
            }
            return any ? value : 1.0;
        }

        public:
        /// <summary>逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-32 校验值。</returns>
        [[nodiscard]] static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                    }
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>逐位 CRC-16/IBM（反射多项式 0xA001）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-16 校验值。</returns>
        [[nodiscard]] static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt16 crc = 0xFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = static_cast<UInt16>((crc >> 1) ^ (0xA001u & (0u - (crc & 1u))));
                    }
                }
            }
            return crc;
        }

        /// <summary>Adler-32 滚动校验（模 65521）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Adler-32 校验值。</returns>
        [[nodiscard]] static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt32 a = 1, b = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    a = (a + data[i]) % 65521u;
                    b = (b + a) % 65521u;
                }
            }
            return (b << 16) | a;
        }

        /// <summary>Fletcher-16 校验（模 255）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Fletcher-16 校验值。</returns>
        [[nodiscard]] static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt16 sum1 = 0, sum2 = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    sum1 = static_cast<UInt16>((sum1 + data[i]) % 255u);
                    sum2 = static_cast<UInt16>((sum2 + sum1) % 255u);
                }
            }
            return static_cast<UInt16>((sum2 << 8) | sum1);
        }

        /// <summary>8 位异或折叠校验（极简完整性检测）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>异或校验字节。</returns>
        [[nodiscard]] static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt8 result = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i) { result ^= data[i]; }
            }
            return result;
        }

    };
}
#endif  // ASL_FORMATS_ACCEPTHEADER_H
