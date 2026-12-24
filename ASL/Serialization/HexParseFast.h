// ASL/Serialization/HexParseFast.h
// 十六进制解析（半字节查表）
#ifndef ASL_SERIALIZATION_HEXPARSEFAST_H
#define ASL_SERIALIZATION_HEXPARSEFAST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>十六进制文本解析。</summary>
    /// <remarks>
    /// 半字节用区间比较直接换算（数字 / 大写 / 小写三段），不需要 256 项表；
    /// 解析前先校验长度与字符集，失败时不写输出。
    /// </remarks>
    class HexParseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexParseFast() = delete;
        /// <summary>单个十六进制字符转半字节。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15；非法返回 -1。</returns>
        [[nodiscard]] static Int32 Nibble(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
        /// <summary>判断是否全为十六进制字符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法返回 true（空串视为合法）。</returns>
        [[nodiscard]] static bool IsHex(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (Nibble(text.Data()[i]) < 0) { return false; }
            }
            return true;
        }
        /// <summary>解析为字节数组。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量（字节）。</param>
        /// <returns>写入字节数；奇数长度或容量不足返回 0。</returns>
        static SizeType Parse(StringView text, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr || text.Length() % 2 != 0) { return 0; }
            const SizeType bytes = text.Length() / 2;
            if (bytes > capacity) { return 0; }
            for (SizeType i = 0; i < bytes; ++i)
            {
                const Int32 high = Nibble(text.Data()[i * 2]);
                const Int32 low = Nibble(text.Data()[i * 2 + 1]);
                if (high < 0 || low < 0) { return 0; }
                output[i] = static_cast<Byte>((high << 4) | low);
            }
            return bytes;
        }
        /// <summary>解析 32 位无符号整数。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseUInt32(StringView text, UInt32& value) noexcept
        {
            value = 0;
            if (text.Length() == 0 || text.Length() > 8) { return false; }
            UInt32 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const Int32 nibble = Nibble(text.Data()[i]);
                if (nibble < 0) { return false; }
                result = (result << 4) | static_cast<UInt32>(nibble);
            }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_SERIALIZATION_HEXPARSEFAST_H
