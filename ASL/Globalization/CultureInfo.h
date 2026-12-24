#pragma once

// ============================================================================
//  ASL/Globalization/CultureInfo.h
//  区域性信息与格式化（对应 System.Globalization 的常用类型）
//
//  提供
//  --------------------------------------------------------------------------
//    CultureInfo        —— 名称、数字格式、日期格式、文本规则、比较规则
//    NumberFormatInfo   —— 小数点 / 分组分隔符 / 正负号 / 小数位数 / 货币符号
//    DateTimeFormatInfo —— 短日期 / 长日期 / 时间分隔符 / 月名 / 日名 / AM-PM
//    TextInfo           —— ToUpper / ToLower / ToTitleCase
//    CompareInfo        —— Compare / IndexOf，支持 IgnoreCase 与 NumericOrdering
//    CompareOptions     —— 与 .NET 同名的标志位（含 .NET 10 的 NumericOrdering）
//
//  实现范围（明确说明）
//  --------------------------------------------------------------------------
//  * 内置少量区域性：不变文化、en-US、zh-CN、de-DE、fr-FR、ja-JP；
//    未收录的名称会得到"名称保留、格式回退到不变文化"的对象，而不是抛异常；
//  * 大小写转换只覆盖 ASCII / Latin-1 与常见 CJK（CJK 无大小写，直接原样）；
//    完整 Unicode 大小写需要 ICU，超出本库范围；
//  * 排序是"码点顺序 + 数字感知"的近似实现，不实现完整的 Unicode 排序规则。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Time/DateTime.h"

#include <cmath>
#include <cstdio>

namespace ASL::Globalization
{
    // ========================================================================
    //  CompareOptions
    // ========================================================================
    /// <summary>类型 <c>CompareOptions</c>：职责与用法见下列公开成员。</summary>
    enum class CompareOptions : Int32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>IgnoreCase</c>。</summary>
        IgnoreCase = 1,
        /// <summary>枚举值 <c>IgnoreNonSpace</c>。</summary>
        IgnoreNonSpace = 2,
        /// <summary>枚举值 <c>IgnoreSymbols</c>。</summary>
        IgnoreSymbols = 4,
        /// <summary>枚举值 <c>IgnoreKanaType</c>。</summary>
        IgnoreKanaType = 8,
        /// <summary>枚举值 <c>IgnoreWidth</c>。</summary>
        IgnoreWidth = 16,
        /// <summary>枚举值 <c>Ordinal</c>。</summary>
        Ordinal = 0x40000000,
        /// <summary>枚举值 <c>OrdinalIgnoreCase</c>。</summary>
        OrdinalIgnoreCase = 0x10000000 | 1,
        /// <summary>枚举值 <c>StringSort</c>。</summary>
        StringSort = 0x20000000,
        /// <summary>.NET 10 新增：数字按数值大小比较（"file10" &gt; "file2"）</summary>
        NumericOrdering = 0x00000020
    };

    // ---- CompareOptionsExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>CompareOptionsExtensions</c>：职责与用法见下列公开成员。</summary>
    class CompareOptionsExtensions
    {
    public:
    /// <summary>判断当前对象是否具有 <c>HasFlag</c> 描述的特征或成员。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="flag">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] static inline bool HasFlag(CompareOptions value, CompareOptions flag) noexcept
    {
        return (static_cast<Int32>(value) & static_cast<Int32>(flag)) != 0;
    }
    };

    // ========================================================================
    //  NumberFormatInfo
    // ========================================================================
    /// <summary>类型 <c>NumberFormatInfo</c>：职责与用法见下列公开成员。</summary>
    class NumberFormatInfo
    {
    public:
        /// <summary>保存 <c>DecimalSeparator</c> 的状态；类型与取值范围见声明。</summary>
        String DecimalSeparator;
        /// <summary>保存 <c>GroupSeparator</c> 的状态；类型与取值范围见声明。</summary>
        String GroupSeparator;
        /// <summary>保存 <c>NegativeSign</c> 的状态；类型与取值范围见声明。</summary>
        String NegativeSign;
        /// <summary>保存 <c>PositiveSign</c> 的状态；类型与取值范围见声明。</summary>
        String PositiveSign;
        /// <summary>保存 <c>CurrencySymbol</c> 的状态；类型与取值范围见声明。</summary>
        String CurrencySymbol;
        /// <summary>保存 <c>NaN</c> 的状态；类型与取值范围见声明。</summary>
        String NaN;
        /// <summary>保存 <c>PositiveInfinity</c> 的状态；类型与取值范围见声明。</summary>
        String PositiveInfinity;
        /// <summary>保存 <c>NegativeInfinity</c> 的状态；类型与取值范围见声明。</summary>
        String NegativeInfinity;
        /// <summary>保存 <c>NumberDecimalDigits</c> 的状态；类型与取值范围见声明。</summary>
        Int32 NumberDecimalDigits;
        /// <summary>保存 <c>CurrencyDecimalDigits</c> 的状态；类型与取值范围见声明。</summary>
        Int32 CurrencyDecimalDigits;
        /// <summary>保存 <c>UseGroupSeparator</c> 的状态；类型与取值范围见声明。</summary>
        bool UseGroupSeparator;

        /// <summary>提供 <c>NumberFormatInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NumberFormatInfo()
            : DecimalSeparator(".")
            , GroupSeparator(",")
            , NegativeSign("-")
            , PositiveSign("")
            , CurrencySymbol("\u00A4")
            , NaN("NaN")
            , PositiveInfinity("Infinity")
            , NegativeInfinity("-Infinity")
            , NumberDecimalDigits(2)
            , CurrencyDecimalDigits(2)
            , UseGroupSeparator(true)
        {}

        /// <summary>千分位分组：从右往左每 3 位插入 GroupSeparator</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String FormatInt64(Int64 value) const
        {
            StringBuilder digits;
            bool negative = value < 0;
            UInt64 magnitude = negative ? (0ULL - static_cast<UInt64>(value))
                                        : static_cast<UInt64>(value);

            char buffer[24];
            SizeType position = sizeof(buffer);
            if (magnitude == 0)
            {
                buffer[--position] = '0';
            }
            while (magnitude != 0)
            {
                buffer[--position] = static_cast<char>('0' + (magnitude % 10));
                magnitude /= 10;
            }
            SizeType digitCount = sizeof(buffer) - position;
            for (SizeType i = 0; i < digitCount; ++i)
            {
                if (UseGroupSeparator && i > 0 && ((digitCount - i) % 3) == 0)
                {
                    digits.Append(GroupSeparator.CStr(), GroupSeparator.Length());
                }
                digits.Append(buffer[position + i]);
            }

            StringBuilder builder;
            if (negative)
            {
                builder.Append(NegativeSign.CStr(), NegativeSign.Length());
            }
            builder.Append(digits.ToString());
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>FormatDouble</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="decimalDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String FormatDouble(double value, Int32 decimalDigits = -1) const
        {
            if (std::isnan(value))
            {
                return NaN;
            }
            if (std::isinf(value))
            {
                return value > 0 ? PositiveInfinity : NegativeInfinity;
            }

            Int32 digits = decimalDigits < 0 ? NumberDecimalDigits : decimalDigits;
            bool negative = value < 0.0;
            double magnitude = negative ? -value : value;

            // 先取整数部分与四舍五入后的小数部分（避免 -0.005 之类的边界误差）
            double scale = std::pow(10.0, digits);
            double rounded = std::floor(magnitude * scale + 0.5) / scale;
            UInt64 integerPart = static_cast<UInt64>(rounded);
            double fraction = rounded - static_cast<double>(integerPart);
            UInt64 fractionPart = static_cast<UInt64>(fraction * scale + 0.5);
            if (fractionPart >= static_cast<UInt64>(scale))
            {
                ++integerPart;
                fractionPart = 0;
            }

            StringBuilder builder;
            if (negative && (integerPart != 0 || fractionPart != 0))
            {
                builder.Append(NegativeSign.CStr(), NegativeSign.Length());
            }
            builder.Append(FormatInt64(static_cast<Int64>(integerPart)).CStr());
            if (digits > 0)
            {
                builder.Append(DecimalSeparator.CStr(), DecimalSeparator.Length());
                char temporary[24];
                std::snprintf(temporary, sizeof(temporary), "%0*llu", digits,
                              static_cast<unsigned long long>(fractionPart));
                builder.Append(temporary);
            }
            return builder.ToStringMove();
        }

        /// <summary>解析（接受分组分隔符与正负号）；失败返回 false</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] bool TryParse(const String& text, double& value) const
        {
            StringBuilder cleaned;
            SizeType index = 0;
            bool negative = false;
            if (index < text.Length() && text[index] == '-')
            {
                negative = true;
                ++index;
            }
            else if (index < text.Length() && text[index] == '+')
            {
                ++index;
            }

            bool seenSeparator = false;
            for (; index < text.Length(); ++index)
            {
                char character = text[index];
                if (character >= '0' && character <= '9')
                {
                    cleaned.Append(character);
                    continue;
                }
                if (!seenSeparator && character == DecimalSeparator[0])
                {
                    cleaned.Append('.');
                    seenSeparator = true;
                    continue;
                }
                if (character == GroupSeparator[0])
                {
                    continue;
                }
                if (character == ' ')
                {
                    continue;
                }
                return false;
            }

            if (cleaned.Length() == 0)
            {
                return false;
            }
            double parsed = 0.0;
            // 手工累积，避免依赖当前 C locale 的 strtod 小数点
            double fractionScale = 1.0;
            bool fractional = false;
            for (SizeType i = 0; i < cleaned.Length(); ++i)
            {
                char character = cleaned[i];
                if (character == '.')
                {
                    fractional = true;
                    continue;
                }
                double digit = static_cast<double>(character - '0');
                if (fractional)
                {
                    fractionScale *= 0.1;
                    parsed += digit * fractionScale;
                }
                else
                {
                    parsed = parsed * 10.0 + digit;
                }
            }
            value = negative ? -parsed : parsed;
            return true;
        }
    };

    // ========================================================================
    //  DateTimeFormatInfo
    // ========================================================================
    /// <summary>类型 <c>DateTimeFormatInfo</c>：职责与用法见下列公开成员。</summary>
    class DateTimeFormatInfo
    {
    public:
        /// <summary>保存 <c>ShortDatePattern</c> 的状态；类型与取值范围见声明。</summary>
        String ShortDatePattern;
        /// <summary>保存 <c>LongDatePattern</c> 的状态；类型与取值范围见声明。</summary>
        String LongDatePattern;
        /// <summary>保存 <c>ShortTimePattern</c> 的状态；类型与取值范围见声明。</summary>
        String ShortTimePattern;
        /// <summary>保存 <c>LongTimePattern</c> 的状态；类型与取值范围见声明。</summary>
        String LongTimePattern;
        /// <summary>保存 <c>DateSeparator</c> 的状态；类型与取值范围见声明。</summary>
        String DateSeparator;
        /// <summary>保存 <c>TimeSeparator</c> 的状态；类型与取值范围见声明。</summary>
        String TimeSeparator;
        /// <summary>保存 <c>AMDesignator</c> 的状态；类型与取值范围见声明。</summary>
        String AMDesignator;
        /// <summary>保存 <c>PMDesignator</c> 的状态；类型与取值范围见声明。</summary>
        String PMDesignator;
        /// <summary>保存 <c>MonthNames</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> MonthNames;
        /// <summary>保存 <c>AbbreviatedMonthNames</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> AbbreviatedMonthNames;
        /// <summary>保存 <c>DayNames</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> DayNames;
        /// <summary>保存 <c>AbbreviatedDayNames</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> AbbreviatedDayNames;

        /// <summary>提供 <c>DateTimeFormatInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DateTimeFormatInfo()
        {
            ShortDatePattern = "MM/dd/yyyy";
            LongDatePattern = "dddd, MMMM d, yyyy";
            ShortTimePattern = "h:mm tt";
            LongTimePattern = "h:mm:ss tt";
            DateSeparator = "/";
            TimeSeparator = ":";
            AMDesignator = "AM";
            PMDesignator = "PM";

            MonthNames = { "January", "February", "March", "April", "May", "June",
                           "July", "August", "September", "October", "November", "December" };
            AbbreviatedMonthNames = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
            DayNames = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
            AbbreviatedDayNames = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
        }

        /// <summary>按自定义模式格式化（支持 y/M/d/H/h/m/s/f/t 与引号字面量）</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Format(const Time::DateTime& time, const String& pattern) const
        {
            StringBuilder builder;
            SizeType index = 0;
            const SizeType patternLength = pattern.Length();
            while (index < patternLength)
            {
                char character = pattern[index];
                if (character == '\\' && index + 1 < pattern.Length())
                {
                    builder.Append(pattern[index + 1]);
                    index += 2;
                    continue;
                }
                if (character == '\'' || character == '"')
                {
                    char quote = character;
                    ++index;
                    while (index < pattern.Length() && pattern[index] != quote)
                    {
                        builder.Append(pattern[index++]);
                    }
                    ++index;
                    continue;
                }

                SizeType run = 1;
                while (index + run < pattern.Length() && pattern[index + run] == character)
                {
                    ++run;
                }

                switch (character)
                {
                case 'y':
                    AppendNumber(builder, time.Year(), run >= 4 ? 4 : (run == 2 ? 2 : 1));
                    break;
                case 'M':
                    if (run >= 4)
                    {
                        AppendName(builder, MonthNames, static_cast<SizeType>(time.Month()) - 1);
                    }
                    else if (run == 3)
                    {
                        AppendName(builder, AbbreviatedMonthNames, static_cast<SizeType>(time.Month()) - 1);
                    }
                    else
                    {
                        AppendNumber(builder, static_cast<Int64>(time.Month()), run == 2 ? 2 : 1);
                    }
                    break;
                case 'd':
                    if (run >= 4)
                    {
                        AppendName(builder, DayNames, static_cast<SizeType>(time.Weekday()));
                    }
                    else if (run == 3)
                    {
                        AppendName(builder, AbbreviatedDayNames, static_cast<SizeType>(time.Weekday()));
                    }
                    else
                    {
                        AppendNumber(builder, static_cast<Int64>(time.Day()), run == 2 ? 2 : 1);
                    }
                    break;
                case 'H':
                    AppendNumber(builder, static_cast<Int64>(time.Hour()), run == 2 ? 2 : 1);
                    break;
                case 'h':
                {
                    Int64 hour = static_cast<Int64>(time.Hour()) % 12;
                    if (hour == 0)
                    {
                        hour = 12;
                    }
                    AppendNumber(builder, hour, run == 2 ? 2 : 1);
                    break;
                }
                case 'm':
                    AppendNumber(builder, static_cast<Int64>(time.Minute()), run == 2 ? 2 : 1);
                    break;
                case 's':
                    AppendNumber(builder, static_cast<Int64>(time.Second()), run == 2 ? 2 : 1);
                    break;
                case 'f':
                {
                    Int64 milliseconds = time.Ticks() % Time::TimeSpan::TicksPerSecond / Time::TimeSpan::TicksPerMillisecond;
                    AppendNumber(builder, milliseconds, static_cast<Int32>(run >= 3 ? 3 : run));
                    break;
                }
                case 't':
                    builder.Append((time.Hour() < 12 ? AMDesignator : PMDesignator).CStr());
                    break;
                case '/':
                    builder.Append(DateSeparator.CStr(), DateSeparator.Length());
                    break;
                case ':':
                    builder.Append(TimeSeparator.CStr(), TimeSeparator.Length());
                    break;
                default:
                    for (SizeType i = 0; i < run; ++i)
                    {
                        builder.Append(character);
                    }
                    break;
                }
                index += run;
            }
            return builder.ToStringMove();
        }

    private:
        static void AppendName(StringBuilder& builder, const Collections::List<String>& names,
                               SizeType index)
        {
            if (index < names.Count())
            {
                builder.Append(names[index].CStr(), names[index].Length());
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendNumber(StringBuilder& builder, Int64 value, Int32 width)
        {
            char buffer[24];
            std::snprintf(buffer, sizeof(buffer), "%0*lld", width, static_cast<long long>(value));
            builder.Append(buffer);
        }
    };

    // ========================================================================
    //  TextInfo
    // ========================================================================
    /// <summary>类型 <c>TextInfo</c>：职责与用法见下列公开成员。</summary>
    class TextInfo
    {
    private:
        /// <summary>提供 <c>ToUpperAscii</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static char ToUpperAscii(char character) noexcept
        {
            return (character >= 'a' && character <= 'z') ? static_cast<char>(character - 'a' + 'A')
                                                          : character;
        }

        /// <summary>提供 <c>ToLowerAscii</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static char ToLowerAscii(char character) noexcept
        {
            return (character >= 'A' && character <= 'Z') ? static_cast<char>(character - 'A' + 'a')
                                                          : character;
        }

    public:
        /// <summary>单字符小写（供比较使用，避免为每个字符构造 String）</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static char ToLowerChar(char character) noexcept
        {
            return ToLowerAscii(character);
        }

        /// <summary>提供 <c>ToUpperChar</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static char ToUpperChar(char character) noexcept
        {
            return ToUpperAscii(character);
        }

        /// <summary>提供 <c>ToUpper</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToUpper(const String& text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                builder.Append(ToUpperAscii(text[i]));
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>ToLower</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToLower(const String& text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                builder.Append(ToLowerAscii(text[i]));
            }
            return builder.ToStringMove();
        }

        /// <summary>每个单词首字母大写、其余小写（以空格/连字符/下划线分词）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToTitleCase(const String& text)
        {
            StringBuilder builder;
            bool startOfWord = true;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char character = text[i];
                bool separator = character == ' ' || character == '\t' || character == '-' ||
                                 character == '_' || character == '/';
                if (separator)
                {
                    startOfWord = true;
                    builder.Append(character);
                    continue;
                }
                builder.Append(startOfWord ? ToUpperAscii(character) : ToLowerAscii(character));
                startOfWord = false;
            }
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  CompareInfo
    // ========================================================================
    /// <summary>类型 <c>CompareInfo</c>：职责与用法见下列公开成员。</summary>
    class CompareInfo
    {
    private:
        /// <summary>跳过符号（IgnoreSymbols）</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static bool IsSymbol(char character) noexcept
        {
            return character == ' ' || character == '\t' || character == '-' || character == '_' ||
                   character == '.' || character == ',' || character == '\'' || character == '"';
        }

        /// <summary>读取一段连续数字的数值，用于 NumericOrdering</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static bool ReadNumber(const String& text, SizeType& index, UInt64& value)
        {
            if (index >= text.Length() || text[index] < '0' || text[index] > '9')
            {
                return false;
            }
            value = 0;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                // 溢出时饱和到最大值，比较仍然可用
                if (value > (0xFFFFFFFFFFFFFFFFull - 9) / 10)
                {
                    value = 0xFFFFFFFFFFFFFFFFull;
                }
                else
                {
                    value = value * 10 + static_cast<UInt64>(text[index] - '0');
                }
                ++index;
            }
            return true;
        }

    public:
        /// <summary>函数 <c>Compare</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Int32 Compare(const String& left, const String& right,
                                           CompareOptions options = CompareOptions::None)
        {
            bool ignoreCase = CompareOptionsExtensions::HasFlag(options, CompareOptions::IgnoreCase);
            bool ignoreSymbols = CompareOptionsExtensions::HasFlag(options, CompareOptions::IgnoreSymbols);
            bool numeric = CompareOptionsExtensions::HasFlag(options, CompareOptions::NumericOrdering);

            SizeType i = 0;
            SizeType j = 0;
            while (i < left.Length() || j < right.Length())
            {
                if (ignoreSymbols)
                {
                    while (i < left.Length() && IsSymbol(left[i]))
                    {
                        ++i;
                    }
                    while (j < right.Length() && IsSymbol(right[j]))
                    {
                        ++j;
                    }
                }
                if (i >= left.Length() || j >= right.Length())
                {
                    break;
                }

                if (numeric && left[i] >= '0' && left[i] <= '9' &&
                    right[j] >= '0' && right[j] <= '9')
                {
                    UInt64 leftNumber = 0;
                    UInt64 rightNumber = 0;
                    SizeType leftIndex = i;
                    SizeType rightIndex = j;
                    ReadNumber(left, leftIndex, leftNumber);
                    ReadNumber(right, rightIndex, rightNumber);
                    if (leftNumber != rightNumber)
                    {
                        return leftNumber < rightNumber ? -1 : 1;
                    }
                    i = leftIndex;
                    j = rightIndex;
                    continue;
                }

                char leftChar = ignoreCase ? TextInfo::ToLowerChar(left[i]) : left[i];
                char rightChar = ignoreCase ? TextInfo::ToLowerChar(right[j]) : right[j];
                if (leftChar != rightChar)
                {
                    return leftChar < rightChar ? -1 : 1;
                }
                ++i;
                ++j;
            }
            if (i >= left.Length() && j >= right.Length())
            {
                return 0;
            }
            return i >= left.Length() ? -1 : 1;
        }

        /// <summary>函数 <c>StartsWith</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool StartsWith(const String& source, const String& value,
                                             CompareOptions options = CompareOptions::None)
        {
            if (value.Length() > source.Length())
            {
                return false;
            }
            return Compare(source.SubString(0, value.Length()), value, options) == 0;
        }

        /// <summary>函数 <c>EndsWith</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool EndsWith(const String& source, const String& value,
                                           CompareOptions options = CompareOptions::None)
        {
            if (value.Length() > source.Length())
            {
                return false;
            }
            return Compare(source.SubString(source.Length() - value.Length()), value, options) == 0;
        }

        /// <summary>简单子串查找（不区分大小写时按小写比较）</summary>
        [[nodiscard]] static SizeType IndexOf(const String& source, const String& value,
                                          CompareOptions options = CompareOptions::None)
        {
            if (value.IsEmpty())
            {
                return 0;
            }
            if (value.Length() > source.Length())
            {
                return InvalidIndex;
            }
            for (SizeType i = 0; i + value.Length() <= source.Length(); ++i)
            {
                if (Compare(source.SubString(i, value.Length()), value, options) == 0)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }
    };

    // ========================================================================
    //  CultureInfo
    // ========================================================================
    /// <summary>类型 <c>CultureInfo</c>：职责与用法见下列公开成员。</summary>
    class CultureInfo
    {
    private:
        /// <summary>保存 <c>cultureName</c> 的状态；类型与取值范围见声明。</summary>
        String cultureName;
        /// <summary>保存 <c>englishName</c> 的状态；类型与取值范围见声明。</summary>
        String englishName;
        /// <summary>保存 <c>numberFormat</c> 的状态；类型与取值范围见声明。</summary>
        NumberFormatInfo numberFormat;
        /// <summary>保存 <c>dateTimeFormat</c> 的状态；类型与取值范围见声明。</summary>
        DateTimeFormatInfo dateTimeFormat;

    public:
        /// <summary>提供 <c>CultureInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CultureInfo()
            : cultureName("")
            , englishName("Invariant Language (Invariant Country)")
        {}

        /// <summary>按名称取文化；未知名称保留名字并回退到不变格式</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static CultureInfo GetCultureInfo(const String& name)
        {
            CultureInfo culture;
            culture.cultureName = name;

            if (name == String("en-US") || name == String("en"))
            {
                culture.englishName = "English (United States)";
                culture.numberFormat.DecimalSeparator = ".";
                culture.numberFormat.GroupSeparator = ",";
                culture.dateTimeFormat.ShortDatePattern = "MM/dd/yyyy";
                culture.dateTimeFormat.LongDatePattern = "dddd, MMMM d, yyyy";
                culture.dateTimeFormat.ShortTimePattern = "h:mm tt";
            }
            else if (name == String("zh-CN") || name == String("zh"))
            {
                culture.englishName = "Chinese (Simplified, China)";
                culture.numberFormat.DecimalSeparator = ".";
                culture.numberFormat.GroupSeparator = ",";
                culture.dateTimeFormat.ShortDatePattern = "yyyy/M/d";
                culture.dateTimeFormat.LongDatePattern = "yyyy年M月d日";
                culture.dateTimeFormat.ShortTimePattern = "H:mm";
                culture.dateTimeFormat.DateSeparator = "/";
            }
            else if (name == String("de-DE") || name == String("de"))
            {
                culture.englishName = "German (Germany)";
                culture.numberFormat.DecimalSeparator = ",";
                culture.numberFormat.GroupSeparator = ".";
                culture.dateTimeFormat.ShortDatePattern = "dd.MM.yyyy";
                culture.dateTimeFormat.LongDatePattern = "dddd, d. MMMM yyyy";
                culture.dateTimeFormat.ShortTimePattern = "HH:mm";
                culture.dateTimeFormat.DateSeparator = ".";
            }
            else if (name == String("fr-FR") || name == String("fr"))
            {
                culture.englishName = "French (France)";
                culture.numberFormat.DecimalSeparator = ",";
                culture.numberFormat.GroupSeparator = " ";
                culture.dateTimeFormat.ShortDatePattern = "dd/MM/yyyy";
                culture.dateTimeFormat.LongDatePattern = "dddd d MMMM yyyy";
                culture.dateTimeFormat.ShortTimePattern = "HH:mm";
            }
            else if (name == String("ja-JP") || name == String("ja"))
            {
                culture.englishName = "Japanese (Japan)";
                culture.numberFormat.DecimalSeparator = ".";
                culture.numberFormat.GroupSeparator = ",";
                culture.dateTimeFormat.ShortDatePattern = "yyyy/MM/dd";
                culture.dateTimeFormat.LongDatePattern = "yyyy年M月d日";
                culture.dateTimeFormat.ShortTimePattern = "H:mm";
            }
            else
            {
                culture.englishName = name.IsEmpty() ? "Invariant Language (Invariant Country)" : name;
            }
            return culture;
        }

        /// <summary>提供 <c>InvariantCulture</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static CultureInfo InvariantCulture()
        {
            return GetCultureInfo(String(""));
        }

        /// <summary>提供 <c>CurrentCulture</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static CultureInfo CurrentCulture()
        {
            return InvariantCulture();
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return cultureName;
        }

        /// <summary>提供 <c>EnglishName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& EnglishName() const noexcept
        {
            return englishName;
        }

        /// <summary>提供 <c>NumberFormat</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] NumberFormatInfo& NumberFormat() noexcept
        {
            return numberFormat;
        }

        /// <summary>提供 <c>NumberFormat</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const NumberFormatInfo& NumberFormat() const noexcept
        {
            return numberFormat;
        }

        /// <summary>提供 <c>DateTimeFormat</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTimeFormatInfo& DateTimeFormat() noexcept
        {
            return dateTimeFormat;
        }

        /// <summary>提供 <c>DateTimeFormat</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const DateTimeFormatInfo& DateTimeFormat() const noexcept
        {
            return dateTimeFormat;
        }

        // --------------------------------------------------------------------
        // 便捷格式化
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString(Int64 value) const
        {
            return numberFormat.FormatInt64(value);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="decimalDigits">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString(double value, Int32 decimalDigits = -1) const
        {
            return numberFormat.FormatDouble(value, decimalDigits);
        }

        /// <summary>短日期（按文化的 ShortDatePattern）</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String FormatShortDate(const Time::DateTime& time) const
        {
            return dateTimeFormat.Format(time, dateTimeFormat.ShortDatePattern);
        }

        /// <summary>长日期</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String FormatLongDate(const Time::DateTime& time) const
        {
            return dateTimeFormat.Format(time, dateTimeFormat.LongDatePattern);
        }

        /// <summary>ISO 8601（与区域性无关）</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String FormatIso8601(const Time::DateTime& time)
        {
            char buffer[40];
            std::snprintf(buffer, sizeof(buffer), "%04lld-%02u-%02uT%02u:%02u:%02u",
                          static_cast<long long>(time.Year()), time.Month(), time.Day(),
                          time.Hour(), time.Minute(), time.Second());
            return String(buffer);
        }
    };
}  // namespace ASL::Globalization
