// ============================================================================
//  ASL/Data/CellAddressFast.h
//  电子表格单元格地址：A1 / $AB$12 解析与格式化（双射 26 进制列名）
// ============================================================================
#ifndef ASL_DATA_CELLADDRESSFAST_H
#define ASL_DATA_CELLADDRESSFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>电子表格单元格地址解析与格式化（行列均从 1 开始）。</summary>
    class CellAddressFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CellAddressFast() = delete;

        /// <summary>解析 A1 风格地址（允许 $ 绝对引用标记）。</summary>
        /// <param name="text">地址文本，如 "A1"、"$AB$12"。</param>
        /// <param name="row">输出行号（1 起）。</param>
        /// <param name="column">输出列号（1 起，A=1）。</param>
        /// <returns>格式合法返回 true；失败时输出为 0。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt32& row,
                                        UInt32& column) noexcept
        {
            row = 0;
            column = 0;
            SizeType position = 0;
            if (position < text.Length() && text[position] == '$') { ++position; }
            const SizeType lettersStart = position;
            UInt32 parsedColumn = 0;
            while (position < text.Length() && IsAsciiLetter(text[position]))
            {
                const UInt32 digit = static_cast<UInt32>(Upper(text[position]) - 'A') + 1u;
                if (parsedColumn > (0xFFFFFFFFu - digit) / 26u) { return false; }
                parsedColumn = parsedColumn * 26u + digit;
                ++position;
            }
            if (position == lettersStart) { return false; }
            if (position < text.Length() && text[position] == '$') { ++position; }
            const SizeType digitsStart = position;
            UInt32 parsedRow = 0;
            while (position < text.Length() && text[position] >= '0' && text[position] <= '9')
            {
                const UInt32 digit = static_cast<UInt32>(text[position] - '0');
                if (parsedRow > (0xFFFFFFFFu - digit) / 10u) { return false; }
                parsedRow = parsedRow * 10u + digit;
                ++position;
            }
            if (position == digitsStart || position != text.Length()) { return false; }
            if (parsedRow == 0 || parsedColumn == 0) { return false; }
            row = parsedRow;
            column = parsedColumn;
            return true;
        }

        /// <summary>格式化行列号为 A1 风格地址。</summary>
        /// <param name="row">行号（1 起）。</param>
        /// <param name="column">列号（1 起）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="absolute">是否给行列都加 $ 绝对引用标记。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool Format(UInt32 row, UInt32 column, String& output,
                                          bool absolute = false)
        {
            output.Clear();
            if (row == 0 || column == 0) { return false; }
            if (absolute) { output.PushBack('$'); }
            AppendColumnName(column, output);
            if (absolute) { output.PushBack('$'); }
            AppendRowNumber(row, output);
            return true;
        }

        /// <summary>把列号转换为列名（1 -> A，26 -> Z，27 -> AA）。</summary>
        /// <param name="column">列号（1 起）。</param>
        /// <returns>列名；0 返回空串。</returns>
        [[nodiscard]] static String ColumnName(UInt32 column)
        {
            String output;
            if (column == 0) { return output; }
            AppendColumnName(column, output);
            return output;
        }

    private:
        /// <summary>是否 ASCII 字母。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>字母返回 true。</returns>
        [[nodiscard]] static bool IsAsciiLetter(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
        }

        /// <summary>转为大写。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>大写字符。</returns>
        [[nodiscard]] static char Upper(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 'a' + 'A') : ch;
        }

        /// <summary>追加双射 26 进制列名。</summary>
        /// <param name="column">列号（1 起）。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendColumnName(UInt32 column, String& output)
        {
            char buffer[16];
            SizeType count = 0;
            UInt32 value = column;
            while (value > 0 && count < 16)
            {
                --value;
                buffer[count++] = static_cast<char>('A' + value % 26u);
                value /= 26u;
            }
            while (count > 0)
            {
                output.PushBack(buffer[--count]);
            }
        }

        /// <summary>追加十进制行号。</summary>
        /// <param name="row">行号。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendRowNumber(UInt32 row, String& output)
        {
            char buffer[16];
            SizeType count = 0;
            UInt32 value = row;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0 && count < 16);
            while (count > 0)
            {
                output.PushBack(buffer[--count]);
            }
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_CELLADDRESSFAST_H
