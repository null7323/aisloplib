// ASL/Formats/SvgPathData.h
// SVG path 的 d 属性解析
#ifndef ASL_FORMATS_SVGPATHDATA_H
#define ASL_FORMATS_SVGPATHDATA_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>path 中的一条命令。</summary>
    struct SvgPathCommand
    {
        /// <summary>命令字母（大写或小写，保持原样）。</summary>
        char Letter = 'M';
        /// <summary>参数个数。</summary>
        SizeType Count = 0;
        /// <summary>参数值（最多 7 个）。</summary>
        double Params[7] = {};
    };

    /// <summary>SVG path d 属性解析器。</summary>
    class SvgPathData final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SvgPathData() = delete;
        /// <summary>解析 d 属性。</summary>
        /// <param name="text">属性文本。</param>
        /// <param name="commands">输出命令列表（先清空）。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Collections::List<SvgPathCommand>& commands,
                          String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            commands.Clear();
            commands.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (IsSpace(ch) || ch == ',') { ++index; continue; }
                const char upper = Upper(ch);
                if (!IsCommand(upper))
                {
                    if (error != nullptr) { *error = String("未知命令字母"); }
                    commands.Clear();
                    return false;
                }
                SvgPathCommand command;
                command.Letter = ch;
                ++index;
                const SizeType needed = ParametersFor(upper);
                for (SizeType p = 0; p < needed; ++p)
                {
                    double value = 0.0;
                    if (!ReadNumber(text, index, value))
                    {
                        if (error != nullptr) { *error = String("参数数量不足或格式非法"); }
                        commands.Clear();
                        return false;
                    }
                    command.Params[p] = value;
                    command.Count = p + 1;
                }
                commands.PushBack(command);
            }
            return true;
        }
        /// <summary>统计命令总数（不解析参数）。</summary>
        /// <param name="text">属性文本。</param>
        /// <returns>命令字母个数。</returns>
        [[nodiscard]] static SizeType CommandCount(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (IsCommand(Upper(text.Data()[index]))) { ++total; }
            }
            return total;
        }
        /// <summary>取命令所需的参数个数。</summary>
        /// <param name="upper">大写命令字母。</param>
        /// <returns>参数个数。</returns>
        [[nodiscard]] static SizeType ParametersFor(char upper) noexcept
        {
            switch (upper)
            {
            case 'M': case 'L': case 'T': return 2;
            case 'H': case 'V': return 1;
            case 'C': return 6;
            case 'S': case 'Q': return 4;
            case 'A': return 7;
            case 'Z': return 0;
            default: return 0;
            }
        }
    private:
        /// <summary>是否空白。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
        }
        /// <summary>转大写。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>大写字符。</returns>
        [[nodiscard]] static char Upper(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 'a' + 'A') : ch;
        }
        /// <summary>是否命令字母。</summary>
        /// <param name="upper">大写字符。</param>
        /// <returns>是命令返回 true。</returns>
        [[nodiscard]] static bool IsCommand(char upper) noexcept
        {
            switch (upper)
            {
            case 'M': case 'L': case 'H': case 'V': case 'C': case 'S':
            case 'Q': case 'T': case 'A': case 'Z':
                return true;
            default:
                return false;
            }
        }
        /// <summary>读取一个数值（支持符号、小数与指数）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="index">游标（就地推进）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadNumber(StringView text, SizeType& index, double& value)
        {
            while (index < text.Length() && (IsSpace(text.Data()[index])
                                             || text.Data()[index] == ','))
            {
                ++index;
            }
            const SizeType begin = index;
            bool negative = false;
            if (index < text.Length() && (text.Data()[index] == '+' || text.Data()[index] == '-'))
            {
                negative = text.Data()[index] == '-';
                ++index;
            }
            double integer = 0.0;
            SizeType digits = 0;
            while (index < text.Length() && text.Data()[index] >= '0' && text.Data()[index] <= '9')
            {
                integer = integer * 10.0 + static_cast<double>(text.Data()[index] - '0');
                ++index;
                ++digits;
            }
            double fraction = 0.0;
            double scale = 1.0;
            if (index < text.Length() && text.Data()[index] == '.')
            {
                ++index;
                while (index < text.Length() && text.Data()[index] >= '0' && text.Data()[index] <= '9')
                {
                    fraction = fraction * 10.0 + static_cast<double>(text.Data()[index] - '0');
                    scale *= 10.0;
                    ++index;
                    ++digits;
                }
            }
            if (digits == 0) { index = begin; return false; }
            value = integer + fraction / scale;
            if (negative) { value = -value; }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_SVGPATHDATA_H
