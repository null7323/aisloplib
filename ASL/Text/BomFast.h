// ============================================================================
//  ASL/Text/BomFast.h
//  Unicode BOM 识别与剥离：前缀字节判定 / 零拷贝跳过 / 写出前缀
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  读取外部 UTF-8/UTF-16/UTF-32 文本时，开头的字节序标记若不去除会污染
//  首行解析；写出时又可能需要显式补回。本文件集中维护各编码 BOM 的字节
//  序列与长度，按最长前缀优先识别，并提供不改动输入的跳过视图与输出
//  写入方法。
// ============================================================================
#ifndef ASL_TEXT_BOMFAST_H
#define ASL_TEXT_BOMFAST_H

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
    class BomFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BomFast() = delete;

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

#endif  // ASL_TEXT_BOMFAST_H
