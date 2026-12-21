// ============================================================================
//  ASL/Text/OrdinalFormat.h
//  英文序数词后缀与格式化（1st / 2nd / 3rd / 11th / 21st）
// ============================================================================
#ifndef ASL_TEXT_ORDINALFORMAT_H
#define ASL_TEXT_ORDINALFORMAT_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>英文序数词格式化工具。</summary>
    class OrdinalFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OrdinalFormat() = delete;

        /// <summary>返回序数后缀 st/nd/rd/th。</summary>
        /// <param name="number">非负整数。</param>
        /// <returns>静态后缀字符串。</returns>
        [[nodiscard]] static const char* Suffix(UInt32 number) noexcept
        {
            const UInt32 lastTwo = number % 100u;
            if (lastTwo >= 11u && lastTwo <= 13u) { return "th"; }
            switch (number % 10u)
            {
            case 1u: return "st";
            case 2u: return "nd";
            case 3u: return "rd";
            default: return "th";
            }
        }

        /// <summary>把序号与后缀追加到输出。</summary>
        /// <param name="number">非负整数。</param>
        /// <param name="output">输出字符串（追加写入）。</param>
        /// <returns>追加字节数。</returns>
        [[nodiscard]] static SizeType Append(UInt32 number, String& output)
        {
            char buffer[16];
            SizeType count = 0;
            UInt32 value = number;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0 && count < 16);
            const SizeType start = output.Length();
            while (count > 0) { output.PushBack(buffer[--count]); }
            const char* suffix = Suffix(number);
            output.PushBack(suffix[0]);
            if (suffix[1] != 0) { output.PushBack(suffix[1]); }
            return output.Length() - start;
        }

        /// <summary>格式化为序数文本。</summary>
        /// <param name="number">非负整数。</param>
        /// <returns>如 "1st"、"12th"。</returns>
        [[nodiscard]] static String Format(UInt32 number)
        {
            String output;
            (void)Append(number, output);
            return output;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_ORDINALFORMAT_H
