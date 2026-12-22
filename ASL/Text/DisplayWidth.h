#pragma once

// ============================================================================
//  ASL/Text/DisplayWidth.h
//  终端显示宽度（列数）计算的本体门面
//
//  为什么放在本体
//  --------------------------------------------------------------------------
//    Extension/Text/TextWrap.h 之前把 UTF-8 解码与东亚宽度区间表藏在私有实现里，
//    表格对齐、日志截断、进度条、ANSI 文本处理都要用同一套规则，各自复制
//    一份必然漂移。本头把「码点宽度」与「字符串宽度」提升为 ASL::Text 的
//    公共能力，TextWrapper 已改为委托这里，不再维护第二份表。
//
//  宽度规则（与常见 wcwidth 实现一致）
//  --------------------------------------------------------------------------
//    * 控制字符（C0/C1）、组合附加符号、变体选择符、零宽连接/空格 → 0 列；
//    * 东亚全角/宽字符、CJK 统一表意文字、全角形式、常见 Emoji → 2 列；
//    * 其余可打印码点 → 1 列；非法 UTF-8 字节按 1 列计，不抛异常；
//    * 不处理 ANSI 转义序列（见 AnsiText.h）。
//
//  已知局限（替代方案）
//  --------------------------------------------------------------------------
//    按「码点」而非「字素簇」计宽：👨‍👩‍👧 这类 ZWJ Emoji 序列、带肤色修饰符
//    的 Emoji、国旗（区域指示符对）会被当成多个码点累加，列宽高于终端实际
//    显示。需要精确语义请用 GraphemeClusters.h（Segment / WidthOf / Truncate /
//    Reverse）；AnsiText 与 TextWrapper 已改为按字素簇计算。本模块保留按码点
//    的快速路径，对纯文本、CJK、单个 Emoji 是准确的。
//
//  内容
//  --------------------------------------------------------------------------
//    CharWidth        —— 单码点宽度、严格 UTF-8 解码、宽字符判定；
//    WidthAlignment   —— 左 / 右 / 居中对齐；
//    DisplayWidth     —— 字符串宽度、按列截断、按列切片、按列补齐。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>Unicode 码点的终端显示宽度。</summary>
    class CharWidth final
    {
    private:
        /// <summary>区间端点对（闭区间，按起点升序）。</summary>
        struct CodePointRange
        {
            /// <summary>区间起点。</summary>
            UInt32 First;
            /// <summary>区间终点。</summary>
            UInt32 Last;
        };

        /// <summary>零宽（组合符号、变体选择符、格式字符）区间。</summary>
        static constexpr CodePointRange ZeroRangesData[] = {
                { 0x0300, 0x036F }, { 0x0483, 0x0489 }, { 0x0591, 0x05BD },
                { 0x05BF, 0x05BF }, { 0x05C1, 0x05C2 }, { 0x0610, 0x061A },
                { 0x064B, 0x065F }, { 0x0670, 0x0670 }, { 0x06D6, 0x06DC },
                { 0x0711, 0x0711 }, { 0x0730, 0x074A }, { 0x07A6, 0x07B0 },
                { 0x07EB, 0x07F3 }, { 0x0816, 0x0819 }, { 0x081B, 0x0823 },
                { 0x0825, 0x0827 }, { 0x0829, 0x082D }, { 0x0900, 0x0902 },
                { 0x093A, 0x093A }, { 0x093C, 0x093C }, { 0x0941, 0x0948 },
                { 0x094D, 0x094D }, { 0x0951, 0x0957 }, { 0x0962, 0x0963 },
                { 0x1AB0, 0x1AFF }, { 0x1DC0, 0x1DFF }, { 0x200B, 0x200F },
                { 0x202A, 0x202E }, { 0x2060, 0x2064 }, { 0x206A, 0x206F },
                { 0x20D0, 0x20F0 }, { 0x2CEF, 0x2CF1 }, { 0x2DE0, 0x2DFF },
                { 0x302A, 0x302F }, { 0x3099, 0x309A }, { 0xA66F, 0xA672 },
                { 0xA674, 0xA67D }, { 0xA69E, 0xA69F }, { 0xA806, 0xA806 },
                { 0xA8E0, 0xA8F1 }, { 0xFB1E, 0xFB1E }, { 0xFE00, 0xFE0F },
                { 0xFE20, 0xFE2F }, { 0xFEFF, 0xFEFF }, { 0x101FD, 0x101FD },
                { 0x10376, 0x1037A }, { 0x1D167, 0x1D169 }, { 0x1D17B, 0x1D182 },
                { 0x1D185, 0x1D18B }, { 0x1D1AA, 0x1D1AD }, { 0x1D242, 0x1D244 },
                { 0xE0100, 0xE01EF }
        };

        /// <summary>零宽区间表的元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static constexpr SizeType ZeroRangeCount() noexcept
        {
            return sizeof(ZeroRangesData) / sizeof(ZeroRangesData[0]);
        }

        /// <summary>东亚全角 / 宽字符区间。</summary>
        static constexpr CodePointRange WideRangesData[] = {
                { 0x1100, 0x115F }, { 0x231A, 0x231B }, { 0x2329, 0x232A },
                { 0x23E9, 0x23EC }, { 0x23F0, 0x23F0 }, { 0x23F3, 0x23F3 },
                { 0x25FD, 0x25FE }, { 0x2614, 0x2615 }, { 0x2648, 0x2653 },
                { 0x267F, 0x267F }, { 0x2693, 0x2693 }, { 0x26A1, 0x26A1 },
                { 0x26AA, 0x26AB }, { 0x26BD, 0x26BE }, { 0x26C4, 0x26C5 },
                { 0x26CE, 0x26CE }, { 0x26D4, 0x26D4 }, { 0x26EA, 0x26EA },
                { 0x26F2, 0x26F3 }, { 0x26F5, 0x26F5 }, { 0x26FA, 0x26FA },
                { 0x26FD, 0x26FD }, { 0x2705, 0x2705 }, { 0x270A, 0x270B },
                { 0x2728, 0x2728 }, { 0x274C, 0x274C }, { 0x274E, 0x274E },
                { 0x2753, 0x2755 }, { 0x2757, 0x2757 }, { 0x2795, 0x2797 },
                { 0x27B0, 0x27B0 }, { 0x27BF, 0x27BF }, { 0x2B1B, 0x2B1C },
                { 0x2B50, 0x2B50 }, { 0x2B55, 0x2B55 }, { 0x2E80, 0x303E },
                { 0x3041, 0x33FF }, { 0x3400, 0x4DBF }, { 0x4E00, 0x9FFF },
                { 0xA000, 0xA4CF }, { 0xA960, 0xA97C }, { 0xAC00, 0xD7A3 },
                { 0xF900, 0xFAFF }, { 0xFE10, 0xFE19 }, { 0xFE30, 0xFE6F },
                { 0xFF00, 0xFF60 }, { 0xFFE0, 0xFFE6 }, { 0x16FE0, 0x16FE4 },
                { 0x17000, 0x18AFF }, { 0x1B000, 0x1B2FF }, { 0x1F004, 0x1F004 },
                { 0x1F0CF, 0x1F0CF }, { 0x1F18E, 0x1F18E }, { 0x1F191, 0x1F19A },
                { 0x1F200, 0x1F2FF }, { 0x1F300, 0x1F64F }, { 0x1F680, 0x1F6FF },
                { 0x1F900, 0x1F9FF }, { 0x1FA70, 0x1FAFF }, { 0x20000, 0x3FFFD }
        };

        /// <summary>宽字符区间表的元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static constexpr SizeType WideRangeCount() noexcept
        {
            return sizeof(WideRangesData) / sizeof(WideRangesData[0]);
        }

        /// <summary>码点是否落在给定区间表中。</summary>
        /// <param name="ranges">区间表。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="codePoint">码点。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] static bool InRanges(const CodePointRange* ranges, SizeType count,
                                           UInt32 codePoint) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (codePoint < ranges[middle].First)
                {
                    high = middle;
                }
                else if (codePoint > ranges[middle].Last)
                {
                    low = middle + 1;
                }
                else
                {
                    return true;
                }
            }
            return false;
        }

    public:
        /// <summary>取码点的显示列数（0 / 1 / 2）。</summary>
        /// <param name="codePoint">Unicode 码点；非法值按 1 列处理。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType Of(UInt32 codePoint) noexcept
        {
            if (codePoint == 0 || codePoint < 0x20 ||
                (codePoint >= 0x7F && codePoint < 0xA0))
            {
                return 0;
            }
            if (InRanges(ZeroRangesData, ZeroRangeCount(), codePoint)) { return 0; }
            if (InRanges(WideRangesData, WideRangeCount(), codePoint)) { return 2; }
            return 1;
        }

        /// <summary>码点是否为东亚宽 / 全角字符。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <returns>宽度为 2 时 true。</returns>
        [[nodiscard]] static bool IsWide(UInt32 codePoint) noexcept
        {
            return Of(codePoint) == 2;
        }

        /// <summary>码点是否为零宽字符。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <returns>宽度为 0 时 true。</returns>
        [[nodiscard]] static bool IsZeroWidth(UInt32 codePoint) noexcept
        {
            return Of(codePoint) == 0;
        }

        /// <summary>从 UTF-8 字节串解码一个码点。</summary>
        /// <param name="data">字节串首地址。</param>
        /// <param name="length">字节串长度。</param>
        /// <param name="index">输入输出下标；非法序列只前进 1 字节。</param>
        /// <returns>码点；非法序列返回 U+FFFD。</returns>
        [[nodiscard]] static UInt32 DecodeUtf8(const char* data, SizeType length,
                                               SizeType& index) noexcept
        {
            if (data == nullptr || index >= length) { return 0xFFFD; }
            const unsigned char first = static_cast<unsigned char>(data[index]);
            if (first < 0x80)
            {
                ++index;
                return first;
            }
            SizeType extra = 0;
            UInt32 value = 0;
            UInt32 minimum = 0;
            if ((first & 0xE0) == 0xC0) { value = first & 0x1FU; extra = 1; minimum = 0x80; }
            else if ((first & 0xF0) == 0xE0) { value = first & 0x0FU; extra = 2; minimum = 0x800; }
            else if ((first & 0xF8) == 0xF0) { value = first & 0x07U; extra = 3; minimum = 0x10000; }
            else { ++index; return 0xFFFD; }

            if (index + extra >= length) { ++index; return 0xFFFD; }
            for (SizeType i = 1; i <= extra; ++i)
            {
                const unsigned char continuation =
                    static_cast<unsigned char>(data[index + i]);
                if ((continuation & 0xC0) != 0x80) { ++index; return 0xFFFD; }
                value = (value << 6) | (continuation & 0x3FU);
            }
            // 拒绝 overlong、代理区与超出 Unicode 上限的编码
            if (value < minimum || value > 0x10FFFF ||
                (value >= 0xD800 && value <= 0xDFFF))
            {
                ++index;
                return 0xFFFD;
            }
            index += extra + 1;
            return value;
        }

        /// <summary>字节串是否为合法 UTF-8。</summary>
        /// <param name="data">字节串首地址。</param>
        /// <param name="length">字节长度。</param>
        /// <returns>全部字节都合法时 true。</returns>
        [[nodiscard]] static bool IsValidUtf8(const char* data, SizeType length) noexcept
        {
            SizeType index = 0;
            while (index < length)
            {
                const SizeType before = index;
                const UInt32 codePoint = DecodeUtf8(data, length, index);
                // 合法的 U+FFFD（EF BF BD）会一次消费 3 字节，只有非法序列
                // 才会以「前进 1 字节 + 返回 U+FFFD」的形式出现
                if (codePoint == 0xFFFD && index == before + 1) { return false; }
            }
            return true;
        }
    };

    /// <summary>按显示宽度补齐时的对齐方式。</summary>
    enum class WidthAlignment : UInt8
    {
        /// <summary>左对齐（右侧补空格）。</summary>
        Left,
        /// <summary>右对齐（左侧补空格）。</summary>
        Right,
        /// <summary>居中（两侧补空格，右侧多一个）。</summary>
        Center
    };

    /// <summary>字符串的终端显示宽度与按列排版。</summary>
    class DisplayWidth final
    {
    public:
        /// <summary>计算字节串的显示列数。</summary>
        /// <param name="data">字节串首地址（UTF-8）。</param>
        /// <param name="length">字节长度。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType Of(const char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType index = 0;
            SizeType width = 0;
            while (index < length)
            {
                const unsigned char first = static_cast<unsigned char>(data[index]);
                if (first < 0x80)
                {
                    // ASCII 快路径：0x20-0x7E 占 1 列，控制字符 0 列
                    width += (first < 0x20 || first == 0x7F) ? 0 : 1;
                    ++index;
                    continue;
                }
                width += CharWidth::Of(CharWidth::DecodeUtf8(data, length, index));
            }
            return width;
        }

        /// <summary>计算字符串的显示列数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType Of(const String& text) noexcept
        {
            return Of(text.Data(), text.Length());
        }

        /// <summary>计算字符串视图的显示列数。</summary>
        /// <param name="text">文本视图。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType Of(StringView text) noexcept
        {
            return Of(text.Data(), text.Length());
        }

        /// <summary>按显示宽度截断，保证不在 UTF-8 码点中间切断。</summary>
        /// <param name="text">文本。</param>
        /// <param name="maxWidth">最大列数；放不下的宽字符整体丢弃（不补空格）。</param>
        /// <returns>截断后的文本。</returns>
        [[nodiscard]] static String Truncate(const String& text, SizeType maxWidth)
        {
            const SizeType length = text.Length();
            if (DisplayWidth::Of(text) <= maxWidth) { return text; }
            SizeType index = 0;
            SizeType width = 0;
            SizeType cut = 0;
            while (index < length)
            {
                const SizeType characterWidth =
                    CharWidth::Of(CharWidth::DecodeUtf8(text.Data(), length, index));
                if (width + characterWidth > maxWidth) { break; }
                width += characterWidth;
                cut = index;
            }
            return cut == 0 ? String() : text.SubString(0, cut);
        }

        /// <summary>按显示宽度补齐到指定列数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="width">目标列数；原文本更宽时原样返回。</param>
        /// <param name="alignment">对齐方式。</param>
        /// <returns>补齐后的文本。</returns>
        [[nodiscard]] static String Pad(const String& text, SizeType width,
                                        WidthAlignment alignment = WidthAlignment::Left)
        {
            const SizeType current = DisplayWidth::Of(text);
            if (current >= width) { return text; }
            const SizeType padding = width - current;
            const SizeType left = alignment == WidthAlignment::Right ? padding
                                : alignment == WidthAlignment::Center ? padding / 2
                                : 0;
            String result;
            for (SizeType i = 0; i < left; ++i) { result.PushBack(' '); }
            result.Append(text);
            for (SizeType i = left; i < padding; ++i) { result.PushBack(' '); }
            return result;
        }

        /// <summary>按显示宽度切成若干段（每段不超过指定列数）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="width">每段最大列数，至少 1。</param>
        /// <returns>段列表；空文本返回含一个空串的列表。</returns>
        [[nodiscard]] static Collections::List<String> Split(const String& text, SizeType width)
        {
            if (width == 0) { width = 1; }
            const SizeType length = text.Length();
            Collections::List<String> result;
            SizeType index = 0;
            SizeType currentWidth = 0;
            SizeType segmentStart = 0;
            while (index < length)
            {
                const SizeType start = index;
                const SizeType characterWidth =
                    CharWidth::Of(CharWidth::DecodeUtf8(text.Data(), length, index));
                if (currentWidth + characterWidth > width && index > segmentStart)
                {
                    result.Add(text.SubString(segmentStart, start - segmentStart));
                    segmentStart = start;
                    currentWidth = 0;
                }
                currentWidth += characterWidth;
            }
            result.Add(text.SubString(segmentStart, length - segmentStart));
            return result;
        }

    };
}
