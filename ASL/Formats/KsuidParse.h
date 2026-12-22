// ASL/Formats/KsuidParse.h
// KSUID：20 字节 Base62 可排序标识
#ifndef ASL_FORMATS_KSUIDPARSE_H
#define ASL_FORMATS_KSUIDPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>KSUID 解析结果。</summary>
    struct KsuidParseInfo
    {
        /// <summary>原始 20 字节：4 字节时间偏移 + 16 字节载荷。</summary>
        Byte Raw[20] = {};
        /// <summary>Unix 时间戳（秒）。</summary>
        UInt32 Timestamp = 0;
        /// <summary>载荷十六进制文本（32 个字符）。</summary>
        String PayloadHex;
        /// <summary>是否解析成功。</summary>
        bool IsValid = false;
    };

    /// <summary>KSUID 编码与解析。</summary>
    /// <remarks>
    /// 20 字节原始值 = 4 字节大端时间偏移（相对 2014-05-13T16:53:20Z）+ 16 字节载荷，
    /// 整体按 62 进制大端编码成 27 个字符。编码结果长度固定，因此字典序即时间序。
    /// </remarks>
    class KsuidParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KsuidParse() = delete;

        /// <summary>时间基准（Unix 秒）。</summary>
        static constexpr UInt32 Epoch = 1400000000u;
        /// <summary>Base62 字符表。</summary>
        static constexpr const char* Base62 = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        /// <summary>文本长度。</summary>
        static constexpr SizeType TextLength = 27;
        /// <summary>原始字节数。</summary>
        static constexpr SizeType RawLength = 20;

        /// <summary>把 20 字节原始值编码成 27 字符（不写结尾 NUL）。</summary>
        /// <param name="raw">原始字节，长度不足 20 返回 false。</param>
        /// <param name="length">原始字节数。</param>
        /// <param name="output">输出缓冲，至少 27 字节。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>成功返回 true。</returns>
        static bool Encode(const Byte* raw, SizeType length, char* output, SizeType capacity) noexcept
        {
            if (raw == nullptr || length < RawLength || output == nullptr) { return false; }
            if (capacity < TextLength) { return false; }
            Byte work[RawLength] = {};
            for (SizeType index = 0; index < RawLength; ++index) { work[index] = raw[index]; }
            char buffer[TextLength] = {};
            for (SizeType position = TextLength; position > 0; --position)
            {
                UInt32 remainder = 0;
                for (SizeType index = 0; index < RawLength; ++index)
                {
                    const UInt32 accumulator = (remainder << 8) | work[index];
                    work[index] = static_cast<Byte>(accumulator / 62u);
                    remainder = accumulator % 62u;
                }
                buffer[position - 1] = Base62[remainder];
            }
            for (SizeType index = 0; index < TextLength; ++index) { output[index] = buffer[index]; }
            return true;
        }

        /// <summary>解析 27 字符 KSUID 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出结果。</param>
        /// <returns>长度、字符与数值范围都合法返回 true。</returns>
        static bool Decode(StringView text, KsuidParseInfo& info)
        {
            if (text.Length() != TextLength) { return false; }
            Byte accumulator[RawLength] = {};
            for (SizeType index = 0; index < TextLength; ++index)
            {
                const char ch = text.Data()[index];
                SizeType digit = 0;
                while (digit < 62 && Base62[digit] != ch) { ++digit; }
                if (digit == 62) { return false; }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType slot = RawLength; slot > 0; --slot)
                {
                    const UInt32 current = static_cast<UInt32>(accumulator[slot - 1]) * 62u + carry;
                    accumulator[slot - 1] = static_cast<Byte>(current & 0xFFu);
                    carry = current >> 8;
                }
                if (carry != 0) { return false; }
            }
            KsuidParseInfo result;
            for (SizeType index = 0; index < RawLength; ++index) { result.Raw[index] = accumulator[index]; }
            result.Timestamp = TimestampOf(accumulator, RawLength);
            for (SizeType index = 4; index < RawLength; ++index)
            {
                result.PayloadHex.PushBack(HexDigit(accumulator[index] >> 4));
                result.PayloadHex.PushBack(HexDigit(accumulator[index] & 0x0Fu));
            }
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>取 4 字节大端时间偏移并换算成 Unix 秒。</summary>
        /// <param name="raw">原始字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Unix 秒；参数非法返回 0。</returns>
        static UInt32 TimestampOf(const Byte* raw, SizeType length) noexcept
        {
            if (raw == nullptr || length < 4) { return 0; }
            const UInt32 offset = (static_cast<UInt32>(raw[0]) << 24)
                | (static_cast<UInt32>(raw[1]) << 16)
                | (static_cast<UInt32>(raw[2]) << 8)
                | static_cast<UInt32>(raw[3]);
            return Epoch + offset;
        }

    private:
        /// <summary>半字节转十六进制字符。</summary>
        /// <param name="value">0-15。</param>
        /// <returns>小写十六进制字符。</returns>
        static char HexDigit(Byte value) noexcept
        {
            return value < 10 ? static_cast<char>('0' + value) : static_cast<char>('a' + value - 10);
        }
    };
}
#endif  // ASL_FORMATS_KSUIDPARSE_H
