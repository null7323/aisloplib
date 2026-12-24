// ASL/Formats/MimeEncodedWord.h
// RFC 2047 编码字（=?charset?B?...?=）
#ifndef ASL_FORMATS_MIMEENCODEDWORD_H
#define ASL_FORMATS_MIMEENCODEDWORD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>编码字摘要字段。</summary>
    struct MimeEncodedWordInfo
    {
        /// <summary>字符集名（如 UTF-8、ISO-8859-1）。</summary>
        String Charset;
        /// <summary>传输编码：'B'（Base64）或 'Q'（Quoted-Printable）。</summary>
        char Encoding = 'B';
        /// <summary>未解码的载荷文本。</summary>
        String Payload;
        /// <summary>解码后的字节数；解码失败为 0。</summary>
        SizeType DecodedLength = 0;
    };

    /// <summary>RFC 2047 编码字解析与解码。</summary>
    /// <remarks>
    /// 编码字固定为 =?charset?encoding?payload?=，只支持 B 与 Q 两种传输编码。
    /// Q 编码里下划线代表空格，=XX 是两位十六进制；解码结果写入调用方缓冲，
    /// 不做字符集转换（输出就是原始字节）。
    /// </remarks>
    class MimeEncodedWord final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MimeEncodedWord() = delete;

        /// <summary>判断文本是否是编码字。</summary>
        /// <param name="word">文本。</param>
        /// <returns>形如 =?charset?X?...?= 返回 true。</returns>
        static bool IsEncodedWord(StringView word) noexcept
        {
            if (word.Length() < 7) { return false; }
            if (word.Data()[0] != '=' || word.Data()[1] != '?') { return false; }
            return word.Data()[word.Length() - 2] == '?' && word.Data()[word.Length() - 1] == '=';
        }

        /// <summary>拆出字符集、编码方式与载荷。</summary>
        /// <param name="word">编码字文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>结构完整返回 true。</returns>
        static bool Parse(StringView word, MimeEncodedWordInfo& info)
        {
            if (!IsEncodedWord(word)) { return false; }
            const SizeType first = word.IndexOf('?', 2);
            if (first == StringView::NPos || first + 3 >= word.Length()) { return false; }
            const char encoding = word.Data()[first + 1];
            if (encoding != 'B' && encoding != 'b' && encoding != 'Q' && encoding != 'q')
            {
                return false;
            }
            if (word.Data()[first + 2] != '?') { return false; }
            MimeEncodedWordInfo result;
            result.Charset = String(word.SubString(2, first - 2));
            result.Encoding = (encoding == 'b' || encoding == 'B') ? 'B' : 'Q';
            result.Payload = String(word.SubString(first + 3, word.Length() - first - 5));
            info = std::move(result);
            return true;
        }

        /// <summary>把编码字解码到调用方缓冲。</summary>
        /// <param name="word">编码字文本。</param>
        /// <param name="output">输出缓冲，可为 nullptr 表示只算长度。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入字节数；失败或容量不足返回 0。</returns>
        static SizeType Decode(StringView word, char* output, SizeType capacity)
        {
            MimeEncodedWordInfo info;
            if (!Parse(word, info)) { return 0; }
            const StringView payload = info.Payload.View();
            if (info.Encoding == 'B')
            {
                SizeType significant = 0;
                for (SizeType index = 0; index < payload.Length(); ++index)
                {
                    if (payload.Data()[index] != '=') { ++significant; }
                }
                const SizeType exact = significant * 6 / 8;
                if (output == nullptr) { return exact; }
                if (capacity < exact) { return 0; }
                return DecodeBase64(payload, output);
            }
            if (output == nullptr)
            {
                SizeType total = 0;
                for (SizeType index = 0; index < payload.Length(); ++index)
                {
                    total += payload.Data()[index] == '=' ? 0 : 1;
                }
                return total;
            }
            SizeType written = 0;
            for (SizeType index = 0; index < payload.Length() && written < capacity; ++index)
            {
                const char ch = payload.Data()[index];
                if (ch == '=')
                {
                    if (index + 2 >= payload.Length()) { break; }
                    const int high = HexValue(payload.Data()[index + 1]);
                    const int low = HexValue(payload.Data()[index + 2]);
                    if (high < 0 || low < 0) { return 0; }
                    output[written] = static_cast<char>(high * 16 + low);
                    index += 2;
                }
                else
                {
                    output[written] = ch == '_' ? ' ' : ch;
                }
                ++written;
            }
            return written;
        }

    private:
        /// <summary>解码 Base64 载荷。</summary>
        /// <param name="payload">载荷。</param>
        /// <param name="output">输出缓冲。</param>
        /// <returns>写入字节数。</returns>
        static SizeType DecodeBase64(StringView payload, char* output)
        {
            SizeType written = 0;
            UInt32 accumulator = 0;
            int bits = 0;
            const SizeType payloadLength = payload.Length();
            for (SizeType index = 0; index < payloadLength; ++index)
            {
                const int value = Base64Value(payload.Data()[index]);
                if (value < 0) { break; }
                accumulator = (accumulator << 6) | static_cast<UInt32>(value);
                bits += 6;
                if (bits >= 8)
                {
                    bits -= 8;
                    output[written] = static_cast<char>((accumulator >> bits) & 0xFFu);
                    ++written;
                }
            }
            return written;
        }

        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15；非法返回 -1。</returns>
        static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }

        /// <summary>Base64 字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-63；非法返回 -1。</returns>
        static int Base64Value(char ch) noexcept
        {
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A'; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a' + 26; }
            if (ch >= '0' && ch <= '9') { return ch - '0' + 52; }
            if (ch == '+') { return 62; }
            if (ch == '/') { return 63; }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_MIMEENCODEDWORD_H
