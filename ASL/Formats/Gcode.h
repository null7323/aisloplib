// ASL/Formats/Gcode.h
// G-code 行解析（字母 + 数值）
#ifndef ASL_FORMATS_GCODE_H
#define ASL_FORMATS_GCODE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>G-code 字（一个字母加一个可选数值）。</summary>
    struct GcodeWord
    {
        /// <summary>字母（大写）。</summary>
        char Letter = 'G';
        /// <summary>数值。</summary>
        double Value = 0.0;
        /// <summary>是否带数值。</summary>
        bool HasValue = false;
    };

    /// <summary>G-code 解析器。</summary>
    class Gcode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Gcode() = delete;
        /// <summary>解析一行 G-code（忽略 ';' 注释与括号注释，跳过行号 N）。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="words">输出字列表（先清空）。</param>
        /// <returns>解析出的字数。</returns>
        static SizeType ParseLine(StringView line, Collections::List<GcodeWord>& words)
        {
            words.Clear();
            words.Reserve(line.Length());
            SizeType index = 0;
            const SizeType lineLength = line.Length();
            while (index < lineLength)
            {
                const char ch = line.Data()[index];
                if (ch == ';') { break; }
                if (ch == '(')
                {
                    while (index < line.Length() && line.Data()[index] != ')') { ++index; }
                    if (index < line.Length()) { ++index; }
                    continue;
                }
                if (ch == ' ' || ch == '\t' || ch == '\r') { ++index; continue; }
                char letter = ch;
                if (letter >= 'a' && letter <= 'z') { letter = static_cast<char>(letter - 'a' + 'A'); }
                if (letter < 'A' || letter > 'Z') { ++index; continue; }
                ++index;
                double value = 0.0;
                bool hasValue = ReadNumber(line, index, value);
                if (letter == 'N') { continue; }
                GcodeWord word;
                word.Letter = letter;
                word.Value = value;
                word.HasValue = hasValue;
                words.PushBack(word);
            }
            return words.Count();
        }
        /// <summary>取指定字母的第一个字。</summary>
        /// <param name="words">字列表。</param>
        /// <param name="letter">字母（大写）。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Find(const Collections::List<GcodeWord>& words, char letter,
                                       double& value)
        {
            for (SizeType index = 0; index < words.Count(); ++index)
            {
                if (words[index].Letter == letter)
                {
                    value = words[index].Value;
                    return true;
                }
            }
            return false;
        }
        /// <summary>判断是否为快速定位（G0/G00）。</summary>
        /// <param name="words">字列表。</param>
        /// <returns>是 G0 返回 true。</returns>
        [[nodiscard]] static bool IsRapidMove(const Collections::List<GcodeWord>& words)
        {
            double value = 0.0;
            return Find(words, 'G', value) && value == 0.0;
        }
    private:
        /// <summary>读取可选的带符号小数。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="index">游标（就地推进）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>读到了数值返回 true。</returns>
        static bool ReadNumber(StringView line, SizeType& index, double& value) noexcept
        {
            SizeType cursor = index;
            bool negative = false;
            if (cursor < line.Length() && (line.Data()[cursor] == '-' || line.Data()[cursor] == '+'))
            {
                negative = line.Data()[cursor] == '-';
                ++cursor;
            }
            double integer = 0.0;
            SizeType digits = 0;
            while (cursor < line.Length() && line.Data()[cursor] >= '0' && line.Data()[cursor] <= '9')
            {
                integer = integer * 10.0 + static_cast<double>(line.Data()[cursor] - '0');
                ++cursor;
                ++digits;
            }
            double fraction = 0.0;
            double scale = 1.0;
            if (cursor < line.Length() && line.Data()[cursor] == '.')
            {
                ++cursor;
                while (cursor < line.Length() && line.Data()[cursor] >= '0'
                       && line.Data()[cursor] <= '9')
                {
                    fraction = fraction * 10.0 + static_cast<double>(line.Data()[cursor] - '0');
                    scale *= 10.0;
                    ++cursor;
                    ++digits;
                }
            }
            if (digits == 0) { return false; }
            value = integer + fraction / scale;
            if (negative) { value = -value; }
            index = cursor;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_GCODE_H
