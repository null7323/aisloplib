// ASL/Text/HexDumpTextFast.h
// 十六进制转储
#ifndef ASL_TEXT_HEXDUMPTEXTFAST_H
#define ASL_TEXT_HEXDUMPTEXTFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>把字节缓冲格式化成经典十六进制转储文本。</summary>
    /// <remarks>
    /// 每行形如 "00000010  DE AD BE EF\n"：先是 8 位大写偏移，
    /// 两个空格后是每字节两位大写十六进制、以单个空格分隔，行尾换行。
    /// 输出不写结尾零，容量不够时直接截断在当前行之前。
    /// 与 Serialization 域的同名工具区分：这里只做纯文本排版，不参与序列化。
    /// </remarks>
    class HexDumpTextFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexDumpTextFast() = delete;
        /// <summary>把数据格式化成十六进制转储。</summary>
        /// <param name="data">待转储的字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="destination">输出字符缓冲。</param>
        /// <param name="capacity">输出缓冲容量（字符数）。</param>
        /// <param name="bytesPerLine">每行字节数，0 视为 1。</param>
        /// <returns>实际写入的字符数，不含结尾零。</returns>
        static SizeType Dump(const Byte* data, SizeType length, char* destination,
                             SizeType capacity, SizeType bytesPerLine) noexcept
        {
            if (data == nullptr || destination == nullptr || capacity == 0) { return 0; }
            const SizeType perLine = bytesPerLine == 0 ? 1 : bytesPerLine;
            SizeType written = 0;
            for (SizeType offset = 0; offset < length; offset += perLine)
            {
                const SizeType chunk = length - offset < perLine ? length - offset : perLine;
                const SizeType needed = PrefixColumns + chunk * 3;
                if (written + needed > capacity) { break; }
                written = AppendOffset(destination, written, offset);
                for (SizeType index = 0; index < chunk; ++index)
                {
                    if (index != 0) { destination[written++] = ' '; }
                    const Byte value = data[offset + index];
                    destination[written++] = NibbleToHex(static_cast<Byte>(value >> 4));
                    destination[written++] = NibbleToHex(static_cast<Byte>(value & 0x0Fu));
                }
                destination[written++] = '\n';
            }
            return written;
        }
        /// <summary>根据一行可用的字符列数推算每行字节数。</summary>
        /// <param name="columns">一行可用的字符列数。</param>
        /// <returns>每行可容纳的字节数，至少为 1（每字节占 3 列）。</returns>
        [[nodiscard]] static SizeType BytesPerLine(SizeType columns) noexcept
        {
            const SizeType bytes = columns / 3;
            return bytes == 0 ? 1 : bytes;
        }
        /// <summary>把半字节转换成大写十六进制字符。</summary>
        /// <param name="value">低 4 位有效的半字节。</param>
        /// <returns>'0'..'9' 或 'A'..'F'。</returns>
        [[nodiscard]] static char NibbleToHex(Byte value) noexcept
        {
            const Byte nibble = static_cast<Byte>(value & 0x0Fu);
            return static_cast<char>(nibble < 10 ? ('0' + nibble) : ('A' + nibble - 10));
        }
    private:
        static constexpr SizeType PrefixColumns = 10;
        /// <summary>写入 8 位偏移与两空格。</summary>
        static SizeType AppendOffset(char* destination, SizeType written, SizeType offset) noexcept
        {
            SizeType cursor = written;
            for (int shift = 28; shift >= 0; shift -= 4)
            {
                destination[cursor++] =
                    NibbleToHex(static_cast<Byte>((offset >> shift) & 0x0Fu));
            }
            destination[cursor++] = ' ';
            destination[cursor++] = ' ';
            return cursor;
        }
    };
}
#endif  // ASL_TEXT_HEXDUMPTEXTFAST_H
