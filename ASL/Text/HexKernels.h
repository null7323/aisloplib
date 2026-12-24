// ASL/Text/HexKernels.h
// 十六进制编解码内核
#ifndef ASL_TEXT_HEXKERNELS_H
#define ASL_TEXT_HEXKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>十六进制编解码内核工具。</summary>
    class HexKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexKernels() = delete;
        /// <summary>按小写十六进制编码字节缓冲区。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EncodeLower(const UInt8* data, SizeType length, String& output)
        {
            return EncodeCore(data, length, output, "0123456789abcdef");
        }
        /// <summary>按大写十六进制编码字节缓冲区。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EncodeUpper(const UInt8* data, SizeType length, String& output)
        {
            return EncodeCore(data, length, output, "0123456789ABCDEF");
        }
        /// <summary>解码十六进制文本到字节缓冲区。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">缓冲区容量。</param>
        /// <param name="written">输出写入字节数（失败清零）。</param>
        /// <returns>合法且容量足够返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, UInt8* output, SizeType capacity,
                                         SizeType& written) noexcept
        {
            written = 0;
            if ((text.Length() % 2u) != 0u) { return false; }
            const SizeType bytes = text.Length() / 2;
            if (bytes > 0 && output == nullptr) { return false; }
            if (bytes > capacity) { return false; }
            for (SizeType i = 0; i < bytes; ++i)
            {
                const int high = Nibble(text[i * 2]);
                const int low = Nibble(text[i * 2 + 1]);
                if (high < 0 || low < 0) { written = 0; return false; }
                output[i] = static_cast<UInt8>((high << 4) | low);
            }
            written = bytes;
            return true;
        }
        /// <summary>判断文本是否为偶数长度且全部为十六进制字符。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHex(StringView text) noexcept
        {
            if ((text.Length() % 2u) != 0u) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (Nibble(text[i]) < 0) { return false; }
            }
            return true;
        }
        /// <summary>把十六进制字符转换为数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15；非法返回 -1。</returns>
        [[nodiscard]] static int Nibble(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    private:
        /// <summary>按给定字符表编码字节。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串。</param>
        /// <param name="digits">十六进制字符表。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EncodeCore(const UInt8* data, SizeType length, String& output,
                                   const char* digits)
        {
            output.Clear();
            output.Reserve(length);
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                output.PushBack(digits[data[i] >> 4]);
                output.PushBack(digits[data[i] & 0x0Fu]);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_HEXKERNELS_H
