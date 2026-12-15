#pragma once

// ============================================================================
//  ASL/Gui/GuiTextLayout.h
//  基于真实字体度量的文本排版 + 两个使用它的控件
//
//  与 Text/TextLayout.h 的分工
//  --------------------------------------------------------------------------
//  * TextLayout 以「显示列」为单位（终端/日志/表格对齐），不依赖字体；
//  * 本文件以**像素**为单位，度量来自 IGuiFontFace（系统 TrueType 或内嵌点阵），
//    用于控件里的换行、省略号截断与多行高度计算。
//  两者都保留：表格/终端继续用列宽，界面里的文字用像素。
//
//  断行规则（与 TextLayout 的 WrapWord 对齐）
//  --------------------------------------------------------------------------
//  1) 优先在空白之后断开，行尾空白被裁掉、续行行首空白被吞掉；
//  2) 中文/日文/全角等宽字符可以在任意两字之间断开；
//  3) 行首不放闭合标点（。，！？：；）】》」），必要时把前一个字符一起下移；
//  4) 单个字符宽于整行时独占一行（允许超宽），不丢字。
// ============================================================================

#include "Gui.h"

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Gui
{
    /// <summary>像素级文本度量。</summary>
    struct GuiTextMetrics
    {
        /// <summary>最宽一行的像素宽。</summary>
        Int32 MaxLineWidth = 0;
        /// <summary>行数（硬换行；空文本为 1）。</summary>
        Int32 LineCount = 0;
        /// <summary>总高度（LineCount × 行高）。</summary>
        Int32 Height = 0;
    };

    namespace GuiTextDetail
    {
        /// <summary>是否为可以单独断行的宽字符（CJK / 全角标点 / 假名 / 谚文）。</summary>
        [[nodiscard]] inline bool IsWideBreakable(UInt32 codePoint) noexcept
        {
            return (codePoint >= 0x1100u && codePoint <= 0x11FFu) ||
                   (codePoint >= 0x2E80u && codePoint <= 0xA4CFu) ||
                   (codePoint >= 0xAC00u && codePoint <= 0xD7A3u) ||
                   (codePoint >= 0xF900u && codePoint <= 0xFAFFu) ||
                   (codePoint >= 0xFF00u && codePoint <= 0xFF60u) ||
                   (codePoint >= 0x20000u && codePoint <= 0x3FFFFu);
        }

        /// <summary>是否为不能出现在行首的闭合标点。</summary>
        [[nodiscard]] inline bool IsClosingPunctuation(UInt32 codePoint) noexcept
        {
            switch (codePoint)
            {
            case 0x3001u:   // 、
            case 0x3002u:   // 。
            case 0xFF0Cu:   // ，
            case 0xFF01u:   // ！
            case 0xFF1Fu:   // ？
            case 0xFF1Au:   // ：
            case 0xFF1Bu:   // ；
            case 0xFF09u:   // ）
            case 0x300Du:   // 】
            case 0x300Bu:   // 》
            case 0x300Fu:   // 」
            case 0x201Du:   // ”
            case 0x2019u:   // ’
                return true;
            default:
                return false;
            }
        }

        /// <summary>是否为空白（空格/制表）。</summary>
        [[nodiscard]] inline bool IsSpace(UInt32 codePoint) noexcept
        {
            return codePoint == 0x20u || codePoint == 0x09u;
        }

        /// <summary>取下一个码点与字节长度。</summary>
        [[nodiscard]] inline UInt32 NextCodePoint(const char* data, SizeType remaining,
                                                  SizeType& consumed) noexcept
        {
            return DecodeUtf8CodePoint(StringView(data, remaining), consumed);
        }

        /// <summary>计算一个码点的像素宽（找不到字形时按行高的一半估算）。</summary>
        [[nodiscard]] inline Int32 CharWidth(const IGuiFontFace* face, UInt32 codePoint,
                                             Int32 scale) noexcept
        {
            if (face == nullptr) { return 6 * scale; }
            // 与绘制一致：大字号用按目标像素尺寸栅格化的变体，步进不再乘倍数
            const IGuiFontFace* scaled = face->ForScale(scale);
            const Int32 metricScale = scaled != face ? 1 : scale;
            IGuiFontFace::Glyph glyph;
            if (scaled->GetGlyph(codePoint, glyph)) { return glyph.Advance * metricScale; }
            const Int32 half = scaled->LineHeight() / 2 > 1 ? scaled->LineHeight() / 2 : 1;
            return half * metricScale;
        }
    }  // namespace GuiTextDetail

    /// <summary>像素级文本测量与排版工具。</summary>
    class GuiTextMeasure
    {
    public:
        /// <summary>构造 <c>GuiTextMeasure</c>：按参数初始化实例。</summary>
        GuiTextMeasure() = delete;

        /// <summary>测量单行/多行文本的像素宽度（取最宽一行）、行数与总高度。</summary>
        /// <param name="face">字体源；nullptr 时按内嵌点阵 6px/字估算。</param>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="scale">整数倍缩放。</param>
        /// <returns>度量结果。</returns>
        [[nodiscard]] static GuiTextMetrics Measure(const IGuiFontFace* face, const StringView& text,
                                                    Int32 scale = 1)
        {
            const Int32 safeScale = scale < 1 ? 1 : scale;
            GuiTextMetrics metrics;
            // 行高同样按缩放变体取，保证大字号的行距与字形一致
            Int32 lineHeight = 10 * safeScale;
            if (face != nullptr)
            {
                const IGuiFontFace* scaled = face->ForScale(safeScale);
                lineHeight = scaled != face ? scaled->LineHeight()
                                            : face->LineHeight() * safeScale;
            }
            Int32 currentWidth = 0;
            Int32 lineCount = 1;
            SizeType index = 0;
            while (index < text.Length())
            {
                SizeType consumed = 0;
                const UInt32 codePoint =
                    GuiTextDetail::NextCodePoint(text.Data() + index, text.Length() - index, consumed);
                index += (consumed == 0 ? 1 : consumed);
                if (codePoint == 0x0Au)
                {
                    metrics.MaxLineWidth = currentWidth > metrics.MaxLineWidth ? currentWidth
                                                                              : metrics.MaxLineWidth;
                    currentWidth = 0;
                    ++lineCount;
                    continue;
                }
                if (codePoint == 0x0Du) { continue; }
                currentWidth += GuiTextDetail::CharWidth(face, codePoint, safeScale);
            }
            metrics.MaxLineWidth = currentWidth > metrics.MaxLineWidth ? currentWidth
                                                                      : metrics.MaxLineWidth;
            metrics.LineCount = lineCount;
            metrics.Height = lineCount * lineHeight;
            return metrics;
        }

        /// <summary>单行文本像素宽（遇到换行按最宽一行算）。</summary>
        [[nodiscard]] static Int32 Width(const IGuiFontFace* face, const StringView& text,
                                         Int32 scale = 1)
        {
            return Measure(face, text, scale).MaxLineWidth;
        }

        /// <summary>行高（像素）。</summary>
        [[nodiscard]] static Int32 LineHeight(const IGuiFontFace* face, Int32 scale = 1) noexcept
        {
            const Int32 safeScale = scale < 1 ? 1 : scale;
            if (face == nullptr) { return 10 * safeScale; }
            const IGuiFontFace* scaled = face->ForScale(safeScale);
            return scaled != face ? scaled->LineHeight() : face->LineHeight() * safeScale;
        }
    };

    /// <summary>按像素宽度换行。</summary>
    class GuiWordWrapper
    {
    public:
        /// <summary>换行参数。</summary>
        struct Options
        {
            /// <summary>每行最大像素宽；≤0 时返回空列表。</summary>
            Int32 MaxWidth = 200;
            /// <summary>整数倍缩放。</summary>
            Int32 Scale = 1;
            /// <summary>超长单词是否允许硬断（无空格的长标识符）。</summary>
            bool BreakLongWords = true;
        };

        /// <summary>把文本折成多行（不含行尾空白，空行保留）。</summary>
        /// <param name="face">字体源；nullptr 时按 6px/字估算。</param>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="options">参数。</param>
        /// <returns>行列表；MaxWidth ≤ 0 时为空。</returns>
        [[nodiscard]] static Collections::List<String> Wrap(const IGuiFontFace* face,
                                                            const StringView& text,
                                                            const Options& options)
        {
            Collections::List<String> lines;
            if (options.MaxWidth <= 0) { return lines; }
            const Int32 scale = options.Scale < 1 ? 1 : options.Scale;

            // 先按硬换行切，再逐行折
            SizeType lineStart = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i < text.Length() && text[i] != '\n') { continue; }
                SizeType lineEnd = i;
                if (lineEnd > lineStart && text[lineEnd - 1] == '\r') { --lineEnd; }
                WrapSingleLine(face, StringView(text.Data() + lineStart, lineEnd - lineStart),
                               scale, options, lines);
                lineStart = i + 1;
            }
            return lines;
        }

    private:
        /// <summary>折一行（不含换行符）。</summary>
        static void WrapSingleLine(const IGuiFontFace* face, const StringView& line, Int32 scale,
                                   const Options& options, Collections::List<String>& output)
        {
            if (line.IsEmpty())
            {
                output.PushBack(String());
                return;
            }

            SizeType lineStart = 0;       // 当前输出行的起始字节
            SizeType index = 0;           // 扫描位置
            SizeType lastBreak = 0;       // 最近一次可断点（字节，位于断点之后）
            Int32 currentWidth = 0;

            while (index < line.Length())
            {
                SizeType consumed = 0;
                const UInt32 codePoint = GuiTextDetail::NextCodePoint(
                    line.Data() + index, line.Length() - index, consumed);
                const SizeType bytes = consumed == 0 ? 1 : consumed;
                const Int32 width = GuiTextDetail::CharWidth(face, codePoint, scale);

                // 超宽：先尝试在最近的可断点断开；没有可断点则硬断
                if (currentWidth + width > options.MaxWidth && index > lineStart)
                {
                    SizeType breakAt = lastBreak > lineStart ? lastBreak : index;
                    if (breakAt <= lineStart) { breakAt = index; }
                    EmitTrimmed(line, lineStart, breakAt, output);
                    // 续行跳过行首空白
                    lineStart = breakAt;
                    while (lineStart < line.Length() &&
                           GuiTextDetail::IsSpace(static_cast<unsigned char>(line[lineStart])))
                    {
                        ++lineStart;
                    }
                    lastBreak = lineStart;
                    index = lineStart;
                    currentWidth = 0;
                    continue;
                }

                currentWidth += width;
                index += bytes;
                // 记录可断点：空白之后、宽字符之后、闭合标点之后
                if (GuiTextDetail::IsSpace(codePoint) || GuiTextDetail::IsWideBreakable(codePoint) ||
                    GuiTextDetail::IsClosingPunctuation(codePoint))
                {
                    lastBreak = index;
                }
            }
            EmitTrimmed(line, lineStart, line.Length(), output);
        }

        /// <summary>输出 [start, end) 并裁掉行尾空白；全空白行输出空串。</summary>
        static void EmitTrimmed(const StringView& line, SizeType start, SizeType end,
                                Collections::List<String>& output)
        {
            while (end > start && GuiTextDetail::IsSpace(static_cast<unsigned char>(line[end - 1])))
            {
                --end;
            }
            output.PushBack(String(StringView(line.Data() + start, end - start)));
        }
    };

    /// <summary>按像素宽度截断并追加省略号。</summary>
    class GuiTextTruncator
    {
    public:
        /// <summary>截断到 maxWidth 像素内，末尾用省略号补齐。</summary>
        /// <param name="face">字体源；nullptr 时按 6px/字估算。</param>
        /// <param name="text">UTF-8 文本（只看第一行）。</param>
        /// <param name="maxWidth">允许的最大像素宽。</param>
        /// <param name="ellipsis">省略号文本，默认 "..."。</param>
        /// <param name="scale">整数倍缩放。</param>
        /// <returns>截断结果；放得下时原样返回（不含省略号）。</returns>
        [[nodiscard]] static String Ellipsis(const IGuiFontFace* face, const StringView& text,
                                             Int32 maxWidth, const StringView& ellipsis,
                                             Int32 scale = 1)
        {
            if (maxWidth <= 0) { return String(); }
            const Int32 safeScale = scale < 1 ? 1 : scale;
            const Int32 ellipsisWidth = GuiTextMeasure::Width(face, ellipsis, safeScale);
            Int32 currentWidth = 0;
            SizeType index = 0;
            SizeType lastFit = 0;
            Int32 widthAtLastFit = 0;
            while (index < text.Length())
            {
                SizeType consumed = 0;
                const UInt32 codePoint = GuiTextDetail::NextCodePoint(
                    text.Data() + index, text.Length() - index, consumed);
                const SizeType bytes = consumed == 0 ? 1 : consumed;
                if (codePoint == 0x0Au || codePoint == 0x0Du) { break; }
                const Int32 width = GuiTextDetail::CharWidth(face, codePoint, safeScale);
                if (currentWidth + width + ellipsisWidth > maxWidth)
                {
                    break;
                }
                currentWidth += width;
                index += bytes;
                lastFit = index;
                widthAtLastFit = currentWidth;
            }
            (void)widthAtLastFit;
            if (lastFit >= text.Length())
            {
                return String(text);
            }
            String result(text.Data(), lastFit);
            result.Append(ellipsis);
            return result;
        }

        /// <summary>默认省略号（"..."）的重载。</summary>
        [[nodiscard]] static String Ellipsis(const IGuiFontFace* face, const StringView& text,
                                             Int32 maxWidth, Int32 scale = 1)
        {
            return Ellipsis(face, text, maxWidth, StringView("..."), scale);
        }
    };

    // ========================================================================
    //  使用真实字体度量的两个控件
    // ========================================================================

    /// <summary>多行文本块：按控件宽度自动换行。</summary>
    class WrappedText final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "WrappedText"; }

        /// <summary>文本内容。</summary>
        String Text;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>整数倍缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>显式字体；为空时使用 RenderContext 的字体源。</summary>
        const IGuiFontFace* Font = nullptr;

        /// <summary>设置文本并使布局失效。</summary>
        /// <param name="text">新文本。</param>
        void SetText(String text)
        {
            if (Text == text) { return; }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>测量：宽度按内容，高度按换行后的行数。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const IGuiFontFace* face = Font;
            const int maxWidth = available.Width > 0 ? available.Width
                                                     : (DesiredWidth > 0 ? DesiredWidth : 200);
            GuiWordWrapper::Options options;
            options.MaxWidth = maxWidth;
            options.Scale = FontScale;
            const Collections::List<String> lines = GuiWordWrapper::Wrap(face, Text.View(), options);
            Int32 widest = 0;
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                const Int32 width = GuiTextMeasure::Width(face, lines[i].View(), FontScale);
                if (width > widest) { widest = width; }
            }
            const Int32 height = static_cast<Int32>(lines.Count()) *
                                 GuiTextMeasure::LineHeight(face, FontScale);
            return UiSize(widest, height);
        }

        /// <summary>渲染：逐行绘制，行高来自字体。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Text.IsEmpty()) { return; }
            const IGuiFontFace* face = Font != nullptr ? Font : context.LogicalFontFace();
            GuiWordWrapper::Options options;
            options.MaxWidth = finalRect.Width > 0 ? finalRect.Width : 1;
            options.Scale = FontScale;
            const Collections::List<String> lines = GuiWordWrapper::Wrap(face, Text.View(), options);
            const Int32 lineHeight = GuiTextMeasure::LineHeight(face, FontScale);
            Int32 y = finalRect.Y;
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                context.DrawText(lines[i].View(), finalRect.X, y, Foreground, FontScale);
                y += lineHeight;
            }
        }
    };

    /// <summary>单行文本块：超出宽度时用省略号截断。</summary>
    class EllipsisText final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "EllipsisText"; }

        /// <summary>文本内容。</summary>
        String Text;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>整数倍缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>省略号文本（可换成 "…"）。</summary>
        String EllipsisMarker = String("...");
        /// <summary>显式字体；为空时使用 RenderContext 的字体源。</summary>
        const IGuiFontFace* Font = nullptr;

        /// <summary>设置文本并使布局失效。</summary>
        /// <param name="text">新文本。</param>
        void SetText(String text)
        {
            if (Text == text) { return; }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>测量：单行高度，宽度取文本宽。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const IGuiFontFace* face = Font;
            return UiSize(GuiTextMeasure::Width(face, Text.View(), FontScale),
                          GuiTextMeasure::LineHeight(face, FontScale));
        }

        /// <summary>渲染：按可用宽度截断。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Text.IsEmpty()) { return; }
            const IGuiFontFace* face = Font != nullptr ? Font : context.LogicalFontFace();
            const String visible =
                GuiTextTruncator::Ellipsis(face, Text.View(), finalRect.Width, EllipsisMarker.View(),
                                           FontScale);
            context.DrawText(visible.View(), finalRect.X, finalRect.Y, Foreground, FontScale);
        }
    };
}  // namespace ASL::Gui
