// ============================================================================
//  ASL/IO/ByteSizeFormatFast.h
//  字节量可读格式互转：1024 进制缩放、一位小数与溢出保护
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志、监控面板与 CLI 参数常需要在原始字节数和 "1.5 KB" 这类可读文本
//  之间转换。用浮点格式化既慢又可能丢失大整数精度；本文件完全使用整数
//  除法与 0..9 小数位生成文本，解析时按单位乘回 1024 的幂并检测溢出，
//  失败不改输出。
// ============================================================================
#ifndef ASL_IO_BYTESIZEFORMATFAST_H
#define ASL_IO_BYTESIZEFORMATFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::IO
{
    /// <summary>字节数量与人类可读单位的互转工具。</summary>
    class ByteSizeFormatFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSizeFormatFast() = delete;

        /// <summary>把字节数格式化为 B/KB/MB/GB/TB 文本（保留一位小数）。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(UInt64 bytes, String& output)
        {
            output.Clear();
            static const char* units[] = { "B", "KB", "MB", "GB", "TB" };
            SizeType unit = 0;
            UInt64 scaled = bytes;
            while (scaled >= 1024ull && unit + 1 < 5)
            {
                scaled /= 1024ull;
                ++unit;
            }
            AppendUInt(output, scaled);
            if (unit > 0)
            {
                UInt64 divisor = 1;
                for (SizeType i = 0; i < unit; ++i) { divisor *= 1024ull; }
                const UInt64 fraction = ((bytes % divisor) * 10ull) / divisor;
                output.PushBack('.');
                output.PushBack(static_cast<char>('0' + fraction));
                output.PushBack(' ');
                Append(output, StringView(units[unit]));
            }
            else
            {
                output.PushBack(' ');
                output.PushBack('B');
            }
            return output.Length();
        }

        /// <summary>解析带可选单位的字节量文本。</summary>
        /// <param name="text">如 "512"、"1.5 KB"、"2 MiB"。</param>
        /// <param name="output">成功时写入字节数；失败保持不变。</param>
        /// <returns>合法且无溢出返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt64& output) noexcept
        {
            SizeType pos = 0;
            UInt64 integerPart = 0;
            if (!ReadUInt(text, pos, integerPart)) { return false; }
            UInt64 fraction = 0;
            UInt64 fractionDivisor = 1;
            if (pos < text.Length() && text[pos] == '.')
            {
                ++pos;
                if (pos >= text.Length() || text[pos] < '0' || text[pos] > '9')
                {
                    return false;
                }
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (fractionDivisor < 1000000000ull)
                    {
                        fraction = fraction * 10ull +
                                   static_cast<UInt64>(text[pos] - '0');
                        fractionDivisor *= 10ull;
                    }
                    ++pos;
                }
            }
            while (pos < text.Length() && text[pos] == ' ') { ++pos; }
            UInt64 scale = 1;
            if (pos < text.Length() && !ParseUnit(text.SubView(pos), scale))
            {
                return false;
            }
            if (scale != 1 &&
                integerPart > 0xFFFFFFFFFFFFFFFFull / scale)
            {
                return false;
            }
            UInt64 result = integerPart * scale;
            if (fraction != 0)
            {
                const UInt64 extra = (fraction * scale) / fractionDivisor;
                if (result > 0xFFFFFFFFFFFFFFFFull - extra) { return false; }
                result += extra;
            }
            output = result;
            return true;
        }

        /// <summary>解析字节单位后缀并给出 1024 进制倍率。</summary>
        /// <param name="unit">单位文本（忽略大小写与末尾 i）。</param>
        /// <param name="scale">成功时写入倍率。</param>
        /// <returns>识别成功返回 true；空串视为 B。</returns>
        [[nodiscard]] static bool ParseUnit(StringView unit,
                                              UInt64& scale) noexcept
        {
            if (unit.IsEmpty())
            {
                scale = 1;
                return true;
            }
            if (unit.Length() > 1 && Lower(unit[unit.Length() - 1]) == 'b')
            {
                SizeType letters = unit.Length() - 1;
                if (letters > 0 &&
                    (unit[letters - 1] == 'i' || unit[letters - 1] == 'I'))
                {
                    --letters;
                }
                unit = unit.SubView(0, letters);
            }
            if (unit.IsEmpty())
            {
                scale = 1;
                return true;
            }
            if (unit.Length() != 1) { return false; }
            switch (Lower(unit[0]))
            {
            case 'b': scale = 1ull; return true;
            case 'k': scale = 1024ull; return true;
            case 'm': scale = 1024ull * 1024ull; return true;
            case 'g': scale = 1024ull * 1024ull * 1024ull; return true;
            case 't':
                scale = 1024ull * 1024ull * 1024ull * 1024ull;
                return true;
            default: return false;
            }
        }

    private:
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
        }

        static void AppendUInt(String& output, UInt64 value)
        {
            char digits[24];
            SizeType count = 0;
            do
            {
                digits[count++] = static_cast<char>('0' + value % 10ull);
                value /= 10ull;
            } while (value != 0);
            for (SizeType i = count; i > 0; --i)
            {
                output.PushBack(digits[i - 1]);
            }
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(text[i]);
            }
        }

        [[nodiscard]] static bool ReadUInt(StringView text, SizeType& pos,
                                             UInt64& value) noexcept
        {
            if (pos >= text.Length() || text[pos] < '0' || text[pos] > '9')
            {
                return false;
            }
            UInt64 result = 0;
            while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
            {
                const UInt64 digit = static_cast<UInt64>(text[pos] - '0');
                if (result > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull)
                {
                    return false;
                }
                result = result * 10ull + digit;
                ++pos;
            }
            value = result;
            return true;
        }
    };
}  // namespace ASL::IO

#endif  // ASL_IO_BYTESIZEFORMATFAST_H
