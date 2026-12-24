#pragma once

/// <summary>
/// ASL/Globalization/AddressFormat.h
/// 地址格式化与粗粒度校验，风格对齐 System.Globalization 中的区域性服务。
/// </summary>
/// <remarks>
/// 设计要点
///   1. 仅依赖 Core/Types.h 与 String.h，保持头文件自包含；
///   2. 内置 CN / US / JP 三条专用规则，其余已识别国家或未知代码走通用顺序；
///   3. 国家代码规范化接受 ISO 两位代码、三位代码、英文别名与常见中文别名，大小写不敏感；
///   4. 校验是粗粒度的：只检查必填字段（Name / City）与国家相关的邮编形态，
///      不尝试覆盖各国 Postal Code 的全部例外情况。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

#include <initializer_list>

namespace ASL::Globalization
{
    /// <summary>一条邮寄地址的各组成部分。</summary>
    struct AddressParts final
    {
        /// <summary>收件人姓名。</summary>
        String Name;
        /// <summary>地址第一行（街道、区、门牌等）。</summary>
        String Line1;
        /// <summary>地址第二行（补充信息）。</summary>
        String Line2;
        /// <summary>城市 / 区县。</summary>
        String City;
        /// <summary>省 / 州 / 都道府县。</summary>
        String Region;
        /// <summary>邮政编码。</summary>
        String PostalCode;
        /// <summary>国家 / 地区名称或代码。</summary>
        String Country;
    };

    /// <summary>按国家或地区规则把 <see cref="AddressParts"/> 拼成多行地址，并做粗粒度校验。</summary>
    class AddressFormat final
    {
    private:
        /// <summary>把 ASCII 字母转成大写；其余字节（含多字节字符）原样保留。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>大写化后的文本。</returns>
        [[nodiscard]] static String ToUpperAscii(StringView text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char character = text[i];
                builder.Append(character >= 'a' && character <= 'z'
                                   ? static_cast<char>(character - ('a' - 'A'))
                                   : character);
            }
            return builder.ToStringMove();
        }

        /// <summary>判断视图是否全部由 ASCII 数字组成；空串视为 false。</summary>
        /// <param name="text">待检查文本。</param>
        /// <returns>全部为数字时返回 true。</returns>
        [[nodiscard]] static bool IsAllDigits(StringView text) noexcept
        {
            if (text.IsEmpty())
            {
                return false;
            }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>判断代码是否位于内置的 ISO 3166 两位代码清单中。</summary>
        /// <param name="code">已大写化的代码。</param>
        /// <returns>属于清单时返回 true。</returns>
        [[nodiscard]] static bool IsKnownCode(StringView code) noexcept
        {
            static const char* const codes[] = {
                "CN", "US", "JP", "GB", "DE", "FR", "IT", "ES", "RU", "BR",
                "CA", "AU", "CH", "NL", "IN", "KR", "SG", "HK", "MO", "TW"
            };
            for (const char* candidate : codes)
            {
                if (code.Equals(candidate))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>用单个分隔符连接若干非空字段，空字段被跳过。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="separator">分隔符。</param>
        /// <param name="fields">字段指针列表。</param>
        /// <returns>无返回值。</returns>
        static void AppendJoined(StringBuilder& builder, char separator,
                                 std::initializer_list<const String*> fields)
        {
            bool first = true;
            for (const String* field : fields)
            {
                if (field == nullptr || field->IsEmpty())
                {
                    continue;
                }
                if (!first)
                {
                    builder.Append(separator);
                }
                builder.Append(*field);
                first = false;
            }
        }

        /// <summary>非空字段独占一行地追加到构建器；空字段不产生空行。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="value">字段值。</param>
        /// <returns>无返回值。</returns>
        static void AppendLineIfNotEmpty(StringBuilder& builder, const String& value)
        {
            if (value.IsEmpty())
            {
                return;
            }
            builder.Append(value);
            builder.AppendLine();
        }

        /// <summary>取用于输出的国家文本：字段为空时回退到规范化代码。</summary>
        /// <param name="parts">地址各部分。</param>
        /// <param name="code">规范化代码，可能为空。</param>
        /// <returns>国家文本。</returns>
        [[nodiscard]] static String CountryText(const AddressParts& parts, const String& code)
        {
            return parts.Country.IsEmpty() ? code : parts.Country;
        }

    public:
        /// <summary>把国家代码 / 别名规范化为支持的 ISO 两位代码；不支持时返回空串。</summary>
        /// <remarks>大小写不敏感；接受三位代码、英文别名与常见中文别名（中国 / 美国 / 日本 / 英国）。</remarks>
        /// <param name="code">国家代码或别名。</param>
        /// <returns>"CN" / "US" / "JP" 等已支持代码，否则空串。</returns>
        [[nodiscard]] static String NormalizeCountry(StringView code)
        {
            if (code.IsEmpty())
            {
                return String();
            }

            const String upper = ToUpperAscii(code);
            const StringView key(upper.CStr(), upper.Length());

            if (key.Equals("CN") || key.Equals("CHN") || key.Equals("CHINA") || key.Equals("中国"))
            {
                return String("CN");
            }
            if (key.Equals("US") || key.Equals("USA") || key.Equals("UNITED STATES") ||
                key.Equals("UNITED STATES OF AMERICA") || key.Equals("美国"))
            {
                return String("US");
            }
            if (key.Equals("JP") || key.Equals("JPN") || key.Equals("JAPAN") || key.Equals("日本"))
            {
                return String("JP");
            }
            if (key.Equals("GB") || key.Equals("GBR") || key.Equals("UK") ||
                key.Equals("UNITED KINGDOM") || key.Equals("英国"))
            {
                return String("GB");
            }

            if (IsKnownCode(key))
            {
                return String(key.Data(), key.Length());
            }
            return String();
        }

        /// <summary>按国家规则把地址各部分拼成多行字符串。</summary>
        /// <remarks>
        /// CN：姓名行 + "国家 省 市 区 邮编" 单行；
        /// US：Name / Line1 / City, Region ZIP / Country；
        /// JP：姓名行 + "〒邮编" 行 + 地区行 + Country 行；
        /// 其它（含空 country 与未知代码）：Name / Line1 / Line2 / City Region Postal / Country。
        /// 空字段不会留下空行，末尾可能带换行符。
        /// </remarks>
        /// <param name="parts">地址各部分。</param>
        /// <param name="country">国家代码或别名；为空时使用通用顺序。</param>
        /// <returns>格式化后的多行地址。</returns>
        [[nodiscard]] static String Format(const AddressParts& parts, StringView country = StringView())
        {
            const String code = NormalizeCountry(country);
            StringBuilder builder;

            if (code == "CN")
            {
                AppendLineIfNotEmpty(builder, parts.Name);
                AppendJoined(builder, ' ', { &parts.Country, &parts.Region, &parts.City,
                                             &parts.Line1, &parts.Line2, &parts.PostalCode });
                builder.AppendLine();
                return builder.ToStringMove();
            }

            if (code == "US")
            {
                AppendLineIfNotEmpty(builder, parts.Name);
                if (!parts.Line1.IsEmpty())
                {
                    builder.Append(parts.Line1);
                    if (!parts.Line2.IsEmpty())
                    {
                        builder.Append(' ');
                        builder.Append(parts.Line2);
                    }
                    builder.AppendLine();
                }
                else
                {
                    AppendLineIfNotEmpty(builder, parts.Line2);
                }
                if (!parts.City.IsEmpty())
                {
                    builder.Append(parts.City);
                    if (!parts.Region.IsEmpty())
                    {
                        builder.Append(", ");
                        builder.Append(parts.Region);
                    }
                    if (!parts.PostalCode.IsEmpty())
                    {
                        builder.Append(' ');
                        builder.Append(parts.PostalCode);
                    }
                    builder.AppendLine();
                }
                AppendLineIfNotEmpty(builder, CountryText(parts, code));
                return builder.ToStringMove();
            }

            if (code == "JP")
            {
                AppendLineIfNotEmpty(builder, parts.Name);
                if (!parts.PostalCode.IsEmpty())
                {
                    builder.Append("\xE3\x80\x92");  // 〒 (U+3012)，UTF-8 转义以避开源文件编码差异
                    builder.Append(parts.PostalCode);
                    builder.AppendLine();
                }
                AppendJoined(builder, ' ', { &parts.Region, &parts.City, &parts.Line1, &parts.Line2 });
                if (!parts.Region.IsEmpty() || !parts.City.IsEmpty() ||
                    !parts.Line1.IsEmpty() || !parts.Line2.IsEmpty())
                {
                    builder.AppendLine();
                }
                AppendLineIfNotEmpty(builder, CountryText(parts, code));
                return builder.ToStringMove();
            }

            AppendLineIfNotEmpty(builder, parts.Name);
            AppendLineIfNotEmpty(builder, parts.Line1);
            AppendLineIfNotEmpty(builder, parts.Line2);
            if (!parts.City.IsEmpty() || !parts.Region.IsEmpty() || !parts.PostalCode.IsEmpty())
            {
                AppendJoined(builder, ' ', { &parts.City, &parts.Region, &parts.PostalCode });
                builder.AppendLine();
            }
            AppendLineIfNotEmpty(builder, CountryText(parts, code));
            return builder.ToStringMove();
        }

        /// <summary>校验必填字段与国家相关的邮编形态。</summary>
        /// <remarks>
        /// Name 与 City 不可为空；CN 邮编为 6 位数字，US 为 5 位或 ZIP+4，
        /// JP 为 7 位且形如 3-4；其它国家不校验邮编。成功时清空 error。
        /// </remarks>
        /// <param name="parts">地址各部分。</param>
        /// <param name="error">失败时写入可读错误信息。</param>
        /// <returns>全部通过时返回 true。</returns>
        [[nodiscard]] static bool Validate(const AddressParts& parts, String& error)
        {
            error = String();

            if (parts.Name.IsEmpty())
            {
                error = String("Name is required.");
                return false;
            }
            if (parts.City.IsEmpty())
            {
                error = String("City is required.");
                return false;
            }

            const String code = NormalizeCountry(parts.Country);
            const StringView postal(parts.PostalCode.CStr(), parts.PostalCode.Length());

            if (code == "CN")
            {
                if (postal.Length() != 6 || !IsAllDigits(postal))
                {
                    error = String("CN postal code must be 6 digits.");
                    return false;
                }
            }
            else if (code == "US")
            {
                const bool five = postal.Length() == 5 && IsAllDigits(postal);
                const bool zipPlus4 = postal.Length() == 10 && postal[5] == '-' &&
                                      IsAllDigits(postal.SubView(0, 5)) &&
                                      IsAllDigits(postal.SubView(6, 4));
                if (!five && !zipPlus4)
                {
                    error = String("US postal code must be 5 digits or ZIP+4.");
                    return false;
                }
            }
            else if (code == "JP")
            {
                const bool valid = postal.Length() == 8 && postal[3] == '-' &&
                                   IsAllDigits(postal.SubView(0, 3)) &&
                                   IsAllDigits(postal.SubView(4, 4));
                if (!valid)
                {
                    error = String("JP postal code must be 7 digits in 3-4 format.");
                    return false;
                }
            }

            return true;
        }
    };
}  // namespace ASL::Globalization
