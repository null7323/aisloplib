// ASL/Scripting/RegisterNameFormat.h
// 寄存器名格式化与解析
#ifndef ASL_SCRIPTING_REGISTERNAMEFORMAT_H
#define ASL_SCRIPTING_REGISTERNAMEFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>寄存器名格式化与解析工具。</summary>
    class RegisterNameFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RegisterNameFormat() = delete;
        /// <summary>把寄存器下标格式化为 rN 形式。</summary>
        /// <param name="index">寄存器下标。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt32 index, String& output)
        {
            output.Clear();
            output.PushBack('r');
            char digits[16] = {};
            SizeType len = 0;
            do { digits[len++] = static_cast<char>('0' + (index % 10u)); index /= 10u; } while (index > 0);
            while (len > 0) { output.PushBack(digits[--len]); }
            return output.Length();
        }
        /// <summary>解析 rN 或 RN 形式的寄存器名。</summary>
        /// <param name="name">寄存器名。</param>
        /// <param name="index">输出寄存器下标。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView name, UInt32& index)
        {
            if (name.Length() < 2 || (name[0] != 'r' && name[0] != 'R')) { return false; }
            UInt32 value = 0;
            for (SizeType i = 1; i < name.Length(); ++i)
            {
                const char ch = name[i];
                if (ch < '0' || ch > '9') { return false; }
                const UInt32 digit = static_cast<UInt32>(ch - '0');
                if (value > (0xFFFFFFFFu - digit) / 10u) { return false; }
                value = value * 10u + digit;
            }
            index = value;
            return true;
        }
    };
}
#endif  // ASL_SCRIPTING_REGISTERNAMEFORMAT_H
