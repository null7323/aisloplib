// ============================================================================
//  ASL/Data/DecimalFormatFast.h
//  整数千分位分组快速路径：栈上逆序取位 + 前导组长度直接写缓冲
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  报表、日志与界面展示需要把整数按千分位分隔输出，先 to_string 再插入
//  分隔符会多次分配并逐字符搬移。本文件在栈上逆序收集十进制数字（最多
//  20 位），计算首组长度后一次预留并顺序写出"数字组+分隔符"，对
//  INT64_MIN 使用无符号绝对值避免取负溢出，支持自定义分隔符（0 则不分隔）。
// ============================================================================
#ifndef ASL_DATA_DECIMALFORMATFAST_H
#define ASL_DATA_DECIMALFORMATFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>整数千分位分组格式化工具。</summary>
    class DecimalFormatFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DecimalFormatFast() = delete;

        /// <summary>把无符号整数分组追加到目标字符串。</summary>
        /// <param name="value">非负整数。</param>
        /// <param name="separator">千分位分隔符；0 表示不插入分隔符。</param>
        /// <param name="output">追加目标。</param>
        static void AppendUnsigned(UInt64 value, char separator, String& output)
        {
            char reversed[20];
            SizeType digits = 0;
            if (value == 0)
            {
                reversed[digits++] = '0';
            }
            else
            {
                while (value != 0)
                {
                    reversed[digits++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
            }
            const SizeType separators = (separator != 0 && digits > 3)
                                            ? (digits - 1) / 3 : 0;
            output.Reserve(output.Length() + digits + separators);
            SizeType remaining = digits;
            SizeType groupLength = digits % 3;
            if (groupLength == 0) { groupLength = 3; }
            while (remaining > 0)
            {
                for (SizeType k = 0; k < groupLength; ++k)
                {
                    output.PushBack(reversed[--remaining]);
                }
                if (remaining > 0)
                {
                    if (separator != 0) { output.PushBack(separator); }
                    groupLength = 3;
                }
            }
        }

        /// <summary>把有符号整数分组追加到目标字符串。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="separator">千分位分隔符；0 表示不插入分隔符。</param>
        /// <param name="output">追加目标。</param>
        static void AppendSigned(Int64 value, char separator, String& output)
        {
            UInt64 magnitude = 0;
            if (value < 0)
            {
                output.PushBack('-');
                magnitude = static_cast<UInt64>(-(value + 1)) + 1ull;
            }
            else
            {
                magnitude = static_cast<UInt64>(value);
            }
            AppendUnsigned(magnitude, separator, output);
        }

        /// <summary>格式化无符号整数为分组字符串。</summary>
        /// <param name="value">非负整数。</param>
        /// <param name="separator">千分位分隔符。</param>
        /// <returns>分组后的十进制文本。</returns>
        [[nodiscard]] static String FormatUnsigned(UInt64 value,
                                                    char separator = ',')
        {
            String output;
            AppendUnsigned(value, separator, output);
            return output;
        }

        /// <summary>格式化有符号整数为分组字符串。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="separator">千分位分隔符。</param>
        /// <returns>分组后的十进制文本。</returns>
        [[nodiscard]] static String Format(Int64 value, char separator = ',')
        {
            String output;
            AppendSigned(value, separator, output);
            return output;
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_DECIMALFORMATFAST_H
