#pragma once

// ============================================================================
//  ASL/Text/Slugify.h
//  Slugify —— 把任意文本压成 ASCII slug（URL / 文件名 / 锚点标识）
//
//  能力
//  --------------------------------------------------------------------------
//    * Slugify::Create —— 一次扫描，输出只含 [a-z0-9] 与分隔符的 ASCII slug；
//    * 拉丁扩展字母按静态表转写为 ASCII（à→a、ß→ss、æ→ae、œ→oe ...）；
//    * 连续的非 ASCII 字母数字（含标点、空白、CJK）折叠为一个分隔符；
//    * 可选长度上限，超长时截断并去掉尾部分隔符。
//
//  ASCII slug 语义（明确说明）
//  --------------------------------------------------------------------------
//  本工具只产出 ASCII。中文、日文、韩文、西里尔、希腊等非拉丁文字**默认
//  丢弃**（与标点同等对待，仅留下一个折叠后的分隔符）。这是 slug 的常见
//  工程约定——URL 片段要能被任意客户端稳定比较。需要保留原文（拼音化、
//  Percent-Encoding、或直接使用 Unicode slug）属于业务层职责，本文件不做。
//
//  实现约定
//  --------------------------------------------------------------------------
//    * 不使用正则表达式；转写用升序静态表 + 二分查找；
//    * UTF-8 解码在本文件内手写最小实现（见 DecodeUtf8 的注释），
//      因此只依赖 ../Core/Types.h 与 ../String.h，不拉入 Text/Unicode.h
//      背后的 Collections / Encoding 依赖链；
//    * 不抛业务异常；空输入、全符号输入都返回空串（仅分配失败由 String
//      自身传播 std::bad_alloc）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    // ========================================================================
    //  SlugifyOptions
    // ========================================================================
    /// <summary>slug 生成选项；默认值等价于"小写、连字符分隔、转写拉丁扩展字母、最多 80 字符"。</summary>
    struct SlugifyOptions final
    {
        /// <summary>分隔符；为 '\0' 时按 '-' 处理（避免把 NUL 写进字符串正文）。</summary>
        char Separator = '-';
        /// <summary>是否把 ASCII 大写字母转为小写；只影响 ASCII，不影响分隔符。</summary>
        bool Lowercase = true;
        /// <summary>是否把拉丁扩展字母转写为 ASCII（à→a、ß→ss、æ→ae ...）。</summary>
        bool Transliterate = true;
        /// <summary>最大长度（字节数，输出恒为 ASCII 故等于字符数）；0 表示不限。</summary>
        SizeType MaxLength = 80;
        /// <summary>
        /// 是否剥离变音符号（é→e、ü→u 等）。
        /// </summary>
        /// <remarks>
        /// 与 <see cref="Transliterate"/> 合并语义：两者共用同一张转写表，
        /// 任一为 true 即启用查表，二者都为 false 时非 ASCII 字母一律丢弃。
        /// 分开保留两个开关是为了让调用方的意图可读，行为上没有差异。
        /// </remarks>
        bool StripDiacritics = true;
    };

    // ========================================================================
    //  Slugify
    // ========================================================================
    /// <summary>ASCII slug 生成器；全部为静态函数，无状态且线程安全。</summary>
    class Slugify final
    {
    private:
        /// <summary>转写表条目：一个码点 → 一段 ASCII 替换文本（不含结尾 '\0' 以外的内容）。</summary>
        struct TransliterationEntry final
        {
            /// <summary>被转写的 Unicode 码点。</summary>
            UInt32 CodePoint;
            /// <summary>替换后的 ASCII 文本（大小写与被转写字符保持一致）。</summary>
            const char* Replacement;
        };

        /// <summary>
        /// 拉丁补充区（U+00C0..U+00FF）与拉丁扩展 A 区（U+0100..U+017F）的转写表。
        /// </summary>
        /// <remarks>
        /// 表按 <c>CodePoint</c> 严格升序排列，供 <see cref="LookupTransliteration"/>
        /// 二分查找。非字母的码点（×、÷ 等）不入表，落到"丢弃"分支。
        /// </remarks>
        static constexpr TransliterationEntry TransliterationTable[] =
        {
            // ---- Latin-1 Supplement：大写 ----
            { 0x00C0, "A" },  // À
            { 0x00C1, "A" },  // Á
            { 0x00C2, "A" },  // Â
            { 0x00C3, "A" },  // Ã
            { 0x00C4, "A" },  // Ä
            { 0x00C5, "A" },  // Å
            { 0x00C6, "AE" }, // Æ
            { 0x00C7, "C" },  // Ç
            { 0x00C8, "E" },  // È
            { 0x00C9, "E" },  // É
            { 0x00CA, "E" },  // Ê
            { 0x00CB, "E" },  // Ë
            { 0x00CC, "I" },  // Ì
            { 0x00CD, "I" },  // Í
            { 0x00CE, "I" },  // Î
            { 0x00CF, "I" },  // Ï
            { 0x00D0, "D" },  // Ð
            { 0x00D1, "N" },  // Ñ
            { 0x00D2, "O" },  // Ò
            { 0x00D3, "O" },  // Ó
            { 0x00D4, "O" },  // Ô
            { 0x00D5, "O" },  // Õ
            { 0x00D6, "O" },  // Ö
            { 0x00D8, "O" },  // Ø
            { 0x00D9, "U" },  // Ù
            { 0x00DA, "U" },  // Ú
            { 0x00DB, "U" },  // Û
            { 0x00DC, "U" },  // Ü
            { 0x00DD, "Y" },  // Ý
            { 0x00DE, "TH" }, // Þ
            { 0x00DF, "ss" }, // ß

            // ---- Latin-1 Supplement：小写 ----
            { 0x00E0, "a" },  // à
            { 0x00E1, "a" },  // á
            { 0x00E2, "a" },  // â
            { 0x00E3, "a" },  // ã
            { 0x00E4, "a" },  // ä
            { 0x00E5, "a" },  // å
            { 0x00E6, "ae" }, // æ
            { 0x00E7, "c" },  // ç
            { 0x00E8, "e" },  // è
            { 0x00E9, "e" },  // é
            { 0x00EA, "e" },  // ê
            { 0x00EB, "e" },  // ë
            { 0x00EC, "i" },  // ì
            { 0x00ED, "i" },  // í
            { 0x00EE, "i" },  // î
            { 0x00EF, "i" },  // ï
            { 0x00F0, "d" },  // ð
            { 0x00F1, "n" },  // ñ
            { 0x00F2, "o" },  // ò
            { 0x00F3, "o" },  // ó
            { 0x00F4, "o" },  // ô
            { 0x00F5, "o" },  // õ
            { 0x00F6, "o" },  // ö
            { 0x00F8, "o" },  // ø
            { 0x00F9, "u" },  // ù
            { 0x00FA, "u" },  // ú
            { 0x00FB, "u" },  // û
            { 0x00FC, "u" },  // ü
            { 0x00FD, "y" },  // ý
            { 0x00FE, "th" }, // þ
            { 0x00FF, "y" },  // ÿ

            // ---- Latin Extended-A ----
            { 0x0100, "A" },  // Ā
            { 0x0101, "a" },  // ā
            { 0x0102, "A" },  // Ă
            { 0x0103, "a" },  // ă
            { 0x0104, "A" },  // Ą
            { 0x0105, "a" },  // ą
            { 0x0106, "C" },  // Ć
            { 0x0107, "c" },  // ć
            { 0x0108, "C" },  // Ĉ
            { 0x0109, "c" },  // ĉ
            { 0x010A, "C" },  // Ċ
            { 0x010B, "c" },  // ċ
            { 0x010C, "C" },  // Č
            { 0x010D, "c" },  // č
            { 0x010E, "D" },  // Ď
            { 0x010F, "d" },  // ď
            { 0x0110, "D" },  // Đ
            { 0x0111, "d" },  // đ
            { 0x0112, "E" },  // Ē
            { 0x0113, "e" },  // ē
            { 0x0114, "E" },  // Ĕ
            { 0x0115, "e" },  // ĕ
            { 0x0116, "E" },  // Ė
            { 0x0117, "e" },  // ė
            { 0x0118, "E" },  // Ę
            { 0x0119, "e" },  // ę
            { 0x011A, "E" },  // Ě
            { 0x011B, "e" },  // ě
            { 0x011C, "G" },  // Ĝ
            { 0x011D, "g" },  // ĝ
            { 0x011E, "G" },  // Ğ
            { 0x011F, "g" },  // ğ
            { 0x0120, "G" },  // Ġ
            { 0x0121, "g" },  // ġ
            { 0x0122, "G" },  // Ģ
            { 0x0123, "g" },  // ģ
            { 0x0124, "H" },  // Ĥ
            { 0x0125, "h" },  // ĥ
            { 0x0126, "H" },  // Ħ
            { 0x0127, "h" },  // ħ
            { 0x0128, "I" },  // Ĩ
            { 0x0129, "i" },  // ĩ
            { 0x012A, "I" },  // Ī
            { 0x012B, "i" },  // ī
            { 0x012C, "I" },  // Ĭ
            { 0x012D, "i" },  // ĭ
            { 0x012E, "I" },  // Į
            { 0x012F, "i" },  // į
            { 0x0130, "I" },  // İ
            { 0x0131, "i" },  // ı
            { 0x0132, "IJ" }, // Ĳ
            { 0x0133, "ij" }, // ĳ
            { 0x0134, "J" },  // Ĵ
            { 0x0135, "j" },  // ĵ
            { 0x0136, "K" },  // Ķ
            { 0x0137, "k" },  // ķ
            { 0x0138, "k" },  // ĸ
            { 0x0139, "L" },  // Ĺ
            { 0x013A, "l" },  // ĺ
            { 0x013B, "L" },  // Ļ
            { 0x013C, "l" },  // ļ
            { 0x013D, "L" },  // Ľ
            { 0x013E, "l" },  // ľ
            { 0x013F, "L" },  // Ŀ
            { 0x0140, "l" },  // ŀ
            { 0x0141, "L" },  // Ł
            { 0x0142, "l" },  // ł
            { 0x0143, "N" },  // Ń
            { 0x0144, "n" },  // ń
            { 0x0145, "N" },  // Ņ
            { 0x0146, "n" },  // ņ
            { 0x0147, "N" },  // Ň
            { 0x0148, "n" },  // ň
            { 0x0149, "n" },  // ŉ
            { 0x014A, "N" },  // Ŋ
            { 0x014B, "n" },  // ŋ
            { 0x014C, "O" },  // Ō
            { 0x014D, "o" },  // ō
            { 0x014E, "O" },  // Ŏ
            { 0x014F, "o" },  // ŏ
            { 0x0150, "O" },  // Ő
            { 0x0151, "o" },  // ő
            { 0x0152, "OE" }, // Œ
            { 0x0153, "oe" }, // œ
            { 0x0154, "R" },  // Ŕ
            { 0x0155, "r" },  // ŕ
            { 0x0156, "R" },  // Ŗ
            { 0x0157, "r" },  // ŗ
            { 0x0158, "R" },  // Ř
            { 0x0159, "r" },  // ř
            { 0x015A, "S" },  // Ś
            { 0x015B, "s" },  // ś
            { 0x015C, "S" },  // Ŝ
            { 0x015D, "s" },  // ŝ
            { 0x015E, "S" },  // Ş
            { 0x015F, "s" },  // ş
            { 0x0160, "S" },  // Š
            { 0x0161, "s" },  // š
            { 0x0162, "T" },  // Ţ
            { 0x0163, "t" },  // ţ
            { 0x0164, "T" },  // Ť
            { 0x0165, "t" },  // ť
            { 0x0166, "T" },  // Ŧ
            { 0x0167, "t" },  // ŧ
            { 0x0168, "U" },  // Ũ
            { 0x0169, "u" },  // ũ
            { 0x016A, "U" },  // Ū
            { 0x016B, "u" },  // ū
            { 0x016C, "U" },  // Ŭ
            { 0x016D, "u" },  // ŭ
            { 0x016E, "U" },  // Ů
            { 0x016F, "u" },  // ů
            { 0x0170, "U" },  // Ű
            { 0x0171, "u" },  // ű
            { 0x0172, "U" },  // Ų
            { 0x0173, "u" },  // ų
            { 0x0174, "W" },  // Ŵ
            { 0x0175, "w" },  // ŵ
            { 0x0176, "Y" },  // Ŷ
            { 0x0177, "y" },  // ŷ
            { 0x0178, "Y" },  // Ÿ
            { 0x0179, "Z" },  // Ź
            { 0x017A, "z" },  // ź
            { 0x017B, "Z" },  // Ż
            { 0x017C, "z" },  // ż
            { 0x017D, "Z" },  // Ž
            { 0x017E, "z" },  // ž
            { 0x017F, "s" },  // ſ
        };

        // --------------------------------------------------------------------
        // 内部工具
        // --------------------------------------------------------------------
        /// <summary>判断是否 ASCII 数字或字母。</summary>
        /// <param name="codePoint">待判断的码点。</param>
        /// <returns>是 ASCII 字母或数字时为 true。</returns>
        [[nodiscard]] static constexpr bool IsAsciiAlnum(UInt32 codePoint) noexcept
        {
            return (codePoint >= '0' && codePoint <= '9')
                || (codePoint >= 'a' && codePoint <= 'z')
                || (codePoint >= 'A' && codePoint <= 'Z');
        }

        /// <summary>把 ASCII 大写字母转为小写；其余字符原样返回。</summary>
        /// <param name="ch">待转换的字符。</param>
        /// <returns>转换结果。</returns>
        [[nodiscard]] static constexpr char ToLowerAscii(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }

        /// <summary>
        /// 解码一个 UTF-8 码点。
        /// </summary>
        /// <param name="text">输入起始位置。</param>
        /// <param name="available">从起始位置起可读的字节数。</param>
        /// <param name="consumed">输出：本次消耗的字节数，恒在 [1, 4] 内。</param>
        /// <returns>解码出的码点；非法序列返回 U+FFFD。</returns>
        /// <remarks>
        /// 手写最小解码器而非复用 Text/Unicode.h 的 <c>Rune::DecodeUtf8</c>：
        /// 后者所在头会连带引入 Collections/List、Span、Encoding 整条依赖链，
        /// 而本文件只需要"读一个码点"。非法 / 截断 / 超长 / 代理区一律返回
        /// U+FFFD 且只消耗 1 字节，保证坏字节不会吞掉后续合法字符，随后在
        /// 主循环里按"非 ASCII → 丢弃"处理。
        /// </remarks>
        [[nodiscard]] static UInt32 DecodeUtf8(const char* text, SizeType available, SizeType& consumed) noexcept
        {
            const auto lead = static_cast<unsigned char>(text[0]);
            if (lead < 0x80)
            {
                consumed = 1;
                return lead;
            }

            SizeType extra = 0;
            UInt32 codePoint = 0;
            if ((lead & 0xE0) == 0xC0)
            {
                extra = 1;
                codePoint = static_cast<UInt32>(lead & 0x1F);
            }
            else if ((lead & 0xF0) == 0xE0)
            {
                extra = 2;
                codePoint = static_cast<UInt32>(lead & 0x0F);
            }
            else if ((lead & 0xF8) == 0xF0)
            {
                extra = 3;
                codePoint = static_cast<UInt32>(lead & 0x07);
            }
            else
            {
                consumed = 1;
                return 0xFFFD;
            }

            if (available <= extra)
            {
                consumed = 1;
                return 0xFFFD;
            }

            for (SizeType i = 1; i <= extra; ++i)
            {
                const auto next = static_cast<unsigned char>(text[i]);
                if ((next & 0xC0) != 0x80)
                {
                    consumed = 1;
                    return 0xFFFD;
                }
                codePoint = (codePoint << 6) | static_cast<UInt32>(next & 0x3F);
            }

            // 拒绝超长编码、超出 Unicode 上界与 UTF-16 代理区
            static constexpr UInt32 MinimumForLength[4] = { 0x00, 0x80, 0x800, 0x10000 };
            if (codePoint < MinimumForLength[extra] || codePoint > 0x10FFFF
                || (codePoint >= 0xD800 && codePoint <= 0xDFFF))
            {
                consumed = 1;
                return 0xFFFD;
            }

            consumed = extra + 1;
            return codePoint;
        }

        /// <summary>在升序转写表中二分查找码点对应的 ASCII 替换文本。</summary>
        /// <param name="codePoint">待查码点。</param>
        /// <returns>命中时返回替换文本，否则返回 nullptr。</returns>
        [[nodiscard]] static const char* LookupTransliteration(UInt32 codePoint) noexcept
        {
            SizeType low = 0;
            SizeType high = sizeof(TransliterationTable) / sizeof(TransliterationTable[0]);
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (TransliterationTable[middle].CodePoint == codePoint)
                {
                    return TransliterationTable[middle].Replacement;
                }
                if (TransliterationTable[middle].CodePoint < codePoint)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return nullptr;
        }

        /// <summary>按需追加一段 ASCII 文本，可选地转成小写。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="ascii">以 '\0' 结尾的 ASCII 文本。</param>
        /// <param name="lowercase">为 true 时把其中的大写字母转成小写。</param>
        static void AppendAscii(String& target, const char* ascii, bool lowercase)
        {
            for (const char* cursor = ascii; *cursor != '\0'; ++cursor)
            {
                target.PushBack(lowercase ? ToLowerAscii(*cursor) : *cursor);
            }
        }

    public:
        /// <summary>详细 slug 结果：文本 + 未截断长度 + 是否发生截断。</summary>
        struct SlugResult final
        {
            /// <summary>最终 slug（已按选项截断）。</summary>
            String Slug;
            /// <summary>截断前的完整长度（字节数）。</summary>
            SizeType FullLength = 0;
            /// <summary>是否因 MaxLength 发生了截断。</summary>
            bool Truncated = false;
        };

        /// <summary>
        /// 把任意 UTF-8 文本转成 ASCII slug。
        /// </summary>
        /// <param name="text">源文本；空串直接得到空串。</param>
        /// <param name="options">生成选项。</param>
        /// <returns>只含 ASCII 字母数字与分隔符的 slug；没有可用字符时为空串。</returns>
        /// <remarks>
        /// 规则：保留 ASCII 字母与数字（<c>Lowercase</c> 时转小写）；其余字符
        /// 转为分隔符，连续分隔符折叠为一个并去掉首尾；截断后同样保证末尾
        /// 不残留分隔符。
        /// </remarks>
        [[nodiscard]] static String Create(StringView text, const SlugifyOptions& options = {})
        {
            String result;
            (void)BuildSlug(text, options, result);
            ApplyLengthLimit(result, options);
            return result;
        }

        /// <summary>生成 slug 并报告未截断长度与是否截断。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="options">生成选项。</param>
        /// <returns>详细结果。</returns>
        [[nodiscard]] static SlugResult CreateDetailed(
            StringView text, const SlugifyOptions& options = {})
        {
            SlugResult info;
            info.FullLength = BuildSlug(text, options, info.Slug);
            ApplyLengthLimit(info.Slug, options);
            info.Truncated = options.MaxLength != 0 && info.FullLength > options.MaxLength;
            return info;
        }

        /// <summary>检查文本是否已经是符合选项的 slug（不转写、不修正）。</summary>
        /// <param name="text">待检查文本。</param>
        /// <param name="options">规则（只看 Separator / Lowercase / MaxLength）。</param>
        /// <returns>完全合规返回 true；空串视为合规。</returns>
        [[nodiscard]] static bool IsSlug(StringView text, const SlugifyOptions& options = {})
        {
            const char separator = options.Separator != '\0' ? options.Separator : '-';
            if (options.MaxLength != 0 && text.Length() > options.MaxLength)
            {
                return false;
            }
            bool previousSeparator = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch == separator)
                {
                    if (index == 0 || previousSeparator || index + 1 == text.Length())
                    {
                        return false;
                    }
                    previousSeparator = true;
                    continue;
                }
                const auto byte = static_cast<unsigned char>(ch);
                if (byte >= 0x80 || !IsAsciiAlnum(byte))
                {
                    return false;
                }
                if (options.Lowercase && byte >= 'A' && byte <= 'Z')
                {
                    return false;
                }
                previousSeparator = false;
            }
            return true;
        }

    private:
        /// <summary>生成未截断的 slug 并返回其长度。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="options">生成选项。</param>
        /// <param name="result">输出 slug。</param>
        /// <returns>未截断的字节长度。</returns>
        static SizeType BuildSlug(StringView text, const SlugifyOptions& options,
                                  String& result)
        {
            if (text.IsEmpty())
            {
                return 0;
            }

            // Separator 为 '\0' 时会往正文里塞 NUL，破坏 CStr 语义，回退到 '-'
            const char separator = options.Separator != '\0' ? options.Separator : '-';
            // 两个开关共用一张表：任一为 true 即启用转写
            const bool transliterate = options.Transliterate || options.StripDiacritics;

            const SizeType reserveHint = (options.MaxLength != 0 && options.MaxLength < text.Length())
                ? options.MaxLength
                : text.Length();
            result.Reserve(reserveHint);

            const char* data = text.Data();
            const SizeType length = text.Length();
            bool separatorPending = false;
            SizeType index = 0;
            while (index < length)
            {
                SizeType consumed = 0;
                const UInt32 codePoint = DecodeUtf8(data + index, length - index, consumed);
                index += consumed;

                if (IsAsciiAlnum(codePoint))
                {
                    if (separatorPending && !result.IsEmpty())
                    {
                        result.PushBack(separator);
                    }
                    separatorPending = false;
                    const char ch = static_cast<char>(codePoint);
                    result.PushBack(options.Lowercase ? ToLowerAscii(ch) : ch);
                    continue;
                }

                const char* replacement = transliterate ? LookupTransliteration(codePoint) : nullptr;
                if (replacement != nullptr)
                {
                    if (separatorPending && !result.IsEmpty())
                    {
                        result.PushBack(separator);
                    }
                    separatorPending = false;
                    AppendAscii(result, replacement, options.Lowercase);
                    continue;
                }

                // 标点、空白、符号与非拉丁文字：折叠为一个分隔符，等下一个有效字符再落盘
                separatorPending = true;
            }
            return result.Length();
        }

        /// <summary>按 MaxLength 截断并去掉尾部分隔符。</summary>
        /// <param name="result">待处理 slug（就地修改）。</param>
        /// <param name="options">生成选项。</param>
        static void ApplyLengthLimit(String& result, const SlugifyOptions& options)
        {
            const char separator = options.Separator != '\0' ? options.Separator : '-';
            if (options.MaxLength != 0 && result.Length() > options.MaxLength)
            {
                result.Resize(options.MaxLength);
            }
            while (!result.IsEmpty() && result[result.Length() - 1] == separator)
            {
                result.Resize(result.Length() - 1);
            }
        }
    };
}
