// ASL/Formats/ShortUuidParse.h
// ShortUUID 的 Base57 编解码
#ifndef ASL_FORMATS_SHORTUUIDPARSE_H
#define ASL_FORMATS_SHORTUUIDPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ShortUUID 字段。</summary>
    struct ShortUuidParseInfo
    {
        /// <summary>解码出的 16 字节 UUID。</summary>
        Byte Bytes[16] = {};
        /// <summary>解码出的字节数（固定 16）。</summary>
        SizeType ByteCount = 0;
        /// <summary>输入字符数。</summary>
        SizeType CharacterCount = 0;
        /// <summary>是否解析成功。</summary>
        bool IsValid = false;
    };

    /// <summary>ShortUUID 解析器。</summary>
    /// <remarks>
    /// Base57 字母表去掉了 0、1、I、O、l 五个易混字符，16 字节 UUID 最多需要 22 个
    /// 字符表示（57^22 大于 2^128）。本类把 16 字节当成一个大端无符号整数编解码，
    /// 输入超过 22 或出现字母表外字符即判非法。
    /// </remarks>
    class ShortUuidParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ShortUuidParse() = delete;

        /// <summary>Base57 字母表。</summary>
        static constexpr const char* Alphabet =
            "23456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

        /// <summary>解析 ShortUUID 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>字符全部属于字母表且未溢出返回 true。</returns>
        static bool Parse(StringView text, ShortUuidParseInfo& info) noexcept
        {
            info = ShortUuidParseInfo();
            if (text.IsEmpty() || text.Length() > 22) { return false; }
            Byte buffer[16] = {};
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const int digit = AlphabetIndex(text.Data()[index]);
                if (digit < 0) { return false; }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType position = 16; position > 0; --position)
                {
                    const UInt32 current = static_cast<UInt32>(buffer[position - 1]) * 57u + carry;
                    buffer[position - 1] = static_cast<Byte>(current & 0xFFu);
                    carry = current >> 8;
                }
                if (carry != 0) { return false; }
            }
            for (SizeType index = 0; index < 16; ++index) { info.Bytes[index] = buffer[index]; }
            info.ByteCount = 16;
            info.CharacterCount = text.Length();
            info.IsValid = true;
            return true;
        }

        /// <summary>把 16 字节 UUID 编码成 22 个字符。</summary>
        /// <param name="bytes">字节缓冲。</param>
        /// <param name="length">字节数，至少 16。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字符数（固定 22）；参数非法返回 0。</returns>
        static SizeType Encode(const Byte* bytes, SizeType length, char* output,
                               SizeType capacity) noexcept
        {
            if (bytes == nullptr || length < 16 || output == nullptr || capacity < 22) { return 0; }
            Byte work[16] = {};
            for (SizeType index = 0; index < 16; ++index) { work[index] = bytes[index]; }
            char buffer[22] = {};
            SizeType written = 0;
            while (written < 22)
            {
                UInt32 remainder = 0;
                bool exhausted = true;
                for (SizeType index = 0; index < 16; ++index)
                {
                    const UInt32 current = (remainder << 8) | work[index];
                    work[index] = static_cast<Byte>(current / 57u);
                    remainder = current % 57u;
                    if (work[index] != 0) { exhausted = false; }
                }
                buffer[written++] = Alphabet[remainder];
                if (exhausted) { break; }
            }
            const SizeType pad = 22 - written;
            for (SizeType index = 0; index < pad; ++index) { output[index] = Alphabet[0]; }
            for (SizeType index = 0; index < written; ++index) { output[pad + index] = buffer[written - 1 - index]; }
            return 22;
        }

        /// <summary>判断字符是否属于 Base57 字母表。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>属于返回 true。</returns>
        [[nodiscard]] static bool IsAlphabetChar(char ch) noexcept
        {
            return AlphabetIndex(ch) >= 0;
        }

    private:
        /// <summary>字母表反查，非法返回 -1。</summary>
        [[nodiscard]] static int AlphabetIndex(char ch) noexcept
        {
            for (SizeType index = 0; Alphabet[index] != '\0'; ++index)
            {
                if (Alphabet[index] == ch) { return static_cast<int>(index); }
            }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_SHORTUUIDPARSE_H
