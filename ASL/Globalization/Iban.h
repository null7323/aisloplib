#pragma once

/// <summary>
/// Iban —— 银行账号国际标识（ISO 13616 / ECBS）解析、校验与格式化静态门面。
/// </summary>
/// <remarks>
/// 设计要点与边界（为什么这样写）：
///   1. IBAN 由「国家码(2 字母) + 校验位(2 数字) + BBAN(字母数字)」组成，总长 15..34。
///      校验只认 ASCII 字母/数字，非 ASCII（如带重音的字符）一律拒绝——ISO 13616
///      的字母表是 A-Z，不是 Unicode 字母，放宽会引入不一致的映射。
///   2. 输入允许任意空白与大小写混合；解析时先把空白全部剔除并统一转大写，得到规范串。
///      这样规范化只做一次，后面的长度判定 / 结构判定 / mod-97 都基于同一份数据，
///      避免「校验用 A 串、输出用 B 串」这类难以察觉的不一致。
///   3. mod-97 不构造大整数：IBAN 最长 34 字符，转数字串可达 60+ 位，远超 64 位。
///      逐字符累积 remainder = (remainder * 10 + digit) % 97 即可，
///      字母 A..Z 映射为 10..35（两位数），用 (remainder * 100 + value) % 97 处理。
///   4. 校验位计算用 BBAN + 国家码 + "00" 做 mod-97，结果 r，校验位 = 98 - r（两位）。
///      把"00"放末尾而不是开头，是因为验证时要把前 4 字符搬到末尾——
///      计算与验证必须是同一套重排规则，否则算出来的校验位通不过验证。
///   5. 所有失败路径都返回 false / 空 String，不抛异常：IBAN 校验是典型的
///      "输入即数据"场景，格式错误是预期内的业务结果，不是程序错误。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Globalization
{
    /// <summary>IBAN 静态门面：无状态、全部公开 API 为 PascalCase 静态方法。</summary>
    class Iban final
    {
    public:
        /// <summary>
        /// 一次解析的结构化结果：国家码、校验位、BBAN 三段分开保存。
        /// </summary>
        /// <remarks>
        /// 保留三段而不是只给规范串，是为了让调用方无需再次切分（避免重复解析）；
        /// Format() / PrintFormat() 可从任意来源（手工构造或 TryParse）还原输出。
        /// 注意：本结构只保证"字段存在"，字段是否构成合法 IBAN 由 TryParse 决定，
        /// 手工填写的字段不会自动做 mod-97 校验。
        /// </remarks>
        struct IbanInfo final
        {
            /// <summary>两位国家码（大写字母）。</summary>
            String CountryCode;

            /// <summary>两位校验位（数字字符）。</summary>
            String CheckDigits;

            /// <summary>银行账号基本标识 BBAN（大写字母 + 数字）。</summary>
            String Bban;

            /// <summary>还原为规范 IBAN（全大写、无空格）。</summary>
            /// <returns>国家码 + 校验位 + BBAN 拼接后的字符串。</returns>
            [[nodiscard]] String Format() const;

            /// <summary>还原为便于人眼阅读的打印格式：每 4 字符一组，空格分隔。</summary>
            /// <remarks>最后一组可以不足 4 字符（例如英国 IBAN 末尾是 2 字符）。</remarks>
            /// <returns>带分组空格的字符串。</returns>
            [[nodiscard]] String PrintFormat() const;
        };

        /// <summary>构造 <c>Iban</c>：按参数初始化实例。</summary>
        Iban() = delete;

        /// <summary>
        /// 解析并完整校验 IBAN：去空白、统一大写、检查结构、执行 mod-97。
        /// </summary>
        /// <param name="text">待解析文本，可含空格、可大小写混合。</param>
        /// <param name="result">成功时写入三段字段；失败时保持原样（不产生半解析结果）。</param>
        /// <returns>是合法 IBAN 则 true。</returns>
        [[nodiscard]] static bool TryParse(const StringView& text, IbanInfo& result);

        /// <summary>是否为合法 IBAN（TryParse 的便捷包装，不需要结构化结果时用）。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>是合法 IBAN 则 true。</returns>
        [[nodiscard]] static bool IsValid(const StringView& text);

        /// <summary>
        /// 按 ISO 13616 计算校验位：构造 BBAN + countryCode + "00"，mod-97 后取 98 - 余数。
        /// </summary>
        /// <remarks>
        /// countryCode 必须是恰好两位 ASCII 字母；bban 必须非空且只含 ASCII 字母/数字。
        /// 这里不接受空白（BBAN 的规范形式无空格），与 TryParse 的输入宽容度有意不同：
        /// 生成校验位是"写"操作，输入应当精确；解析是"读"操作，才需要容忍用户排版。
        /// "00" 追加在末尾与验证时的"前 4 后移"互为逆运算，这是算法正确性的关键。
        /// </remarks>
        /// <param name="countryCode">两位国家码（大小写不敏感）。</param>
        /// <param name="bban">BBAN（大小写不敏感，不含空格）。</param>
        /// <returns>两位数字校验位；参数非法时返回空 String。</returns>
        [[nodiscard]] static String ComputeCheckDigits(const StringView& countryCode,
                                                       const StringView& bban);

        /// <summary>拼接规范 IBAN：各段统一大写并剔除空白。</summary>
        /// <param name="countryCode">国家码。</param>
        /// <param name="checkDigits">校验位。</param>
        /// <param name="bban">BBAN。</param>
        /// <returns>全大写、无空格的 IBAN。</returns>
        [[nodiscard]] static String Format(const StringView& countryCode,
                                           const StringView& checkDigits,
                                           const StringView& bban);

        /// <summary>提取合法 IBAN 的国家码；非法输入返回空 String。</summary>
        /// <param name="text">待提取文本。</param>
        /// <returns>两位大写国家码，或空 String。</returns>
        [[nodiscard]] static String GetCountryCode(const StringView& text);

        /// <summary>提取合法 IBAN 的 BBAN；非法输入返回空 String。</summary>
        /// <param name="text">待提取文本。</param>
        /// <returns>大写 BBAN，或空 String。</returns>
        [[nodiscard]] static String GetBban(const StringView& text);

    private:
        /// <summary>ASCII 小写转大写（只处理 a..z，其它字符原样返回）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>大写形式。</returns>
        [[nodiscard]] static char Upper(char value) noexcept
        {
            return value >= 'a' && value <= 'z' ? static_cast<char>(value - 32) : value;
        }

        /// <summary>是否 ASCII 字母（先转大写再判定，天然大小写不敏感）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是字母则 true。</returns>
        [[nodiscard]] static bool IsLetter(char value) noexcept
        {
            char upper = Upper(value);
            return upper >= 'A' && upper <= 'Z';
        }

        /// <summary>是否 ASCII 数字。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是数字则 true。</returns>
        [[nodiscard]] static bool IsDigit(char value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        /// <summary>是否 ASCII 字母或数字（IBAN 允许的唯一字符类别）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是字母或数字则 true。</returns>
        [[nodiscard]] static bool IsAlnum(char value) noexcept
        {
            return IsLetter(value) || IsDigit(value);
        }

        /// <summary>是否 IBAN 输入中可忽略的空白字符（含空格与常见控制空白）。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是空白则 true。</returns>
        [[nodiscard]] static bool IsSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n' ||
                   value == '\v' || value == '\f';
        }

        /// <summary>
        /// 把一个字符折算进 mod-97 累积器；字母按 A=10..Z=35 当作两位数处理。
        /// </summary>
        /// <remarks>
        /// remainder 始终保持在 0..96，乘 100 后不超过 9700，用 32 位整数绝无溢出——
        /// 这正是避免大整数的核心技巧。非法字符返回 false，调用方据此立即判失败。
        /// </remarks>
        /// <param name="remainder">累积余数（输入/输出）。</param>
        /// <param name="value">字符。</param>
        /// <returns>字符合法则 true。</returns>
        [[nodiscard]] static bool Accumulate(Int32& remainder, char value) noexcept
        {
            if (IsDigit(value))
            {
                remainder = (remainder * 10 + (value - '0')) % 97;
                return true;
            }
            char upper = Upper(value);
            if (upper >= 'A' && upper <= 'Z')
            {
                Int32 mapped = (upper - 'A') + 10;   // A=10 … Z=35
                remainder = (remainder * 100 + mapped) % 97;
                return true;
            }
            return false;
        }
    };

    /// <summary>
    /// 命名空间级别名：让 IbanInfo 既可写作 Iban::IbanInfo 也可写作 Globalization::IbanInfo。
    /// </summary>
    /// <remarks>两者是同一类型；提供别名是为了兼容不同的使用习惯，不引入任何新类型。</remarks>
    using IbanInfo = Iban::IbanInfo;

    // IbanInfo 的成员函数放在 Iban 定义完成之后：此时 Iban 已是完整类型，
    // 调用 Iban::Format 才不依赖嵌套类内"外围类是否完整"的编译器差异。
    /// <summary>函数 <c>Format</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Iban::IbanInfo::Format() const
    {
        return Iban::Format(CountryCode, CheckDigits, Bban);
    }

    /// <summary>函数 <c>PrintFormat</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Iban::IbanInfo::PrintFormat() const
    {
        String canonical = Format();
        String result;
        for (SizeType i = 0; i < canonical.Length(); ++i)
        {
            // 每满 4 字符插入一个空格；i==0 不插，避免前导空格；末尾不插，避免尾随空格。
            if (i != 0 && (i % 4) == 0)
            {
                result.Append(' ');
            }
            result.Append(canonical[i]);
        }
        return result;
    }

    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Iban::TryParse(const StringView& text, IbanInfo& result)
    {
        // 第一遍：剔除空白 + 统一大写 + 顺手拒绝非法字符。失败时不触碰 result。
        String compact;
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            char value = text[i];
            if (IsSpace(value))
            {
                continue;
            }
            if (!IsAlnum(value))
            {
                return false;
            }
            compact.Append(Upper(value));
        }

        const SizeType length = compact.Length();
        // ISO 13616 规定的总长区间，提前挡掉明显不合法的输入。
        if (length < 15 || length > 34)
        {
            return false;
        }
        // 前两位必须字母、第 3-4 位必须数字；其余位在第一遍已确认是字母或数字。
        if (!IsLetter(compact[0]) || !IsLetter(compact[1]) ||
            !IsDigit(compact[2]) || !IsDigit(compact[3]))
        {
            return false;
        }

        // mod-97：先 BBAN（下标 4 起），再把前 4 字符搬到末尾，余数必须为 1。
        Int32 remainder = 0;
        for (SizeType i = 4; i < length; ++i)
        {
            if (!Accumulate(remainder, compact[i]))
            {
                return false;
            }
        }
        for (SizeType i = 0; i < 4; ++i)
        {
            if (!Accumulate(remainder, compact[i]))
            {
                return false;
            }
        }
        if (remainder != 1)
        {
            return false;
        }

        // 全部校验通过后才写 result，保证"失败即无副作用"。
        result.CountryCode = compact.SubView(0, 2).ToString();
        result.CheckDigits = compact.SubView(2, 2).ToString();
        result.Bban = compact.SubView(4).ToString();
        return true;
    }

    /// <summary>函数 <c>IsValid</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Iban::IsValid(const StringView& text)
    {
        IbanInfo ignored;
        return TryParse(text, ignored);
    }

    /// <summary>函数 <c>ComputeCheckDigits</c>：按参数完成对应操作。</summary>
    /// <param name="countryCode">输入参数 <c>countryCode</c>。</param>
    /// <param name="bban">输入参数 <c>bban</c>。</param>
    /// <returns>操作结果。</returns>
    inline String Iban::ComputeCheckDigits(const StringView& countryCode,
                                           const StringView& bban)
    {
        // 国家码必须恰好两位字母；大小写不敏感（先转大写再判定）。
        if (countryCode.Length() != 2)
        {
            return String();
        }
        const char first = Upper(countryCode[0]);
        const char second = Upper(countryCode[1]);
        if (!IsLetter(first) || !IsLetter(second) || bban.IsEmpty())
        {
            return String();
        }

        // BBAN + 国家码 + "00"：与验证时"前 4 后移"互为逆操作。
        String rearranged;
        for (SizeType i = 0; i < bban.Length(); ++i)
        {
            const char value = bban[i];
            if (!IsAlnum(value))
            {
                return String();
            }
            rearranged.Append(Upper(value));
        }
        rearranged.Append(first);
        rearranged.Append(second);
        rearranged.Append('0');
        rearranged.Append('0');

        Int32 remainder = 0;
        for (SizeType i = 0; i < rearranged.Length(); ++i)
        {
            // 字符已在上面校验过，这里必定成功；保留返回值判断以防未来改动漏检。
            if (!Accumulate(remainder, rearranged[i]))
            {
                return String();
            }
        }

        // 98 - 余数落在 2..98，恒为两位数；小于 10 时补前导 0。
        const Int32 check = 98 - remainder;
        String result;
        if (check < 10)
        {
            result.Append('0');
        }
        result.Append(static_cast<char>('0' + check / 10));
        result.Append(static_cast<char>('0' + check % 10));
        return result;
    }

    /// <summary>函数 <c>Format</c>：按参数完成对应操作。</summary>
    /// <param name="countryCode">输入参数 <c>countryCode</c>。</param>
    /// <param name="checkDigits">输入参数 <c>checkDigits</c>。</param>
    /// <param name="bban">输入参数 <c>bban</c>。</param>
    /// <returns>操作结果。</returns>
    inline String Iban::Format(const StringView& countryCode,
                               const StringView& checkDigits,
                               const StringView& bban)
    {
        // 逐段规范化（大写 + 去空白）后再拼接，输出保证是规范形式。
        String result;
        const StringView parts[] = { countryCode, checkDigits, bban };
        for (const StringView& part : parts)
        {
            for (SizeType i = 0; i < part.Length(); ++i)
            {
                if (!IsSpace(part[i]))
                {
                    result.Append(Upper(part[i]));
                }
            }
        }
        return result;
    }

    /// <summary>函数 <c>GetCountryCode</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline String Iban::GetCountryCode(const StringView& text)
    {
        IbanInfo info;
        return TryParse(text, info) ? info.CountryCode : String();
    }

    /// <summary>函数 <c>GetBban</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline String Iban::GetBban(const StringView& text)
    {
        IbanInfo info;
        return TryParse(text, info) ? info.Bban : String();
    }
}  // namespace ASL::Globalization
