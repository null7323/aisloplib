// ASL/Scripting/IntLiteralParse.h
// 整数字面量解析
#ifndef ASL_SCRIPTING_INTLITERALPARSE_H
#define ASL_SCRIPTING_INTLITERALPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>整数字面量解析工具。</summary>
    class IntLiteralParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IntLiteralParse() = delete;
        /// <summary>解析带可选符号与 0x/0b/0o 前缀的整数字面量。</summary>
        /// <param name="text">字面量文本。</param>
        /// <param name="value">输出 64 位有符号整数。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Int64& value)
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (text[i] == '-' || text[i] == '+')
            {
                negative = text[i] == '-';
                ++i;
            }
            if (i >= text.Length()) { return false; }
            UInt32 radix = 10;
            if (text[i] == '0' && i + 1 < text.Length())
            {
                const char p = text[i + 1];
                if (p == 'x' || p == 'X') { radix = 16; i += 2; }
                else if (p == 'b' || p == 'B') { radix = 2; i += 2; }
                else if (p == 'o' || p == 'O') { radix = 8; i += 2; }
            }
            if (i >= text.Length()) { return false; }
            UInt64 acc = 0;
            for (; i < text.Length(); ++i)
            {
                const char ch = text[i];
                UInt32 digit = 0;
                if (ch >= '0' && ch <= '9') { digit = static_cast<UInt32>(ch - '0'); }
                else if (ch >= 'a' && ch <= 'f') { digit = static_cast<UInt32>(ch - 'a' + 10); }
                else if (ch >= 'A' && ch <= 'F') { digit = static_cast<UInt32>(ch - 'A' + 10); }
                else { return false; }
                if (digit >= radix) { return false; }
                acc = acc * radix + digit;
            }
            value = negative ? -static_cast<Int64>(acc) : static_cast<Int64>(acc);
            return true;
        }
    };
}
#endif  // ASL_SCRIPTING_INTLITERALPARSE_H
