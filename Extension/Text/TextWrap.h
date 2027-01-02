#pragma once

// ============================================================================
//  Extension/TextWrap.h
//  终端文本排版：显示宽度、换行、缩进、对齐、截断
//
//  语义
//  --------------------------------------------------------------------------
//    * 宽度按「终端显示列」计算：CJK / 全角 / Emoji 记 2 列，组合附加符号记 0，
//      其余记 1；UTF-8 非法字节按单字节宽 1 处理，不抛异常。
//      宽度表与 UTF-8 解码统一委托 ASL/Text/DisplayWidth.h（本体门面），
//      这里只负责换行 / 缩进 / 对齐 / 截断的策略；
//    * Wrap 优先在空格处断行，CJK 字符之间允许断行，超长英文单词硬切；
//      显式 '\n' 保留为空行边界；返回值至少包含一行；
//    * Align / Indent / Truncate 都按显示宽度而不是字节数计算；
//    * 不处理 ANSI 颜色转义（带颜色的文本请先剥离或自行按宽度补偿）。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Runtime/Exceptions.h"
#include "../../ASL/String.h"
#include "../../ASL/Text/DisplayWidth.h"
#include "../../ASL/Text/GraphemeClusters.h"

#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>文本对齐方式。</summary>
    enum class TextAlignment : UInt8
    {
        /// <summary>左对齐。</summary>
        Left,
        /// <summary>右对齐。</summary>
        Right,
        /// <summary>居中。</summary>
        Center
    };

    /// <summary>终端文本排版工具。</summary>
    class TextWrapper final
    {
    private:
        /// <summary>UTF-8 解码一个码点（委托本体门面）。</summary>
        /// <param name="data">字节串。</param>
        /// <param name="length">长度。</param>
        /// <param name="index">输入输出下标。</param>
        /// <returns>码点；非法字节返回 U+FFFD。</returns>
        [[nodiscard]] static UInt32 DecodeUtf8(const std::string& data, SizeType length,
                                               SizeType& index) noexcept
        {
            return CharWidth::DecodeUtf8(data.data(), length, index);
        }

        /// <summary>码点显示宽度（委托本体门面）。</summary>
        /// <param name="codePoint">码点。</param>
        /// <returns>0 / 1 / 2。</returns>
        [[nodiscard]] static SizeType CodePointWidth(UInt32 codePoint) noexcept
        {
            return CharWidth::Of(codePoint);
        }

        /// <summary>字符串显示宽度（委托本体门面）。</summary>
        /// <param name="text">字节串。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType WidthOf(const std::string& text)
        {
            // 按字素簇：ZWJ Emoji / 国旗 / 键帽不会被高估
            return GraphemeClusters::WidthOf(text.data(),
                                             static_cast<SizeType>(text.size()));
        }

    public:
        /// <summary>按显示列计算文本宽度。</summary>
        /// <param name="text">文本。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType DisplayWidth(const String& text)
        {
            const std::string source(text.Data(), text.Length());
            return WidthOf(source);
        }

        /// <summary>按显示宽度换行。</summary>
        /// <param name="text">文本。</param>
        /// <param name="width">每行最大显示宽度，至少 1。</param>
        /// <returns>行列表（至少一行）。</returns>
        [[nodiscard]] static Collections::List<String> Wrap(const String& text,
                                                            SizeType width)
        {
            if (width == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("width");
            }
            const std::string source(text.Data(), text.Length());
            Collections::List<String> lines;
            std::string paragraph;
            const auto flushParagraph = [&]()
            {
                std::string current;
                SizeType currentWidth = 0;
                const Collections::List<GraphemeCluster> clusters =
                    GraphemeClusters::Segment(paragraph.data(),
                                              static_cast<SizeType>(paragraph.size()));
                for (SizeType clusterIndex = 0; clusterIndex < clusters.Count();
                     ++clusterIndex)
                {
                    const GraphemeCluster& cluster = clusters[clusterIndex];
                    const std::string piece = paragraph.substr(
                        cluster.ByteStart, cluster.ByteEnd - cluster.ByteStart);
                    const SizeType characterWidth = cluster.Width;
                    const bool isSpace = piece == " ";
                    const bool wideBreak = characterWidth == 2;
                    if (currentWidth + characterWidth > width && !current.empty())
                    {
                        // 去掉行尾空格
                        while (!current.empty() && current.back() == ' ')
                        {
                            current.pop_back();
                        }
                        lines.Add(String(current.data(), current.size()));
                        current.clear();
                        currentWidth = 0;
                        if (isSpace) { continue; }
                    }
                    if (isSpace && current.empty()) { continue; }
                    current += piece;
                    currentWidth += characterWidth;
                    if (wideBreak && currentWidth >= width)
                    {
                        lines.Add(String(current.data(), current.size()));
                        current.clear();
                        currentWidth = 0;
                    }
                }
                while (!current.empty() && current.back() == ' ')
                {
                    current.pop_back();
                }
                if (!current.empty() || (paragraph.empty() && lines.IsEmpty()))
                {
                    lines.Add(String(current.data(), current.size()));
                }
                paragraph.clear();
            };
            for (SizeType i = 0; i < source.size(); ++i)
            {
                if (source[i] == '\n')
                {
                    flushParagraph();
                    if (i + 1 == source.size() || source[i + 1] == '\n')
                    {
                        lines.Add(String());
                    }
                }
                else
                {
                    paragraph.push_back(source[i]);
                }
            }
            flushParagraph();
            if (lines.IsEmpty()) { lines.Add(String()); }
            return lines;
        }

        /// <summary>给每一行加前缀空格。</summary>
        /// <param name="text">文本。</param>
        /// <param name="spaces">缩进空格数。</param>
        /// <returns>缩进后的文本。</returns>
        [[nodiscard]] static String Indent(const String& text, SizeType spaces)
        {
            const std::string source(text.Data(), text.Length());
            const std::string prefix(spaces, ' ');
            std::string result;
            bool atLineStart = true;
            for (char character : source)
            {
                if (atLineStart)
                {
                    result += prefix;
                    atLineStart = false;
                }
                result.push_back(character);
                if (character == '\n') { atLineStart = true; }
            }
            return String(result.data(), result.size());
        }

        /// <summary>按显示宽度对齐每一行。</summary>
        /// <param name="text">文本。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="alignment">对齐方式。</param>
        /// <returns>对齐后的文本。</returns>
        [[nodiscard]] static String Align(const String& text, SizeType width,
                                          TextAlignment alignment = TextAlignment::Left)
        {
            const std::string source(text.Data(), text.Length());
            std::vector<std::string> lines;
            std::string current;
            for (char character : source)
            {
                if (character == '\n')
                {
                    lines.push_back(current);
                    current.clear();
                }
                else
                {
                    current.push_back(character);
                }
            }
            lines.push_back(current);
            std::string result;
            for (SizeType i = 0; i < lines.size(); ++i)
            {
                const std::string& line = lines[i];
                const SizeType lineWidth = WidthOf(line);
                const SizeType padding = lineWidth < width ? width - lineWidth : 0;
                SizeType left = 0;
                if (alignment == TextAlignment::Right) { left = padding; }
                else if (alignment == TextAlignment::Center) { left = padding / 2; }
                result.append(left, ' ');
                result += line;
                result.append(padding - left, ' ');
                if (i + 1 < lines.size()) { result.push_back('\n'); }
            }
            return String(result.data(), result.size());
        }

        /// <summary>按显示宽度截断并追加省略号。</summary>
        /// <param name="text">文本。</param>
        /// <param name="width">最大显示宽度。</param>
        /// <param name="ellipsis">省略号（默认 U+2026）。</param>
        /// <returns>截断结果。</returns>
        [[nodiscard]] static String Truncate(const String& text, SizeType width,
                                             const String& ellipsis = String("\xE2\x80\xA6"))
        {
            if (width == 0) { return String(); }
            const std::string source(text.Data(), text.Length());
            if (WidthOf(source) <= width) { return text; }
            const std::string suffix(ellipsis.Data(), ellipsis.Length());
            const SizeType suffixWidth = WidthOf(suffix);
            if (suffixWidth >= width) { return ellipsis; }
            const SizeType budget = width - suffixWidth;
            std::string result;
            SizeType used = 0;
            const Collections::List<GraphemeCluster> clusters =
                GraphemeClusters::Segment(source.data(),
                                          static_cast<SizeType>(source.size()));
            for (SizeType i = 0; i < clusters.Count(); ++i)
            {
                const GraphemeCluster& cluster = clusters[i];
                if (used + cluster.Width > budget) { break; }
                result.append(source, cluster.ByteStart,
                              cluster.ByteEnd - cluster.ByteStart);
                used += cluster.Width;
            }
            result += suffix;
            return String(result.data(), result.size());
        }
    };
}
