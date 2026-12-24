// ============================================================================
//  ASL/Formats/FitsHeader.h
//  FITS 天文数据头卡读写
//
//    * 解析 80 字符卡：KEYWORD= value / comment 与纯注释卡，直至 END；
//    * 字符串值保留单引号，支持 '' 转义与值内 /；
//    * 写出按 2880 字节块填充；卡片长度/未闭合字符串/缺 END 报错不改输出。
// ============================================================================
#ifndef ASL_FORMATS_FITSHEADER_H
#define ASL_FORMATS_FITSHEADER_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>FITS 头卡。</summary>
    struct FitsCard final
    {
        /// <summary>8 字符关键字（去尾空格）。</summary>
        String Keyword;
        /// <summary>是否为 KEYWORD= value 形式。</summary>
        bool HasValue = false;
        /// <summary>值原文（字符串保留外层单引号）。</summary>
        String Value;
        /// <summary>注释文本（不含 /）。</summary>
        String Comment;
    };

    /// <summary>FITS 头部。</summary>
    struct FitsHeader final
    {
        /// <summary>卡列表（不含 END）。</summary>
        Collections::List<FitsCard> Cards;
    };

    /// <summary>FITS 头卡解析与写出。</summary>
    class Fits final
    {
    public:
        /// <summary>解析 FITS 头文本（每 80 字符一张卡）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, FitsHeader& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (text.Length() % 80 != 0 || text.Length() == 0)
            {
                return Fail(error, "length must be a positive multiple of 80");
            }
            FitsHeader header;
            bool ended = false;
            const SizeType textLength = text.Length();
            for (SizeType offset = 0; offset < textLength; offset += 80)
            {
                const StringView card(text.Data() + offset, 80);
                const StringView keyword = StringView(card.Data(), 8).TrimEnd(' ');
                if (keyword == StringView("END"))
                {
                    ended = true;
                    break;
                }
                if (card.Trim().IsEmpty()) { continue; }
                FitsCard parsed;
                parsed.Keyword = String(keyword);
                if (card.Length() >= 10 && card[8] == '=' && card[9] == ' ')
                {
                    parsed.HasValue = true;
                    SizeType i = 10;
                    StringView value;
                    if (i < 80 && card[i] == '\'')
                    {
                        const SizeType start = i++;
                        while (i < 80)
                        {
                            if (card[i] == '\'')
                            {
                                if (i + 1 < 80 && card[i + 1] == '\'') { i += 2; continue; }
                                ++i;
                                break;
                            }
                            ++i;
                        }
                        value = StringView(card.Data() + start, i - start);
                    }
                    else
                    {
                        const SizeType start = i;
                        while (i < 80 && card[i] != '/') { ++i; }
                        value = StringView(card.Data() + start, i - start);
                    }
                    while (!value.IsEmpty() && value[value.Length() - 1] == ' ')
                    {
                        value = StringView(value.Data(), value.Length() - 1);
                    }
                    parsed.Value = String(value);
                    const SizeType slash = card.IndexOf('/', i);
                    if (slash != InvalidIndex)
                    {
                        parsed.Comment = String(StringView(card.Data() + slash + 1,
                                                           card.Length() - slash - 1).Trim());
                    }
                }
                else
                {
                    parsed.Comment = String(card.SubView(8).Trim());
                }
                header.Cards.PushBack(std::move(parsed));
            }
            if (!ended) { return Fail(error, "missing END card"); }
            output = std::move(header);
            return true;
        }

        /// <summary>写出 FITS 头文本（2880 字节对齐）。</summary>
        /// <param name="header">FITS 头部。</param>
        /// <returns>头部文本；卡片超过 80 字符时返回空串。</returns>
        [[nodiscard]] static String Write(const FitsHeader& header)
        {
            String output;
            for (const FitsCard& card : header.Cards)
            {
                if (card.Keyword.IsEmpty() || card.Keyword.Length() > 8) { return String(); }
                String line;
                line.Append(card.Keyword);
                while (line.Length() < 8) { line.PushBack(' '); }
                if (card.HasValue)
                {
                    line.Append(String("= "));
                    line.Append(card.Value);
                    if (!card.Comment.IsEmpty())
                    {
                        line.Append(String(" / "));
                        line.Append(card.Comment);
                    }
                }
                else if (!card.Comment.IsEmpty())
                {
                    line.Append(card.Comment);
                }
                if (line.Length() > 80) { return String(); }
                while (line.Length() < 80) { line.PushBack(' '); }
                output.Append(line);
            }
            String end("END");
            while (end.Length() < 80) { end.PushBack(' '); }
            output.Append(end);
            const SizeType remainder = output.Length() % 2880;
            if (remainder != 0)
            {
                for (SizeType i = remainder; i < 2880; ++i) { output.PushBack(' '); }
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }
    };
}  // namespace ASL::Formats
#endif
