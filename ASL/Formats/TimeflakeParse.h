// ASL/Formats/TimeflakeParse.h
// Timeflake 的 Base62 编解码
#ifndef ASL_FORMATS_TIMEFLAKEPARSE_H
#define ASL_FORMATS_TIMEFLAKEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Timeflake 字段。</summary>
    struct TimeflakeParseInfo
    {
        /// <summary>前 48 位毫秒时间戳。</summary>
        UInt64 Millis = 0;
        /// <summary>Base62 文本字符数（固定 22）。</summary>
        SizeType CharacterCount = 0;
        /// <summary>是否解析成功。</summary>
        bool IsValid = false;
    };

    /// <summary>Timeflake 解析器。</summary>
    /// <remarks>
    /// Timeflake 是 16 字节值：48 位毫秒时间戳加 80 位随机数，写成定长 22 个 Base62
    /// 字符。62^22 略大于 2^128，任意 16 字节值都能装进 22 位；解码时乘加溢出即判非法。
    /// </remarks>
    class TimeflakeParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TimeflakeParse() = delete;

        /// <summary>Base62 字母表。</summary>
        static constexpr const char* Alphabet =
            "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

        /// <summary>解析 Timeflake 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>长度恰为 22 且字符全部属于 Base62 返回 true。</returns>
        static bool Parse(StringView text, TimeflakeParseInfo& info) noexcept
        {
            info = TimeflakeParseInfo();
            if (text.Length() != 22) { return false; }
            Byte bytes[16] = {};
            if (!DecodeBytes(text, bytes)) { return false; }
            info.Millis = ReadMillis(bytes);
            info.CharacterCount = text.Length();
            info.IsValid = true;
            return true;
        }

        /// <summary>解码毫秒时间戳。</summary>
        /// <param name="text">文本。</param>
        /// <param name="millis">输出毫秒数。</param>
        /// <returns>文本合法返回 true。</returns>
        static bool DecodeMillis(StringView text, UInt64& millis) noexcept
        {
            TimeflakeParseInfo info;
            if (!Parse(text, info)) { return false; }
            millis = info.Millis;
            return true;
        }

        /// <summary>把毫秒时间戳与 10 字节随机数编码成 22 个字符。</summary>
        /// <param name="millis">毫秒时间戳（只取低 48 位）。</param>
        /// <param name="random">10 字节随机数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字符数（固定 22）；参数非法返回 0。</returns>
        static SizeType Encode(UInt64 millis, const Byte* random, char* output, SizeType capacity) noexcept
        {
            if (random == nullptr || output == nullptr || capacity < 22) { return 0; }
            Byte bytes[16] = {};
            for (SizeType index = 0; index < 6; ++index)
            {
                bytes[index] = static_cast<Byte>(millis >> (8 * (5 - index)));
            }
            for (SizeType index = 0; index < 10; ++index) { bytes[6 + index] = random[index]; }
            char buffer[22] = {};
            SizeType written = 0;
            while (written < 22)
            {
                UInt32 remainder = 0;
                bool exhausted = true;
                for (SizeType index = 0; index < 16; ++index)
                {
                    const UInt32 current = (remainder << 8) | bytes[index];
                    bytes[index] = static_cast<Byte>(current / 62u);
                    remainder = current % 62u;
                    if (bytes[index] != 0) { exhausted = false; }
                }
                buffer[written++] = Alphabet[remainder];
                if (exhausted) { break; }
            }
            while (written < 22) { buffer[written++] = Alphabet[0]; }
            for (SizeType index = 0; index < 22; ++index) { output[index] = buffer[21 - index]; }
            return 22;
        }

    private:
        /// <summary>Base62 解码成 16 字节大端数组。</summary>
        [[nodiscard]] static bool DecodeBytes(StringView text, Byte* bytes) noexcept
        {
            Byte buffer[16] = {};
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const int digit = AlphabetIndex(text.Data()[index]);
                if (digit < 0) { return false; }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType position = 16; position > 0; --position)
                {
                    const UInt32 current = static_cast<UInt32>(buffer[position - 1]) * 62u + carry;
                    buffer[position - 1] = static_cast<Byte>(current & 0xFFu);
                    carry = current >> 8;
                }
                if (carry != 0) { return false; }
            }
            for (SizeType index = 0; index < 16; ++index) { bytes[index] = buffer[index]; }
            return true;
        }

        /// <summary>Base62 字母表反查，非法返回 -1。</summary>
        [[nodiscard]] static int AlphabetIndex(char ch) noexcept
        {
            for (SizeType index = 0; Alphabet[index] != '\0'; ++index)
            {
                if (Alphabet[index] == ch) { return static_cast<int>(index); }
            }
            return -1;
        }

        /// <summary>读取前 48 位毫秒时间戳。</summary>
        [[nodiscard]] static UInt64 ReadMillis(const Byte* bytes) noexcept
        {
            UInt64 millis = 0;
            for (SizeType index = 0; index < 6; ++index) { millis = (millis << 8) | bytes[index]; }
            return millis;
        }
    };
}
#endif  // ASL_FORMATS_TIMEFLAKEPARSE_H
