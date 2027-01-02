// ASL/Text/HexEncodeTable.h
// 查表法十六进制编码
#ifndef ASL_TEXT_HEXENCODETABLE_H
#define ASL_TEXT_HEXENCODETABLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>十六进制编码（大小写查表）。</summary>
    /// <remarks>
    /// 用 512 字节表把半字节直接映射为字符，避免每次判断 "是否小于 10"；
    /// 编码循环一次写出两个字符，长度按 2*n 精确预留。
    /// </remarks>
    class HexEncodeTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexEncodeTable() = delete;
        /// <summary>把字节数组编码为十六进制文本。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="uppercase">是否使用大写字母。</param>
        /// <returns>编码结果（每个字节两字符）。</returns>
        [[nodiscard]] static String Encode(const Byte* data, SizeType count, bool uppercase)
        {
            String result;
            if (data == nullptr || count == 0) { return result; }
            result.ResizeUninitialized(count * 2);
            EncodeInto(data, count, result.Begin(), count * 2, uppercase);
            return result;
        }
        /// <summary>把字节数组编码到调用方缓冲。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量（字符数）。</param>
        /// <param name="uppercase">是否使用大写字母。</param>
        /// <returns>实际写入的字符数；容量不足返回 0 且不写。</returns>
        static SizeType EncodeInto(const Byte* data, SizeType count, char* output,
                                   SizeType capacity, bool uppercase) noexcept
        {
            if (data == nullptr || output == nullptr) { return 0; }
            if (capacity < count * 2) { return 0; }
            const char* digits = uppercase ? UpperDigits() : LowerDigits();
            for (SizeType i = 0; i < count; ++i)
            {
                output[i * 2] = digits[data[i] >> 4];
                output[i * 2 + 1] = digits[data[i] & 0x0F];
            }
            return count * 2;
        }
        /// <summary>取单个半字节的字符。</summary>
        /// <param name="nibble">0-15。</param>
        /// <param name="uppercase">是否大写。</param>
        /// <returns>十六进制字符。</returns>
        [[nodiscard]] static char Digit(Byte nibble, bool uppercase) noexcept
        {
            return (uppercase ? UpperDigits() : LowerDigits())[nibble & 0x0F];
        }
    private:
        /// <summary>小写字符表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const char* LowerDigits() noexcept
        {
            static const char kDigits[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                                             '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
            return kDigits;
        }
        /// <summary>大写字符表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const char* UpperDigits() noexcept
        {
            static const char kDigits[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                                             '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};
            return kDigits;
        }
    };
}
#endif  // ASL_TEXT_HEXENCODETABLE_H
