// ASL/Formats/Bech32Address.h
// Bech32（BIP-173）校验与编解码
#ifndef ASL_FORMATS_BECH32ADDRESS_H
#define ASL_FORMATS_BECH32ADDRESS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Bech32 解码结果。</summary>
    struct Bech32AddressInfo
    {
        /// <summary>人类可读部分（已转小写）。</summary>
        String Hrp;
        /// <summary>数据部分（每个字节是一个 5 位值）。</summary>
        Byte Data[64] = {};
        /// <summary>数据字节数。</summary>
        SizeType DataLength = 0;
        /// <summary>是否解码成功。</summary>
        bool IsValid = false;
    };

    /// <summary>Bech32 编码器。</summary>
    /// <remarks>
    /// 文本为 hrp + '1' + 数据字符 + 6 个校验字符，校验多项式模数为 1（非 bech32m）。
    /// 全串总长 8~90，hrp 1~83 字符，数据每项必须不大于 31，大小写不可混用。
    /// </remarks>
    class Bech32Address final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Bech32Address() = delete;

        /// <summary>数据字符表（32 个）。</summary>
        static constexpr const char* Charset = "qpzry9x8gf2tvdw0s3jn54khce6mua7l";

        /// <summary>编码成 bech32 文本（不写结尾 NUL）。</summary>
        /// <param name="hrp">人类可读部分。</param>
        /// <param name="data">5 位值数组，可为 nullptr 表示空数据。</param>
        /// <param name="dataLength">数据项数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入字符数；参数非法或容量不足返回 0。</returns>
        static SizeType Encode(StringView hrp, const Byte* data, SizeType dataLength,
                               char* output, SizeType capacity) noexcept
        {
            if (output == nullptr || hrp.IsEmpty() || hrp.Length() > 83 || dataLength > 64)
            {
                return 0;
            }
            const SizeType total = hrp.Length() + 7 + dataLength;
            if (total > 90 || capacity < total) { return 0; }
            const SizeType hrpLength = hrp.Length();
            for (SizeType index = 0; index < hrpLength; ++index)
            {
                output[index] = LowerChar(hrp.Data()[index]);
            }
            output[hrp.Length()] = '1';
            for (SizeType index = 0; index < dataLength; ++index)
            {
                if (data[index] > 31) { return 0; }
                output[hrp.Length() + 1 + index] = Charset[data[index]];
            }
            Byte values[256] = {};
            SizeType count = 0;
            for (SizeType index = 0; index < hrp.Length(); ++index)
            {
                values[count++] = static_cast<Byte>(LowerChar(hrp.Data()[index]) >> 5);
            }
            values[count++] = 0;
            for (SizeType index = 0; index < hrp.Length(); ++index)
            {
                values[count++] = static_cast<Byte>(LowerChar(hrp.Data()[index]) & 0x1F);
            }
            for (SizeType index = 0; index < dataLength; ++index) { values[count++] = data[index]; }
            count += 6;
            const UInt32 checksum = Polymod(values, count) ^ 1u;
            for (SizeType index = 0; index < 6; ++index)
            {
                output[hrp.Length() + 1 + dataLength + index] =
                    Charset[(checksum >> (5 * (5 - index))) & 0x1F];
            }
            return total;
        }

        /// <summary>解码 bech32 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出结果。</param>
        /// <returns>校验通过返回 true。</returns>
        static bool Decode(StringView text, Bech32AddressInfo& info)
        {
            if (text.Length() < 8 || text.Length() > 90) { return false; }
            bool hasLower = false;
            bool hasUpper = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch >= 'a' && ch <= 'z') { hasLower = true; }
                else if (ch >= 'A' && ch <= 'Z') { hasUpper = true; }
                else if (ch < '!' || ch > '~') { return false; }
            }
            if (hasLower && hasUpper) { return false; }
            const SizeType separator = text.LastIndexOf('1');
            if (separator == StringView::NPos || separator == 0) { return false; }
            if (separator + 7 > text.Length()) { return false; }
            const SizeType dataLength = text.Length() - separator - 7;
            if (dataLength > 64) { return false; }
            Byte values[256] = {};
            SizeType count = 0;
            for (SizeType index = 0; index < separator; ++index)
            {
                values[count++] = static_cast<Byte>(LowerChar(text.Data()[index]) >> 5);
            }
            values[count++] = 0;
            for (SizeType index = 0; index < separator; ++index)
            {
                values[count++] = static_cast<Byte>(LowerChar(text.Data()[index]) & 0x1F);
            }
            for (SizeType index = separator + 1; index < text.Length(); ++index)
            {
                const int value = CharsetIndex(text.Data()[index]);
                if (value < 0) { return false; }
                values[count++] = static_cast<Byte>(value);
            }
            if (Polymod(values, count) != 1u) { return false; }
            Bech32AddressInfo result;
            result.Hrp = String(text.SubString(0, separator)).ToLowerInvariant();
            for (SizeType index = 0; index < dataLength; ++index)
            {
                result.Data[index] = values[separator * 2 + 1 + index];
            }
            result.DataLength = dataLength;
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>校验和多项式。</summary>
        /// <param name="values">5 位值序列（已展开 hrp）。</param>
        /// <param name="length">序列长度。</param>
        /// <returns>校验值；合法串返回 1。</returns>
        static UInt32 Polymod(const Byte* values, SizeType length) noexcept
        {
            static constexpr UInt32 generator[5] = {
                0x3B6A57B2u, 0x26508E6Du, 0x1EA119FAu, 0x3D4233DDu, 0x2A1462B3u
            };
            UInt32 checksum = 1;
            for (SizeType index = 0; index < length; ++index)
            {
                const UInt32 top = checksum >> 25;
                checksum = ((checksum & 0x1FFFFFFu) << 5) ^ static_cast<UInt32>(values[index]);
                for (SizeType bit = 0; bit < 5; ++bit)
                {
                    if (((top >> bit) & 1u) != 0) { checksum ^= generator[bit]; }
                }
            }
            return checksum;
        }

    private:
        /// <summary>转小写。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>小写字符。</returns>
        static char LowerChar(char ch) noexcept
        {
            return ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + 32) : ch;
        }

        /// <summary>字符表反查。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-31；非法返回 -1。</returns>
        static int CharsetIndex(char ch)
        {
            const char lowered = LowerChar(ch);
            for (SizeType index = 0; index < 32; ++index)
            {
                if (Charset[index] == lowered) { return static_cast<int>(index); }
            }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_BECH32ADDRESS_H
