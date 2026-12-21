// ASL/Serialization/HexInt.h
// 0x 前缀十六进制整数解析与格式化
#ifndef ASL_SERIALIZATION_HEXINT_H
#define ASL_SERIALIZATION_HEXINT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>十六进制整数文本工具。</summary>
    class HexInt final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexInt() = delete;
        /// <summary>解析可带 0x/0X 前缀的十六进制整数。</summary>
        /// <param name="text">输入文本（不允许空白）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>至少一位数字且无溢出返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt64& value) noexcept
        {
            value = 0;
            SizeType pos = 0;
            if (text.Length() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
            {
                pos = 2;
            }
            if (pos >= text.Length()) { return false; }
            UInt64 result = 0;
            for (; pos < text.Length(); ++pos)
            {
                const int digit = Digit(text[pos]);
                if (digit < 0) { return false; }
                if (result > (0xFFFFFFFFFFFFFFFFull >> 4)) { return false; }
                result = (result << 4) | static_cast<UInt64>(digit);
            }
            value = result;
            return true;
        }
        /// <summary>格式化整数为十六进制文本。</summary>
        /// <param name="value">整数值。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="upper">是否大写字母。</param>
        /// <param name="prefix">是否包含 0x 前缀。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt64 value, String& output, bool upper = false,
                               bool prefix = true)
        {
            output.Clear();
            const char* digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
            if (prefix)
            {
                output.PushBack('0');
                output.PushBack(upper ? 'X' : 'x');
            }
            char buffer[16];
            SizeType n = 0;
            do
            {
                buffer[n++] = digits[value & 0xFu];
                value >>= 4;
            } while (value != 0);
            while (n > 0) { output.PushBack(buffer[--n]); }
            return output.Length();
        }
    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0..15 或 -1。</returns>
        [[nodiscard]] static int Digit(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}
#endif  // ASL_SERIALIZATION_HEXINT_H
