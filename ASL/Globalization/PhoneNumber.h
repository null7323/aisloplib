#pragma once

/// <summary>
/// PhoneNumber —— E.164 国际电话号码的解析、校验与规范化（ITU-T E.164 / E.123）。
/// </summary>
/// <remarks>
/// 本模块的职责边界（为什么只做这些，避免被误用成 libphonenumber）：
///   1. 只处理「国际格式」：文本必须以 '+' 开头，后跟国家码 + 国内号码。
///      不带 '+' 的国内格式（例如 "(202) 555-0123"）不是 E.164 国际格式，一律拒绝。
///   2. 只做语法层 + 长度层的校验：字符集合法性、国家码是否在已知表内、
///      国内号码长度是否落在该国家码规定的区间内。
///   3. 明确「不」做以下事情：
///      - 不解析各国国内特殊格式（如国内长途前缀、区号写法、分组习惯）；
///      - 不做运营商 / 地区 / 号段的细分（那是编号规划数据库的工作）；
///      - 不做号码可携性（number portability）查询；
///      - 不校验号码是否真实分配 / 可接通（valid number allocation）。
///      这些都需要外部实时数据，与本模块「纯字符串、无副作用、可 constexpr 思维」的定位冲突。
///   4. 国家码表是有意保守的白名单：表里没有的国家码一律拒绝。
///      理由是与其「猜测一个可能错误的长度规则并接受非法号码」，不如明确拒绝，
///      让调用方扩展表时显式承担数据正确性的责任。
///   5. 依据：ITU-T E.164（国际公众电信编号计划，总长不超过 15 位数字，
///      国家码 1..3 位）；ITU-T E.123（号码的书写 / 打印表示法）。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Globalization
{
    /// <summary>内部实现细节：国家码规则表与匹配辅助，不属于公开 API。</summary>
    /// <remarks>
    /// 放在 Implementation 命名空间而不是类私有区，是为了让表数据在所有内联成员函数间
    /// 只有一份定义（inline constexpr 变量），避免每个翻译单元各持一份导致 ODR 隐患。
    /// </remarks>
    namespace Implementation
    {
        /// <summary>一条国家码规则：国家码字符串 + 国内号码长度的闭区间。</summary>
        struct CountryRule final
        {
            /// <summary>国家码数字串（不含 '+'），长度 1..3。</summary>
            const char* Code;

            /// <summary>国内号码最小长度（含端点）。</summary>
            UInt32 MinLength;

            /// <summary>国内号码最大长度（含端点）。</summary>
            UInt32 MaxLength;
        };

        /// <summary>
        /// 已知国家码表。数据来自 ITU-T E.164 与各国编号规划；
        /// 「国内号码长度」一列即题设给定的区间，未列出的国家码按保守策略拒绝。
        /// </summary>
        inline constexpr CountryRule CountryRules[] = {
            { "1",   10, 10 },  /// US / CA（NANP）
            { "7",   10, 10 },  /// RU / KZ
            { "33",   9,  9 },  /// FR
            { "34",   9,  9 },  /// ES
            { "39",   9, 10 },  /// IT
            { "44",   9, 10 },  /// UK
            { "49",   6, 11 },  /// DE
            { "55",  10, 11 },  /// BR
            { "61",   9,  9 },  /// AU
            { "81",   9, 10 },  /// JP
            { "86",  11, 11 },  /// CN
            { "91",  10, 10 },  /// IN
            { "92",  10, 10 },  /// PK
            { "234",  8, 10 },  /// NG
            { "254",  9,  9 },  /// KE
            { "27",   9,  9 },  /// ZA
            { "31",   9,  9 },  /// NL
            { "32",   8,  9 },  /// BE
            { "41",   9,  9 },  /// CH
            { "43",   7, 13 },  /// AT
            { "45",   8,  8 },  /// DK
            { "46",   7,  9 },  /// SE
            { "47",   8,  8 },  /// NO
            { "358",  6, 10 },  /// FI
        };

        /// <summary>求以 NUL 结尾的国家码字面量的长度（避免引入 cstring 依赖）。</summary>
        /// <param name="code">国家码字面量。</param>
        /// <returns>字符数。</returns>
        [[nodiscard]] inline SizeType CodeLength(const char* code) noexcept
        {
            SizeType length = 0;
            while (code[length] != '\0')
            {
                ++length;
            }
            return length;
        }

        /// <summary>精确查找国家码（用于 GetNationalNumberLengthRange）。</summary>
        /// <remarks>精确匹配而非前缀匹配：查询规则时必须给出完整国家码，避免 "1" 误命中 "234" 之类。</remarks>
        /// <param name="countryCode">待查询的国家码。</param>
        /// <returns>命中则指向表项，否则 nullptr。</returns>
        [[nodiscard]] inline const CountryRule* FindRule(const StringView& countryCode) noexcept
        {
            if (countryCode.IsEmpty())
            {
                return nullptr;
            }
            for (const CountryRule& rule : CountryRules)
            {
                const SizeType length = CodeLength(rule.Code);
                if (length != countryCode.Length())
                {
                    continue;
                }
                bool equal = true;
                for (SizeType i = 0; i < length; ++i)
                {
                    if (countryCode[i] != rule.Code[i])
                    {
                        equal = false;
                        break;
                    }
                }
                if (equal)
                {
                    return &rule;
                }
            }
            return nullptr;
        }

        /// <summary>
        /// 从纯数字串的开头做「最长国家码」前缀匹配（E.164 国家码为 1..3 位）。
        /// </summary>
        /// <remarks>
        /// 从 3 位向 1 位递减，命中即返回，因此保证取到最长匹配。
        /// 本表内不存在互为前缀的国家码，但实现仍按最长匹配书写，以便未来扩表时保持正确。
        /// </remarks>
        /// <param name="digits">已剥离分隔符的纯数字串。</param>
        /// <param name="matchedLength">成功时写回匹配到的国家码位数。</param>
        /// <returns>命中则指向表项，否则 nullptr。</returns>
        [[nodiscard]] inline const CountryRule* MatchLongestPrefix(const String& digits,
                                                                   SizeType& matchedLength) noexcept
        {
            const SizeType count = digits.Length();
            for (SizeType wanted = 3; wanted >= 1; --wanted)
            {
                if (wanted > count)
                {
                    continue;
                }
                for (const CountryRule& rule : CountryRules)
                {
                    if (CodeLength(rule.Code) != wanted)
                    {
                        continue;
                    }
                    bool prefix = true;
                    for (SizeType i = 0; i < wanted; ++i)
                    {
                        if (digits[i] != rule.Code[i])
                        {
                            prefix = false;
                            break;
                        }
                    }
                    if (prefix)
                    {
                        matchedLength = wanted;
                        return &rule;
                    }
                }
            }
            return nullptr;
        }
    }  /// namespace Implementation

    /// <summary>PhoneNumber 静态门面：无状态，全部公开 API 为 PascalCase 静态方法。</summary>
    class PhoneNumber final
    {
    public:
        /// <summary>解析结果：国家码、国内号码与规范 E.164 三段。</summary>
        /// <remarks>
        /// 三个字段都只保存数字 / '+'，不含任何分隔符；因此 E164 可直接再次交给 TryParse，
        /// 构成幂等往返（这是本模块保证的核心不变量之一）。
        /// </remarks>
        struct Parsed final
        {
            /// <summary>国家码数字串（如 "1" / "44" / "86"），不含 '+'。</summary>
            String CountryCode;

            /// <summary>国内号码，已去掉所有允许的分隔符，仅剩数字。</summary>
            String NationalNumber;

            /// <summary>规范形式："+" + CountryCode + NationalNumber。</summary>
            String E164;
        };

        /// <summary>构造 <c>PhoneNumber</c>：按参数初始化实例。</summary>
        PhoneNumber() = delete;

        /// <summary>
        /// 从「带 + 的国际格式」解析并校验：允许空格、'-'、'('、')'、'.' 作为分隔符。
        /// </summary>
        /// <remarks>
        /// 校验链（任一失败即返回 false，且不触碰 result）：
        ///   1. 首字符必须是 '+'；其后出现的任何 '+' 都视为非法（第二个 '+' 直接拒绝）。
        ///   2. 除数字与上述 5 种分隔符外的字符一律拒绝：字母、Tab、换行、NUL 等都不放行。
        ///      括号只当作可忽略的排版符号，不校验配对——E.123 中括号仅用于阅读分组，
        ///      不属于号码本体，强行校验配对只会让「只有左括号」这类无害排版被误判。
        ///   3. 数字总数 1..15（E.164 上限），且至少 1 位。
        ///   4. 数字串开头按「最长匹配」从已知国家码表中选出国家码；未命中即拒绝（保守策略）。
        ///   5. 国内号码长度必须落在该国家码的区间内，且 1..(15 - 国家码位数)。
        /// 注意：本函数不做国内格式解析，也不验证号码是否被分配。
        /// </remarks>
        /// <param name="text">待解析文本，必须是国际格式（以 '+' 开头）。</param>
        /// <param name="result">成功时写入三段字段；失败时保持原样，不产生半解析结果。</param>
        /// <returns>符合 E.164 语法且国家码 / 长度均通过校验则 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Parsed& result);

        /// <summary>纯 E.164 语法校验：必须以 '+' 开头，其后只含数字，数字数 1..15。</summary>
        /// <remarks>
        /// 这是「语法层」校验，刻意比 TryParse 宽松：不查国家码表、不查号码长度区间，
        /// 因此 "+1" 合法（语法层长度 2），"+999" 也合法。
        /// E.164 规定国际号码最多 15 位数字（不含 '+'），故数字数上限定为 15。
        /// 任何空格、制表符、换行或第二个 '+' 都使校验失败——E.164 本体不含分隔符，
        /// 带分隔符的书写形式属于 E.123 表示层，须先由 TryParse 剥离。
        /// </remarks>
        /// <param name="text">待校验的纯 E.164 文本。</param>
        /// <returns>符合纯 E.164 语法则 true。</returns>
        [[nodiscard]] static bool IsValidE164(StringView text);

        /// <summary>按 E.123 风格输出 "+CC national"，其中国家码与国内号码之间以一个空格分隔。</summary>
        /// <remarks>
        /// 分组规则（必须明确说明，故在此写清楚）：
        ///   - 国家码后恒定插入 1 个空格，与国内号码分开；
        ///   - 国家码为 "1"（NANP）时，国内号码按 3-3-4 分组（NPA-NXX-XXXX），
        ///     这与 E.123 示例中 "+1 202 555 0123" 的通行写法一致；
        ///   - 其它国家码按「自左向右每 3 位一组，最后一组容纳剩余 1..3 位」的通用规则分组。
        /// Parsed 只保存数字、不保留用户原始排版，因此 ToE123 不承诺还原输入的分组方式，
        /// 只保证输出稳定、可读且符合 E.123 的表示形式；本函数不重新校验号码合法性，
        /// 调用方应传入由 TryParse 产生的 Parsed（或自行保证字段为纯数字）。
        /// </remarks>
        /// <param name="number">由 TryParse 得到的解析结果。</param>
        /// <returns>E.123 风格的带空格字符串；空字段按原样输出，仅保证不崩溃。</returns>
        [[nodiscard]] static String ToE123(const Parsed& number);

        /// <summary>查询已知国家码对应的国内号码长度闭区间 [minLength, maxLength]。</summary>
        /// <remarks>
        /// 只做精确匹配，且表外国家码一律返回 false——这是有意的保守策略：
        /// 与其返回一个猜测的区间，不如让调用方显式扩展表并承担数据正确性责任。
        /// 失败时不修改两个输出参数，避免调用方误用上一次查询的残留值。
        /// </remarks>
        /// <param name="countryCode">国家码数字串（不含 '+'）。</param>
        /// <param name="minLength">成功时写回最小国内号码长度。</param>
        /// <param name="maxLength">成功时写回最大国内号码长度。</param>
        /// <returns>国家码在已知表内则 true。</returns>
        [[nodiscard]] static bool GetNationalNumberLengthRange(const StringView& countryCode,
                                                               UInt32& minLength, UInt32& maxLength);
    };

    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool PhoneNumber::TryParse(StringView text, Parsed& result)
    {
        /// 空输入 / null 视图直接拒绝；IsEmpty 已涵盖「nullptr + 长度 0」的构造形式。
        if (text.IsEmpty() || text.Data() == nullptr)
        {
            return false;
        }

        /// 国际格式的硬性前提：首字符必须是 '+'。
        if (text[0] != '+')
        {
            return false;
        }

        /// 第一遍：剥离 5 种允许的分隔符并累积纯数字；非法字符立即拒绝。
        String digits;
        for (SizeType i = 1; i < text.Length(); ++i)
        {
            const char value = text[i];
            if (value >= '0' && value <= '9')
            {
                digits.Append(value);
                /// E.164 总长上限 15 位数字，提前挡掉超长输入。
                if (digits.Length() > 15)
                {
                    return false;
                }
                continue;
            }
            /// '+' 只允许出现在开头；此处出现即为第二个 '+'。
            if (value == '+')
            {
                return false;
            }
            /// E.123 允许的排版分隔符只有这 5 种；其它字符（字母、Tab、换行等）一律拒绝。
            if (value == ' ' || value == '-' || value == '(' || value == ')' || value == '.')
            {
                continue;
            }
            return false;
        }

        /// "+"、"+++"、仅分隔符等都没有产生任何数字，拒绝。
        if (digits.IsEmpty())
        {
            return false;
        }

        /// 最长前缀匹配国家码；本表外国家码直接拒绝（保守策略）。
        SizeType countryLength = 0;
        const Implementation::CountryRule* rule = Implementation::MatchLongestPrefix(digits, countryLength);
        if (rule == nullptr)
        {
            return false;
        }

        const SizeType nationalLength = digits.Length() - countryLength;
        /// 国内号码至少 1 位，且必须落在该国家码的规定区间内。
        if (nationalLength < 1 ||
            nationalLength < static_cast<SizeType>(rule->MinLength) ||
            nationalLength > static_cast<SizeType>(rule->MaxLength) ||
            /// 双重保险：即便未来扩表写错区间，也不得突破 E.164 的 15 位总长。
            nationalLength > static_cast<SizeType>(15 - countryLength))
        {
            return false;
        }

        /// 全部校验通过后才写 result：先写临时对象再整体赋值，保证失败路径零副作用。
        Parsed parsed;
        parsed.CountryCode = digits.SubView(0, countryLength).ToString();
        parsed.NationalNumber = digits.SubView(countryLength).ToString();
        parsed.E164.Append('+');
        for (SizeType i = 0; i < digits.Length(); ++i)
        {
            parsed.E164.Append(digits[i]);
        }
        result = parsed;
        return true;
    }

    /// <summary>函数 <c>IsValidE164</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool PhoneNumber::IsValidE164(StringView text)
    {
        if (text.IsEmpty() || text.Data() == nullptr || text[0] != '+')
        {
            return false;
        }
        SizeType digits = 0;
        for (SizeType i = 1; i < text.Length(); ++i)
        {
            const char value = text[i];
            /// 纯 E.164 不接受任何分隔符或第二个 '+'，只接受 ASCII 数字。
            if (value < '0' || value > '9')
            {
                return false;
            }
            ++digits;
            if (digits > 15)
            {
                return false;
            }
        }
        return digits >= 1;
    }

    /// <summary>函数 <c>ToE123</c>：按参数完成对应操作。</summary>
    /// <param name="number">输入参数 <c>number</c>。</param>
    /// <returns>操作结果。</returns>
    inline String PhoneNumber::ToE123(const Parsed& number)
    {
        String result;
        result.Append('+');
        for (SizeType i = 0; i < number.CountryCode.Length(); ++i)
        {
            result.Append(number.CountryCode[i]);
        }

        const String& national = number.NationalNumber;
        if (national.IsEmpty())
        {
            return result;
        }

        /// E.123：国家码与国内号码之间用一个空格分隔。
        result.Append(' ');

        /// NANP（CC=1）采用通行的 3-3-4 分组，精确匹配题设示例 "+1 202 555 0123"。
        if (number.CountryCode.Length() == 1 && number.CountryCode[0] == '1')
        {
            SizeType position = 0;
            const UInt32 groupSizes[3] = { 3, 3, 4 };
            for (SizeType group = 0; group < 3 && position < national.Length(); ++group)
            {
                if (group != 0)
                {
                    result.Append(' ');
                }
                SizeType take = static_cast<SizeType>(groupSizes[group]);
                if (take > national.Length() - position)
                {
                    take = national.Length() - position;
                }
                for (SizeType i = 0; i < take; ++i)
                {
                    result.Append(national[position + i]);
                }
                position += take;
            }
            /// 非标准长度（手工构造的 Parsed）时，余下数字仍按 3 位一组补齐，避免丢字符。
            while (position < national.Length())
            {
                result.Append(' ');
                SizeType take = 3;
                if (take > national.Length() - position)
                {
                    take = national.Length() - position;
                }
                for (SizeType i = 0; i < take; ++i)
                {
                    result.Append(national[position + i]);
                }
                position += take;
            }
            return result;
        }

        /// 其它国家码：自左向右每 3 位一组，末组容纳剩余的 1..3 位。
        for (SizeType position = 0; position < national.Length(); position += 3)
        {
            if (position != 0)
            {
                result.Append(' ');
            }
            SizeType take = 3;
            if (take > national.Length() - position)
            {
                take = national.Length() - position;
            }
            for (SizeType i = 0; i < take; ++i)
            {
                result.Append(national[position + i]);
            }
        }
        return result;
    }

    /// <summary>函数 <c>GetNationalNumberLengthRange</c>：按参数完成对应操作。</summary>
    /// <param name="countryCode">输入参数 <c>countryCode</c>。</param>
    /// <param name="minLength">输入参数 <c>minLength</c>。</param>
    /// <param name="maxLength">输入参数 <c>maxLength</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool PhoneNumber::GetNationalNumberLengthRange(const StringView& countryCode,
                                                          UInt32& minLength, UInt32& maxLength)
    {
        const Implementation::CountryRule* rule = Implementation::FindRule(countryCode);
        if (rule == nullptr)
        {
            return false;
        }
        minLength = rule->MinLength;
        maxLength = rule->MaxLength;
        return true;
    }
}  /// namespace ASL::Globalization
