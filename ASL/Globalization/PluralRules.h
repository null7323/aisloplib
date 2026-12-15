#pragma once

// ============================================================================
//  ASL/Globalization/PluralRules.h
//  CLDR 复数类别（zero / one / two / few / many / other）
//
//  为什么需要
//  --------------------------------------------------------------------------
//  英文只有单复数两种形式（1 apple / 2 apples），但：
//    * 中文、日文、韩文没有数的变化，永远用同一形式；
//    * 俄语、波兰语按"末位数字"分 3~4 类；
//    * 阿拉伯语有零、单、双、少量、大量、其它共 6 类。
//  硬编码 `count == 1 ? "item" : "items"` 在这些语言里会直接错。
//
//  设计
//  --------------------------------------------------------------------------
//  * 规则按 CLDR 的"整数部分 i / 小数部分 v / 数值 n"三要素实现，
//    与规范中的 one/few/many 判定式一一对应；
//  * 语言只用 ISO 639-1 两字母代码（`en`、`ru`、`ar`），地区后缀（`en-US`）
//    被忽略——CLDR 的复数规则本身也不按地区分；
//  * 未收录的语言一律退回"英文规则"（one / other），不会抛异常；
//  * `v`（可见小数位数）在 double 上无法精确还原，这里用"是否为整数"近似：
//    整数 → v=0，否则 v=1。要精确控制请用 `ForCount` 传整数。
//
//  用法
//  --------------------------------------------------------------------------
//      const auto category = Globalization::PluralRules::ForCount(String("ru"), 3);
//      // category == PluralCategory::Few  → 选择 "3 файла"
//
//      const auto c2 = Globalization::PluralRules::ForNumber(String("en"), 1.5);
//      // c2 == PluralCategory::Other
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>

namespace ASL::Globalization
{
    /// <summary>CLDR 复数类别。</summary>
    enum class PluralCategory : UInt8
    {
        /// <summary>零（阿拉伯语等）。</summary>
        Zero = 0,
        /// <summary>单数。</summary>
        One,
        /// <summary>双数（阿拉伯语等）。</summary>
        Two,
        /// <summary>少量（俄语 2~4、波兰语等）。</summary>
        Few,
        /// <summary>大量（俄语 5~20、波兰语等）。</summary>
        Many,
        /// <summary>其它（默认类别，所有语言都有）。</summary>
        Other
    };

    /// <summary>CLDR 复数规则查询。</summary>
    class PluralRules final
    {
    private:
        /// <summary>把语言代码归一化为两字母小写。</summary>
        /// <param name="language">输入，如 <c>ru-RU</c>。</param>
        /// <returns>两个字符的小写代码。</returns>
        [[nodiscard]] static String Normalize(const String& language)
        {
            if (language.IsEmpty())
            {
                return String("en");
            }
            const String lowered = language.ToLower();
            // 取第一个 '-' 或 '_' 之前的部分
            SizeType end = 0;
            while (end < lowered.Length() && lowered[end] != '-' && lowered[end] != '_')
            {
                ++end;
            }
            if (end > 2)
            {
                end = 2;
            }
            return lowered.SubString(0, end);
        }

        /// <summary>语言是否属于"无复数变化"一类（中日韩越泰印尼等）。</summary>
        /// <param name="language">归一化后的语言代码。</param>
        /// <returns>是则 true。</returns>
        [[nodiscard]] static bool IsInvariant(const String& language) noexcept
        {
            return language == String("zh") || language == String("ja") ||
                   language == String("ko") || language == String("vi") ||
                   language == String("th") || language == String("id") ||
                   language == String("ms") || language == String("lo") ||
                   language == String("my") || language == String("km");
        }

        /// <summary>英文式规则：整数 1 用 one，其余 other。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Germanic(Int64 integer, bool hasFraction) noexcept
        {
            return (!hasFraction && integer == 1) ? PluralCategory::One
                                                  : PluralCategory::Other;
        }

        /// <summary>俄语 / 乌克兰语 / 塞尔维亚语式规则。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Slavic(Int64 integer, bool hasFraction) noexcept
        {
            if (hasFraction)
            {
                return PluralCategory::Other;
            }
            const Int64 mod10 = integer % 10;
            const Int64 mod100 = integer % 100;
            if (mod10 == 1 && mod100 != 11)
            {
                return PluralCategory::One;
            }
            if (mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14))
            {
                return PluralCategory::Few;
            }
            // 0、5~9、11~14 走 many
            return PluralCategory::Many;
        }

        /// <summary>波兰语式规则（比俄语多一条 many 的排除）。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Polish(Int64 integer, bool hasFraction) noexcept
        {
            if (hasFraction)
            {
                return PluralCategory::Other;
            }
            if (integer == 1)
            {
                return PluralCategory::One;
            }
            const Int64 mod10 = integer % 10;
            const Int64 mod100 = integer % 100;
            if (mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14))
            {
                return PluralCategory::Few;
            }
            return PluralCategory::Many;
        }

        /// <summary>捷克语 / 斯洛伐克语式规则。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Czech(Int64 integer, bool hasFraction) noexcept
        {
            if (hasFraction)
            {
                return PluralCategory::Many;
            }
            if (integer == 1)
            {
                return PluralCategory::One;
            }
            if (integer >= 2 && integer <= 4)
            {
                return PluralCategory::Few;
            }
            return PluralCategory::Other;
        }

        /// <summary>阿拉伯语式规则（六类齐全）。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Arabic(Int64 integer, bool hasFraction) noexcept
        {
            if (hasFraction)
            {
                return PluralCategory::Other;
            }
            if (integer == 0)
            {
                return PluralCategory::Zero;
            }
            if (integer == 1)
            {
                return PluralCategory::One;
            }
            if (integer == 2)
            {
                return PluralCategory::Two;
            }
            const Int64 mod100 = integer % 100;
            if (mod100 >= 3 && mod100 <= 10)
            {
                return PluralCategory::Few;
            }
            if (mod100 >= 11 && mod100 <= 99)
            {
                return PluralCategory::Many;
            }
            return PluralCategory::Other;
        }

        /// <summary>立陶宛语式规则。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Lithuanian(Int64 integer, bool hasFraction) noexcept
        {
            const Int64 mod10 = integer % 10;
            const Int64 mod100 = integer % 100;
            if (hasFraction)
            {
                return PluralCategory::Many;
            }
            if (mod10 == 1 && (mod100 < 11 || mod100 > 19))
            {
                return PluralCategory::One;
            }
            if (mod10 >= 2 && mod10 <= 9 && (mod100 < 11 || mod100 > 19))
            {
                return PluralCategory::Few;
            }
            return PluralCategory::Many;
        }

        /// <summary>拉脱维亚语式规则。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Latvian(Int64 integer, bool hasFraction) noexcept
        {
            const Int64 mod10 = integer % 10;
            const Int64 mod100 = integer % 100;
            if (mod10 == 0 || (mod100 >= 11 && mod100 <= 19))
            {
                return PluralCategory::Zero;
            }
            if (mod10 == 1 && mod100 != 11)
            {
                // 拉脱维亚语的 one 要求没有小数
                return hasFraction ? PluralCategory::Other : PluralCategory::One;
            }
            return PluralCategory::Other;
        }

        /// <summary>罗马尼亚语式规则。</summary>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否有可见小数。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static PluralCategory Romanian(Int64 integer, bool hasFraction) noexcept
        {
            const Int64 mod100 = integer % 100;
            if (integer == 1 && !hasFraction)
            {
                return PluralCategory::One;
            }
            if (!hasFraction && (integer == 0 || (mod100 >= 1 && mod100 <= 19)))
            {
                return PluralCategory::Few;
            }
            return PluralCategory::Other;
        }

        /// <summary>CLDR 序数规则：英语及多数西欧语言（1st / 2nd / 3rd / 4th）。</summary>
        /// <param name="integer">整数（取绝对值参与判断）。</param>
        /// <returns>序数类别：One=第 1、Two=第 2、Few=第 3、Other=其余。</returns>
        [[nodiscard]] static PluralCategory GermanicOrdinal(Int64 integer) noexcept
        {
            Int64 value = integer < 0 ? -integer : integer;
            // 11、12、13 是例外，全部走 other（11th / 12th / 13th）
            const Int64 lastTwo = value % 100;
            if (lastTwo >= 11 && lastTwo <= 13)
            {
                return PluralCategory::Other;
            }
            switch (value % 10)
            {
                case 1: return PluralCategory::One;
                case 2: return PluralCategory::Two;
                case 3: return PluralCategory::Few;
                default: return PluralCategory::Other;
            }
        }

        /// <summary>CLDR 序数规则：瑞典语（1:a / 2:a，但 11:e / 12:e）。</summary>
        /// <param name="integer">整数。</param>
        /// <returns>序数类别。</returns>
        [[nodiscard]] static PluralCategory SwedishOrdinal(Int64 integer) noexcept
        {
            const Int64 value = integer < 0 ? -integer : integer;
            const Int64 lastTwo = value % 100;
            if (lastTwo == 11 || lastTwo == 12)
            {
                return PluralCategory::Other;
            }
            const Int64 last = value % 10;
            return (last == 1 || last == 2) ? PluralCategory::One : PluralCategory::Other;
        }

        /// <summary>CLDR 序数规则：加泰罗尼亚语（1r / 2n / 3r / 4t）。</summary>
        /// <param name="integer">整数。</param>
        /// <returns>序数类别。</returns>
        [[nodiscard]] static PluralCategory CatalanOrdinal(Int64 integer) noexcept
        {
            const Int64 value = integer < 0 ? -integer : integer;
            if (value == 1 || value == 3)
            {
                return PluralCategory::One;
            }
            if (value == 2)
            {
                return PluralCategory::Two;
            }
            if (value == 4)
            {
                return PluralCategory::Few;
            }
            return PluralCategory::Other;
        }

    public:
        /// <summary>按语言与浮点数值选择复数类别。</summary>
        /// <param name="language">语言代码（大小写与地区后缀都不敏感）。</param>
        /// <param name="value">数值。</param>
        /// <returns>复数类别。</returns>
        [[nodiscard]] static PluralCategory ForNumber(const String& language, double value)
        {
            const bool hasFraction = value != std::trunc(value);
            const Int64 integer = static_cast<Int64>(std::trunc(value));
            return Select(language, integer, hasFraction);
        }

        /// <summary>按语言与整数选择复数类别（推荐入口，语义最明确）。</summary>
        /// <param name="language">语言代码。</param>
        /// <param name="count">整数。</param>
        /// <returns>复数类别。</returns>
        [[nodiscard]] static PluralCategory ForCount(const String& language, Int64 count)
        {
            return Select(language, count, false);
        }

        /// <summary>按语言、整数部分与"是否有小数"选择类别。</summary>
        /// <param name="language">语言代码。</param>
        /// <param name="integer">整数部分。</param>
        /// <param name="hasFraction">是否存在可见小数位。</param>
        /// <returns>复数类别。</returns>
        [[nodiscard]] static PluralCategory Select(const String& language, Int64 integer,
                                                   bool hasFraction)
        {
            const String code = Normalize(language);
            if (IsInvariant(code))
            {
                return PluralCategory::Other;
            }
            if (code == String("ru") || code == String("uk") || code == String("be") ||
                code == String("sr") || code == String("hr") || code == String("bs"))
            {
                return Slavic(integer, hasFraction);
            }
            if (code == String("pl"))
            {
                return Polish(integer, hasFraction);
            }
            if (code == String("cs") || code == String("sk"))
            {
                return Czech(integer, hasFraction);
            }
            if (code == String("ar"))
            {
                return Arabic(integer, hasFraction);
            }
            if (code == String("lt"))
            {
                return Lithuanian(integer, hasFraction);
            }
            if (code == String("lv"))
            {
                return Latvian(integer, hasFraction);
            }
            if (code == String("ro"))
            {
                return Romanian(integer, hasFraction);
            }
            if (code == String("fr") || code == String("pt") || code == String("ff"))
            {
                // 法语：0 和 1 都算单数
                return (!hasFraction && (integer == 0 || integer == 1))
                    ? PluralCategory::One
                    : PluralCategory::Other;
            }
            // 其它（en/de/es/it/nl/sv/...）统一按英文规则
            return Germanic(integer, hasFraction);
        }

        /// <summary>按语言与整数选择**序数**类别（1st / 2nd / 3rd）。</summary>
        /// <param name="language">语言代码（大小写与地区后缀都不敏感）。</param>
        /// <param name="count">整数。</param>
        /// <returns>序数类别；无专门规则的语言返回 Other。</returns>
        [[nodiscard]] static PluralCategory OrdinalForCount(const String& language, Int64 count)
        {
            const String code = Normalize(language);
            if (code == String("en"))
            {
                return GermanicOrdinal(count);
            }
            if (code == String("sv"))
            {
                return SwedishOrdinal(count);
            }
            if (code == String("ca"))
            {
                return CatalanOrdinal(count);
            }
            if (code == String("fr"))
            {
                // 法语只有"第 1"特殊（1er / 1re），其余统一 -e
                const Int64 value = count < 0 ? -count : count;
                return value == 1 ? PluralCategory::One : PluralCategory::Other;
            }
            if (code == String("it"))
            {
                // 意大利语的序数有 many 类别：8º / 11º / 80º / 800º
                const Int64 value = count < 0 ? -count : count;
                if (value == 11 || value == 8 || value == 80 || value == 800)
                {
                    return PluralCategory::Many;
                }
                return PluralCategory::Other;
            }
            // zh / ja / ko / ru / de / es 等没有序数词形变化
            return PluralCategory::Other;
        }

        /// <summary>该语言是否有专门的序数规则。</summary>
        /// <param name="language">语言代码。</param>
        /// <returns>有专门规则（en / sv / ca / fr / it）时 true。</returns>
        [[nodiscard]] static bool HasOrdinalRules(const String& language)
        {
            const String code = Normalize(language);
            return code == String("en") || code == String("sv") || code == String("ca") ||
                   code == String("fr") || code == String("it");
        }

        /// <summary>类别名（与 CLDR 关键字一致，可直接用于属性键）。</summary>
        /// <param name="category">类别。</param>
        /// <returns>形如 <c>one</c> 的字符串。</returns>
        [[nodiscard]] static const char* Name(PluralCategory category) noexcept
        {
            switch (category)
            {
                case PluralCategory::Zero: return "zero";
                case PluralCategory::One: return "one";
                case PluralCategory::Two: return "two";
                case PluralCategory::Few: return "few";
                case PluralCategory::Many: return "many";
                default: return "other";
            }
        }

        /// <summary>语言是否有专门的复数规则（否则退回英文规则）。</summary>
        /// <param name="language">语言代码。</param>
        /// <returns>收录过则 true。</returns>
        [[nodiscard]] static bool IsSupported(const String& language)
        {
            const String code = Normalize(language);
            return IsInvariant(code) || code == String("en") || code == String("de") ||
                   code == String("fr") || code == String("es") || code == String("it") ||
                   code == String("pt") || code == String("ru") || code == String("uk") ||
                   code == String("pl") || code == String("cs") || code == String("sk") ||
                   code == String("ar") || code == String("lt") || code == String("lv") ||
                   code == String("ro");
        }
    };
}  // namespace ASL::Globalization
