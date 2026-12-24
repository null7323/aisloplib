// ============================================================================
//  ASL/Text/Utf8Scan.h
//  UTF-8 快速扫描：一次遍历完成验证 / 码点计数 / 统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  文本进入系统时常见三种需求同时出现：这根字节流是不是合法 UTF-8？有多少
//  个码点（不是字节）？含多少多字节字符？现有 Text/Encoding 与 Unicode 模块
//  面向"转换"，逐码点调用时都要重复做首字节分类。本文件把分类收敛成
//  **一次线性扫描**，同时给出统计值，供长度校验、行宽计算与输入过滤复用。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 严格模式：拒绝 overlong（C0/C1、E0 80）、UTF-16 代理区（ED A0..BF）、
//    超出 U+10FFFF（F4 90..）与所有孤立续字节；
//  * 结构只记录"非法序列个数"，不提前返回，便于一次性报告全部问题；
//  * TryDecode 失败时**不推进**游标，调用方可按字节跳过继续扫描；
//  * 所有解码结果都用 UInt32 承载，避免符号扩展。
// ============================================================================
#ifndef ASL_TEXT_UTF8SCAN_H
#define ASL_TEXT_UTF8SCAN_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>UTF-8 扫描统计。</summary>
    struct Utf8ScanStats
    {
        /// <summary>总字节数。</summary>
        SizeType Bytes = 0;
        /// <summary>码点数（含非法序列按 1 个计）。</summary>
        SizeType CodePoints = 0;
        /// <summary>其中单字节 ASCII 码点数。</summary>
        SizeType AsciiCodePoints = 0;
        /// <summary>多字节码点数。</summary>
        SizeType MultiByteCodePoints = 0;
        /// <summary>非法序列个数。</summary>
        SizeType InvalidSequences = 0;
        /// <summary>观察到的最大码点。</summary>
        UInt32 MaxCodePoint = 0;
    };

    /// <summary>UTF-8 扫描器。</summary>
    class Utf8Scan final
    {
    public:
        /// <summary>替换字符（解码失败时的常用替代值）。</summary>
        static constexpr UInt32 ReplacementCharacter = 0xFFFD;

        /// <summary>静态类，禁止实例化。</summary>
        Utf8Scan() = delete;

        /// <summary>是否全部为 ASCII 字节。</summary>
        /// <param name="text">文本。</param>
        /// <returns>全是 &lt; 0x80 返回 true（空文本返回 true）。</returns>
        [[nodiscard]] static bool IsAscii(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (static_cast<unsigned char>(text[index]) >= 0x80) { return false; }
            }
            return true;
        }

        /// <summary>验证 UTF-8 并（可选）输出统计。</summary>
        /// <param name="text">文本。</param>
        /// <param name="stats">可选统计输出。</param>
        /// <returns>完全合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView text, Utf8ScanStats* stats = nullptr) noexcept
        {
            Utf8ScanStats local;
            Utf8ScanStats& out = stats != nullptr ? *stats : local;
            out = Utf8ScanStats();
            out.Bytes = text.Length();
            SizeType position = 0;
            bool valid = true;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                UInt32 codePoint = 0;
                SizeType consumed = DecodeAt(text, position, codePoint);
                if (consumed == 0)
                {
                    ++out.InvalidSequences;
                    ++out.CodePoints;
                    ++position;
                    valid = false;
                    continue;
                }
                ++out.CodePoints;
                if (consumed == 1) { ++out.AsciiCodePoints; }
                else { ++out.MultiByteCodePoints; }
                if (codePoint > out.MaxCodePoint) { out.MaxCodePoint = codePoint; }
                position += consumed;
            }
            return valid;
        }

        /// <summary>统计码点数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="valid">可选：输出是否完全合法。</param>
        /// <returns>码点数（非法序列按 1 个计）。</returns>
        [[nodiscard]] static SizeType CountCodePoints(StringView text,
                                                      bool* valid = nullptr) noexcept
        {
            Utf8ScanStats stats;
            const bool ok = Validate(text, &stats);
            if (valid != nullptr) { *valid = ok; }
            return stats.CodePoints;
        }

        /// <summary>从指定字节位置解码一个码点。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标（成功时前进）。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <returns>成功返回 true；失败时游标不变。</returns>
        [[nodiscard]] static bool TryDecode(StringView text, SizeType& position,
                                            UInt32& codePoint) noexcept
        {
            if (position >= text.Length()) { return false; }
            const SizeType consumed = DecodeAt(text, position, codePoint);
            if (consumed == 0) { return false; }
            position += consumed;
            return true;
        }

        /// <summary>把码点编码为 UTF-8 字节序列。</summary>
        /// <param name="codePoint">码点（超出 U+10FFFF 或代理区时用替换字符）。</param>
        /// <returns>1–4 字节的字符串。</returns>
        [[nodiscard]] static String Encode(UInt32 codePoint)
        {
            String text;
            if (codePoint > 0x10FFFF || (codePoint >= 0xD800 && codePoint <= 0xDFFF))
            {
                codePoint = ReplacementCharacter;
            }
            if (codePoint < 0x80)
            {
                text.PushBack(static_cast<char>(codePoint));
                return text;
            }
            if (codePoint < 0x800)
            {
                text.PushBack(static_cast<char>(0xC0 | (codePoint >> 6)));
                text.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
                return text;
            }
            if (codePoint < 0x10000)
            {
                text.PushBack(static_cast<char>(0xE0 | (codePoint >> 12)));
                text.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                text.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
                return text;
            }
            text.PushBack(static_cast<char>(0xF0 | (codePoint >> 18)));
            text.PushBack(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
            text.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            text.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
            return text;
        }

        /// <summary>把码点下标换算成字节偏移。</summary>
        /// <param name="text">文本。</param>
        /// <param name="codePointIndex">码点下标（0 起）。</param>
        /// <param name="valid">可选：输出扫描过程是否合法。</param>
        /// <returns>字节偏移；越界返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType CodePointToByte(StringView text, SizeType codePointIndex,
                                                      bool* valid = nullptr) noexcept
        {
            SizeType position = 0;
            SizeType codePoints = 0;
            bool ok = true;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                if (codePoints == codePointIndex)
                {
                    if (valid != nullptr) { *valid = ok; }
                    return position;
                }
                UInt32 codePoint = 0;
                const SizeType consumed = DecodeAt(text, position, codePoint);
                if (consumed == 0)
                {
                    ok = false;
                    ++position;
                }
                else
                {
                    position += consumed;
                }
                ++codePoints;
            }
            if (valid != nullptr) { *valid = ok; }
            return codePointIndex == codePoints ? position : InvalidIndex;
        }

    private:
        /// <summary>在指定位置解码一个码点，返回消耗字节数（0 表示非法）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">起始字节位置。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <returns>1–4 表示成功；0 表示非法。</returns>
        [[nodiscard]] static SizeType DecodeAt(StringView text, SizeType position,
                                               UInt32& codePoint) noexcept
        {
            const SizeType length = text.Length();
            const unsigned char lead = static_cast<unsigned char>(text[position]);
            if (lead < 0x80)
            {
                codePoint = lead;
                return 1;
            }
            if (lead < 0xC2 || lead > 0xF4) { return 0; }
            if (lead < 0xE0)
            {
                if (position + 1 >= length) { return 0; }
                const unsigned char second = static_cast<unsigned char>(text[position + 1]);
                if ((second & 0xC0) != 0x80) { return 0; }
                codePoint = (static_cast<UInt32>(lead & 0x1F) << 6) |
                            static_cast<UInt32>(second & 0x3F);
                return 2;
            }
            if (lead < 0xF0)
            {
                if (position + 2 >= length) { return 0; }
                const unsigned char second = static_cast<unsigned char>(text[position + 1]);
                const unsigned char third = static_cast<unsigned char>(text[position + 2]);
                if ((second & 0xC0) != 0x80 || (third & 0xC0) != 0x80) { return 0; }
                if (lead == 0xE0 && second < 0xA0) { return 0; }          // overlong
                if (lead == 0xED && second > 0x9F) { return 0; }          // 代理区
                codePoint = (static_cast<UInt32>(lead & 0x0F) << 12) |
                            (static_cast<UInt32>(second & 0x3F) << 6) |
                            static_cast<UInt32>(third & 0x3F);
                return 3;
            }
            if (position + 3 >= length) { return 0; }
            const unsigned char second = static_cast<unsigned char>(text[position + 1]);
            const unsigned char third = static_cast<unsigned char>(text[position + 2]);
            const unsigned char fourth = static_cast<unsigned char>(text[position + 3]);
            if ((second & 0xC0) != 0x80 || (third & 0xC0) != 0x80 ||
                (fourth & 0xC0) != 0x80)
            {
                return 0;
            }
            if (lead == 0xF0 && second < 0x90) { return 0; }               // overlong
            if (lead == 0xF4 && second > 0x8F) { return 0; }               // > U+10FFFF
            codePoint = (static_cast<UInt32>(lead & 0x07) << 18) |
                        (static_cast<UInt32>(second & 0x3F) << 12) |
                        (static_cast<UInt32>(third & 0x3F) << 6) |
                        static_cast<UInt32>(fourth & 0x3F);
            return 4;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_UTF8SCAN_H
