#pragma once

// ============================================================================
//  ASL/Globalization/NumberSpelling.h
//  NumberSpelling —— 把数字读成人话：英语基数词 / 序数词、中文口语基数、
//                    中文财务大写、英语小数读法。
//
//  为什么需要
//  --------------------------------------------------------------------------
//  支票、发票、合同金额、TTS 朗读、无障碍文本都需要"数字 → 词语"。这并不
//  只是查表：英语要处理 hundred / thousand 的进位和 "and" 的插入位置，中文
//  要处理"零"的省略、"一十"的缩写，财务大写还有一套只有票据才用的字形。
//  这三套规则互相独立，放在同一个模块里是因为它们共享同一套分组（分节）
//  逻辑，而且调用方通常只需要其中一两项。
//
//  本模块选定的四条约定（下面的实现严格按此执行，不再按"我觉得顺口"临时改）
//  --------------------------------------------------------------------------
//  1. 英语的 "and"（英式写法）：
//     * 百位组内部：345 → "three hundred and forty-five"，整百不带 and
//       （100 → "one hundred"）；
//     * 组与组之间：只在"整个数最靠后的那个非零组，其值 < 100，且它前面还有
//       更高的非零组"时，才在这最后一组前插入一个 "and"。于是
//       12345 → "twelve thousand three hundred and forty-five"（末组 345
//       ≥ 100，组间不再加 and），1001 → "one thousand and one"，
//       1000001 → "one million and one"。
//     * 为什么不是"每个 < 100 的组前都加 and"：那样 1001001 会读出两个 and
//       （"one million and one thousand and one"），英式书写里只保留最后一个。
//  2. 中文的量级单位：
//     按 8 位一节（亿节）拆分，节内再按 4 位读"万"，因此 10^12 读"一万亿"
//     （亿节里的一万 + 亿），10^16 读"一亿亿"（亿节号 2，"亿"重复两次）。
//     选这个而不是"万/亿/万亿/亿亿"的 4 位分节，是因为 1,2345,6789,0123
//     在前者读作"一万二千三百四十五亿六千七百八十九万零一百二十三"，是日常
//     口语；后者会读成"一万亿二千三百四十五亿…"，同一个数出现两个"亿"。
//     没有采用"兆"：现代中文里"兆"在两岸分别指 10^6 与 10^12，含义不唯一；
//     也没有引入"京"，那已经超出 Int64 的常用读数范围。
//  3. 中文"二 / 两"：
//     本模块做的是"读数字"，不是"数量 + 量词"。因此统一用"二"（二百、二千、
//     二万），不生成"两百""两万"这类量词搭配。需要口语化量词的场景属于业务
//     文案，应当在调用侧改写，而不是让一个纯数字读法模块去猜量词。
//  4. 财务大写不做口语缩写：
//     普通基数里"一十 → 十"的缩写（10 读"十"）在票据上是不允许的，财务体
//     必须写"壹拾"。原因见下面的 ToChineseFinancial 注释。
//
//  用法
//  --------------------------------------------------------------------------
//      using ASL::Globalization::NumberSpelling;
//      NumberSpelling::ToEnglish(12345);         // "twelve thousand three hundred and forty-five"
//      NumberSpelling::ToEnglishOrdinal(21);     // "twenty-first"
//      NumberSpelling::ToChinese(12345);         // "一万二千三百四十五"
//      NumberSpelling::ToChineseFinancial(12345); // "壹万贰仟叁佰肆拾伍"
//      NumberSpelling::ToEnglishDecimal(12.5);   // "twelve point five"
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>

namespace ASL::Globalization
{
    namespace Implementation
    {
        // --------------------------------------------------------------------
        //  英语词表
        // --------------------------------------------------------------------

        /// <summary>0..19 的基数词。0 也放进来，小数逐位朗读时要用到。</summary>
        inline constexpr const char* EnglishUnderTwenty[] = {
            "zero", "one", "two", "three", "four", "five", "six", "seven",
            "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen",
            "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"};

        /// <summary>十位词；下标即十位数（0、1 留空，避免用值/10 时越界判断）。</summary>
        inline constexpr const char* EnglishTens[] = {
            "", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy",
            "eighty", "ninety"};

        /// <summary>
        /// 千分位组名，下标即组号（组 n 的权是 10^(3n)）。
        /// </summary>
        /// <remarks>
        /// 需求只要求到 trillion（10^12），但 Int64 最大 9.2×10^18 需要第 6 组，
        /// 所以补上 quadrillion / quintillion；UInt64 上限 1.8×10^19 也刚好落在
        /// quintillion 内，7 个名字够用。
        /// </remarks>
        inline constexpr const char* EnglishScales[] = {
            "", "thousand", "million", "billion", "trillion", "quadrillion",
            "quintillion"};

        /// <summary>组名的个数（也是 UInt64 十进制下最多需要的组数）。</summary>
        inline constexpr UInt32 EnglishScaleCount = 7;

        /// <summary>十的幂（0..3），用于从一节里取千 / 百 / 十 / 个位。</summary>
        inline constexpr UInt32 DecimalPlaceValues[] = {1, 10, 100, 1000};

        /// <summary>
        /// 英语序数词的不规则形式；表外的词一律按 y→ieth 或 +th 处理。
        /// </summary>
        /// <remarks>
        /// 只有这 7 个词不能靠后缀规则得到：one/two/three 完全不规则，
        /// five→fifth、eight→eighth、nine→ninth 改了词干，twelve→twelfth
        /// 同时改了词干与后缀（ve → f）。
        /// </remarks>
        inline constexpr const char* EnglishIrregularOrdinals[][2] = {
            {"one", "first"},     {"two", "second"},   {"three", "third"},
            {"five", "fifth"},    {"eight", "eighth"}, {"nine", "ninth"},
            {"twelve", "twelfth"}};

        // --------------------------------------------------------------------
        //  中文词表
        // --------------------------------------------------------------------

        /// <summary>中文口语数字（0..9）。</summary>
        inline constexpr const char* ChineseDigits[] = {
            "零", "一", "二", "三", "四", "五", "六", "七", "八", "九"};

        /// <summary>中文财务大写数字（0..9）。</summary>
        inline constexpr const char* ChineseFinancialDigits[] = {
            "零", "壹", "贰", "叁", "肆", "伍", "陆", "柒", "捌", "玖"};

        /// <summary>节内位名，下标即位号（0 个位、1 十、2 百、3 千）。</summary>
        inline constexpr const char* ChinesePlaces[] = {"", "十", "百", "千"};

        /// <summary>节内位名的财务大写形式。</summary>
        inline constexpr const char* ChineseFinancialPlaces[] = {"", "拾", "佰", "仟"};

        /// <summary>万位单位；财务体与口语体同形（简体不写"萬"）。</summary>
        inline constexpr const char* ChineseMyriad = "万";

        /// <summary>
        /// 亿节后缀，下标即亿节号（节 n 的权是 10^(8n)）。
        /// 亿节号直接决定"亿"重复几次：10^8 → "亿"，10^16 → "亿亿"。
        /// 采用 8 位一节的理由见文件头"约定 2"。
        /// </summary>
        inline constexpr const char* ChineseBillionSuffixes[] = {"", "亿", "亿亿"};

        /// <summary>亿节个数：Int64 最大 9.2×10^18 只有 19 位，3 节足够。</summary>
        inline constexpr UInt32 ChineseBillionSectionCount = 3;

        /// <summary>一个亿节覆盖的数值跨度（10^8）。</summary>
        inline constexpr UInt32 ChineseBillionSectionSpan = 100000000;

        /// <summary>一个亿节里"万"以下的部分跨度（10^4）。</summary>
        inline constexpr UInt32 ChineseMyriadSpan = 10000;

        /// <summary>一个亿节里千位以上才算"没缺高位"，低于此值要补"零"。</summary>
        inline constexpr UInt32 ChineseBillionSectionMinimum = 10000000;

        /// <summary>小数最多支持的位数。</summary>
        /// <remarks>
        /// double 只有约 15~17 位有效数字，6 位小数已经能覆盖货币、汇率、赔率
        /// 等常见场景；再多的位只是把二进制噪声读出来。
        /// </remarks>
        inline constexpr UInt32 MaxFractionDigits = 6;

        // --------------------------------------------------------------------
        //  公共小工具
        // --------------------------------------------------------------------

        /// <summary>取 Int64 的绝对值并以无符号返回。</summary>
        /// <param name="value">任意 Int64，包括 INT64_MIN。</param>
        /// <returns>绝对值。</returns>
        /// <remarks>
        /// 不能直接写 <c>-value</c>：INT64_MIN 的相反数无法用 Int64 表示，
        /// 那是有符号溢出的未定义行为。先 +1 再取负，最后补回 1，全程不溢出。
        /// </remarks>
        [[nodiscard]] inline UInt64 MagnitudeOf(Int64 value) noexcept
        {
            return value < 0
                       ? static_cast<UInt64>(-(value + 1)) + 1
                       : static_cast<UInt64>(value);
        }

        // --------------------------------------------------------------------
        //  英语基数
        // --------------------------------------------------------------------

        /// <summary>追加 1..99 的英语基数词。</summary>
        /// <param name="text">输出串，直接追加在尾部。</param>
        /// <param name="value">取值 1..99；调用方负责保证范围。</param>
        inline void AppendEnglishBelowHundred(String& text, UInt32 value)
        {
            if (value < 20)
            {
                text += EnglishUnderTwenty[value];
                return;
            }
            text += EnglishTens[value / 10];
            if (value % 10 != 0)
            {
                // 21..99 的连字符：英语正字法要求 "twenty-one" 连写，
                // 写成 "twenty one" 在英美都被视为拼写错误。
                text += '-';
                text += EnglishUnderTwenty[value % 10];
            }
        }

        /// <summary>追加 1..999 的英语基数词（不含更高位的组名）。</summary>
        /// <param name="text">输出串。</param>
        /// <param name="value">取值 1..999。</param>
        /// <remarks>
        /// 整百不加 and（100 → "one hundred"），有零头才加（101 →
        /// "one hundred and one"）。这条规则对每一个三位组都成立，所以
        /// 12345 中间的 "three hundred and forty-five" 自带一个 and。
        /// </remarks>
        inline void AppendEnglishGroup(String& text, UInt32 value)
        {
            if (value < 100)
            {
                AppendEnglishBelowHundred(text, value);
                return;
            }
            text += EnglishUnderTwenty[value / 100];
            text += " hundred";
            const UInt32 remainder = value % 100;
            if (remainder != 0)
            {
                text += " and ";
                AppendEnglishBelowHundred(text, remainder);
            }
        }

        /// <summary>把无符号数读成英语基数词（不含符号前缀）。</summary>
        /// <param name="magnitude">数值，0..UInt64 上限。</param>
        /// <returns>如 "twelve thousand three hundred and forty-five"。</returns>
        /// <remarks>
        /// 组间 "and" 的规则见文件头"约定 1"：只有最靠后的非零组、
        /// 且该组小于 100、且前面还有更高组时，才补一个 "and"。
        /// </remarks>
        [[nodiscard]] inline String BuildEnglishCardinal(UInt64 magnitude)
        {
            if (magnitude == 0)
            {
                return String("zero");
            }

            // 三位一组，低位在前。UInt64 最多 20 位十进制，7 组足够。
            UInt32 groups[EnglishScaleCount] = {};
            UInt32 groupCount = 0;
            UInt64 remaining = magnitude;
            while (remaining != 0)
            {
                groups[groupCount] = static_cast<UInt32>(remaining % 1000);
                ++groupCount;
                remaining /= 1000;
            }

            // 最靠右（最低位）的非零组：只有它可能触发组间的 "and"。
            // 注意是"最靠右"而不是"最靠左"——读数从高位往低位走，最后落到
            // 的就是最低的那个非零组。
            UInt32 lastNonZero = 0;
            for (UInt32 i = 0; i < groupCount; ++i)
            {
                if (groups[i] != 0)
                {
                    lastNonZero = i;
                    break;
                }
            }

            String text;
            for (UInt32 offset = groupCount; offset > 0; --offset)
            {
                const UInt32 index = offset - 1;
                const UInt32 value = groups[index];
                if (value == 0)
                {
                    // 空组不读词，也不留位置；它造成的"零"由下一组的 and 体现。
                    continue;
                }
                if (!text.IsEmpty())
                {
                    text += ' ';
                }
                if (index == lastNonZero && (lastNonZero + 1 < groupCount) && value < 100)
                {
                    // 末尾非零组 < 100 且它上面还有更高的非零组 → 补 "and"
                    // （约定 1）。两个附加条件缺一不可：没有更高组时
                    // 7 不能读成 "and seven"，1000 不能读成 "and one thousand"。
                    text += "and ";
                }
                AppendEnglishGroup(text, value);
                if (index != 0)
                {
                    text += ' ';
                    text += EnglishScales[index];
                }
            }
            return text;
        }

        // --------------------------------------------------------------------
        //  英语序数
        // --------------------------------------------------------------------

        /// <summary>把单个基数词改写成序数词。</summary>
        /// <param name="word">一个基数词，如 "one"、"twenty"、"hundred"。</param>
        /// <returns>对应的序数词。</returns>
        inline String ToOrdinalWord(const String& word)
        {
            for (const auto& entry : EnglishIrregularOrdinals)
            {
                if (word == entry[0])
                {
                    return String(entry[1]);
                }
            }
            if (!word.IsEmpty() && word[word.Length() - 1] == 'y')
            {
                // twenty → twentieth：以 y 结尾的十位词去 y 加 ieth，
                // 否则会得到 "twentyth" 这种不存在的拼写。
                return word.SubString(0, word.Length() - 1) + "ieth";
            }
            // 其余（four、hundred、thousand、million、zero…）直接加 th。
            return word + "th";
        }

        /// <summary>把一整串基数词的最后"一个词"改写成序数词。</summary>
        /// <param name="cardinal">完整的基数词串，如 "one hundred and twenty-one"。</param>
        /// <returns>序数词串，如 "one hundred and twenty-first"。</returns>
        /// <remarks>
        /// 英语只把最后一个词变序数（one hundred and twenty-first），前面的
        /// 词保持基数形式。复合十位 "twenty-one" 是一个词但含连字符，真正的
        /// 词干在连字符之后，所以要再定位一次连字符。
        /// </remarks>
        [[nodiscard]] inline String OrdinalizeLastWord(const String& cardinal)
        {
            const SizeType space = cardinal.LastIndexOf(' ');
            const SizeType wordStart = (space == InvalidIndex) ? 0 : space + 1;
            const String head = cardinal.SubString(0, wordStart);   // 含分隔空格
            const String tail = cardinal.SubString(wordStart);

            const SizeType hyphen = tail.LastIndexOf('-');
            const SizeType lastStart = (hyphen == InvalidIndex) ? 0 : hyphen + 1;
            const String prefix = tail.SubString(0, lastStart);     // 含连字符
            const String last = tail.SubString(lastStart);
            return head + prefix + ToOrdinalWord(last);
        }

        // --------------------------------------------------------------------
        //  中文基数 / 财务大写
        // --------------------------------------------------------------------

        /// <summary>追加"万"以下一节（1..9999）的读法。</summary>
        /// <param name="text">输出串。</param>
        /// <param name="value">取值 1..9999。</param>
        /// <param name="digits">数字词表（口语或财务）。</param>
        /// <param name="places">位名词表（口语或财务）。</param>
        /// <remarks>
        /// 零的省略规则在这里落地：只有"前面已经读过数字"且"后面还有非零
        /// 数字"时才补一个"零"。于是 1001 → "一千零一"（不是"一千零零一"），
        /// 1010 → "一千零一十"，1000 → "一千"（末尾零不读）。
        /// </remarks>
        inline void AppendChineseSection(String& text, UInt32 value,
                                         const char* const* digits,
                                         const char* const* places)
        {
            bool started = false;
            // 连续零只读一个：空位先把"待补零"记下来，真正遇到非零数字时才
            // 写出去。1001 因此是"一千零一"，而不会读成"一千零零一"。
            bool zeroPending = false;
            for (UInt32 offset = 4; offset > 0; --offset)
            {
                const UInt32 place = offset - 1;
                const UInt32 digit = (value / DecimalPlaceValues[place]) % 10;
                if (digit == 0)
                {
                    if (started && (value % DecimalPlaceValues[place]) != 0)
                    {
                        zeroPending = true;
                    }
                    continue;
                }
                if (zeroPending)
                {
                    text += digits[0];
                    zeroPending = false;
                }
                text += digits[digit];
                text += places[place];
                started = true;
            }
        }

        /// <summary>追加一个亿节（1..99999999）的读法，节内的"万"在这里展开。</summary>
        /// <param name="text">输出串。</param>
        /// <param name="value">取值 1..99999999。</param>
        /// <param name="digits">数字词表（口语或财务）。</param>
        /// <param name="places">位名词表（口语或财务）。</param>
        /// <remarks>
        /// 亿节内部先读万位以上，再读"万"，最后读万位以下。万位以下不足四位
        /// 时要补"零"（10001 → "一万零一"）；不足三位（如 10010 的 0010）
        /// 也只要一个"零"，由 AppendChineseSection 保证。
        /// </remarks>
        inline void AppendChineseBillionSection(String& text, UInt32 value,
                                                const char* const* digits,
                                                const char* const* places)
        {
            const UInt32 high = value / ChineseMyriadSpan;
            const UInt32 low = value % ChineseMyriadSpan;
            if (high == 0)
            {
                AppendChineseSection(text, low, digits, places);
                return;
            }
            AppendChineseSection(text, high, digits, places);
            text += ChineseMyriad;
            if (low == 0)
            {
                return;
            }
            // 万位以下的高位缺位要补零：10001 → "一万零一"，11000 → "一万一千"
            // （low = 1000 已经占满千位，不需要零）。
            if (low < 1000)
            {
                text += digits[0];
            }
            AppendChineseSection(text, low, digits, places);
        }

        /// <summary>把无符号数读成中文（口语基数或财务大写）。</summary>
        /// <param name="magnitude">数值，0..UInt64 上限。</param>
        /// <param name="financial">true 用财务大写字形，false 用口语字形。</param>
        /// <returns>如 "一万二千三百四十五" / "壹万贰仟叁佰肆拾伍"。</returns>
        /// <remarks>
        /// 按 8 位一节（亿节）拆分，节内再按"万"读，因此 1,2345,6789,0123 读作
        /// "一万二千三百四十五亿六千七百八十九万零一百二十三"——与日常口语一致；
        /// 若改成 4 位一节（万/亿/万亿/亿亿）会读成"一万亿二千三百四十五亿…"，
        /// 同一个数出现两个"亿"，反而不像中文。10^12 仍读"一万亿"（亿节内的
        /// 一万 + 亿），10^16 读"一亿亿"（亿节号 2 → "亿"重复两次），与文件头
        /// "约定 2"一致。口语体最后把开头的"一十"缩成"十"，财务体不缩写。
        /// </remarks>
        [[nodiscard]] inline String BuildChinese(UInt64 magnitude, bool financial)
        {
            const char* const* digits = financial ? ChineseFinancialDigits : ChineseDigits;
            const char* const* places = financial ? ChineseFinancialPlaces : ChinesePlaces;

            if (magnitude == 0)
            {
                return String(digits[0]);
            }

            // 八位一节，低位在前。UInt64 最多 20 位十进制，3 节足够。
            UInt32 sections[ChineseBillionSectionCount] = {};
            UInt32 sectionCount = 0;
            UInt64 remaining = magnitude;
            while (remaining != 0)
            {
                sections[sectionCount] = static_cast<UInt32>(remaining % ChineseBillionSectionSpan);
                ++sectionCount;
                remaining /= ChineseBillionSectionSpan;
            }

            String text;
            // 中间出现整节为零时，等下一个非零节出现再补一个"零"，
            // 这样连续多个空节（一亿零一）也只会读一个"零"。
            bool zeroPending = false;
            for (UInt32 offset = sectionCount; offset > 0; --offset)
            {
                const UInt32 index = offset - 1;
                const UInt32 value = sections[index];
                if (value == 0)
                {
                    if (!text.IsEmpty())
                    {
                        zeroPending = true;
                    }
                    continue;
                }
                // 补零的两种来源：跳过了整节（zeroPending），
                // 或本节高位缺位——不足八位即千万位是空的（10001 的亿节是 00010001）。
                if (!text.IsEmpty() && (zeroPending || value < ChineseBillionSectionMinimum))
                {
                    text += digits[0];
                }
                zeroPending = false;
                AppendChineseBillionSection(text, value, digits, places);
                text += ChineseBillionSuffixes[index];
            }

            // 口语基数：整串以"一十"开头时读作"十"（十、十一、十万、十亿…）。
            // 只处理开头：后面各节必须保留"一十"，10010 要读"一万零一十"，
            // 若全局替换会变成错误的"一万零十"。"一"在 UTF-8 里占 3 字节，
            // 去掉它就剩下"十…"。
            if (!financial && text.StartsWith("一十"))
            {
                text = text.SubString(3);
            }
            return text;
        }

        // --------------------------------------------------------------------
        //  英语小数
        // --------------------------------------------------------------------

        /// <summary>逐位朗读小数部分，并抹掉尾随零。</summary>
        /// <param name="fractionValue">小数部分的定点整数表示（如 0.50 → 50）。</param>
        /// <param name="digitCount">小数位数（含前导零，如 0.05 → 2）。</param>
        /// <returns>如 "five"、"one four"；全零时返回空串。</returns>
        /// <remarks>
        /// 12.50 应读 "twelve point five" 而不是 "twelve point five zero"：
        /// 口语里不会把补位的零读出来。所以先补足位数，再从尾部删零。
        /// </remarks>
        [[nodiscard]] inline String SpellFractionDigits(UInt64 fractionValue, UInt32 digitCount)
        {
            char buffer[MaxFractionDigits] = {};
            UInt64 remaining = fractionValue;
            for (UInt32 i = digitCount; i > 0; --i)
            {
                buffer[i - 1] = static_cast<char>('0' + (remaining % 10));
                remaining /= 10;
            }

            UInt32 length = digitCount;
            while (length > 0 && buffer[length - 1] == '0')
            {
                --length;
            }

            String text;
            for (UInt32 i = 0; i < length; ++i)
            {
                if (i != 0)
                {
                    text += ' ';
                }
                text += EnglishUnderTwenty[static_cast<UInt32>(buffer[i] - '0')];
            }
            return text;
        }
    }  // namespace Implementation

    /// <summary>数字的自然语言读法（英语 / 中文，基数 / 序数 / 财务大写）。</summary>
    class NumberSpelling final
    {
    public:
        /// <summary>英语基数词（英式，含 "and"）。</summary>
        /// <param name="value">任意 64 位有符号整数。</param>
        /// <returns>如 12345 → "twelve thousand three hundred and forty-five"。</returns>
        /// <remarks>
        /// 负数加 "minus " 前缀；组间 "and" 的规则见文件头"约定 1"。
        /// </remarks>
        [[nodiscard]] static String ToEnglish(Int64 value)
        {
            String text;
            if (value < 0)
            {
                text += "minus ";
            }
            text += Implementation::BuildEnglishCardinal(Implementation::MagnitudeOf(value));
            return text;
        }

        /// <summary>英语序数词。</summary>
        /// <param name="value">任意 64 位有符号整数。</param>
        /// <returns>如 21 → "twenty-first"、1000 → "one thousandth"。</returns>
        /// <remarks>
        /// 先取基数词，再把最后一个词改成序数形式：大数只有末词变化
        /// （"one hundred and twenty-first"），前面的词保持基数。
        /// 负数读作 "minus …"，末词同样变序数（-5 → "minus fifth"）。
        /// </remarks>
        [[nodiscard]] static String ToEnglishOrdinal(Int64 value)
        {
            return Implementation::OrdinalizeLastWord(ToEnglish(value));
        }

        /// <summary>中文基数词（简体口语）。</summary>
        /// <param name="value">任意 64 位有符号整数。</param>
        /// <returns>如 12345 → "一万二千三百四十五"。</returns>
        /// <remarks>
        /// 负数前缀"负"；末尾零不读、连续零只读一个；开头"一十"缩成"十"；
        /// 统一用"二"不生成"两百"（见文件头"约定 3"）。
        /// </remarks>
        [[nodiscard]] static String ToChinese(Int64 value)
        {
            String text;
            if (value < 0)
            {
                text += "负";
            }
            text += Implementation::BuildChinese(Implementation::MagnitudeOf(value), false);
            return text;
        }

        /// <summary>中文财务大写（票据金额写法）。</summary>
        /// <param name="value">任意 64 位有符号整数。</param>
        /// <returns>如 12345 → "壹万贰仟叁佰肆拾伍"。</returns>
        /// <remarks>
        /// 财务体与口语体只有字形不同，零的省略规则完全一致（10001 →
        /// "壹万零壹"）。但 10 必须写"壹拾"而不是"拾"：票据首位若是空的，
        /// "拾元"前面添一笔就能改成"贰拾元"，"壹拾元"没有这个空间——这正是
        /// 大写金额存在的目的，所以财务体不做"一十 → 十"的缩写。
        /// </remarks>
        [[nodiscard]] static String ToChineseFinancial(Int64 value)
        {
            String text;
            if (value < 0)
            {
                text += "负";
            }
            text += Implementation::BuildChinese(Implementation::MagnitudeOf(value), true);
            return text;
        }

        /// <summary>带小数的英语读法（整数部分按基数词，小数部分逐位朗读）。</summary>
        /// <param name="value">浮点数。</param>
        /// <param name="fractionDigits">保留的小数位数，0..6，默认 2。</param>
        /// <returns>如 12.5 → "twelve point five"、3.14 → "three point one four"。</returns>
        /// <remarks>
        /// 小数部分按位数四舍五入后逐位朗读，并去掉尾随零；因此 12.5 与
        /// 12.50 都读 "twelve point five"。超过 6 位的小数被截到 6 位，
        /// 因为 double 的有效数字本来就不足以支撑更长的读数。
        /// 非有限值无法用词读出，返回 "not a number" / "infinity" /
        /// "minus infinity"，而不是抛出异常——读数是展示层工具，调用方
        /// 不该为了一个 NaN 去写 try/catch。
        /// </remarks>
        [[nodiscard]] static String ToEnglishDecimal(Float64 value, UInt32 fractionDigits = 2)
        {
            if (std::isnan(value))
            {
                return String("not a number");
            }
            if (std::isinf(value))
            {
                return value < 0 ? String("minus infinity") : String("infinity");
            }

            const bool negative = value < 0;
            const Float64 magnitude = std::fabs(value);
            const UInt32 requested = fractionDigits > Implementation::MaxFractionDigits
                                         ? Implementation::MaxFractionDigits
                                         : fractionDigits;

            // 整数部分夹到 Int64 上限：double → 超范围整数的转换是未定义行为。
            const Float64 integral = std::floor(magnitude);
            constexpr Float64 Int64Limit = 9223372036854775807.0;
            UInt64 integerPart = integral >= Int64Limit
                                     ? static_cast<UInt64>(9223372036854775807LL)
                                     : static_cast<UInt64>(integral);

            UInt64 fractionPart = 0;
            // 超过 1e15 的 double 已无法保留小数位（2^53 定律），此时读小数
            // 只会把二进制噪声念出来，干脆当作没有小数部分。
            if (integral < 1.0e15)
            {
                Float64 scale = 1.0;
                for (UInt32 i = 0; i < requested; ++i)
                {
                    scale *= 10.0;
                }
                UInt64 scaled = static_cast<UInt64>(
                    std::llround((magnitude - integral) * scale));
                const UInt64 scaleInteger = static_cast<UInt64>(scale);
                if (scaled >= scaleInteger)
                {
                    // 四舍五入把小数进到了整数位（9.999 保留两位 → 10.00）。
                    scaled -= scaleInteger;
                    ++integerPart;
                }
                fractionPart = scaled;
            }

            String text;
            if (negative)
            {
                text += "minus ";
            }
            text += ToEnglish(static_cast<Int64>(integerPart));
            if (fractionPart != 0)
            {
                text += " point ";
                text += Implementation::SpellFractionDigits(fractionPart, requested);
            }
            return text;
        }
    };
}  // namespace ASL::Globalization
