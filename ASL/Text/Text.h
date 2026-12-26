#pragma once

// ============================================================================
//  ASL/Text/Text.h
//  Text 门类汇总头
//
//    * Encoding.h            —— UTF-8/16/32 转换、Base32/Base64、Encoding 门面
//    * StringFormat.h        —— String::Format / FormatProvider / StringBuilder
//    * StringAlgorithms.h    —— Trim / Split / Join / Replace 等 Boost.StringAlgo 风格算法
//    * LexicalCast.h         —— Boost.LexicalCast 风格值 ↔ 文本转换
//    * UnicodeString.h       —— U8String / U16String / U32String / WString 互转
//    * Unicode.h             —— UnicodeRanges / Rune / Utf8
//    * RegularExpressions.h  —— Regex / Match / Group
//    * Encodings/            —— HtmlEncoder / JavaScriptEncoder / UrlEncoder
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Text.Encoding           → Text::Encoding
//    System.Text.Rune               → Text::Rune
//    System.Text.Unicode.UnicodeRanges → Text::UnicodeRanges
//    System.Text.RegularExpressions → Text::Regex
//    System.Text.Encodings.Web      → Text::Encodings::HtmlEncoder 等
//    Boost.StringAlgo               → Text::BasicStringAlgorithms<CharT, Traits>
//    Boost.LexicalCast              → Text::LexicalCast / TryLexicalCast
// ============================================================================

#include "Encoding.h"
#include "EncodingDetection.h"
#include "StringFormat.h"
#include "StringAlgorithms.h"
#include "LexicalCast.h"
#include "UnicodeString.h"
#include "Unicode.h"
#include "DisplayWidth.h"
#include "GraphemeClusters.h"
#include "AnsiText.h"
#include "RomanNumeral.h"
#include "Encodings/WebEncoders.h"
#include "RegularExpressions.h"
#include "StringSimilarity.h"
#include "Diff.h"
#include "MarkdownRenderer.h"
#include "SecretMasking.h"
#include "UnifiedDiff.h"
#include "TemplateRenderer.h"
#include "NaturalSort.h"
#include "GlobMatcher.h"
#include "HtmlEntities.h"
#include "PhoneticCodes.h"
#include "Slugify.h"
#include "Eertree.h"
#include "RollingHash.h"
#include "TextRank.h"
#include "Sparkline.h"
#include "UriParser.h"
#include "PorterStemmer.h"
#include "Base91.h"

// ---- 合并自 Text/Affix.h ----
// ============================================================================
//  ASL/Text/Affix.h
//  前后缀判定与公共首尾快速路径：长度先行比较 + ASCII 忽略大小写匹配
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  路径前缀、扩展名、协议头与按后缀分派都需要高频做前后缀检查。反复构造
//  子串再比较会产生分配；本文件直接在视图上比较长度与字节，并提供最长
//  公共前缀/后缀长度、剥离前缀/后缀的零拷贝视图，全部无分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>字符串前后缀判定与剥离工具。</summary>
    class Affix final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Affix() = delete;

        /// <summary>判断文本是否以指定前缀开头（区分大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>以 prefix 开头返回 true；空前缀恒为 true。</returns>
        [[nodiscard]] static bool StartsWith(StringView text, StringView prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            const SizeType prefixLength = prefix.Length();
            for (SizeType i = 0; i < prefixLength; ++i)
            {
                if (text[i] != prefix[i]) { return false; }
            }
            return true;
        }

        /// <summary>判断文本是否以指定后缀结尾（区分大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="suffix">后缀。</param>
        /// <returns>以 suffix 结尾返回 true；空后缀恒为 true。</returns>
        [[nodiscard]] static bool EndsWith(StringView text, StringView suffix) noexcept
        {
            if (suffix.Length() > text.Length()) { return false; }
            const SizeType offset = text.Length() - suffix.Length();
            const SizeType suffixLength = suffix.Length();
            for (SizeType i = 0; i < suffixLength; ++i)
            {
                if (text[offset + i] != suffix[i]) { return false; }
            }
            return true;
        }

        /// <summary>判断文本是否以指定前缀开头（ASCII 忽略大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>忽略 ASCII 大小写后匹配返回 true。</returns>
        [[nodiscard]] static bool StartsWithIgnoreCase(StringView text,
                                                        StringView prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            const SizeType prefixLength = prefix.Length();
            for (SizeType i = 0; i < prefixLength; ++i)
            {
                if (LowerByte(text[i]) != LowerByte(prefix[i])) { return false; }
            }
            return true;
        }

        /// <summary>判断文本是否以指定后缀结尾（ASCII 忽略大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="suffix">后缀。</param>
        /// <returns>忽略 ASCII 大小写后匹配返回 true。</returns>
        [[nodiscard]] static bool EndsWithIgnoreCase(StringView text,
                                                      StringView suffix) noexcept
        {
            if (suffix.Length() > text.Length()) { return false; }
            const SizeType offset = text.Length() - suffix.Length();
            const SizeType suffixLength = suffix.Length();
            for (SizeType i = 0; i < suffixLength; ++i)
            {
                if (LowerByte(text[offset + i]) != LowerByte(suffix[i])) { return false; }
            }
            return true;
        }

        /// <summary>计算两个视图从首部开始的最长公共字节数。</summary>
        /// <param name="left">第一个视图。</param>
        /// <param name="right">第二个视图。</param>
        /// <returns>公共前缀长度。</returns>
        [[nodiscard]] static SizeType CommonPrefixLength(StringView left,
                                                          StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            SizeType i = 0;
            while (i < limit && left[i] == right[i]) { ++i; }
            return i;
        }

        /// <summary>计算两个视图从尾部开始的最长公共字节数。</summary>
        /// <param name="left">第一个视图。</param>
        /// <param name="right">第二个视图。</param>
        /// <returns>公共后缀长度。</returns>
        [[nodiscard]] static SizeType CommonSuffixLength(StringView left,
                                                          StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            SizeType i = 0;
            while (i < limit &&
                   left[left.Length() - 1 - i] == right[right.Length() - 1 - i])
            {
                ++i;
            }
            return i;
        }

        /// <summary>若文本以指定前缀开头则返回去掉前缀的视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">待剥离前缀。</param>
        /// <returns>剥离后的视图；不匹配时原样返回。</returns>
        [[nodiscard]] static StringView StripPrefix(StringView text,
                                                     StringView prefix) noexcept
        {
            if (!StartsWith(text, prefix)) { return text; }
            return StringView(text.Data() + prefix.Length(),
                              text.Length() - prefix.Length());
        }

        /// <summary>若文本以指定后缀结尾则返回去掉后缀的视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="suffix">待剥离后缀。</param>
        /// <returns>剥离后的视图；不匹配时原样返回。</returns>
        [[nodiscard]] static StringView StripSuffix(StringView text,
                                                     StringView suffix) noexcept
        {
            if (!EndsWith(text, suffix)) { return text; }
            return StringView(text.Data(), text.Length() - suffix.Length());
        }

    private:
        [[nodiscard]] static char LowerByte(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + ('a' - 'A')) : ch;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/AnsiStrip.h ----
// ============================================================================
//  ASL/Text/AnsiStrip.h
//  ANSI 转义序列剥离：CSI/OSC 与双字符 ESC 扫描，可见长度统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  终端彩色日志与进度控制在写入文件、搜索或统计列宽前需要去掉 ANSI
//  转义序列。逐字节正则既慢又容易漏掉 OSC 的 BEL/ST 终止符；本文件
//  用单遍状态识别 CSI（ESC [ ... 结束字节）、OSC（ESC ] ... BEL/ST）和
//  双字符 ESC，其余字节原样保留，并提供 HasAnsi 与 VisibleLength。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ANSI 终端转义序列剥离与可见长度工具。</summary>
    class AnsiStrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AnsiStrip() = delete;

        /// <summary>剥离 ANSI 转义序列。</summary>
        /// <param name="text">含终端控制序列的文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>可见字节数。</returns>
        [[nodiscard]] static SizeType Strip(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType i = 0;
            const SizeType length = text.Length();
            while (i < length)
            {
                if (ConsumeEscape(text, i)) { continue; }
                output.PushBack(text[i++]);
            }
            return output.Length();
        }

        /// <summary>判断文本是否包含 ANSI 转义序列。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>存在至少一个转义序列返回 true。</returns>
        [[nodiscard]] static bool HasAnsi(StringView text) noexcept
        {
            SizeType i = 0;
            bool found = false;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                if (ConsumeEscape(text, i)) { found = true; }
                else { ++i; }
            }
            return found;
        }

        /// <summary>统计剥离转义序列后的可见字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>可见字节数。</returns>
        [[nodiscard]] static SizeType VisibleLength(StringView text) noexcept
        {
            SizeType i = 0;
            SizeType visible = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                if (ConsumeEscape(text, i)) { continue; }
                ++visible;
                ++i;
            }
            return visible;
        }

    private:
        [[nodiscard]] static bool ConsumeEscape(StringView text,
                                                  SizeType& i) noexcept
        {
            const SizeType length = text.Length();
            if (i >= length || text[i] != '\x1B') { return false; }
            SizeType pos = i + 1;
            if (pos >= length)
            {
                i = length;
                return true;
            }
            const char kind = text[pos];
            if (kind == '[')
            {
                ++pos;
                while (pos < length)
                {
                    const unsigned char ch = static_cast<unsigned char>(text[pos++]);
                    if (ch >= 0x40 && ch <= 0x7E) { break; }
                }
                i = pos;
                return true;
            }
            if (kind == ']')
            {
                ++pos;
                while (pos < length)
                {
                    if (text[pos] == '\x07')
                    {
                        ++pos;
                        break;
                    }
                    if (text[pos] == '\x1B' && pos + 1 < length &&
                        text[pos + 1] == '\\')
                    {
                        pos += 2;
                        break;
                    }
                    ++pos;
                }
                i = pos;
                return true;
            }
            i = pos + 1;
            return true;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/AsciiTransform.h ----
// ============================================================================
//  ASL/Text/AsciiTransform.h
//  ASCII 大小写变换快速路径：原地翻转 / 生成新串，返回实际改动计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  键名归一化、协议头折叠与命令行选项处理经常需要对整段 ASCII 做大小写
//  变换。逐字符拼接构造新串在长文本下产生多余分配；本文件提供原地与
//  写出两种路径，单遍扫描并根据查找表范围判断是否改动，返回改动字节数
//  便于判断是否需要后续重排。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 大小写与大小写互换工具。</summary>
    class AsciiTransform final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiTransform() = delete;

        /// <summary>原地把 ASCII 小写字母转为大写。</summary>
        /// <param name="data">可写字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>发生改变的字节个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType ToUpperInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] >= 'a' && data[i] <= 'z')
                {
                    data[i] = static_cast<char>(data[i] - ('a' - 'A'));
                    ++changed;
                }
            }
            return changed;
        }

        /// <summary>原地把 ASCII 大写字母转为小写。</summary>
        /// <param name="data">可写字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>发生改变的字节个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType ToLowerInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] >= 'A' && data[i] <= 'Z')
                {
                    data[i] = static_cast<char>(data[i] + ('a' - 'A'));
                    ++changed;
                }
            }
            return changed;
        }

        /// <summary>原地交换 ASCII 字母大小写（非字母不变）。</summary>
        /// <param name="data">可写字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>发生改变的字节个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType SwapCaseInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                char ch = data[i];
                if (ch >= 'a' && ch <= 'z') { data[i] = static_cast<char>(ch - 32); ++changed; }
                else if (ch >= 'A' && ch <= 'Z') { data[i] = static_cast<char>(ch + 32); ++changed; }
            }
            return changed;
        }

        /// <summary>把文本中的 ASCII 小写字母转为大写并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType ToUpper(StringView text, String& output)
        {
            output.Clear();
            output.Resize(text.Length());
            char* target = output.MutableData();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                target[i] = (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 32) : ch;
            }
            return output.Length();
        }

        /// <summary>把文本中的 ASCII 大写字母转为小写并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType ToLower(StringView text, String& output)
        {
            output.Clear();
            output.Resize(text.Length());
            char* target = output.MutableData();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                target[i] = (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
            }
            return output.Length();
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/Base36.h ----
// ============================================================================
//  ASL/Text/Base36.h
//  Base36 大整数编码：字节串与 0-9a-z 文本互转（无动态大数依赖）
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>Base36 编解码器（大端字节串按无符号大整数解释）。</summary>
    class Base36 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base36() = delete;

        /// <summary>Base36 字符表（小写）。</summary>
        /// <returns>36 字符字母表指针。</returns>
        [[nodiscard]] static const char* Alphabet() noexcept
        {
            return "0123456789abcdefghijklmnopqrstuvwxyz";
        }

        /// <summary>把字节串编码为 Base36 文本。</summary>
        /// <param name="data">大端字节串；空或空指针返回空串。</param>
        /// <param name="length">字节数。</param>
        /// <returns>规范 Base36 文本（最小长度，零字节串为 "0"）。</returns>
        [[nodiscard]] static String Encode(const UInt8* data, SizeType length)
        {
            if (length == 0 || data == nullptr) { return String(); }
            const char* alphabet = Alphabet();
            // 小端 36 进制数字数组
            Collections::List<UInt32> digits;
            digits.PushBack(0);
            for (SizeType index = 0; index < length; ++index)
            {
                UInt32 carry = static_cast<UInt32>(data[index]);
                for (SizeType d = 0; d < digits.Count(); ++d)
                {
                    const UInt32 value = digits[d] * 256u + carry;
                    digits[d] = value % 36u;
                    carry = value / 36u;
                }
                while (carry != 0)
                {
                    digits.PushBack(carry % 36u);
                    carry /= 36u;
                }
            }
            while (digits.Count() > 1 && digits[digits.Count() - 1] == 0)
            {
                digits.RemoveAt(digits.Count() - 1);
            }
            String output;
            output.Reserve(digits.Count());
            for (SizeType index = digits.Count(); index > 0; --index)
            {
                output.PushBack(alphabet[digits[index - 1]]);
            }
            return output;
        }

        /// <summary>解码 Base36 文本为大端字节串（忽略前导零）。</summary>
        /// <param name="text">Base36 文本，大小写均可。</param>
        /// <param name="output">输出字节列表；失败时被清空。</param>
        /// <returns>字符合法返回 true；空文本成功且输出为空。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<UInt8>& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (text.IsEmpty()) { return true; }
            SizeType position = 0;
            while (position < text.Length() && text[position] == '0') { ++position; }
            if (position == text.Length())
            {
                output.PushBack(0);
                return true;
            }
            // 小端字节数组
            Collections::List<UInt8> littleEndian;
            littleEndian.PushBack(0);
            for (; position < text.Length(); ++position)
            {
                const int digit = ValueOf(text[position]);
                if (digit < 0)
                {
                    output.Clear();
                    return false;
                }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType index = 0; index < littleEndian.Count(); ++index)
                {
                    const UInt32 value =
                        static_cast<UInt32>(littleEndian[index]) * 36u + carry;
                    littleEndian[index] = static_cast<UInt8>(value & 0xFFu);
                    carry = value >> 8;
                }
                while (carry != 0)
                {
                    littleEndian.PushBack(static_cast<UInt8>(carry & 0xFFu));
                    carry >>= 8;
                }
            }
            for (SizeType index = littleEndian.Count(); index > 0; --index)
            {
                if (output.IsEmpty() && littleEndian[index - 1] == 0) { continue; }
                output.PushBack(littleEndian[index - 1]);
            }
            if (output.IsEmpty()) { output.PushBack(0); }
            return true;
        }

        /// <summary>判断文本是否为合法 Base36（允许前导零）。</summary>
        /// <param name="text">待判定文本。</param>
        /// <returns>非空且全部字符合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (ValueOf(text[index]) < 0) { return false; }
            }
            return true;
        }

        /// <summary>字符对应的 36 进制数值。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>0..35；非法字符返回 -1。</returns>
        [[nodiscard]] static int ValueOf(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/Bom.h ----
// ============================================================================
//  ASL/Text/Bom.h
//  Unicode BOM 识别与剥离：前缀字节判定 / 零拷贝跳过 / 写出前缀
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  读取外部 UTF-8/UTF-16/UTF-32 文本时，开头的字节序标记若不去除会污染
//  首行解析；写出时又可能需要显式补回。本文件集中维护各编码 BOM 的字节
//  序列与长度，按最长前缀优先识别，并提供不改动输入的跳过视图与输出
//  写入方法。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>文本字节序标记类型。</summary>
    enum class TextBomKind : UInt8
    {
        /// <summary>无 BOM。</summary>
        None = 0,
        /// <summary>UTF-8 BOM（EF BB BF）。</summary>
        Utf8 = 1,
        /// <summary>UTF-16 小端（FF FE）。</summary>
        Utf16LE = 2,
        /// <summary>UTF-16 大端（FE FF）。</summary>
        Utf16BE = 3,
        /// <summary>UTF-32 小端（FF FE 00 00）。</summary>
        Utf32LE = 4,
        /// <summary>UTF-32 大端（00 00 FE FF）。</summary>
        Utf32BE = 5
    };

    /// <summary>Unicode BOM 识别、剥离与写出工具。</summary>
    class Bom final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Bom() = delete;

        /// <summary>识别字节串开头的 BOM，按最长匹配优先。</summary>
        /// <param name="text">输入字节视图。</param>
        /// <returns>识别出的 BOM 类型；无匹配返回 None。</returns>
        [[nodiscard]] static TextBomKind Detect(StringView text) noexcept
        {
            if (StartsBytes(text, "\x00\x00\xFE\xFF", 4)) { return TextBomKind::Utf32BE; }
            if (StartsBytes(text, "\xFF\xFE\x00\x00", 4)) { return TextBomKind::Utf32LE; }
            if (StartsBytes(text, "\xEF\xBB\xBF", 3)) { return TextBomKind::Utf8; }
            if (StartsBytes(text, "\xFE\xFF", 2)) { return TextBomKind::Utf16BE; }
            if (StartsBytes(text, "\xFF\xFE", 2)) { return TextBomKind::Utf16LE; }
            return TextBomKind::None;
        }

        /// <summary>返回指定 BOM 类型的字节长度。</summary>
        /// <param name="kind">BOM 类型。</param>
        /// <returns>字节数；None 返回 0。</returns>
        [[nodiscard]] static SizeType PrefixLength(TextBomKind kind) noexcept
        {
            switch (kind)
            {
            case TextBomKind::Utf8: return 3;
            case TextBomKind::Utf16LE:
            case TextBomKind::Utf16BE: return 2;
            case TextBomKind::Utf32LE:
            case TextBomKind::Utf32BE: return 4;
            default: return 0;
            }
        }

        /// <summary>剥离开头 BOM 并返回剩余视图。</summary>
        /// <param name="text">输入字节视图。</param>
        /// <param name="kind">输出识别到的 BOM 类型。</param>
        /// <returns>去掉 BOM 后的视图；无 BOM 时原样返回。</returns>
        [[nodiscard]] static StringView Strip(StringView text, TextBomKind& kind) noexcept
        {
            kind = Detect(text);
            const SizeType length = PrefixLength(kind);
            if (length == 0) { return text; }
            return StringView(text.Data() + length, text.Length() - length);
        }

        /// <summary>剥离开头 BOM 并返回剩余视图。</summary>
        /// <param name="text">输入字节视图。</param>
        /// <returns>去掉 BOM 后的视图；无 BOM 时原样返回。</returns>
        [[nodiscard]] static StringView Strip(StringView text) noexcept
        {
            TextBomKind kind = TextBomKind::None;
            return Strip(text, kind);
        }

        /// <summary>把指定 BOM 的字节前缀写入输出字符串。</summary>
        /// <param name="kind">要写入的 BOM 类型。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>写出的字节数；None 输出空串并返回 0。</returns>
        [[nodiscard]] static SizeType Prepend(TextBomKind kind, String& output)
        {
            output.Clear();
            switch (kind)
            {
            case TextBomKind::Utf8:
                PushBytes(output, "\xEF\xBB\xBF", 3);
                break;
            case TextBomKind::Utf16LE:
                PushBytes(output, "\xFF\xFE", 2);
                break;
            case TextBomKind::Utf16BE:
                PushBytes(output, "\xFE\xFF", 2);
                break;
            case TextBomKind::Utf32LE:
                PushBytes(output, "\xFF\xFE\x00\x00", 4);
                break;
            case TextBomKind::Utf32BE:
                PushBytes(output, "\x00\x00\xFE\xFF", 4);
                break;
            default:
                break;
            }
            return output.Length();
        }

    private:
        [[nodiscard]] static bool StartsBytes(StringView text, const char* prefix,
                                                SizeType length) noexcept
        {
            if (text.Length() < length) { return false; }
            for (SizeType i = 0; i < length; ++i)
            {
                if (static_cast<unsigned char>(text[i]) !=
                    static_cast<unsigned char>(prefix[i]))
                {
                    return false;
                }
            }
            return true;
        }

        static void PushBytes(String& output, const char* bytes, SizeType length)
        {
            output.Reserve(length);
            for (SizeType i = 0; i < length; ++i) { output.PushBack(bytes[i]); }
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/CaseFold.h ----
// ============================================================================
//  ASL/Text/CaseFold.h
//  ASCII 大小写折叠：256 项查表 + 原地转换 + 不敏感比较/查找
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  协议解析（HTTP 头名、MIME 类型、JSON 键）里的大小写折叠几乎全是 ASCII，
//  但通用字符串接口每次都要做范围判断（'A'..'Z'）并构造新字符串。头解析、
//  配置键匹配、日志过滤都属于"高频小字符串"负载，逐字符分支的成本不可忽略。
//  本文件用两张 256 项查表把折叠降为一次内存访问，并提供原地版本与
//  不敏感查找，避免中间分配。
//
//  边界
//  --------------------------------------------------------------------------
//  * 只处理 ASCII（A–Z / a–z），非 ASCII 字节原样保留，不破坏 UTF-8；
//  * 原地版本要求调用方保证缓冲区可写；
//  * IndexOfIgnoreAsciiCase 是朴素扫描（对短模式足够快，且零分配）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 大小写折叠工具。</summary>
    class CaseFold final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CaseFold() = delete;

        /// <summary>小写查表（256 项，非字母项映射到自身）。</summary>
        /// <returns>表指针。</returns>
        [[nodiscard]] static const UInt8* LowerTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int index = 0; index < 256; ++index)
                    {
                        values[index] = static_cast<UInt8>(index);
                    }
                    for (int index = 'A'; index <= 'Z'; ++index)
                    {
                        values[index] = static_cast<UInt8>(index - 'A' + 'a');
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>大写查表（256 项）。</summary>
        /// <returns>表指针。</returns>
        [[nodiscard]] static const UInt8* UpperTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int index = 0; index < 256; ++index)
                    {
                        values[index] = static_cast<UInt8>(index);
                    }
                    for (int index = 'a'; index <= 'z'; ++index)
                    {
                        values[index] = static_cast<UInt8>(index - 'a' + 'A');
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>转小写（返回新字符串）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>折叠结果。</returns>
        [[nodiscard]] static String ToLower(StringView text)
        {
            const UInt8* table = LowerTable();
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                result.PushBack(static_cast<char>(
                    table[static_cast<unsigned char>(text[index])]));
            }
            return result;
        }

        /// <summary>转大写（返回新字符串）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>折叠结果。</returns>
        [[nodiscard]] static String ToUpper(StringView text)
        {
            const UInt8* table = UpperTable();
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                result.PushBack(static_cast<char>(
                    table[static_cast<unsigned char>(text[index])]));
            }
            return result;
        }

        /// <summary>原地转小写。</summary>
        /// <param name="data">可写缓冲区。</param>
        /// <param name="length">字节数。</param>
        static void ToLowerInPlace(char* data, SizeType length) noexcept
        {
            const UInt8* table = LowerTable();
            for (SizeType index = 0; index < length; ++index)
            {
                data[index] = static_cast<char>(table[static_cast<unsigned char>(data[index])]);
            }
        }

        /// <summary>原地转大写。</summary>
        /// <param name="data">可写缓冲区。</param>
        /// <param name="length">字节数。</param>
        static void ToUpperInPlace(char* data, SizeType length) noexcept
        {
            const UInt8* table = UpperTable();
            for (SizeType index = 0; index < length; ++index)
            {
                data[index] = static_cast<char>(table[static_cast<unsigned char>(data[index])]);
            }
        }

        /// <summary>ASCII 不敏感相等比较（零分配）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const UInt8* table = LowerTable();
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                if (table[static_cast<unsigned char>(left[index])] !=
                    table[static_cast<unsigned char>(right[index])])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>ASCII 不敏感子串查找。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType IndexOfIgnoreCase(StringView text, StringView pattern,
                                                        SizeType start = 0) noexcept
        {
            const SizeType textLength = text.Length();
            const SizeType patternLength = pattern.Length();
            if (patternLength == 0 || textLength < patternLength ||
                start > textLength - patternLength)
            {
                return InvalidIndex;
            }
            const UInt8* table = LowerTable();
            for (SizeType position = start; position + patternLength <= textLength; ++position)
            {
                SizeType matched = 0;
                while (matched < patternLength &&
                       table[static_cast<unsigned char>(text[position + matched])] ==
                           table[static_cast<unsigned char>(pattern[matched])])
                {
                    ++matched;
                }
                if (matched == patternLength) { return position; }
            }
            return InvalidIndex;
        }

        /// <summary>是否全为 ASCII 大写字面量。</summary>
        /// <param name="text">文本。</param>
        /// <returns>全是大写返回 true（空串返回 false）。</returns>
        [[nodiscard]] static bool IsUpper(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text[index];
                if (c < 'A' || c > 'Z') { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/CharClass.h ----
// ============================================================================
//  ASL/Text/CharClass.h
//  ASCII 字符类别 256 项位掩码表与批量扫描
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  词法分析、字段名校验与标识符扫描常要同时询问多个字符类别。逐字符调用
//  IsDigit/IsLetter/IsWhiteSpace 会反复做范围分支；本文件把 9 类常用 ASCII
//  属性预编译进一张 256 项 UInt16 位图，单次查表即可判断任意属性组合，
//  并提供 Count/HasAll/FindFirst 等批量扫描，全部零分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 字符类别位掩码快速判定。</summary>
    class CharClass final
    {
    public:
        /// <summary>字符属性位（可按位或组合）。</summary>
        enum class Flags : UInt16
        {
            /// <summary>ASCII 空白（0x09–0x0D 与空格）。</summary>
            Space = 1u << 0,
            /// <summary>十进制数字 0–9。</summary>
            Digit = 1u << 1,
            /// <summary>小写字母 a–z。</summary>
            Lower = 1u << 2,
            /// <summary>大写字母 A–Z。</summary>
            Upper = 1u << 3,
            /// <summary>ASCII 字母。</summary>
            Alpha = 1u << 4,
            /// <summary>字母或数字。</summary>
            Alnum = 1u << 5,
            /// <summary>十六进制数字。</summary>
            Hex = 1u << 6,
            /// <summary>标识符起始字符（字母或下划线）。</summary>
            IdentStart = 1u << 7,
            /// <summary>标识符后续字符（字母、数字或下划线）。</summary>
            IdentContinue = 1u << 8
        };

        /// <summary>静态类，禁止实例化。</summary>
        CharClass() = delete;

        /// <summary>返回 256 项字符类别位图表。</summary>
        /// <returns>只读 UInt16 表指针，按字节值索引。</returns>
        [[nodiscard]] static const UInt16* FlagTable() noexcept
        {
            struct Table
            {
                UInt16 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    for (int i = 0x09; i <= 0x0D; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Space);
                    }
                    values[0x20] |= static_cast<UInt16>(Flags::Space);
                    for (int i = '0'; i <= '9'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Digit) |
                                     static_cast<UInt16>(Flags::Alnum) |
                                     static_cast<UInt16>(Flags::Hex) |
                                     static_cast<UInt16>(Flags::IdentContinue);
                    }
                    for (int i = 'a'; i <= 'f'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Hex);
                    }
                    for (int i = 'A'; i <= 'F'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Hex);
                    }
                    for (int i = 'a'; i <= 'z'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Lower) |
                                     static_cast<UInt16>(Flags::Alpha) |
                                     static_cast<UInt16>(Flags::Alnum) |
                                     static_cast<UInt16>(Flags::IdentStart) |
                                     static_cast<UInt16>(Flags::IdentContinue);
                    }
                    for (int i = 'A'; i <= 'Z'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Upper) |
                                     static_cast<UInt16>(Flags::Alpha) |
                                     static_cast<UInt16>(Flags::Alnum) |
                                     static_cast<UInt16>(Flags::IdentStart) |
                                     static_cast<UInt16>(Flags::IdentContinue);
                    }
                    values['_'] |= static_cast<UInt16>(Flags::IdentStart) |
                                   static_cast<UInt16>(Flags::IdentContinue);
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>取字节的全部类别位。</summary>
        /// <param name="value">字符字节。</param>
        /// <returns>属性位掩码。</returns>
        [[nodiscard]] static UInt16 FlagsOf(char value) noexcept
        {
            return FlagTable()[static_cast<unsigned char>(value)];
        }

        /// <summary>判断字符是否满足指定的全部类别位。</summary>
        /// <param name="value">字符字节。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <returns>全部类别位均置位返回 true。</returns>
        [[nodiscard]] static bool Is(char value, Flags required) noexcept
        {
            return (FlagsOf(value) & static_cast<UInt16>(required)) ==
                   static_cast<UInt16>(required);
        }

        /// <summary>判断文本非空且每个字节都满足指定类别位。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <returns>全部满足返回 true；空输入返回 false。</returns>
        [[nodiscard]] static bool HasAll(StringView text, Flags required) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) != mask)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>统计文本中满足指定类别位的字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <returns>命中字节数。</returns>
        [[nodiscard]] static SizeType CountWith(StringView text,
                                                Flags required) noexcept
        {
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) == mask)
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>查找第一个满足指定类别位的字节下标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>命中下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindFirstWith(StringView text, Flags required,
                                                    SizeType start = 0) noexcept
        {
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) == mask)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>查找第一个不满足指定类别位的字节下标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>首个不匹配下标；全部匹配返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindFirstWithout(StringView text, Flags required,
                                                       SizeType start = 0) noexcept
        {
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) != mask)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/CharFrequency.h ----
// ============================================================================
//  ASL/Text/CharFrequency.h
//  ASCII 字节频率统计快速路径：单遍累计 256 项直方图与分类计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  文本画像、字符熵估算与编码检测常需要一次扫描得到每个字节出现次数。
//  逐项调用 Count/Contains 会重复扫描；本文件在一个循环内累加 256 项表，
//  同时给出非零项数、最高频字节以及字母/数字/空白分类计数，分配为零。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 字节频率与字符分类统计工具。</summary>
    class CharFrequency final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CharFrequency() = delete;

        /// <summary>统计每个字节出现次数，并返回不同字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="counts">调用方提供的 256 项数组，调用前清零后累加。</param>
        /// <returns>非零计数项数；counts 为空指针时返回 0。</returns>
        [[nodiscard]] static SizeType Count(StringView text, SizeType* counts) noexcept
        {
            if (counts == nullptr) { return 0; }
            for (SizeType i = 0; i < 256; ++i) { counts[i] = 0; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                ++counts[static_cast<unsigned char>(text[i])];
            }
            SizeType distinct = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (counts[i] != 0) { ++distinct; }
            }
            return distinct;
        }

        /// <summary>统计文本中不同字节的种数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>不同字节数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType Distinct(StringView text) noexcept
        {
            bool seen[256] = {};
            SizeType distinct = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char value = static_cast<unsigned char>(text[i]);
                if (!seen[value])
                {
                    seen[value] = true;
                    ++distinct;
                }
            }
            return distinct;
        }

        /// <summary>查找出现次数最多的字节，并列时取字节值较小者。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="byteValue">成功时写入最高频字节值，失败保持不变。</param>
        /// <returns>最高频字节出现次数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType MaxByte(StringView text, UInt32& byteValue) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType counts[256] = {};
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                ++counts[static_cast<unsigned char>(text[i])];
            }
            SizeType best = 0;
            UInt32 bestValue = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (counts[i] > best)
                {
                    best = counts[i];
                    bestValue = static_cast<UInt32>(i);
                }
            }
            byteValue = bestValue;
            return best;
        }

        /// <summary>统计 ASCII 字母（A-Z、a-z）个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>字母字节数。</returns>
        [[nodiscard]] static SizeType LetterCount(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 数字（0-9）个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>数字字节数。</returns>
        [[nodiscard]] static SizeType DigitCount(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch >= '0' && ch <= '9') { ++total; }
            }
            return total;
        }

        /// <summary>统计 ASCII 空白（空格、制表、回车、换行、换页、垂直制表）个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>空白字节数。</returns>
        [[nodiscard]] static SizeType WhitespaceCount(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
                    ch == '\f' || ch == '\v')
                {
                    ++total;
                }
            }
            return total;
        }

        /// <summary>统计指定字节出现次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">待统计字节。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountChar(StringView text, char value) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == value) { ++total; }
            }
            return total;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/CharsetName.h ----
// ============================================================================
//  ASL/Text/CharsetName.h
//  字符集名称规范化：忽略大小写与分隔符，将常见别名映射到标准名
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>字符集别名规范化工具。</summary>
    class CharsetName final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CharsetName() = delete;

        /// <summary>把字符集别名规范化为标准小写名称。</summary>
        /// <param name="name">输入名称（大小写、连字符、下划线、空格不限）。</param>
        /// <param name="canonical">输出标准名；未知时为空。</param>
        /// <returns>已识别返回 true。</returns>
        [[nodiscard]] static bool Canonical(StringView name, String& canonical)
        {
            canonical.Clear();
            canonical.Reserve(name.Length());
            String compact;
            const SizeType nameLength = name.Length();
            for (SizeType index = 0; index < nameLength; ++index)
            {
                char ch = name[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
                {
                    compact.PushBack(ch);
                }
            }
            if (compact.IsEmpty()) { return false; }
            const StringView key(compact);
            if (Matches(key, "utf8", "unicode11utf8", "unicode20utf8"))
            {
                canonical = String("utf-8");
                return true;
            }
            if (Matches(key, "ascii", "usascii", "ansix341968"))
            {
                canonical = String("us-ascii");
                return true;
            }
            if (Matches(key, "iso88591", "latin1", "l1", "cp819"))
            {
                canonical = String("iso-8859-1");
                return true;
            }
            if (Matches(key, "utf16", "utf16le"))
            {
                canonical = String("utf-16le");
                return true;
            }
            if (Matches(key, "utf16be"))
            {
                canonical = String("utf-16be");
                return true;
            }
            if (Matches(key, "utf32", "utf32le"))
            {
                canonical = String("utf-32le");
                return true;
            }
            if (Matches(key, "utf32be"))
            {
                canonical = String("utf-32be");
                return true;
            }
            if (Matches(key, "gbk", "cp936", "windows936"))
            {
                canonical = String("gbk");
                return true;
            }
            if (Matches(key, "gb2312"))
            {
                canonical = String("gb2312");
                return true;
            }
            if (Matches(key, "gb18030"))
            {
                canonical = String("gb18030");
                return true;
            }
            if (Matches(key, "big5", "cp950"))
            {
                canonical = String("big5");
                return true;
            }
            if (Matches(key, "shiftjis", "sjis", "csshiftjis", "mskanji"))
            {
                canonical = String("shift_jis");
                return true;
            }
            if (Matches(key, "eucjp"))
            {
                canonical = String("euc-jp");
                return true;
            }
            if (Matches(key, "euckr", "cp949"))
            {
                canonical = String("euc-kr");
                return true;
            }
            if (Matches(key, "windows1252", "cp1252"))
            {
                canonical = String("windows-1252");
                return true;
            }
            return false;
        }

    private:
        /// <summary>判断 key 是否匹配任一候选别名（compact 形式）。</summary>
        /// <param name="key">紧凑小写键。</param>
        /// <param name="a">候选一。</param>
        /// <param name="b">候选二。</param>
        /// <param name="c">候选三。</param>
        /// <param name="d">候选四。</param>
        /// <returns>命中任一返回 true。</returns>
        [[nodiscard]] static bool Matches(StringView key, const char* a,
                                            const char* b = nullptr,
                                            const char* c = nullptr,
                                            const char* d = nullptr) noexcept
        {
            if (key == StringView(a)) { return true; }
            if (b != nullptr && key == StringView(b)) { return true; }
            if (c != nullptr && key == StringView(c)) { return true; }
            if (d != nullptr && key == StringView(d)) { return true; }
            return false;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/EscapeHtml.h ----
// ============================================================================
//  ASL/Text/EscapeHtml.h
//  HTML 文本转义快速路径：精确长度 + 256 项宽度表 + 安全区段批量拷贝
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板引擎与 WebUI 输出频繁转义文本节点与属性值。逐字符分支并追加多段
//  常量会反复进入字符串追加函数；本文件先用 256 项宽度表一次算出精确
//  输出长度并预留容量，再按"安全区段 Append + 转义实体写入"推进，
//  映射为 &amp; &lt; &gt; &quot; 与 &#39;，与常见 HTML 文本/属性转义一致。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>HTML 特殊字符转义快速路径。</summary>
    class EscapeHtml final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeHtml() = delete;

        /// <summary>返回 256 项转义宽度表（普通字节为 1，特殊字符为实体长度）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* EscapeWidthTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 1; }
                    values[static_cast<unsigned char>('&')] = 5;
                    values[static_cast<unsigned char>('<')] = 4;
                    values[static_cast<unsigned char>('>')] = 4;
                    values[static_cast<unsigned char>('"')] = 6;
                    values[static_cast<unsigned char>('\'')] = 5;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>计算转义后的精确字节数。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义输出长度。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView text) noexcept
        {
            const UInt8* table = EscapeWidthTable();
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                total += table[static_cast<unsigned char>(text[i])];
            }
            return total;
        }

        /// <summary>判断文本是否无需转义（不含任何 HTML 特殊字符）。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>无需转义返回 true（空文本返回 true）。</returns>
        [[nodiscard]] static bool IsSafe(StringView text) noexcept
        {
            const UInt8* table = EscapeWidthTable();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] != 1) { return false; }
            }
            return true;
        }

        /// <summary>把转义结果追加到目标字符串（一次预留精确容量）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">追加目标。</param>
        static void AppendEscaped(StringView text, String& output)
        {
            if (text.IsEmpty()) { return; }
            const UInt8* table = EscapeWidthTable();
            output.Reserve(output.Length() + EscapedLength(text));
            SizeType safeStart = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '&': case '<': case '>': case '"': case '\'':
                    if (i > safeStart)
                    {
                        output.Append(StringView(text.Data() + safeStart, i - safeStart));
                    }
                    switch (text[i])
                    {
                    case '&': output.Append(StringView("&amp;")); break;
                    case '<': output.Append(StringView("&lt;")); break;
                    case '>': output.Append(StringView("&gt;")); break;
                    case '"': output.Append(StringView("&quot;")); break;
                    default: output.Append(StringView("&#39;")); break;
                    }
                    safeStart = i + 1;
                    break;
                default:
                    break;
                }
                (void)table;
            }
            if (text.Length() > safeStart)
            {
                output.Append(StringView(text.Data() + safeStart,
                                         text.Length() - safeStart));
            }
        }

        /// <summary>转义并返回独立字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义结果。</returns>
        [[nodiscard]] static String Escape(StringView text)
        {
            String output;
            AppendEscaped(text, output);
            return output;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/GlobMatch.h ----
// ============================================================================
//  ASL/Text/GlobMatch.h
//  通配符匹配快速路径：* ? 与字符类 [abc]/[a-z]/[!x]，单星回溯
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  文件筛选、路由规则与配置键匹配广泛使用 shell 风格通配符。递归匹配在
//  多个 * 下可能指数回溯；本文件用经典的"最近星号位置 + 匹配起点"双指针
//  回溯，只保留一个回溯点，最坏 O(模式长度 × 文本长度)，零分配且不递归。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>shell 风格通配符匹配工具。</summary>
    class GlobMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GlobMatch() = delete;

        /// <summary>判断文本是否匹配通配模式。</summary>
        /// <param name="pattern">模式，支持 *、?、[abc]、[a-z]、[!abc] 与反斜杠转义。</param>
        /// <param name="text">待匹配文本。</param>
        /// <returns>完全匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView pattern, StringView text) noexcept
        {
            SizeType p = 0;
            SizeType t = 0;
            const SizeType pLength = pattern.Length();
            const SizeType tLength = text.Length();
            SizeType star = static_cast<SizeType>(-1);
            SizeType starText = 0;
            while (t < tLength)
            {
                if (p < pLength && pattern[p] == '*')
                {
                    star = p++;
                    starText = t;
                    continue;
                }
                if (p < pLength && pattern[p] == '?')
                {
                    ++p;
                    ++t;
                    continue;
                }
                if (p < pLength && pattern[p] == '[')
                {
                    SizeType next = 0;
                    if (MatchClass(pattern, p, text[t], next))
                    {
                        p = next;
                        ++t;
                        continue;
                    }
                }
                else if (p < pLength && pattern[p] == '\\' && p + 1 < pLength)
                {
                    if (pattern[p + 1] == text[t])
                    {
                        p += 2;
                        ++t;
                        continue;
                    }
                }
                else if (p < pLength && pattern[p] == text[t])
                {
                    ++p;
                    ++t;
                    continue;
                }
                if (star == static_cast<SizeType>(-1)) { return false; }
                p = star + 1;
                t = ++starText;
            }
            while (p < pLength && pattern[p] == '*') { ++p; }
            return p == pLength;
        }

        /// <summary>判断模式中是否含有未转义的通配符。</summary>
        /// <param name="pattern">模式文本。</param>
        /// <returns>含有 *、? 或字符类返回 true。</returns>
        [[nodiscard]] static bool HasWildcard(StringView pattern) noexcept
        {
            const SizeType patternLength = pattern.Length();
            for (SizeType i = 0; i < patternLength; ++i)
            {
                const char ch = pattern[i];
                if (ch == '\\' && i + 1 < pattern.Length())
                {
                    ++i;
                    continue;
                }
                if (ch == '*' || ch == '?' || ch == '[') { return true; }
            }
            return false;
        }

        /// <summary>统计一组文本中匹配模式的数量。</summary>
        /// <param name="pattern">通配模式。</param>
        /// <param name="texts">待匹配文本数组。</param>
        /// <param name="count">文本个数。</param>
        /// <returns>匹配成功的文本个数；texts 为空指针时返回 0。</returns>
        [[nodiscard]] static SizeType CountMatches(StringView pattern,
                                                    const StringView* texts,
                                                    SizeType count) noexcept
        {
            if (texts == nullptr) { return 0; }
            SizeType matched = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (Match(pattern, texts[i])) { ++matched; }
            }
            return matched;
        }

    private:
        [[nodiscard]] static bool MatchClass(StringView pattern, SizeType openPos,
                                              char value, SizeType& nextPos) noexcept
        {
            SizeType p = openPos + 1;
            if (p >= pattern.Length()) { return false; }
            bool negate = false;
            if (pattern[p] == '!' || pattern[p] == '^')
            {
                negate = true;
                ++p;
            }
            bool matched = false;
            bool first = true;
            const SizeType patternLength = pattern.Length();
            while (p < patternLength)
            {
                if (pattern[p] == ']' && !first)
                {
                    nextPos = p + 1;
                    return matched != negate;
                }
                first = false;
                char low = pattern[p++];
                if (low == '\\' && p < pattern.Length()) { low = pattern[p++]; }
                char high = low;
                if (p + 1 < pattern.Length() && pattern[p] == '-' &&
                    pattern[p + 1] != ']')
                {
                    ++p;
                    high = pattern[p++];
                    if (high == '\\' && p < pattern.Length()) { high = pattern[p++]; }
                }
                const unsigned char v = static_cast<unsigned char>(value);
                const unsigned char lo = static_cast<unsigned char>(low);
                const unsigned char hi = static_cast<unsigned char>(high);
                if (v >= lo && v <= hi) { matched = true; }
            }
            return false;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/HtmlTagStrip.h ----
// ============================================================================
//  ASL/Text/HtmlTagStrip.h
//  HTML 标签剥离：跳过普通标签、引号内 '>' 与注释，保留文本
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>HTML 标签剥离工具（不做实体解码）。</summary>
    class HtmlTagStrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HtmlTagStrip() = delete;

        /// <summary>移除标签与注释，仅保留文本节点。</summary>
        /// <param name="html">输入 HTML 文本。</param>
        /// <param name="output">输出文本（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Strip(StringView html, String& output)
        {
            output.Clear();
            output.Reserve(html.Length());
            const SizeType length = html.Length();
            SizeType position = 0;
            while (position < length)
            {
                if (html[position] != '<')
                {
                    output.PushBack(html[position++]);
                    continue;
                }
                if (position + 3 < length && html[position + 1] == '!' &&
                    html[position + 2] == '-' && html[position + 3] == '-')
                {
                    position += 4;
                    bool closed = false;
                    while (position + 2 < length)
                    {
                        if (html[position] == '-' && html[position + 1] == '-' &&
                            html[position + 2] == '>')
                        {
                            position += 3;
                            closed = true;
                            break;
                        }
                        ++position;
                    }
                    if (!closed) { position = length; }
                    continue;
                }
                // 扫描到标签结束的 '>'，忽略引号内的 '>'
                ++position;
                char quote = 0;
                while (position < length)
                {
                    const char ch = html[position++];
                    if (quote != 0)
                    {
                        if (ch == quote) { quote = 0; }
                    }
                    else if (ch == '"' || ch == '\'')
                    {
                        quote = ch;
                    }
                    else if (ch == '>')
                    {
                        break;
                    }
                }
            }
            return output.Length();
        }

        /// <summary>统计非注释标签的起始个数。</summary>
        /// <param name="html">输入 HTML 文本。</param>
        /// <returns>标签数量（不含注释与未闭合的 '&lt;'）。</returns>
        [[nodiscard]] static SizeType CountTags(StringView html) noexcept
        {
            const SizeType length = html.Length();
            SizeType count = 0;
            SizeType position = 0;
            while (position < length)
            {
                if (html[position] != '<') { ++position; continue; }
                if (position + 3 < length && html[position + 1] == '!' &&
                    html[position + 2] == '-' && html[position + 3] == '-')
                {
                    position += 4;
                    SizeType close = InvalidIndex;
                    for (SizeType index = position; index + 2 < length; ++index)
                    {
                        if (html[index] == '-' && html[index + 1] == '-' &&
                            html[index + 2] == '>')
                        {
                            close = index + 3;
                            break;
                        }
                    }
                    position = close == InvalidIndex ? length : close;
                    continue;
                }
                ++position;
                char quote = 0;
                bool closed = false;
                while (position < length)
                {
                    const char ch = html[position++];
                    if (quote != 0)
                    {
                        if (ch == quote) { quote = 0; }
                    }
                    else if (ch == '"' || ch == '\'')
                    {
                        quote = ch;
                    }
                    else if (ch == '>')
                    {
                        closed = true;
                        break;
                    }
                }
                if (closed) { ++count; }
            }
            return count;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/JoinOps.h ----
// ============================================================================
//  ASL/Text/JoinOps.h
//  字符串视图连接快速路径：预计算总长 + 单次预留 + 可选引用包装
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  拼接 CSV 行、URL 查询串与日志字段常把多个 StringView 用分隔符连接。
//  逐个使用 operator+ 会构造中间字符串并多次扩容；本文件先精确计算总
//  长度一次预留，再按"元素 + 分隔符"顺序写入，并提供总长估算与每项
//  加引号并双写引号的 JoinQuoted。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>多个字符串视图的分隔连接工具。</summary>
    class JoinOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JoinOps() = delete;

        /// <summary>计算连接后的精确字节数。</summary>
        /// <param name="items">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="separator">元素间分隔符。</param>
        /// <returns>连接结果字节数；元素为空或 items 为空指针时返回 0。</returns>
        [[nodiscard]] static SizeType TotalLength(const StringView* items,
                                                    SizeType count,
                                                    StringView separator) noexcept
        {
            if (items == nullptr || count == 0) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { total += items[i].Length(); }
            total += separator.Length() * (count - 1);
            return total;
        }

        /// <summary>把元素数组按分隔符连接并写出。</summary>
        /// <param name="items">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="separator">元素间分隔符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Join(const StringView* items, SizeType count,
                                            StringView separator, String& output)
        {
            output.Clear();
            if (items == nullptr || count == 0) { return 0; }
            output.Reserve(TotalLength(items, count, separator));
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0)
                {
                    const SizeType separatorLength = separator.Length();
                    for (SizeType j = 0; j < separatorLength; ++j)
                    {
                        output.PushBack(separator[j]);
                    }
                }
                const StringView item = items[i];
                for (SizeType j = 0; j < item.Length(); ++j)
                {
                    output.PushBack(item[j]);
                }
            }
            return output.Length();
        }

        /// <summary>每项加引用符并双写内部引用符后连接（CSV 风格）。</summary>
        /// <param name="items">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="separator">元素间分隔符。</param>
        /// <param name="quote">引用字符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType JoinQuoted(const StringView* items,
                                                   SizeType count,
                                                   StringView separator,
                                                   char quote, String& output)
        {
            output.Clear();
            output.Reserve(separator.Length());
            if (items == nullptr || count == 0) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0)
                {
                    const SizeType separatorLength = separator.Length();
                    for (SizeType j = 0; j < separatorLength; ++j)
                    {
                        output.PushBack(separator[j]);
                    }
                }
                output.PushBack(quote);
                const StringView item = items[i];
                for (SizeType j = 0; j < item.Length(); ++j)
                {
                    if (item[j] == quote) { output.PushBack(quote); }
                    output.PushBack(item[j]);
                }
                output.PushBack(quote);
            }
            return output.Length();
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/LineDiff.h ----
// ============================================================================
//  ASL/Text/LineDiff.h
//  行级差异计算：外部 DP 表的 LCS 回溯与三类编辑操作输出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码审查、生成文件对比与补丁预览需要按行给出相等/删除/插入序列。
//  本文件在调用方提供的 UInt32 DP 表上计算最长公共子序列，再从右下角
//  回溯并翻转得到操作序列（1=相等，2=删除，3=插入），零内部容器分配，
//  容量不足时返回 false 且不改输出。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>按行 LCS 差异计算工具。</summary>
    class LineDiff final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineDiff() = delete;

        /// <summary>计算 DP 表所需 UInt32 单元数。</summary>
        /// <param name="leftCount">左行数。</param>
        /// <param name="rightCount">右行数。</param>
        /// <returns>(m+1)*(n+1)；溢出时返回 0。</returns>
        [[nodiscard]] static SizeType RequiredCells(SizeType leftCount,
                                                      SizeType rightCount) noexcept
        {
            const SizeType rows = leftCount + 1;
            const SizeType cols = rightCount + 1;
            if (rows == 0 || cols == 0 || rows > static_cast<SizeType>(-1) / cols)
            {
                return 0;
            }
            return rows * cols;
        }

        /// <summary>计算两组行的 LCS 长度。</summary>
        /// <param name="left">左行数组。</param>
        /// <param name="leftCount">左行数。</param>
        /// <param name="right">右行数组。</param>
        /// <param name="rightCount">右行数。</param>
        /// <param name="dp">长度至少 RequiredCells 的 DP 数组。</param>
        /// <param name="dpCapacity">DP 数组容量。</param>
        /// <returns>公共行数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType LcsLength(const StringView* left,
                                                  SizeType leftCount,
                                                  const StringView* right,
                                                  SizeType rightCount,
                                                  UInt32* dp,
                                                  SizeType dpCapacity) noexcept
        {
            const SizeType cells = RequiredCells(leftCount, rightCount);
            if (cells == 0 || dp == nullptr || dpCapacity < cells ||
                (leftCount > 0 && left == nullptr) ||
                (rightCount > 0 && right == nullptr))
            {
                return 0;
            }
            const SizeType cols = rightCount + 1;
            for (SizeType i = 0; i <= leftCount; ++i)
            {
                for (SizeType j = 0; j <= rightCount; ++j)
                {
                    const SizeType at = i * cols + j;
                    if (i == 0 || j == 0) { dp[at] = 0; }
                    else if (left[i - 1] == right[j - 1])
                    {
                        dp[at] = dp[(i - 1) * cols + (j - 1)] + 1u;
                    }
                    else
                    {
                        const UInt32 up = dp[(i - 1) * cols + j];
                        const UInt32 before = dp[i * cols + (j - 1)];
                        dp[at] = up > before ? up : before;
                    }
                }
            }
            return static_cast<SizeType>(dp[leftCount * cols + rightCount]);
        }

        /// <summary>回溯生成行级操作序列。</summary>
        /// <param name="left">左行数组。</param>
        /// <param name="leftCount">左行数。</param>
        /// <param name="right">右行数组。</param>
        /// <param name="rightCount">右行数。</param>
        /// <param name="dp">DP 数组。</param>
        /// <param name="dpCapacity">DP 容量。</param>
        /// <param name="ops">操作数组：1=相等，2=删除左行，3=插入右行。</param>
        /// <param name="opCapacity">至少 leftCount+rightCount。</param>
        /// <param name="opCount">成功时写入操作条数。</param>
        /// <returns>容量足够返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool Diff(const StringView* left, SizeType leftCount,
                                         const StringView* right,
                                         SizeType rightCount, UInt32* dp,
                                         SizeType dpCapacity, UInt8* ops,
                                         SizeType opCapacity,
                                         SizeType& opCount) noexcept
        {
            if (dp == nullptr || ops == nullptr ||
                opCapacity < leftCount + rightCount ||
                LcsLength(left, leftCount, right, rightCount, dp, dpCapacity) == 0 &&
                (leftCount != 0 || rightCount != 0))
            {
                return false;
            }
            const SizeType cells = RequiredCells(leftCount, rightCount);
            if (cells == 0 || dpCapacity < cells) { return false; }
            const SizeType cols = rightCount + 1;
            SizeType i = leftCount;
            SizeType j = rightCount;
            SizeType count = 0;
            while (i > 0 || j > 0)
            {
                if (i > 0 && j > 0 && left[i - 1] == right[j - 1])
                {
                    ops[count++] = 1;
                    --i;
                    --j;
                }
                else if (i > 0 && (j == 0 || dp[(i - 1) * cols + j] >=
                                              dp[i * cols + (j - 1)]))
                {
                    ops[count++] = 2;
                    --i;
                }
                else
                {
                    ops[count++] = 3;
                    --j;
                }
            }
            for (SizeType a = 0, b = count; b > a + 1; ++a)
            {
                --b;
                const UInt8 temp = ops[a];
                ops[a] = ops[b];
                ops[b] = temp;
            }
            opCount = count;
            return true;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/LineEndingNormalizeOps.h ----
// ============================================================================
//  ASL/Text/LineEndingNormalizeOps.h
//  行尾归一化快速路径：CRLF / CR → LF，安全区段批量拷贝与原地压缩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  跨平台文本读入后常含 CRLF 或老的 CR 行尾。逐字节 PushBack 会反复检查
//  容量并阻碍大段 memcpy。本文件先一次扫描统计转换后的精确长度，再按
//  "普通区段 Append(StringView) + 行尾单字节写" 推进；另提供原地压缩，
//  只向前移动字节、输出长度 ≤ 输入长度、零额外分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>行尾归一化（CRLF / CR → LF）工具。</summary>
    class LineEndingNormalizeOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineEndingNormalizeOps() = delete;

        /// <summary>统计三类行尾出现次数。</summary>
        struct Counts
        {
            /// <summary>CRLF 双字节行尾个数。</summary>
            SizeType CrLf = 0;
            /// <summary>独立的 LF（非 CRLF）个数。</summary>
            SizeType Lf = 0;
            /// <summary>独立的 CR（非 CRLF）个数。</summary>
            SizeType Cr = 0;

            /// <summary>总行数（行尾总数）。</summary>
            /// <returns>CrLf + Lf + Cr。</returns>
            [[nodiscard]] SizeType Total() const noexcept
            {
                return CrLf + Lf + Cr;
            }
        };

        /// <summary>统计文本中的行尾类别。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>分类计数。</returns>
        [[nodiscard]] static Counts Count(StringView text) noexcept
        {
            Counts result;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    if (i + 1 < text.Length() && text[i + 1] == '\n')
                    {
                        ++result.CrLf;
                        ++i;
                    }
                    else
                    {
                        ++result.Cr;
                    }
                }
                else if (text[i] == '\n')
                {
                    ++result.Lf;
                }
            }
            return result;
        }

        /// <summary>计算归一化后的精确字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>Normalize 返回的字符串长度。</returns>
        [[nodiscard]] static SizeType NormalizedLength(StringView text) noexcept
        {
            const Counts counts = Count(text);
            return text.Length() - counts.CrLf;
        }

        /// <summary>判断文本是否已全部使用 LF（不含 CR 字节）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>无 CR 返回 true。</returns>
        [[nodiscard]] static bool IsNormalized(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r') { return false; }
            }
            return true;
        }

        /// <summary>归一化并追加到目标字符串（精确预留一次）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">追加目标。</param>
        static void NormalizeInto(StringView text, String& output)
        {
            const SizeType extra = NormalizedLength(text);
            if (extra == 0) { return; }
            output.Reserve(output.Length() + extra);
            SizeType safeStart = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '\r')
                {
                    if (i > safeStart)
                    {
                        output.Append(StringView(text.Data() + safeStart, i - safeStart));
                    }
                    output.PushBack('\n');
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                    safeStart = i + 1;
                }
            }
            if (text.Length() > safeStart)
            {
                output.Append(StringView(text.Data() + safeStart,
                                         text.Length() - safeStart));
            }
        }

        /// <summary>归一化文本为 LF 行尾。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>归一化结果。</returns>
        [[nodiscard]] static String Normalize(StringView text)
        {
            String output;
            NormalizeInto(text, output);
            return output;
        }

        /// <summary>原地归一化可变缓冲区，返回新的有效长度（≤ 原长度）。</summary>
        /// <param name="data">可写字符缓冲区。</param>
        /// <param name="length">原始有效长度。</param>
        /// <returns>归一化后的有效长度；data 为空时返回 0。</returns>
        static SizeType NormalizeInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType write = 0;
            for (SizeType read = 0; read < length; ++read)
            {
                const char ch = data[read];
                if (ch == '\r')
                {
                    data[write++] = '\n';
                    if (read + 1 < length && data[read + 1] == '\n') { ++read; }
                }
                else
                {
                    data[write++] = ch;
                }
            }
            return write;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/LineScan.h ----
// ============================================================================
//  ASL/Text/LineScan.h
//  零拷贝行游标：统一处理 LF / CRLF / CR 行尾与末行无换行
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志、CSV 记录与配置文件逐行扫描时，常见做法先按 '\n' 切分再手工去掉
//  末尾 '\r'，会产生容器分配并遗漏独立 CR 行尾。本文件以游标推进：
//  每行返回指向原缓冲的 StringView，自动吞掉 CRLF 的 CR 与 LF，支持独立
//  CR 行尾，且末尾换行不会产生多余空行；另提供行计数与按下标定位。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>零拷贝逐行扫描游标工具。</summary>
    class LineScan final
    {
    public:
        /// <summary>扫描状态：源文本、当前偏移与已读行号。</summary>
        struct Cursor
        {
            /// <summary>源文本视图。</summary>
            StringView Source;
            /// <summary>下一行起始字节偏移。</summary>
            SizeType Offset = 0;
            /// <summary>已返回行数（从 0 开始计数）。</summary>
            SizeType LineIndex = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        LineScan() = delete;

        /// <summary>创建指向文本起点的行游标。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>初始游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView text) noexcept
        {
            return Cursor{text, 0, 0};
        }

        /// <summary>读取下一行内容（不含行尾换行符）。</summary>
        /// <param name="cursor">读写游标，成功后推进到下一行。</param>
        /// <param name="line">输出行视图；结束后清空。</param>
        /// <returns>读到一行返回 true；到达末尾返回 false。</returns>
        static bool Next(Cursor& cursor, StringView& line) noexcept
        {
            const SizeType length = cursor.Source.Length();
            if (cursor.Offset >= length)
            {
                cursor.Offset = length;
                line = StringView();
                return false;
            }
            const SizeType start = cursor.Offset;
            SizeType pos = start;
            while (pos < length && cursor.Source[pos] != '\n' && cursor.Source[pos] != '\r')
            {
                ++pos;
            }
            line = cursor.Source.SubView(start, pos - start);
            if (pos < length)
            {
                if (cursor.Source[pos] == '\r' && pos + 1 < length &&
                    cursor.Source[pos + 1] == '\n')
                {
                    pos += 2;
                }
                else
                {
                    ++pos;
                }
            }
            cursor.Offset = pos;
            ++cursor.LineIndex;
            return true;
        }

        /// <summary>统计文本行数（空文本为 0，末尾换行不额外计行）。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
            Cursor cursor = Begin(text);
            StringView line;
            SizeType count = 0;
            while (Next(cursor, line)) { ++count; }
            return count;
        }

        /// <summary>收集全部行视图。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>行视图列表，生命周期与 text 一致。</returns>
        [[nodiscard]] static Collections::List<StringView> Collect(StringView text)
        {
            Collections::List<StringView> lines;
            Cursor cursor = Begin(text);
            StringView line;
            while (Next(cursor, line)) { lines.PushBack(line); }
            return lines;
        }

        /// <summary>按零基行号取单行视图。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="lineIndex">目标行号（从 0 开始）。</param>
        /// <param name="line">命中行视图。</param>
        /// <returns>行号存在返回 true，否则 false 且不修改 line。</returns>
        [[nodiscard]] static bool LineAt(StringView text, SizeType lineIndex,
                                          StringView& line) noexcept
        {
            Cursor cursor = Begin(text);
            StringView current;
            while (Next(cursor, current))
            {
                if (cursor.LineIndex - 1 == lineIndex)
                {
                    line = current;
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/NumberParse.h ----
// ============================================================================
//  ASL/Text/NumberParse.h
//  十进制/十六进制整数查表解析：零分配、逐位溢出检测
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用词法转换在短整数上要构造临时缓冲并调用系统转换函数；
//  协议头、配置项、索引字段的解析却要求严格整串消费、无空白、可预测溢出。
//  本文件用 256 项数字值表把"判数字 + 取值"合成一次查表，循环内只做
//  无符号乘加与上限比较，失败时绝不修改输出参数。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <limits>

namespace ASL::Text
{
    /// <summary>严格整数文本解析快速路径。</summary>
    class NumberParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NumberParse() = delete;

    private:
        [[nodiscard]] static StringView SkipLeadingSpace(StringView text) noexcept
        {
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const unsigned char code = static_cast<unsigned char>(text[i]);
                if (code != 0x20u && (code < 0x09u || code > 0x0Du)) { break; }
                ++i;
            }
            return text.SubView(i);
        }

    public:
        /// <summary>返回 256 项十进制数字值表（非数字为 0xFF）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* DecimalDigitTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0xFFu; }
                    for (int i = '0'; i <= '9'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - '0');
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>返回 256 项十六进制数字值表（非十六进制数字为 0xFF）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* HexDigitTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0xFFu; }
                    for (int i = '0'; i <= '9'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - '0');
                    }
                    for (int i = 'a'; i <= 'f'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - 'a' + 10);
                    }
                    for (int i = 'A'; i <= 'F'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - 'A' + 10);
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>解析无符号十进制整数（允许前导 ASCII 空白与单个 +，与 LexicalCast 一致）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool TryParseUInt64(StringView text, UInt64& output) noexcept
        {
            text = SkipLeadingSpace(text);
            if (!text.IsEmpty() && text[0] == '+') { text = text.SubView(1); }
            if (text.IsEmpty()) { return false; }
            const UInt8* table = DecimalDigitTable();
            UInt64 value = 0;
            constexpr UInt64 limit = static_cast<UInt64>(-1);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const UInt8 digit = table[static_cast<unsigned char>(text[i])];
                if (digit == 0xFFu) { return false; }
                if (value > (limit - digit) / 10u) { return false; }
                value = value * 10u + digit;
            }
            output = value;
            return true;
        }

        /// <summary>解析有符号十进制整数（允许前导 ASCII 空白与 +/-，与 LexicalCast 一致）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且在 Int64 范围内返回 true。</returns>
        [[nodiscard]] static bool TryParseInt64(StringView text, Int64& output) noexcept
        {
            text = SkipLeadingSpace(text);
            if (text.IsEmpty()) { return false; }
            SizeType start = 0;
            bool negative = false;
            if (text[0] == '-' || text[0] == '+')
            {
                negative = text[0] == '-';
                start = 1;
            }
            if (start >= text.Length()) { return false; }
            const UInt8* table = DecimalDigitTable();
            const UInt64 limit = negative ? (static_cast<UInt64>(1) << 63)
                                          : ((static_cast<UInt64>(1) << 63) - 1u);
            UInt64 value = 0;
            for (SizeType i = start; i < text.Length(); ++i)
            {
                const UInt8 digit = table[static_cast<unsigned char>(text[i])];
                if (digit == 0xFFu) { return false; }
                if (value > (limit - digit) / 10u) { return false; }
                value = value * 10u + digit;
            }
            output = negative
                         ? (value == (static_cast<UInt64>(1) << 63)
                                ? std::numeric_limits<Int64>::min()
                                : -static_cast<Int64>(value))
                         : static_cast<Int64>(value);
            return true;
        }

        /// <summary>解析 32 位有符号十进制整数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且在 Int32 范围内返回 true。</returns>
        [[nodiscard]] static bool TryParseInt32(StringView text, Int32& output) noexcept
        {
            Int64 value = 0;
            if (!TryParseInt64(text, value)) { return false; }
            if (value < -2147483648LL || value > 2147483647LL) { return false; }
            output = static_cast<Int32>(value);
            return true;
        }

        /// <summary>解析十六进制整数（可选 0x/0X 前缀，不允许空白与符号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool TryParseHex64(StringView text, UInt64& output) noexcept
        {
            SizeType start = 0;
            if (text.Length() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
            {
                start = 2;
            }
            if (start >= text.Length()) { return false; }
            const UInt8* table = HexDigitTable();
            UInt64 value = 0;
            constexpr UInt64 limit = static_cast<UInt64>(-1);
            for (SizeType i = start; i < text.Length(); ++i)
            {
                const UInt8 digit = table[static_cast<unsigned char>(text[i])];
                if (digit == 0xFFu) { return false; }
                if (value > (limit - digit) / 16u) { return false; }
                value = value * 16u + digit;
            }
            output = value;
            return true;
        }

        /// <summary>解析失败时返回回退值的有符号整数读取。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="fallback">解析失败时返回的值。</param>
        /// <returns>解析结果或 fallback。</returns>
        [[nodiscard]] static Int64 ParseInt64Or(StringView text,
                                                Int64 fallback) noexcept
        {
            Int64 value = fallback;
            return TryParseInt64(text, value) ? value : fallback;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/Padding.h ----
// ============================================================================
//  ASL/Text/Padding.h
//  文本填充快速路径：单次预留 + 批量填充字符 + 数字零填充
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志对齐列、表格固定列宽与编号补零常需要左/右/居中填充。逐字符拼接
//  会产生多次边界检查；本文件计算精确输出长度后一次预留，把填充部分
//  连续写入再追加原文，居中时奇数余量右侧多 1；另提供有符号整数的
//  零填充（符号计入宽度，如 -0042），溢出宽度时保持完整数字。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>字符串与数字填充格式化工具。</summary>
    class Padding final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Padding() = delete;

        /// <summary>左侧填充直到达到指定宽度并追加到输出。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标字节宽度。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="fill">填充字节，默认空格。</param>
        static void AppendLeft(StringView text, SizeType width, String& output,
                                char fill = ' ')
        {
            if (text.Length() >= width) { output.Append(text); return; }
            const SizeType pad = width - text.Length();
            output.Reserve(output.Length() + width);
            AppendFill(fill, pad, output);
            output.Append(text);
        }

        /// <summary>右侧填充直到达到指定宽度并追加到输出。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标字节宽度。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="fill">填充字节。</param>
        static void AppendRight(StringView text, SizeType width, String& output,
                                 char fill = ' ')
        {
            if (text.Length() >= width) { output.Append(text); return; }
            const SizeType pad = width - text.Length();
            output.Reserve(output.Length() + width);
            output.Append(text);
            AppendFill(fill, pad, output);
        }

        /// <summary>两侧填充使其居中（奇数余量右侧多 1）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标字节宽度。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="fill">填充字节。</param>
        static void AppendCenter(StringView text, SizeType width, String& output,
                                  char fill = ' ')
        {
            if (text.Length() >= width) { output.Append(text); return; }
            const SizeType pad = width - text.Length();
            const SizeType left = pad / 2;
            const SizeType right = pad - left;
            output.Reserve(output.Length() + width);
            AppendFill(fill, left, output);
            output.Append(text);
            AppendFill(fill, right, output);
        }

        /// <summary>左侧填充并返回新字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="fill">填充字节。</param>
        /// <returns>填充结果。</returns>
        [[nodiscard]] static String Left(StringView text, SizeType width,
                                          char fill = ' ')
        {
            String output;
            AppendLeft(text, width, output, fill);
            return output;
        }

        /// <summary>右侧填充并返回新字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="fill">填充字节。</param>
        /// <returns>填充结果。</returns>
        [[nodiscard]] static String Right(StringView text, SizeType width,
                                           char fill = ' ')
        {
            String output;
            AppendRight(text, width, output, fill);
            return output;
        }

        /// <summary>居中填充并返回新字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="fill">填充字节。</param>
        /// <returns>填充结果。</returns>
        [[nodiscard]] static String Center(StringView text, SizeType width,
                                            char fill = ' ')
        {
            String output;
            AppendCenter(text, width, output, fill);
            return output;
        }

        /// <summary>把有符号整数按指定最小宽度零填充并追加。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="width">最小总字符数（负号计入宽度）。</param>
        /// <param name="output">追加目标。</param>
        static void AppendZeroPadded(Int64 value, SizeType width, String& output)
        {
            char reversed[20];
            SizeType digits = 0;
            UInt64 magnitude = 0;
            if (value < 0)
            {
                magnitude = static_cast<UInt64>(-(value + 1)) + 1ull;
            }
            else
            {
                magnitude = static_cast<UInt64>(value);
            }
            if (magnitude == 0)
            {
                reversed[digits++] = '0';
            }
            else
            {
                while (magnitude != 0)
                {
                    reversed[digits++] = static_cast<char>('0' + (magnitude % 10));
                    magnitude /= 10;
                }
            }
            const SizeType total = digits + (value < 0 ? 1 : 0);
            output.Reserve(output.Length() + (total > width ? total : width));
            if (value < 0) { output.PushBack('-'); }
            if (width > total)
            {
                AppendFill('0', width - total, output);
            }
            while (digits > 0) { output.PushBack(reversed[--digits]); }
        }

    private:
        static void AppendFill(char fill, SizeType count, String& output)
        {
            for (SizeType i = 0; i < count; ++i) { output.PushBack(fill); }
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/PorterStemmerMemo.h ----
// ============================================================================
//  ASL/Text/PorterStemmerMemo.h
//  带缓存的 Porter 词干提取：结果与 PorterStemmer 完全一致
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  TextRank、BM25、搜索建议都会对**同一批词**反复取词干：一篇文章里 "running"
//  可能出现几十次，每次都重跑一遍 Porter 状态机（多轮后缀判定 + 字符串改写）
//  是纯浪费。本文件在 PorterStemmer 之上加一层小型 LRU 风格缓存（线性表 +
//  容量上限），并保持**输出逐字节一致**；非 ASCII 词直接原样返回，避免把
//  UTF-8 多字节序列当拉丁字母处理而破坏文本。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 缓存用线性表而非哈希表：词表通常几十到几百项，避免额外哈希开销；
//  * 容量上限 4096，超出后清空重建（实现简单、避免链表维护）；
//  * 只缓存 ASCII 词；非 ASCII 词不进缓存（避免占用容量）；
//  * CacheHits/CacheSize 暴露给测试与监控，不参与语义。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "PorterStemmer.h"

#include <string>

namespace ASL::Text
{
    /// <summary>带缓存的 Porter 词干提取器。</summary>
    class PorterStemmerMemo final
    {
    public:
        /// <summary>缓存容量上限。</summary>
        static constexpr SizeType MaxCacheEntries = 4096;

        /// <summary>清空缓存与计数。</summary>
        void Clear() noexcept
        {
            cache.Clear();
            hits = 0;
            misses = 0;
        }

        /// <summary>命中次数。</summary>
        /// <returns>缓存命中数。</returns>
        [[nodiscard]] SizeType CacheHits() const noexcept { return hits; }

        /// <summary>未命中次数。</summary>
        /// <returns>缓存未命中数。</returns>
        [[nodiscard]] SizeType CacheMisses() const noexcept { return misses; }

        /// <summary>当前缓存条目数。</summary>
        /// <returns>条目数。</returns>
        [[nodiscard]] SizeType CacheSize() const noexcept { return cache.Count(); }

        /// <summary>取词干（带缓存）。</summary>
        /// <param name="word">单词。</param>
        /// <returns>词干；非 ASCII 词原样返回。</returns>
        [[nodiscard]] String Stem(StringView word)
        {
            if (!IsAsciiWord(word))
            {
                return String(word);
            }
            const String key(word);
            for (SizeType index = 0; index < cache.Count(); ++index)
            {
                if (cache[index].Word == key)
                {
                    ++hits;
                    return cache[index].Stem;
                }
            }
            ++misses;
            if (cache.Count() >= MaxCacheEntries) { cache.Clear(); }
            Entry entry;
            entry.Word = key;
            entry.Stem = StemUncached(word);
            cache.PushBack(std::move(entry));
            return cache[cache.Count() - 1].Stem;
        }

        /// <summary>取词干（不走缓存，直接调用 PorterStemmer）。</summary>
        /// <param name="word">单词。</param>
        /// <returns>词干；非 ASCII 词原样返回。</returns>
        [[nodiscard]] static String StemUncached(StringView word)
        {
            if (!IsAsciiWord(word))
            {
                return String(word);
            }
            const std::string source(word.Data(), word.Length());
            const std::string stemmed = PorterStemmer::Stem(source);
            return String(stemmed.c_str());
        }

        /// <summary>是否只含 ASCII 字母（允许结尾撇号与内部连字符由调用方过滤）。</summary>
        /// <param name="word">单词。</param>
        /// <returns>全是 ASCII 字符返回 true（空词返回 false）。</returns>
        [[nodiscard]] static bool IsAsciiWord(StringView word) noexcept
        {
            if (word.IsEmpty()) { return false; }
            const SizeType wordLength = word.Length();
            for (SizeType index = 0; index < wordLength; ++index)
            {
                if (static_cast<unsigned char>(word[index]) >= 0x80) { return false; }
            }
            return true;
        }

    private:
        /// <summary>缓存条目。</summary>
        struct Entry
        {
            /// <summary>原词。</summary>
            String Word;
            /// <summary>词干。</summary>
            String Stem;
        };

        /// <summary>缓存表。</summary>
        Collections::List<Entry> cache;
        /// <summary>命中计数。</summary>
        SizeType hits = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses = 0;
    };
}  // namespace ASL::Text

// ---- 合并自 Text/ReplaceAll.h ----
// ============================================================================
//  ASL/Text/ReplaceAll.h
//  ASCII 子串批量替换快速路径：先定位再整段追加，单次预留输出缓冲
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板展开、路径改写与日志脱敏常需要在字符串中替换全部子串。逐字符
//  PushBack 并在每次命中时插入替换串会反复扩容；本文件一次扫描记录命中
//  区间，按"原样区段 + 替换串"顺序写出，并支持计数与删除两种轻量用法。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>子串非重叠替换、删除与计数工具。</summary>
    class ReplaceAll final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReplaceAll() = delete;

        /// <summary>统计模式在文本中不重叠出现的次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="from">待查找子串；空串返回 0。</param>
        /// <returns>非重叠出现次数。</returns>
        [[nodiscard]] static SizeType Count(StringView text, StringView from) noexcept
        {
            const SizeType m = from.Length();
            if (m == 0 || m > text.Length()) { return 0; }
            SizeType count = 0;
            SizeType pos = 0;
            while (pos + m <= text.Length())
            {
                if (MatchesAt(text, pos, from))
                {
                    ++count;
                    pos += m;
                }
                else
                {
                    ++pos;
                }
            }
            return count;
        }

        /// <summary>把文本中所有非重叠的 from 替换为 to 并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="from">待替换子串；空串时原样输出并返回 0。</param>
        /// <param name="to">替换目标串。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>实际替换次数。</returns>
        [[nodiscard]] static SizeType Replace(StringView text, StringView from,
                                               StringView to, String& output)
        {
            output.Clear();
            const SizeType m = from.Length();
            if (m == 0)
            {
                AppendView(output, text);
                return 0;
            }
            const SizeType hits = Count(text, from);
            const SizeType resultLength = text.Length() + hits * (to.Length() - m);
            output.Reserve(resultLength);
            SizeType replacements = 0;
            SizeType copied = 0;
            SizeType pos = 0;
            while (pos + m <= text.Length())
            {
                if (MatchesAt(text, pos, from))
                {
                    AppendRange(output, text, copied, pos - copied);
                    AppendView(output, to);
                    copied = pos + m;
                    pos = copied;
                    ++replacements;
                }
                else
                {
                    ++pos;
                }
            }
            AppendRange(output, text, copied, text.Length() - copied);
            return replacements;
        }

        /// <summary>删除文本中所有非重叠的 pattern 并写出。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="pattern">待删除子串；空串时原样输出并返回 0。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>删除次数。</returns>
        [[nodiscard]] static SizeType Erase(StringView text, StringView pattern,
                                             String& output)
        {
            return Replace(text, pattern, StringView(), output);
        }

    private:
        [[nodiscard]] static bool MatchesAt(StringView text, SizeType pos,
                                             StringView needle) noexcept
        {
            const SizeType needleLength = needle.Length();
            for (SizeType i = 0; i < needleLength; ++i)
            {
                if (text[pos + i] != needle[i]) { return false; }
            }
            return true;
        }

        static void AppendRange(String& output, StringView text, SizeType start,
                                SizeType count)
        {
            if (count == 0) { return; }
            output.Reserve(output.Length() + count);
            for (SizeType i = 0; i < count; ++i)
            {
                output.PushBack(text[start + i]);
            }
        }

        static void AppendView(String& output, StringView text)
        {
            AppendRange(output, text, 0, text.Length());
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/ShellQuote.h ----
// ============================================================================
//  ASL/Text/ShellQuote.h
//  POSIX shell 参数引用：安全字符直通，其余单引号包裹并转义内部单引号
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>POSIX shell 参数引用工具。</summary>
    class ShellQuote final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ShellQuote() = delete;

        /// <summary>判断文本是否需要引用。</summary>
        /// <param name="text">待判定文本。</param>
        /// <returns>空串或含不安全字符返回 true。</returns>
        [[nodiscard]] static bool NeedsQuote(StringView text) noexcept
        {
            if (text.IsEmpty()) { return true; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(text[index]);
                const bool safe = (ch >= 'a' && ch <= 'z') ||
                                  (ch >= 'A' && ch <= 'Z') ||
                                  (ch >= '0' && ch <= '9') ||
                                  ch == '_' || ch == '@' || ch == '%' ||
                                  ch == '+' || ch == '=' || ch == ':' ||
                                  ch == ',' || ch == '.' || ch == '/' ||
                                  ch == '-';
                if (!safe) { return true; }
            }
            return false;
        }

        /// <summary>把文本引用为单个 shell 参数。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Quote(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (!NeedsQuote(text))
            {
                const SizeType textLength = text.Length();
                for (SizeType index = 0; index < textLength; ++index)
                {
                    output.PushBack(text[index]);
                }
                return output.Length();
            }
            output.PushBack('\'');
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch == '\'')
                {
                    output.Append(StringView("'\\''"));
                }
                else
                {
                    output.PushBack(ch);
                }
            }
            output.PushBack('\'');
            return output.Length();
        }

        /// <summary>把参数数组引用为以空格分隔的命令行片段。</summary>
        /// <param name="arguments">参数视图数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType QuoteAll(const StringView* arguments,
                                                SizeType count, String& output)
        {
            output.Clear();
            output.Reserve(count);
            if (arguments == nullptr) { return 0; }
            String part;
            for (SizeType index = 0; index < count; ++index)
            {
                if (index != 0) { output.PushBack(' '); }
                (void)Quote(arguments[index], part);
                for (SizeType i = 0; i < part.Length(); ++i)
                {
                    output.PushBack(part[i]);
                }
            }
            return output.Length();
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/SplitAny.h ----
// ============================================================================
//  ASL/Text/SplitAny.h
//  多分隔符零拷贝分词游标：256 项位图 + 单遍推进
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  StringView::SplitAny 一次性构造片段列表（便于批量处理），但流式解析
//  （如逐行读取 CSV 记录、按空白与标点切词）只需要顺序取片段，避免容器
//  分配。本文件复用 256 项分隔符位图，以游标逐段返回视图，支持计数、
//  限量收集与跳过空段，行为与 SplitAny 的非裁剪选项一致。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>按任意 ASCII 分隔符集合切分的零拷贝游标。</summary>
    class SplitAny final
    {
    public:
        /// <summary>分词游标：源视图、当前位置与分隔符位图。</summary>
        struct Cursor
        {
            /// <summary>待扫描源文本。</summary>
            StringView Source;
            /// <summary>当前读取偏移。</summary>
            SizeType Offset = 0;
            /// <summary>256 项分隔符位图（1 表示该字节为分隔符）。</summary>
            UInt8 Separators[256] = {};
            /// <summary>是否已产出最后一个片段（用于无分隔符与末尾空段）。</summary>
            bool Done = false;
        };

        /// <summary>静态类，禁止实例化。</summary>
        SplitAny() = delete;

        /// <summary>构建指向文本起点的分词游标。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="separators">任意字符分隔符集合；空集合视为无分隔符。</param>
        /// <returns>已布置位图的游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView text,
                                           StringView separators) noexcept
        {
            Cursor cursor;
            cursor.Source = text;
            const SizeType separatorsLength = separators.Length();
            for (SizeType i = 0; i < separatorsLength; ++i)
            {
                cursor.Separators[static_cast<unsigned char>(separators[i])] = 1;
            }
            return cursor;
        }

        /// <summary>读取下一个字段视图。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="piece">成功时写入片段视图，结束后为空；片段可为空串。</param>
        /// <returns>仍有片段返回 true，读完返回 false。</returns>
        static bool Next(Cursor& cursor, StringView& piece) noexcept
        {
            if (cursor.Done)
            {
                piece = StringView();
                return false;
            }
            const SizeType length = cursor.Source.Length();
            const SizeType start = cursor.Offset;
            if (start > length)
            {
                cursor.Done = true;
                piece = StringView();
                return false;
            }
            SizeType end = start;
            while (end < length &&
                   cursor.Separators[static_cast<unsigned char>(cursor.Source[end])] == 0)
            {
                ++end;
            }
            piece = cursor.Source.SubView(start, end - start);
            if (end >= length)
            {
                cursor.Offset = length + 1;
                cursor.Done = true;
            }
            else
            {
                cursor.Offset = end + 1;
            }
            return true;
        }

        /// <summary>统计切分后的片段总数（含空片段）。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="separators">分隔符集合。</param>
        /// <returns>片段个数；空文本返回 1。</returns>
        [[nodiscard]] static SizeType Count(StringView text,
                                             StringView separators) noexcept
        {
            Cursor cursor = Begin(text, separators);
            StringView piece;
            SizeType count = 0;
            while (Next(cursor, piece)) { ++count; }
            return count;
        }

        /// <summary>收集全部片段视图。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="separators">分隔符集合。</param>
        /// <param name="removeEmpty">true 时丢弃空片段。</param>
        /// <param name="limit">最多收集片段数；0 表示不限制。</param>
        /// <returns>片段视图列表，生命周期与 text 一致。</returns>
        [[nodiscard]] static Collections::List<StringView> Collect(
            StringView text, StringView separators, bool removeEmpty = false,
            SizeType limit = 0)
        {
            Collections::List<StringView> pieces;
            Cursor cursor = Begin(text, separators);
            StringView piece;
            while (Next(cursor, piece))
            {
                if (removeEmpty && piece.IsEmpty()) { continue; }
                pieces.PushBack(piece);
                if (limit != 0 && pieces.Count() >= limit) { break; }
            }
            return pieces;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/SqueezeSpaces.h ----
// ============================================================================
//  ASL/Text/SqueezeSpaces.h
//  空白折叠与词数统计：连续空白压成单空格，可选去首尾
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 空白折叠、词数统计与空文本判断。</summary>
    class SqueezeSpaces final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqueezeSpaces() = delete;

        /// <summary>是否为 ASCII 空白（空格、制表、回车、换行、垂直制表、换页）。</summary>
        /// <param name="ch">输入字节。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
                   ch == '\v' || ch == '\f';
        }

        /// <summary>折叠连续 ASCII 空白为单个空格。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="trim">是否去除首尾空白。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Squeeze(StringView text, String& output,
                                               bool trim = true)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool pendingSpace = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (IsSpace(text[index]))
                {
                    pendingSpace = true;
                    continue;
                }
                if (pendingSpace)
                {
                    if (!(trim && output.IsEmpty())) { output.PushBack(' '); }
                    pendingSpace = false;
                }
                output.PushBack(text[index]);
            }
            if (pendingSpace && !trim) { output.PushBack(' '); }
            return output.Length();
        }

        /// <summary>统计以 ASCII 空白分隔的词数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>词数（连续空白不重复计数）。</returns>
        [[nodiscard]] static SizeType CountWords(StringView text) noexcept
        {
            SizeType count = 0;
            bool inside = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (IsSpace(text[index]))
                {
                    inside = false;
                }
                else if (!inside)
                {
                    inside = true;
                    ++count;
                }
            }
            return count;
        }

        /// <summary>判断文本是否全为空白（空串视为空白）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全为空白返回 true。</returns>
        [[nodiscard]] static bool IsBlank(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (!IsSpace(text[index])) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/TokenScan.h ----
// ============================================================================
//  ASL/Text/TokenScan.h
//  轻量词法扫描游标：标识符/数字/字符串/单字符运算符零拷贝切分
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置表达式、简单脚本与查询语言只需要将文本切成若干粗粒度 token，
//  完整编译器前端过重。本文件提供无分配 Next 游标：跳过 ASCII 空白后
//  识别标识符（字母/_/$ 开头）、十进制数字（含小数与指数）、引号字符串
//  （处理反斜杠转义，未闭合归为 Unknown）与单字节运算符，视图指向原文本。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>粗粒度词法单元类别。</summary>
    enum class TokenScanKind : UInt8
    {
        /// <summary>输入结束标记。</summary>
        End = 0,
        /// <summary>标识符或关键字。</summary>
        Identifier = 1,
        /// <summary>十进制数字字面量。</summary>
        Number = 2,
        /// <summary>单引号或双引号字符串（含引号）。</summary>
        String = 3,
        /// <summary>单个运算符或标点字符。</summary>
        Operator = 4,
        /// <summary>无法识别的片段（如未闭合字符串）。</summary>
        Unknown = 5
    };

    /// <summary>扫描得到的词法单元视图。</summary>
    struct TokenScanToken
    {
        /// <summary>token 文本（未闭合字符串为剩余输入）。</summary>
        StringView Text;
        /// <summary>token 类别；输入结束时为 End。</summary>
        TokenScanKind Kind = TokenScanKind::End;
    };

    /// <summary>零拷贝词法扫描工具。</summary>
    class TokenScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TokenScan() = delete;

        /// <summary>读取下一个 token。</summary>
        /// <param name="text">完整源文本。</param>
        /// <param name="offset">读写字节偏移，成功后推进到 token 末尾。</param>
        /// <param name="token">输出 token 视图与类别。</param>
        /// <returns>读到 token 返回 true；输入空白或结束时返回 false（token.Kind 为 End）。</returns>
        static bool Next(StringView text, SizeType& offset, TokenScanToken& token) noexcept
        {
            token.Text = StringView();
            token.Kind = TokenScanKind::End;
            const SizeType length = text.Length();
            SizeType pos = offset;
            while (pos < length && IsSpace(text[pos])) { ++pos; }
            if (pos >= length)
            {
                offset = length;
                return false;
            }
            const char first = text[pos];
            if (IsIdentifierStart(first))
            {
                const SizeType start = pos++;
                while (pos < length && IsIdentifierPart(text[pos])) { ++pos; }
                token.Text = text.SubView(start, pos - start);
                token.Kind = TokenScanKind::Identifier;
                offset = pos;
                return true;
            }
            if (first >= '0' && first <= '9')
            {
                const SizeType start = pos;
                while (pos < length && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                if (pos + 1 < length && text[pos] == '.' &&
                    text[pos + 1] >= '0' && text[pos + 1] <= '9')
                {
                    ++pos;
                    while (pos < length && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                }
                if (pos < length && (text[pos] == 'e' || text[pos] == 'E'))
                {
                    SizeType cursor = pos + 1;
                    if (cursor < length && (text[cursor] == '+' || text[cursor] == '-'))
                    {
                        ++cursor;
                    }
                    if (cursor < length && text[cursor] >= '0' && text[cursor] <= '9')
                    {
                        ++cursor;
                        while (cursor < length && text[cursor] >= '0' &&
                               text[cursor] <= '9')
                        {
                            ++cursor;
                        }
                        pos = cursor;
                    }
                }
                token.Text = text.SubView(start, pos - start);
                token.Kind = TokenScanKind::Number;
                offset = pos;
                return true;
            }
            if (first == '"' || first == '\'')
            {
                const char quote = first;
                const SizeType start = pos++;
                bool closed = false;
                while (pos < length)
                {
                    const char ch = text[pos++];
                    if (ch == '\\' && pos < length)
                    {
                        ++pos;
                        continue;
                    }
                    if (ch == quote)
                    {
                        closed = true;
                        break;
                    }
                }
                token.Text = text.SubView(start, pos - start);
                token.Kind = closed ? TokenScanKind::String : TokenScanKind::Unknown;
                offset = pos;
                return true;
            }
            ++pos;
            token.Text = text.SubView(pos - 1, 1);
            token.Kind = TokenScanKind::Operator;
            offset = pos;
            return true;
        }

    private:
        static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
        }

        static bool IsIdentifierStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   ch == '_' || ch == '$';
        }

        static bool IsIdentifierPart(char ch) noexcept
        {
            return IsIdentifierStart(ch) || (ch >= '0' && ch <= '9');
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/TrimOps.h ----
// ============================================================================
//  ASL/Text/TrimOps.h
//  ASCII 空白裁剪查表：零分配视图裁剪 + 原地就地收缩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用 String::Trim() 会构造新 String（可能分配堆内存），而配置、日志与
//  协议解析中的裁剪结果通常只需要一个 StringView。本文件用 256 项查表把
//  空白判定降为一次内存访问，提供无分配的视图裁剪与原地长度收缩两种路径，
//  空白集合与 BasicStringView::Trim()（ASCII 空白）保持一致。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 空白裁剪快速路径。</summary>
    class TrimOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrimOps() = delete;

        /// <summary>返回 256 项空白标记表（空格、制表、换行、回车、垂直制表、换页、NUL）。</summary>
        /// <returns>只读表指针，下标为字节值。</returns>
        [[nodiscard]] static const UInt8* WhitespaceTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    values['\t'] = 1;
                    values['\n'] = 1;
                    values['\v'] = 1;
                    values['\f'] = 1;
                    values['\r'] = 1;
                    values[' '] = 1;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>判断单个字节是否为 ASCII 空白。</summary>
        /// <param name="value">字节值。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsWhite(char value) noexcept
        {
            return WhitespaceTable()[static_cast<unsigned char>(value)] != 0;
        }

        /// <summary>裁剪首尾 ASCII 空白并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图；全空白时为空视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            return TrimEnd(TrimStart(text));
        }

        /// <summary>裁剪首部 ASCII 空白并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首部非空白起始的视图。</returns>
        [[nodiscard]] static StringView TrimStart(StringView text) noexcept
        {
            const UInt8* table = WhitespaceTable();
            SizeType begin = 0;
            const SizeType length = text.Length();
            while (begin < length && table[static_cast<unsigned char>(text[begin])] != 0)
            {
                ++begin;
            }
            return StringView(text.Data() + begin, length - begin);
        }

        /// <summary>裁剪尾部 ASCII 空白并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>尾部非空白结束的视图。</returns>
        [[nodiscard]] static StringView TrimEnd(StringView text) noexcept
        {
            const UInt8* table = WhitespaceTable();
            SizeType length = text.Length();
            while (length > 0 && table[static_cast<unsigned char>(text[length - 1])] != 0)
            {
                --length;
            }
            return StringView(text.Data(), length);
        }

        /// <summary>原地收缩可变缓冲区首尾空白，不移动任何字节。</summary>
        /// <param name="data">可写字符缓冲区。</param>
        /// <param name="length">有效字节数。</param>
        /// <returns>指向原缓冲区内部、收缩后的视图；调用方仍负责原缓冲区释放。</returns>
        [[nodiscard]] static StringView TrimInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return StringView(); }
            const UInt8* table = WhitespaceTable();
            SizeType begin = 0;
            while (begin < length && table[static_cast<unsigned char>(data[begin])] != 0)
            {
                ++begin;
            }
            SizeType end = length;
            while (end > begin && table[static_cast<unsigned char>(data[end - 1])] != 0)
            {
                --end;
            }
            return StringView(data + begin, end - begin);
        }

        /// <summary>判断文本是否全部由 ASCII 空白组成（空串视为空白）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全空白或无字符返回 true。</returns>
        [[nodiscard]] static bool IsBlank(StringView text) noexcept
        {
            return TrimStart(text).IsEmpty();
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/TrimSet.h ----
// ============================================================================
//  ASL/Text/TrimSet.h
//  任意字符集合裁剪快速路径：256 项成员位图 + 零拷贝视图 / 原地收缩
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  TrimOps 只处理 ASCII 空白。解析 CSV、路径、括号和引号时经常需要按
//  任意字符集合裁剪两端（如 "/ \t" 或 "\r\n"）。逐字符线性查找集合在
//  长串与多分隔符下成本高；本文件一次建立 256 项位图，之后每次判定
//  只有一次数组访问，并提供零分配视图与原地收缩两种返回形式。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Text
{
    /// <summary>按任意 ASCII 字符集合裁剪首尾的工具。</summary>
    class TrimSet final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrimSet() = delete;

        /// <summary>建立 256 项字符集合位图（按字节值索引，1 表示属于集合）。</summary>
        /// <param name="chars">集合字符；重复字符只置位一次。</param>
        /// <param name="table">调用方提供的 256 字节可写位图，调用前覆盖写入。</param>
        static void BuildTable(StringView chars, UInt8* table) noexcept
        {
            if (table == nullptr) { return; }
            std::memset(table, 0, 256);
            const SizeType charsLength = chars.Length();
            for (SizeType i = 0; i < charsLength; ++i)
            {
                table[static_cast<unsigned char>(chars[i])] = 1;
            }
        }

        /// <summary>裁剪首尾属于集合的字节并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>裁剪后的视图；全部命中时为空视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text, StringView chars) noexcept
        {
            return TrimEnd(TrimStart(text, chars), chars);
        }

        /// <summary>裁剪首部属于集合的字节并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>首部不在集合内的起始视图。</returns>
        [[nodiscard]] static StringView TrimStart(StringView text,
                                                   StringView chars) noexcept
        {
            if (text.IsEmpty() || chars.IsEmpty()) { return text; }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType begin = 0;
            const SizeType length = text.Length();
            while (begin < length && table[static_cast<unsigned char>(text[begin])] != 0)
            {
                ++begin;
            }
            return StringView(text.Data() + begin, length - begin);
        }

        /// <summary>裁剪尾部属于集合的字节并返回零拷贝视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>尾部不在集合内的结束视图。</returns>
        [[nodiscard]] static StringView TrimEnd(StringView text,
                                                 StringView chars) noexcept
        {
            if (text.IsEmpty() || chars.IsEmpty()) { return text; }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType length = text.Length();
            while (length > 0 && table[static_cast<unsigned char>(text[length - 1])] != 0)
            {
                --length;
            }
            return StringView(text.Data(), length);
        }

        /// <summary>原地收缩可变缓冲区的首尾集合并返回收缩后的视图。</summary>
        /// <param name="data">可写字符缓冲。</param>
        /// <param name="length">有效字节数。</param>
        /// <param name="chars">要裁剪的字符集合。</param>
        /// <returns>指向原缓冲内部的收缩视图；不移动任何字节。</returns>
        [[nodiscard]] static StringView TrimInPlace(char* data, SizeType length,
                                                     StringView chars) noexcept
        {
            if (data == nullptr || length == 0) { return StringView(); }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType begin = 0;
            while (begin < length && table[static_cast<unsigned char>(data[begin])] != 0)
            {
                ++begin;
            }
            SizeType end = length;
            while (end > begin && table[static_cast<unsigned char>(data[end - 1])] != 0)
            {
                --end;
            }
            return StringView(data + begin, end - begin);
        }

        /// <summary>判断文本是否全部字节都属于集合（空文本返回 true）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">字符集合。</param>
        /// <returns>全部命中或文本为空返回 true。</returns>
        [[nodiscard]] static bool IsAllInSet(StringView text, StringView chars) noexcept
        {
            if (text.IsEmpty()) { return true; }
            if (chars.IsEmpty()) { return false; }
            UInt8 table[256];
            BuildTable(chars, table);
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] == 0) { return false; }
            }
            return true;
        }

        /// <summary>统计文本中不属于集合的字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="chars">字符集合。</param>
        /// <returns>不在集合内的字节个数。</returns>
        [[nodiscard]] static SizeType CountOutside(StringView text,
                                                    StringView chars) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            UInt8 table[256];
            BuildTable(chars, table);
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (table[static_cast<unsigned char>(text[i])] == 0) { ++count; }
            }
            return count;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/Utf16Ascii.h ----
// ============================================================================
//  ASL/Text/Utf16Ascii.h
//  UTF-16 ↔ UTF-8 的纯 ASCII 快速转换：批量窄化/宽化 + 快速失败
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Windows API、注册表与资源文件普遍给出 UTF-16，而库内文本与协议使用
//  UTF-8。绝大多数标识符、路径与配置值只含 ASCII：只需逐单元判断高 9 位
//  是否为 0，然后连续写字节或单元，不必进入代理对与多字节编码路径。
//  非 ASCII 出现时立即返回 false 且不修改调用方输出，由调用方回退通用编码器。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>UTF-16 与 UTF-8 的 ASCII 快速转换器。</summary>
    class Utf16Ascii final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf16Ascii() = delete;

        /// <summary>判断 UTF-16 单元序列是否全部落在 ASCII 范围。</summary>
        /// <param name="data">UTF-16 单元指针（可为空，此时 units 必须为 0）。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>全部 ≤ U+007F 返回 true；空序列返回 true。</returns>
        [[nodiscard]] static bool IsAscii(const UInt16* data, SizeType units) noexcept
        {
            if (data == nullptr) { return units == 0; }
            for (SizeType i = 0; i < units; ++i)
            {
                if ((data[i] & 0xFF80u) != 0) { return false; }
            }
            return true;
        }

        /// <summary>计算 UTF-16 序列的连续 ASCII 前缀长度。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>首个非 ASCII 单元下标；全 ASCII 返回 units。</returns>
        [[nodiscard]] static SizeType AsciiPrefixLength(const UInt16* data,
                                                         SizeType units) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType i = 0;
            while (i < units && (data[i] & 0xFF80u) == 0) { ++i; }
            return i;
        }

        /// <summary>统计 UTF-16 序列中非 ASCII 的单元个数。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>高位非零单元个数。</returns>
        [[nodiscard]] static SizeType CountNonAscii(const UInt16* data,
                                                     SizeType units) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < units; ++i)
            {
                if ((data[i] & 0xFF80u) != 0) { ++count; }
            }
            return count;
        }

        /// <summary>把纯 ASCII 的 UTF-16 序列追加为 UTF-8 字节。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <param name="output">字节追加目标；遇到非 ASCII 时保持不变。</param>
        /// <returns>全部为 ASCII 并完成追加返回 true。</returns>
        static bool AppendAsUtf8(const UInt16* data, SizeType units, String& output)
        {
            if (!IsAscii(data, units)) { return false; }
            if (units == 0) { return true; }
            output.Reserve(output.Length() + units);
            for (SizeType i = 0; i < units; ++i)
            {
                output.PushBack(static_cast<char>(data[i]));
            }
            return true;
        }

        /// <summary>把纯 ASCII 的 UTF-8 文本转换为 UTF-16 单元序列。</summary>
        /// <param name="text">UTF-8 文本；必须全部为 ASCII。</param>
        /// <param name="output">单元追加目标；遇到非 ASCII 时保持不变。</param>
        /// <returns>全部为 ASCII 并完成追加返回 true。</returns>
        static bool AppendUtf16(StringView text, Collections::List<UInt16>& output)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (static_cast<unsigned char>(text[i]) >= 0x80u) { return false; }
            }
            output.Reserve(output.Count() + text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(static_cast<UInt16>(
                    static_cast<unsigned char>(text[i])));
            }
            return true;
        }

        /// <summary>纯 ASCII 的 UTF-16 转 UTF-8；返回新字符串，失败返回空串。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>UTF-8 字符串；含非 ASCII 时返回空串。</returns>
        [[nodiscard]] static String ToUtf8OrEmpty(const UInt16* data,
                                                   SizeType units)
        {
            String output;
            if (!AppendAsUtf8(data, units, output)) { return String(); }
            return output;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/Utf8Position.h ----
// ============================================================================
//  ASL/Text/Utf8Position.h
//  UTF-8 码位定位与按码位切片：只数前导字节，零分配遍历
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  编辑器光标、日志截断与摘要生成常需要按"第 n 个字符"定位 UTF-8 字节
//  偏移。逐次解码并校验整个序列成本偏高；合法 UTF-8 中每个码位恰有一个
//  非续字节（高两位不为 10），本文件据此单遍计数码位、按索引换算字节
//  偏移，并在偏移未知时通过 Next 游标增量推进。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>UTF-8 码位计数、偏移换算与切片工具。</summary>
    class Utf8Position final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8Position() = delete;

        /// <summary>统计文本中的 UTF-8 码位数。</summary>
        /// <param name="text">输入文本（预期为合法 UTF-8）。</param>
        /// <returns>码位数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountCodePoints(StringView text) noexcept
        {
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if ((static_cast<unsigned char>(text[i]) & 0xC0u) != 0x80u) { ++count; }
            }
            return count;
        }

        /// <summary>返回第 index 个码位对应的字节偏移（超出时钳制到文本长度）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">码位下标，从 0 开始。</param>
        /// <returns>字节偏移；index 大于等于码位数时返回 text.Length()。</returns>
        [[nodiscard]] static SizeType ByteOffsetOfCodePoint(StringView text,
                                                              SizeType index) noexcept
        {
            SizeType current = 0;
            SizeType offset = 0;
            const SizeType length = text.Length();
            while (offset < length && current < index)
            {
                ++offset;
                while (offset < length &&
                       (static_cast<unsigned char>(text[offset]) & 0xC0u) == 0x80u)
                {
                    ++offset;
                }
                ++current;
            }
            return offset;
        }

        /// <summary>按码位下标截取子视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始码位下标，超出时返回空视图。</param>
        /// <param name="count">最多包含的码位数。</param>
        /// <returns>对应字节区间视图。</returns>
        [[nodiscard]] static StringView SliceByCodePoint(StringView text,
                                                           SizeType start,
                                                           SizeType count) noexcept
        {
            if (count == 0) { return StringView(); }
            const SizeType begin = ByteOffsetOfCodePoint(text, start);
            if (begin >= text.Length()) { return StringView(); }
            const SizeType end = ByteOffsetOfCodePoint(text, start + count);
            return text.SubView(begin, end - begin);
        }

        /// <summary>从字节偏移解码下一个 UTF-8 码位。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">读写字节偏移，成功时推进到下一码位。</param>
        /// <param name="codePoint">成功时写入解码出的码位值。</param>
        /// <returns>存在下一码位返回 true；到达末尾返回 false 且 offset 不变。</returns>
        [[nodiscard]] static bool NextCodePoint(StringView text, SizeType& offset,
                                                  UInt32& codePoint) noexcept
        {
            if (offset >= text.Length()) { return false; }
            const unsigned char lead = static_cast<unsigned char>(text[offset]);
            SizeType width = 1;
            UInt32 value = lead;
            if ((lead & 0xE0u) == 0xC0u)
            {
                width = 2;
                value = lead & 0x1Fu;
            }
            else if ((lead & 0xF0u) == 0xE0u)
            {
                width = 3;
                value = lead & 0x0Fu;
            }
            else if ((lead & 0xF8u) == 0xF0u)
            {
                width = 4;
                value = lead & 0x07u;
            }
            else if ((lead & 0xC0u) == 0x80u || lead >= 0x80u)
            {
                codePoint = 0xFFFDu;
                ++offset;
                return true;
            }
            if (offset + width > text.Length())
            {
                codePoint = 0xFFFDu;
                ++offset;
                return true;
            }
            for (SizeType i = 1; i < width; ++i)
            {
                const unsigned char next = static_cast<unsigned char>(text[offset + i]);
                if ((next & 0xC0u) != 0x80u)
                {
                    codePoint = 0xFFFDu;
                    ++offset;
                    return true;
                }
                value = (value << 6) | (next & 0x3Fu);
            }
            codePoint = value;
            offset += width;
            return true;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/Utf8Truncate.h ----
// ============================================================================
//  ASL/Text/Utf8Truncate.h
//  UTF-8 安全截断：按码点边界取前缀，支持省略后缀与码点计数
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>UTF-8 码点边界截断与计数工具。</summary>
    class Utf8Truncate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8Truncate() = delete;

        /// <summary>按首字节推断 UTF-8 序列长度。</summary>
        /// <param name="lead">首字节。</param>
        /// <returns>1..4；非法前导字节返回 1。</returns>
        [[nodiscard]] static SizeType SequenceLength(UInt8 lead) noexcept
        {
            if (lead < 0x80u) { return 1; }
            if ((lead & 0xE0u) == 0xC0u) { return 2; }
            if ((lead & 0xF0u) == 0xE0u) { return 3; }
            if ((lead & 0xF8u) == 0xF0u) { return 4; }
            return 1;
        }

        /// <summary>返回不超过 maxBytes 的最长完整码点前缀字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxBytes">最大字节数。</param>
        /// <returns>前缀字节数（0..text.Length()）。</returns>
        [[nodiscard]] static SizeType PrefixBytes(StringView text,
                                                   SizeType maxBytes) noexcept
        {
            const SizeType length = text.Length();
            if (maxBytes >= length) { return length; }
            SizeType position = 0;
            while (position < length)
            {
                const SizeType step = EffectiveLength(text, position);
                if (position + step > maxBytes) { break; }
                position += step;
            }
            return position;
        }

        /// <summary>统计合法码点数（非法字节按单字节计）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>码点数。</returns>
        [[nodiscard]] static SizeType CodePointCount(StringView text) noexcept
        {
            SizeType position = 0;
            SizeType count = 0;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                position += EffectiveLength(text, position);
                ++count;
            }
            return count;
        }

        /// <summary>按最大字节数截断并在末尾追加后缀（如 "..."）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxBytes">输出最大字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="suffix">省略后缀；长度超过 maxBytes 时不追加。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Truncate(StringView text, SizeType maxBytes,
                                                String& output,
                                                StringView suffix = StringView())
        {
            output.Clear();
            output.Reserve(suffix.Length());
            if (text.Length() <= maxBytes)
            {
                const SizeType textLength = text.Length();
                for (SizeType index = 0; index < textLength; ++index)
                {
                    output.PushBack(text[index]);
                }
                return output.Length();
            }
            const bool appendSuffix = suffix.Length() <= maxBytes;
            const SizeType budget = appendSuffix ? maxBytes - suffix.Length() : 0;
            const SizeType prefix = PrefixBytes(text, budget);
            for (SizeType index = 0; index < prefix; ++index)
            {
                output.PushBack(text[index]);
            }
            if (appendSuffix)
            {
                const SizeType suffixLength = suffix.Length();
                for (SizeType index = 0; index < suffixLength; ++index)
                {
                    output.PushBack(suffix[index]);
                }
            }
            return output.Length();
        }

    private:
        /// <summary>计算位置处实际应前进的字节数（非法或残缺序列按 1 字节）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">当前位置。</param>
        /// <returns>1..4。</returns>
        [[nodiscard]] static SizeType EffectiveLength(StringView text,
                                                       SizeType position) noexcept
        {
            const unsigned char lead = static_cast<unsigned char>(text[position]);
            const SizeType expected = SequenceLength(lead);
            if (expected == 1) { return 1; }
            if (position + expected > text.Length()) { return 1; }
            for (SizeType offset = 1; offset < expected; ++offset)
            {
                const unsigned char next =
                    static_cast<unsigned char>(text[position + offset]);
                if ((next & 0xC0u) != 0x80u) { return 1; }
            }
            return expected;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/Utf8Validate.h ----
// ============================================================================
//  ASL/Text/Utf8Validate.h
//  UTF-8 严格校验快速路径：ASCII 字块跳读 + 单次分支解码 + 精确错误定位
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  纯 ASCII 文本在网络与配置负载中占比很高，逐字节 UTF-8 状态机仍要为
//  每个字节做一次范围判断。本文件先用 8 字节字块与 0x8080... 掩码批量
//  跳过纯 ASCII 片段，再对多字节序列做严格 RFC 3629 校验（拒绝过长编码、
//  代理区与超过 U+10FFFF），并提供首个非法字节定位与码点迭代。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Text
{
    /// <summary>UTF-8 严格校验与码点迭代快速路径。</summary>
    class Utf8Validate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8Validate() = delete;

        /// <summary>计算从起点连续 ASCII 字节数（按 8 字节块跳读）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首个高位为 1 的字节下标；全 ASCII 时返回文本长度。</returns>
        [[nodiscard]] static SizeType AsciiPrefixLength(StringView text) noexcept
        {
            const SizeType length = text.Length();
            SizeType i = 0;
            constexpr UInt64 highBits = 0x8080808080808080ull;
            while (i + 8 <= length)
            {
                UInt64 word = 0;
                std::memcpy(&word, text.Data() + i, sizeof(word));
                if ((word & highBits) != 0) { break; }
                i += 8;
            }
            while (i < length && static_cast<unsigned char>(text[i]) < 0x80u) { ++i; }
            return i;
        }

        /// <summary>严格验证整段文本是否为合法 UTF-8。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="codePointCount">可选：合法时写入码点数。</param>
        /// <returns>全部序列合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView text,
                                            SizeType* codePointCount = nullptr) noexcept
        {
            const SizeType length = text.Length();
            SizeType i = 0;
            SizeType count = 0;
            while (i < length)
            {
                const SizeType asciiRun = AsciiPrefixLength(text.SubView(i));
                i += asciiRun;
                count += asciiRun;
                if (i >= length) { break; }
                const unsigned char lead = static_cast<unsigned char>(text[i]);
                UInt32 cp = 0;
                SizeType width = 0;
                if (lead >= 0xC2u && lead <= 0xDFu)
                {
                    if (i + 1 >= length) { return false; }
                    const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                    if ((b1 & 0xC0u) != 0x80u) { return false; }
                    cp = ((lead & 0x1Fu) << 6) | (b1 & 0x3Fu);
                    width = 2;
                }
                else if (lead >= 0xE0u && lead <= 0xEFu)
                {
                    if (i + 2 >= length) { return false; }
                    const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                    const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                    if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u) { return false; }
                    if (lead == 0xE0u && b1 < 0xA0u) { return false; }
                    if (lead == 0xEDu && b1 >= 0xA0u) { return false; }
                    cp = ((lead & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu);
                    width = 3;
                }
                else if (lead >= 0xF0u && lead <= 0xF4u)
                {
                    if (i + 3 >= length) { return false; }
                    const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                    const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                    const unsigned char b3 = static_cast<unsigned char>(text[i + 3]);
                    if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u ||
                        (b3 & 0xC0u) != 0x80u)
                    {
                        return false;
                    }
                    if (lead == 0xF0u && b1 < 0x90u) { return false; }
                    if (lead == 0xF4u && b1 >= 0x90u) { return false; }
                    cp = ((lead & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) |
                         ((b2 & 0x3Fu) << 6) | (b3 & 0x3Fu);
                    width = 4;
                }
                else
                {
                    return false;
                }
                (void)cp;
                i += width;
                ++count;
            }
            if (codePointCount != nullptr) { *codePointCount = count; }
            return true;
        }

        /// <summary>定位首个非法 UTF-8 字节偏移。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首个非法序列起始下标；完全合法返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindInvalid(StringView text) noexcept
        {
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                i = AsciiPrefixLength(text.SubView(i)) + i;
                if (i >= length) { return InvalidIndex; }
                UInt32 cp = 0;
                const SizeType next = DecodeAt(text, i, cp);
                if (next == 0) { return i; }
                i = next;
            }
            return InvalidIndex;
        }

        /// <summary>从偏移处严格解码一个码点并前进游标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">字节偏移；成功时推进，失败保持不变。</param>
        /// <param name="codePoint">成功时写入解码码点。</param>
        /// <returns>成功返回 true；非法或截断返回 false。</returns>
        [[nodiscard]] static bool NextCodepoint(StringView text, SizeType& offset,
                                                UInt32& codePoint) noexcept
        {
            if (offset >= text.Length()) { return false; }
            const SizeType next = DecodeAt(text, offset, codePoint);
            if (next == 0) { return false; }
            offset = next;
            return true;
        }

    private:
        /// <summary>解码单序列，返回新偏移；非法返回 0。</summary>
        static SizeType DecodeAt(StringView text, SizeType i, UInt32& codePoint) noexcept
        {
            const SizeType length = text.Length();
            const unsigned char lead = static_cast<unsigned char>(text[i]);
            if (lead < 0x80u)
            {
                codePoint = lead;
                return i + 1;
            }
            if (lead >= 0xC2u && lead <= 0xDFu)
            {
                if (i + 1 >= length) { return 0; }
                const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                if ((b1 & 0xC0u) != 0x80u) { return 0; }
                codePoint = ((lead & 0x1Fu) << 6) | (b1 & 0x3Fu);
                return i + 2;
            }
            if (lead >= 0xE0u && lead <= 0xEFu)
            {
                if (i + 2 >= length) { return 0; }
                const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u) { return 0; }
                if (lead == 0xE0u && b1 < 0xA0u) { return 0; }
                if (lead == 0xEDu && b1 >= 0xA0u) { return 0; }
                codePoint = ((lead & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) |
                            (b2 & 0x3Fu);
                return i + 3;
            }
            if (lead >= 0xF0u && lead <= 0xF4u)
            {
                if (i + 3 >= length) { return 0; }
                const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
                const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);
                const unsigned char b3 = static_cast<unsigned char>(text[i + 3]);
                if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u ||
                    (b3 & 0xC0u) != 0x80u)
                {
                    return 0;
                }
                if (lead == 0xF0u && b1 < 0x90u) { return 0; }
                if (lead == 0xF4u && b1 >= 0x90u) { return 0; }
                codePoint = ((lead & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) |
                            ((b2 & 0x3Fu) << 6) | (b3 & 0x3Fu);
                return i + 4;
            }
            return 0;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/WhitespaceSplit.h ----
// ============================================================================
//  ASL/Text/WhitespaceSplit.h
//  ASCII 空白分词零拷贝游标：单遍查表跳过空白、不构造中间列表
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志与命令行常见"按空白取词"场景，只需要逐个读取 token 而不需要一次性
//  分配 List<StringView>。本文件以 256 项空白表单遍扫描，提供游标式 Next、
//  计数、限量收集与 token 序列比较；空白集合与
//  StringView::SplitAny(" \t\r\n\v\f", RemoveEmptyEntries) 一致。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 空白分词的零拷贝扫描器。</summary>
    class WhitespaceSplit final
    {
    public:
        /// <summary>分词游标：保存源视图与当前读取位置。</summary>
        struct Cursor
        {
            /// <summary>待扫描的源文本视图。</summary>
            StringView Source;
            /// <summary>当前字节偏移。</summary>
            SizeType Offset = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        WhitespaceSplit() = delete;

        /// <summary>返回 256 项 ASCII 空白标记表。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* WhitespaceTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    for (int i = 0x09; i <= 0x0D; ++i) { values[i] = 1; }
                    values[0x20] = 1;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>创建指向文本起点的游标。</summary>
        /// <param name="text">待扫描文本。</param>
        /// <returns>初始游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView text) noexcept
        {
            return Cursor{text, 0};
        }

        /// <summary>读取下一个非空白 token（不复制字节）。</summary>
        /// <param name="cursor">读写游标，成功后推进到 token 末尾。</param>
        /// <param name="token">输出的 token 视图；无更多 token 时清空。</param>
        /// <returns>读到 token 返回 true，否则 false。</returns>
        static bool Next(Cursor& cursor, StringView& token) noexcept
        {
            const UInt8* table = WhitespaceTable();
            const SizeType length = cursor.Source.Length();
            SizeType i = cursor.Offset;
            while (i < length && table[static_cast<unsigned char>(cursor.Source[i])] != 0)
            {
                ++i;
            }
            if (i >= length)
            {
                cursor.Offset = length;
                token = StringView();
                return false;
            }
            const SizeType start = i;
            while (i < length && table[static_cast<unsigned char>(cursor.Source[i])] == 0)
            {
                ++i;
            }
            token = cursor.Source.SubView(start, i - start);
            cursor.Offset = i;
            return true;
        }

        /// <summary>跳过当前位置的空白，返回下一个非空白偏移。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始偏移（越界时按末尾处理）。</param>
        /// <returns>下一个非空白偏移；若已到末尾则返回 text.Length()。</returns>
        [[nodiscard]] static SizeType SkipWhitespace(StringView text,
                                                     SizeType start = 0) noexcept
        {
            const UInt8* table = WhitespaceTable();
            SizeType i = start > text.Length() ? text.Length() : start;
            while (i < text.Length() &&
                   table[static_cast<unsigned char>(text[i])] != 0)
            {
                ++i;
            }
            return i;
        }

        /// <summary>统计文本中非空白 token 的个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>token 数量。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
            SizeType count = 0;
            Cursor cursor = Begin(text);
            StringView token;
            while (Next(cursor, token)) { ++count; }
            return count;
        }

        /// <summary>收集最多 limit 个 token 视图（limit 为 0 表示不限制）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="limit">最大 token 个数。</param>
        /// <returns>token 视图列表，生命周期与 text 一致。</returns>
        [[nodiscard]] static Collections::List<StringView> Collect(StringView text,
                                                                   SizeType limit = 0)
        {
            Collections::List<StringView> tokens;
            Cursor cursor = Begin(text);
            StringView token;
            while (Next(cursor, token))
            {
                tokens.PushBack(token);
                if (limit != 0 && tokens.Count() >= limit) { break; }
            }
            return tokens;
        }

        /// <summary>逐 token 比较两个文本的空白分词结果是否一致。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>token 数量与内容逐项一致返回 true。</returns>
        [[nodiscard]] static bool EqualsTokens(StringView left, StringView right) noexcept
        {
            Cursor a = Begin(left);
            Cursor b = Begin(right);
            StringView leftToken;
            StringView rightToken;
            for (;;)
            {
                const bool aOk = Next(a, leftToken);
                const bool bOk = Next(b, rightToken);
                if (aOk != bOk) { return false; }
                if (!aOk) { return true; }
                if (leftToken != rightToken) { return false; }
            }
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/WordMetrics.h ----
// ============================================================================
//  ASL/Text/WordMetrics.h
//  文本度量快速路径：词数 / 行数 / 最长行 / 最长词 / 非重叠出现次数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志摘要、源码统计与文本预览需要在一遍扫描中得到多个度量指标。拆分
//  字符串再逐项统计会产生大量子串对象；本文件直接在字节视图上维护运行
//  状态，统一识别 CRLF/LF/CR 行界与 ASCII 空白分隔的词，零分配完成统计。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>文本词、行与模式出现次数度量工具。</summary>
    class WordMetrics final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordMetrics() = delete;

        /// <summary>统计以 ASCII 空白分隔的词个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>词个数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountWords(StringView text) noexcept
        {
            SizeType words = 0;
            bool inWord = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (IsSpace(text[i]))
                {
                    inWord = false;
                }
                else if (!inWord)
                {
                    inWord = true;
                    ++words;
                }
            }
            return words;
        }

        /// <summary>统计行数，识别 LF、CRLF 与单独 CR 行界。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数；空文本返回 0，结尾换行会多计一个空行。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType lines = 1;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\r')
                {
                    ++lines;
                    if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                }
                else if (text[i] == '\n')
                {
                    ++lines;
                }
            }
            return lines;
        }

        /// <summary>计算最长行的字节长度（不含行界字符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长行字节数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType MaxLineLength(StringView text) noexcept
        {
            SizeType current = 0;
            SizeType best = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '\r' || ch == '\n')
                {
                    if (current > best) { best = current; }
                    current = 0;
                    if (ch == '\r' && i + 1 < text.Length() && text[i + 1] == '\n')
                    {
                        ++i;
                    }
                }
                else
                {
                    ++current;
                }
            }
            if (current > best) { best = current; }
            return best;
        }

        /// <summary>计算最长词的字节长度（词以 ASCII 空白分隔）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长词字节数；无词返回 0。</returns>
        [[nodiscard]] static SizeType LongestWordLength(StringView text) noexcept
        {
            SizeType current = 0;
            SizeType best = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (IsSpace(text[i]))
                {
                    if (current > best) { best = current; }
                    current = 0;
                }
                else
                {
                    ++current;
                }
            }
            return current > best ? current : best;
        }

        /// <summary>统计模式在文本中不重叠出现的次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="pattern">待查找模式；空模式返回 0。</param>
        /// <returns>非重叠出现次数。</returns>
        [[nodiscard]] static SizeType CountOccurrences(StringView text,
                                                         StringView pattern) noexcept
        {
            const SizeType needleLength = pattern.Length();
            if (needleLength == 0 || needleLength > text.Length()) { return 0; }
            SizeType count = 0;
            SizeType pos = 0;
            while (pos + needleLength <= text.Length())
            {
                bool matched = true;
                for (SizeType j = 0; j < needleLength; ++j)
                {
                    if (text[pos + j] != pattern[j])
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched)
                {
                    ++count;
                    pos += needleLength;
                }
                else
                {
                    ++pos;
                }
            }
            return count;
        }

    private:
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
                   ch == '\f' || ch == '\v';
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/WordWrap.h ----
// ============================================================================
//  ASL/Text/WordWrap.h
//  贪心单词换行快速路径：单遍扫描 + 精确预留 + 长词可选硬切
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  终端表格、日志摘要与纯文本邮件经常按固定列宽折行。逐字符拼接再构造
//  临时的 break 位置列表会产生额外分配。本文件单遍扫描输入并在行内记录
//  最近的空白位置，宽度到达时直接把该位置写成换行（必要时回退覆盖行尾
//  空格），输出一次预留容量；硬换行字符保留为强制断行。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>按目标列宽的贪心单词换行工具。</summary>
    class WordWrap final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordWrap() = delete;

        /// <summary>把文本按列宽折行并追加到输出。</summary>
        /// <param name="text">输入文本；换行符按硬断行处理。</param>
        /// <param name="width">每行最大列数；0 表示只保留硬断行。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="breakLongWords">为 true 时超长单词在列宽处直接切断。</param>
        static void WrapInto(StringView text, SizeType width, String& output,
                             bool breakLongWords = false)
        {
            if (width == 0)
            {
                const SizeType textLength = text.Length();
                for (SizeType i = 0; i < textLength; ++i)
                {
                    const char ch = text[i];
                    if (ch == '\r')
                    {
                        output.PushBack('\n');
                        if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                    }
                    else
                    {
                        output.PushBack(ch);
                    }
                }
                return;
            }
            output.Reserve(output.Length() + text.Length() + text.Length() / width + 1);
            SizeType column = 0;
            SizeType lastSpace = InvalidIndex;
            SizeType lineStart = output.Length();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '\r' || ch == '\n')
                {
                    if (ch == '\r' && i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                    output.PushBack('\n');
                    column = 0;
                    lastSpace = InvalidIndex;
                    lineStart = output.Length();
                    continue;
                }
                const bool breakable = (ch == ' ' || ch == '\t');
                if (!breakable && column >= width)
                {
                    if (lastSpace != InvalidIndex && lastSpace >= lineStart)
                    {
                        output[lastSpace] = '\n';
                        column = output.Length() - lastSpace - 1;
                        lineStart = lastSpace + 1;
                        lastSpace = InvalidIndex;
                    }
                    else if (breakLongWords)
                    {
                        output.PushBack('\n');
                        column = 0;
                        lineStart = output.Length();
                        lastSpace = InvalidIndex;
                    }
                }
                if (breakable) { lastSpace = output.Length(); }
                output.PushBack(ch);
                ++column;
            }
        }

        /// <summary>折行文本并返回新字符串。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="width">每行最大列数；0 表示只保留硬断行。</param>
        /// <param name="breakLongWords">是否硬切超长单词。</param>
        /// <returns>折行结果。</returns>
        [[nodiscard]] static String Wrap(StringView text, SizeType width,
                                          bool breakLongWords = false)
        {
            String output;
            WrapInto(text, width, output, breakLongWords);
            return output;
        }

        /// <summary>统计按指定宽度折行后的逻辑行数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="width">每行最大列数；0 表示只按硬断行计。</param>
        /// <param name="breakLongWords">是否硬切超长单词。</param>
        /// <returns>行数；空文本返回 1。</returns>
        [[nodiscard]] static SizeType LineCount(StringView text, SizeType width,
                                                 bool breakLongWords = false)
        {
            const String wrapped = Wrap(text, width, breakLongWords);
            SizeType lines = 1;
            for (SizeType i = 0; i < wrapped.Length(); ++i)
            {
                if (wrapped[i] == '\n') { ++lines; }
            }
            return lines;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/XmlEscape.h ----
// ============================================================================
//  ASL/Text/XmlEscape.h
//  XML 文本/属性转义与实体还原：查表分支 + 单次预留写出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  生成 XML、SVG、配置与日志片段时需要把 & < > 以及属性内的引号转义；
//  读入配置时又要还原命名实体与数字字符引用。逐字符字符串拼接会产生大量
//  临时对象；本文件一次扫描预留输出，查表写出固定实体，并把常见命名
//  实体与十进制/十六进制引用解码回 UTF-8 字节。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "Utf8PerfKernels.h"

namespace ASL::Text
{
    /// <summary>XML 转义与实体还原工具。</summary>
    class XmlEscape final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XmlEscape() = delete;

        /// <summary>转义 XML 文本内容（只处理 &amp; &lt; &gt;）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeText(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(EscapedLength(text, false));
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                AppendEscaped(output, text[i], false);
            }
            return output.Length();
        }

        /// <summary>转义 XML 属性值（额外处理双引号与单引号）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeAttribute(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(EscapedLength(text, true));
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                AppendEscaped(output, text[i], true);
            }
            return output.Length();
        }

        /// <summary>计算转义后的精确字节长度。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="attribute">true 时额外转义单双引号。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView text,
                                                     bool attribute) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                total += EscapeWidth(text[i], attribute);
            }
            return total;
        }

        /// <summary>还原 XML 实体的文本，支持命名实体与数字字符引用。</summary>
        /// <param name="text">含实体的输入文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数；无法识别的实体原样保留。</returns>
        [[nodiscard]] static SizeType Unescape(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType i = 0;
            const SizeType length = text.Length();
            while (i < length)
            {
                if (text[i] != '&')
                {
                    output.PushBack(text[i++]);
                    continue;
                }
                const SizeType consumed = DecodeEntity(text, i, output);
                if (consumed == 0)
                {
                    output.PushBack(text[i++]);
                }
                else
                {
                    i += consumed;
                }
            }
            return output.Length();
        }

    private:
        [[nodiscard]] static UInt8 EscapeWidth(char ch, bool attribute) noexcept
        {
            if (ch == '&') { return 5; }
            if (ch == '<' || ch == '>') { return 4; }
            if (attribute && ch == '"') { return 6; }
            if (attribute && ch == '\'') { return 6; }
            return 1;
        }

        static void AppendEscaped(String& output, char ch, bool attribute)
        {
            switch (ch)
            {
            case '&': output.Reserve(output.Length() + 5); output.PushBack('&'); output.PushBack('a');
                output.PushBack('m'); output.PushBack('p'); output.PushBack(';'); return;
            case '<': output.Reserve(output.Length() + 4); output.PushBack('&'); output.PushBack('l');
                output.PushBack('t'); output.PushBack(';'); return;
            case '>': output.Reserve(output.Length() + 4); output.PushBack('&'); output.PushBack('g');
                output.PushBack('t'); output.PushBack(';'); return;
            case '"':
                if (attribute)
                {
                    output.Reserve(output.Length() + 6);
                    output.PushBack('&'); output.PushBack('q'); output.PushBack('u');
                    output.PushBack('o'); output.PushBack('t'); output.PushBack(';');
                    return;
                }
                break;
            case '\'':
                if (attribute)
                {
                    output.Reserve(output.Length() + 6);
                    output.PushBack('&'); output.PushBack('a'); output.PushBack('p');
                    output.PushBack('o'); output.PushBack('s'); output.PushBack(';');
                    return;
                }
                break;
            default:
                break;
            }
            output.PushBack(ch);
        }

        [[nodiscard]] static bool MatchAt(StringView text, SizeType pos,
                                           const char* literal) noexcept
        {
            SizeType i = 0;
            while (literal[i] != '\0')
            {
                if (pos + i >= text.Length() || text[pos + i] != literal[i])
                {
                    return false;
                }
                ++i;
            }
            return true;
        }

        static void AppendUtf8(String& output, UInt32 codePoint)
        {
            if (codePoint < 0x80)
            {
                output.PushBack(static_cast<char>(codePoint));
            }
            else if (codePoint < 0x800)
            {
                output.PushBack(static_cast<char>(0xC0 | (codePoint >> 6)));
                output.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else if (codePoint < 0x10000)
            {
                output.PushBack(static_cast<char>(0xE0 | (codePoint >> 12)));
                output.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                output.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else if (codePoint <= 0x10FFFF)
            {
                output.PushBack(static_cast<char>(0xF0 | (codePoint >> 18)));
                output.PushBack(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
                output.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                output.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
        }

        [[nodiscard]] static SizeType DecodeEntity(StringView text, SizeType pos,
                                                    String& output)
        {
            if (MatchAt(text, pos, "&amp;")) { output.PushBack('&'); return 5; }
            if (MatchAt(text, pos, "&lt;")) { output.PushBack('<'); return 4; }
            if (MatchAt(text, pos, "&gt;")) { output.PushBack('>'); return 4; }
            if (MatchAt(text, pos, "&quot;")) { output.PushBack('"'); return 6; }
            if (MatchAt(text, pos, "&apos;")) { output.PushBack('\''); return 6; }
            if (pos + 2 >= text.Length() || text[pos + 1] != '#') { return 0; }
            SizeType cursor = pos + 2;
            bool hex = false;
            if (cursor < text.Length() && (text[cursor] == 'x' || text[cursor] == 'X'))
            {
                hex = true;
                ++cursor;
            }
            const SizeType digitStart = cursor;
            UInt32 value = 0;
            while (cursor < text.Length() && text[cursor] != ';')
            {
                const char ch = text[cursor];
                UInt32 digit = 0;
                if (ch >= '0' && ch <= '9') { digit = static_cast<UInt32>(ch - '0'); }
                else if (hex && ch >= 'a' && ch <= 'f')
                {
                    digit = static_cast<UInt32>(ch - 'a' + 10);
                }
                else if (hex && ch >= 'A' && ch <= 'F')
                {
                    digit = static_cast<UInt32>(ch - 'A' + 10);
                }
                else { return 0; }
                if (value > 0x10FFFFu) { return 0; }
                value = value * (hex ? 16u : 10u) + digit;
                ++cursor;
            }
            if (cursor == digitStart || cursor >= text.Length() || text[cursor] != ';')
            {
                return 0;
            }
            if (value > 0x10FFFFu || (value >= 0xD800u && value <= 0xDFFFu)) { return 0; }
            AppendUtf8(output, value);
            return cursor - pos + 1;
        }
    };
}  // namespace ASL::Text

// ---- 合并自 Text/CaseFoldHashFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>忽略 ASCII 大小写的文本哈希。</summary>
    /// <remarks>
    /// 逐字节折叠到小写后做 FNV-1a 乘法混合，末尾再用 splitmix64 的收尾函数打散，
    /// 因此 "Header" 与 "header" 得到同一个哈希，可直接用于不区分大小写的字典键。
    /// 非 ASCII 字节（UTF-8 续字节 ≥ 0x80）不参与折叠，折叠前后长度不变。
    /// </remarks>
    class CaseFoldHash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CaseFoldHash() = delete;
        /// <summary>求忽略大小写的哈希。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 Hash(const char* text, SizeType length,
                                        UInt64 seed = 0) noexcept
        {
            UInt64 hash = 0xCBF29CE484222325ull ^ seed;
            if (text == nullptr) { return Finalize(hash); }
            for (SizeType index = 0; index < length; ++index)
            {
                hash = (hash ^ static_cast<UInt64>(Fold(text[index]))) * 0x100000001B3ull;
            }
            return Finalize(hash);
        }
        /// <summary>判断两段文本折叠后是否相等。</summary>
        /// <param name="left">左串。</param>
        /// <param name="leftLength">左串长度。</param>
        /// <param name="right">右串。</param>
        /// <param name="rightLength">右串长度。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        [[nodiscard]] static bool Equals(const char* left, SizeType leftLength, const char* right,
                                         SizeType rightLength) noexcept
        {
            if (left == nullptr || right == nullptr || leftLength != rightLength) { return false; }
            for (SizeType index = 0; index < leftLength; ++index)
            {
                if (Fold(left[index]) != Fold(right[index])) { return false; }
            }
            return true;
        }
        /// <summary>统计折叠后发生变化的字符个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>大写字母个数。</returns>
        [[nodiscard]] static SizeType FoldedCount(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                total += text[index] >= 'A' && text[index] <= 'Z' ? 1u : 0u;
            }
            return total;
        }
    private:
        /// <summary>把单个字符折叠为小写。</summary>
        /// <param name="value">字符。</param>
        /// <returns>折叠结果。</returns>
        static char Fold(char value) noexcept
        {
            return value >= 'A' && value <= 'Z' ? static_cast<char>(value - 'A' + 'a') : value;
        }
        /// <summary>收尾打散。</summary>
        /// <param name="hash">中间哈希。</param>
        /// <returns>打散后的哈希。</returns>
        static UInt64 Finalize(UInt64 hash) noexcept
        {
            hash ^= hash >> 33;
            hash *= 0xFF51AFD7ED558CCDull;
            hash ^= hash >> 33;
            return hash;
        }
    };
}

// ---- 合并自 Text/EscapeCountFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>统计需要转义的字符并预估转义后长度。</summary>
    /// <remarks>
    /// 转义通常会把 1 个字符变成 2 个（反斜杠 + 原字符），因此"先数再写"
    /// 可以一次性分配准确容量。判定把控制字符、反斜杠、引号与调用方给出的
    /// 额外字符统一覆盖，避免不同调用点各写一份逻辑而产生不一致。
    /// </remarks>
    class EscapeCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeCount() = delete;
        /// <summary>判断字符是否需要转义。</summary>
        /// <param name="value">字符。</param>
        /// <param name="extra">额外需要转义的字符集合，可为 nullptr。</param>
        /// <returns>需要转义返回 true。</returns>
        [[nodiscard]] static bool NeedsEscape(char value, const char* extra) noexcept
        {
            const unsigned char code = static_cast<unsigned char>(value);
            if (code < 0x20 || code == 0x7F) { return true; }
            if (value == '\\' || value == '"' || value == '\'') { return true; }
            if (extra == nullptr) { return false; }
            for (const char* cursor = extra; *cursor != '\0'; ++cursor)
            {
                if (*cursor == value) { return true; }
            }
            return false;
        }
        /// <summary>统计需要转义的字符个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="extra">额外需要转义的字符集合，可为 nullptr。</param>
        /// <returns>需要转义的字符个数。</returns>
        [[nodiscard]] static SizeType CountEscapes(const char* text, SizeType length,
                                                   const char* extra = nullptr) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                total += NeedsEscape(text[index], extra) ? 1u : 0u;
            }
            return total;
        }
        /// <summary>预估转义后的长度。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="extra">额外需要转义的字符集合，可为 nullptr。</param>
        /// <returns>转义后的字符数（每个待转义字符记两个）。</returns>
        [[nodiscard]] static SizeType EscapedLength(const char* text, SizeType length,
                                                    const char* extra = nullptr) noexcept
        {
            return length + CountEscapes(text, length, extra);
        }
        /// <summary>统计控制字符个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>控制字符个数。</returns>
        [[nodiscard]] static SizeType CountControls(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                const unsigned char code = static_cast<unsigned char>(text[index]);
                total += (code < 0x20 || code == 0x7F) ? 1u : 0u;
            }
            return total;
        }
    };
}

// ---- 合并自 Text/HexDumpTextFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>把字节缓冲格式化成经典十六进制转储文本。</summary>
    /// <remarks>
    /// 每行形如 "00000010  DE AD BE EF\n"：先是 8 位大写偏移，
    /// 两个空格后是每字节两位大写十六进制、以单个空格分隔，行尾换行。
    /// 输出不写结尾零，容量不够时直接截断在当前行之前。
    /// 与 Serialization 域的同名工具区分：这里只做纯文本排版，不参与序列化。
    /// </remarks>
    class HexDumpText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexDumpText() = delete;
        /// <summary>把数据格式化成十六进制转储。</summary>
        /// <param name="data">待转储的字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="destination">输出字符缓冲。</param>
        /// <param name="capacity">输出缓冲容量（字符数）。</param>
        /// <param name="bytesPerLine">每行字节数，0 视为 1。</param>
        /// <returns>实际写入的字符数，不含结尾零。</returns>
        static SizeType Dump(const Byte* data, SizeType length, char* destination,
                             SizeType capacity, SizeType bytesPerLine) noexcept
        {
            if (data == nullptr || destination == nullptr || capacity == 0) { return 0; }
            const SizeType perLine = bytesPerLine == 0 ? 1 : bytesPerLine;
            SizeType written = 0;
            for (SizeType offset = 0; offset < length; offset += perLine)
            {
                const SizeType chunk = length - offset < perLine ? length - offset : perLine;
                const SizeType needed = PrefixColumns + chunk * 3;
                if (written + needed > capacity) { break; }
                written = AppendOffset(destination, written, offset);
                for (SizeType index = 0; index < chunk; ++index)
                {
                    if (index != 0) { destination[written++] = ' '; }
                    const Byte value = data[offset + index];
                    destination[written++] = NibbleToHex(static_cast<Byte>(value >> 4));
                    destination[written++] = NibbleToHex(static_cast<Byte>(value & 0x0Fu));
                }
                destination[written++] = '\n';
            }
            return written;
        }
        /// <summary>根据一行可用的字符列数推算每行字节数。</summary>
        /// <param name="columns">一行可用的字符列数。</param>
        /// <returns>每行可容纳的字节数，至少为 1（每字节占 3 列）。</returns>
        [[nodiscard]] static SizeType BytesPerLine(SizeType columns) noexcept
        {
            const SizeType bytes = columns / 3;
            return bytes == 0 ? 1 : bytes;
        }
        /// <summary>把半字节转换成大写十六进制字符。</summary>
        /// <param name="value">低 4 位有效的半字节。</param>
        /// <returns>'0'..'9' 或 'A'..'F'。</returns>
        [[nodiscard]] static char NibbleToHex(Byte value) noexcept
        {
            const Byte nibble = static_cast<Byte>(value & 0x0Fu);
            return static_cast<char>(nibble < 10 ? ('0' + nibble) : ('A' + nibble - 10));
        }
    private:
        static constexpr SizeType PrefixColumns = 10;
        /// <summary>写入 8 位偏移与两空格。</summary>
        static SizeType AppendOffset(char* destination, SizeType written, SizeType offset) noexcept
        {
            SizeType cursor = written;
            for (int shift = 28; shift >= 0; shift -= 4)
            {
                destination[cursor++] =
                    NibbleToHex(static_cast<Byte>((offset >> shift) & 0x0Fu));
            }
            destination[cursor++] = ' ';
            destination[cursor++] = ' ';
            return cursor;
        }
    };
}

// ---- 合并自 Text/QuoteScanFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>带反斜杠转义的引号扫描。</summary>
    /// <remarks>
    /// 只维护"是否处于转义中"一个状态位，遇到反斜杠直接跳过下一个字符，
    /// 因此对 JSON/配置类文本可以一次扫描找到闭合引号。
    /// </remarks>
    class QuoteScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuoteScan() = delete;
        /// <summary>从 from 起找未转义的引号。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <param name="from">起始偏移。</param>
        /// <returns>引号位置；未找到返回 length。</returns>
        [[nodiscard]] static SizeType FindUnescaped(const char* text, SizeType length, char quote,
                                                    SizeType from = 0) noexcept
        {
            if (text == nullptr || from >= length) { return length; }
            SizeType index = from;
            while (index < length)
            {
                const char ch = text[index];
                if (ch == '\\')
                {
                    index += 2;
                    continue;
                }
                if (ch == quote) { return index; }
                ++index;
            }
            return length;
        }
        /// <summary>统计未转义引号个数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <returns>引号个数。</returns>
        [[nodiscard]] static SizeType CountUnescaped(const char* text, SizeType length,
                                                     char quote) noexcept
        {
            SizeType total = 0;
            SizeType index = 0;
            while (index < length)
            {
                const SizeType found = FindUnescaped(text, length, quote, index);
                if (found >= length) { break; }
                ++total;
                index = found + 1;
            }
            return total;
        }
        /// <summary>判断整段是否被同一对引号完整包裹。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <returns>完整包裹返回 true。</returns>
        [[nodiscard]] static bool IsQuoted(const char* text, SizeType length, char quote) noexcept
        {
            if (text == nullptr || length < 2) { return false; }
            if (text[0] != quote) { return false; }
            return FindUnescaped(text, length, quote, 1) == length - 1;
        }
        /// <summary>取引号内文本长度（不含引号）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="quote">引号字符。</param>
        /// <returns>内部长度；未闭合返回 0。</returns>
        [[nodiscard]] static SizeType InnerLength(const char* text, SizeType length,
                                                  char quote) noexcept
        {
            if (!IsQuoted(text, length, quote)) { return 0; }
            return length - 2;
        }
    };
}

// ---- 合并自 Text/ReverseWordsFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>原地翻转字符序列与单词顺序。</summary>
    /// <remarks>
    /// 先整体翻转、再逐个单词翻转，两步都是双指针向中间靠拢，
    /// 每个字符被交换一次，额外空间为零。"单词"以空格、制表、换行分隔，
    /// 连续分隔符之间的空段会被跳过而不产生空单词。
    /// </remarks>
    class ReverseWordsOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReverseWordsOps() = delete;
        /// <summary>原地翻转整段字符。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>处理的字符数。</returns>
        static SizeType ReverseChars(char* text, SizeType length) noexcept
        {
            if (text == nullptr || length < 2) { return length; }
            SizeType left = 0;
            SizeType right = length - 1;
            while (left < right)
            {
                const char swap = text[left];
                text[left] = text[right];
                text[right] = swap;
                ++left;
                --right;
            }
            return length;
        }
        /// <summary>原地翻转单词顺序（单词内部字符保持原序）。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>单词个数。</returns>
        static SizeType ReverseWords(char* text, SizeType length) noexcept
        {
            if (text == nullptr || length == 0) { return 0; }
            ReverseChars(text, length);
            SizeType words = 0;
            SizeType index = 0;
            while (index < length)
            {
                while (index < length && IsSpace(text[index])) { ++index; }
                const SizeType begin = index;
                while (index < length && !IsSpace(text[index])) { ++index; }
                if (index > begin)
                {
                    ReverseChars(text + begin, index - begin);
                    ++words;
                }
            }
            return words;
        }
        /// <summary>统计单词个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>单词个数。</returns>
        [[nodiscard]] static SizeType CountWords(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType words = 0;
            bool inside = false;
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsSpace(text[index]))
                {
                    inside = false;
                }
                else if (!inside)
                {
                    inside = true;
                    ++words;
                }
            }
            return words;
        }
    private:
        /// <summary>判断是否为词间分隔符。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是分隔符返回 true。</returns>
        static bool IsSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n' ||
                   value == '\f' || value == '\v';
        }
    };
}

// ---- 合并自 Text/SentenceSplitFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>按终止符把文本切分成句子区间。</summary>
    /// <remarks>
    /// 终止符为 '.'、'!'、'?' 三种；区间包含终止符本身，
    /// 但会去掉终止符前后的空白，句首空白不进入区间。
    /// 不追求语言学意义上的正确（不识别缩写与省略号），只保证确定性。
    /// </remarks>
    class SentenceSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SentenceSplit() = delete;
        /// <summary>一个句子的字节区间，End 不含。</summary>
        struct Range
        {
            /// <summary>起始偏移（含）。</summary>
            SizeType Begin;
            /// <summary>结束偏移（不含）。</summary>
            SizeType End;
        };
        /// <summary>把文本切分成句子区间。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="ranges">输出区间数组，长度不小于 capacity。</param>
        /// <param name="capacity">输出数组可容纳的区间数。</param>
        /// <returns>写入的句子数，不超过 capacity。</returns>
        static SizeType Split(const Byte* data, SizeType length, Range* ranges, SizeType capacity) noexcept
        {
            if (data == nullptr || ranges == nullptr || capacity == 0) { return 0; }
            SizeType written = 0;
            SizeType index = 0;
            while (index < length && written < capacity)
            {
                while (index < length && IsSeparator(data[index])) { ++index; }
                if (index >= length) { break; }
                const SizeType begin = index;
                SizeType end = length;
                while (index < length)
                {
                    if (IsTerminator(data[index])) { end = ++index; break; }
                    ++index;
                }
                while (end > begin && IsSeparator(data[end - 1])) { --end; }
                ranges[written].Begin = begin;
                ranges[written].End = end;
                ++written;
            }
            return written;
        }
        /// <summary>统计句子数。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>句子数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountSentences(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType sentences = 0;
            bool pending = false;
            for (SizeType index = 0; index < length; ++index)
            {
                const Byte value = data[index];
                if (IsTerminator(value)) { if (pending) { ++sentences; } pending = false; }
                else if (!IsSeparator(value)) { pending = true; }
            }
            return pending ? sentences + 1 : sentences;
        }
        /// <summary>判断字节是否为句子终止符。</summary>
        /// <param name="value">待判断的字节。</param>
        /// <returns>是 '.'、'!' 或 '?' 时返回 true。</returns>
        [[nodiscard]] static bool IsTerminator(Byte value) noexcept
        {
            return value == '.' || value == '!' || value == '?';
        }
    private:
        static bool IsSeparator(Byte value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\n' || value == '\r';
        }
    };
}

// ---- 合并自 Text/TrimWhitespaceFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>计算空白裁剪后的区间边界。</summary>
    /// <remarks>
    /// 裁剪本质上是"返回两个下标"而不是"改写字符串"：找到首个非空白与末个非空白，
    /// 调用方据此切片即可，不复制任何字节。两端的扫描彼此独立，
    /// 因此对"前导短、尾部长"或相反的输入都只做必要的工作。
    /// </remarks>
    class TrimWhitespace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrimWhitespace() = delete;
        /// <summary>求首个非空白字符的下标。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>下标；全为空白时返回 length。</returns>
        [[nodiscard]] static SizeType TrimStart(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType index = 0;
            while (index < length && IsWhitespace(text[index])) { ++index; }
            return index;
        }
        /// <summary>求裁剪后的长度（保留前缀部分）。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>去掉首尾空白后的长度。</returns>
        [[nodiscard]] static SizeType TrimEnd(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType end = length;
            while (end > 0 && IsWhitespace(text[end - 1])) { --end; }
            const SizeType begin = TrimStart(text, end);
            return begin >= end ? 0 : end - begin;
        }
        /// <summary>同时给出裁剪区间的起点与终点。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="begin">输出起点。</param>
        /// <param name="end">输出终点（不含）。</param>
        static void Bounds(const char* text, SizeType length, SizeType& begin,
                           SizeType& end) noexcept
        {
            begin = TrimStart(text, length);
            end = length;
            if (text == nullptr) { end = 0; return; }
            while (end > begin && IsWhitespace(text[end - 1])) { --end; }
        }
        /// <summary>判断字符是否为空白。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsWhitespace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n' ||
                   value == '\f' || value == '\v';
        }
    };
}

// ---- 合并自 Text/Utf8LengthFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>UTF-8 码点计数、编码长度与安全截断。</summary>
    /// <remarks>
    /// 计数只看首字节的高位模式：0xxxxxxx 记 1 字节、110 记 2、1110 记 3、11110 记 4，
    /// 续字节 10xxxxxx 直接跳过，因此不用解码码点就能得到码点数。
    /// 截断必须停在字符边界上，否则会把多字节序列切成两半，产生非法 UTF-8。
    /// </remarks>
    class Utf8Length final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8Length() = delete;
        /// <summary>统计码点个数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>码点个数。</returns>
        [[nodiscard]] static SizeType CodePointCount(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                total += (data[index] & 0xC0u) != 0x80u ? 1u : 0u;
            }
            return total;
        }
        /// <summary>求一个码点编码成 UTF-8 后的字节数。</summary>
        /// <param name="codePoint">码点。</param>
        /// <returns>1..4；超过 0x10FFFF 返回 0。</returns>
        [[nodiscard]] static SizeType EncodedLength(UInt32 codePoint) noexcept
        {
            if (codePoint < 0x80u) { return 1; }
            if (codePoint < 0x800u) { return 2; }
            if (codePoint < 0x10000u) { return 3; }
            if (codePoint <= 0x10FFFFu) { return 4; }
            return 0;
        }
        /// <summary>把上限回退到最近的字符边界。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="limit">期望的字节上限。</param>
        /// <returns>不超过 limit 的合法边界。</returns>
        [[nodiscard]] static SizeType TruncateBoundary(const Byte* data, SizeType length,
                                                       SizeType limit) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType end = limit < length ? limit : length;
            SizeType steps = 0;
            while (end > 0 && (data[end] & 0xC0u) == 0x80u && steps < 3)
            {
                --end;
                ++steps;
            }
            return end;
        }
        /// <summary>求字节偏移对应的码点序号。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="offset">字节偏移。</param>
        /// <returns>码点序号（从 0 开始）。</returns>
        [[nodiscard]] static SizeType CodePointIndexOf(const Byte* data, SizeType length,
                                                       SizeType offset) noexcept
        {
            if (data == nullptr || offset > length) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < offset; ++index)
            {
                total += (data[index] & 0xC0u) != 0x80u ? 1u : 0u;
            }
            return total;
        }
    };
}

// ---- 合并自 Text/Utf8ValidateFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>UTF-8 字节序列的合法性校验。</summary>
    /// <remarks>
    /// 除了检查每个续字节的高两位是 10，还必须拒绝三类"过长编码"：
    /// 两字节序列小于 0x80、三字节小于 0x800、四字节小于 0x10000，
    /// 以及代理区 0xD800..0xDFFF 和超过 0x10FFFF 的码点。
    /// 先算出所需续字节数，再把码点从高位往低位拼起来，最后一次判定。
    /// </remarks>
    class Utf8Validator final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf8Validator() = delete;
        /// <summary>校验整段字节是否是合法 UTF-8。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Validate(const Byte* data, SizeType length) noexcept
        {
            return InvalidOffset(data, length) == InvalidIndex;
        }
        /// <summary>定位首个非法序列的起始偏移。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>非法起点；全部合法返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType InvalidOffset(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return length == 0 ? InvalidIndex : 0; }
            SizeType index = 0;
            while (index < length)
            {
                SizeType consumed = 0;
                if (!DecodeAt(data, length, index, consumed)) { return index; }
                index += consumed;
            }
            return InvalidIndex;
        }
        /// <summary>校验并解出 index 处的码点与占用字节数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">起始偏移。</param>
        /// <param name="consumed">输出占用字节数（1..4）。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool DecodeAt(const Byte* data, SizeType length, SizeType index,
                                           SizeType& consumed) noexcept
        {
            consumed = 0;
            if (data == nullptr || index >= length) { return false; }
            const Byte lead = data[index];
            if (lead < 0x80)
            {
                consumed = 1;
                return true;
            }
            SizeType extra = 0;
            UInt32 code = 0;
            UInt32 minimum = 0;
            if ((lead & 0xE0u) == 0xC0u)
            {
                extra = 1;
                code = lead & 0x1Fu;
                minimum = 0x80u;
            }
            else if ((lead & 0xF0u) == 0xE0u)
            {
                extra = 2;
                code = lead & 0x0Fu;
                minimum = 0x800u;
            }
            else if ((lead & 0xF8u) == 0xF0u)
            {
                extra = 3;
                code = lead & 0x07u;
                minimum = 0x10000u;
            }
            else
            {
                return false;
            }
            if (index + extra >= length) { return false; }
            for (SizeType step = 1; step <= extra; ++step)
            {
                const Byte continuation = data[index + step];
                if ((continuation & 0xC0u) != 0x80u) { return false; }
                code = (code << 6) | (continuation & 0x3Fu);
            }
            if (code < minimum || code > 0x10FFFFu) { return false; }
            if (code >= 0xD800u && code <= 0xDFFFu) { return false; }
            consumed = extra + 1;
            return true;
        }
    };
}

// ---- 合并自 Text/WordCountFast.h（已移除 Fast 后缀）----
namespace ASL::Text
{
    /// <summary>ASCII 文本的词数、行数与最长词长度统计。</summary>
    /// <remarks>
    /// 空白只认空格、制表、换行、回车、垂直制表与换页六种字节，
    /// 词数按"从空白进入词"计次，所以连续多个空白不会被重复计数；
    /// 行数把末尾换行视为上一行的结束，不额外产生空行。
    /// </remarks>
    class WordCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordCount() = delete;
        /// <summary>统计空白分隔的词数。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>词数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Count(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType words = 0;
            bool inside = false;
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsSpace(data[index]))
                {
                    inside = false;
                }
                else if (!inside)
                {
                    inside = true;
                    ++words;
                }
            }
            return words;
        }
        /// <summary>统计行数。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>行数；空指针或零长度返回 0。</returns>
        [[nodiscard]] static SizeType CountLines(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType lines = 1;
            for (SizeType index = 0; index < length; ++index)
            {
                if (data[index] == '\n') { ++lines; }
            }
            if (data[length - 1] == '\n') { --lines; }
            return lines;
        }
        /// <summary>求最长单词的字节长度。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>最长词长度；全是空白或空指针返回 0。</returns>
        [[nodiscard]] static SizeType LongestWordLength(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType longest = 0;
            SizeType current = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsSpace(data[index]))
                {
                    current = 0;
                }
                else
                {
                    ++current;
                    if (current > longest) { longest = current; }
                }
            }
            return longest;
        }
    private:
        static bool IsSpace(Byte value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\n' || value == '\r' ||
                   value == '\v' || value == '\f';
        }
    };
}
