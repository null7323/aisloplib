#pragma once
#ifndef ASL_GUI_TEXT_MORE_H
#define ASL_GUI_TEXT_MORE_H

// ============================================================================
//  ASL/Gui/GuiTextMore.h
//  富文本、省略标签与跑马灯
//
//  背景
//  --------------------------------------------------------------------------
//  Gui.h 的 TextBlock 只支持单色单缩放的短文本。本头补齐三种排印能力：
//    * RichTextBlock —— 多个样式片段（颜色 / 缩放 / 下划线 / 高亮背景）
//                       顺序排布，支持按字符换行与换行符；
//    * EllipsisLabel —— 单行省略标签，按可用宽度保留前缀并补省略号；
//    * MarqueeText   —— 超宽文本的水平跑马灯，调用方按固定 dt 推进。
//  三者都使用内嵌字体的逐字符宽度，不依赖系统文本引擎。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 字体会按整数倍缩放；行高取当前行所有片段的最大值，片段按底边对齐；
//  * 换行时不会把空格放到新行行首；负增量不推进跑马灯；
//  * RichTextBlock 在测量阶段不绘制，渲染与测量共用同一套排布逻辑；
//  * 文本超出自身矩形时由 RenderContext 裁剪，不改变布局尺寸。
// ============================================================================

#include "Gui.h"

#include <functional>
#include <vector>

namespace ASL::Gui
{
    /// <summary>富文本片段。</summary>
    struct TextRun final
    {
        /// <summary>文本内容（可包含换行符）。</summary>
        String Text;
        /// <summary>前景色（Empty = 继承 RichTextBlock 的前景色）。</summary>
        Drawing::Color Foreground = Drawing::Color::Empty;
        /// <summary>字体缩放。</summary>
        Int32 Scale = 1;
        /// <summary>是否绘制下划线。</summary>
        bool Underline = false;
        /// <summary>高亮背景色（Transparent = 不绘制）。</summary>
        Drawing::Color Highlight = Drawing::Color::Transparent;
        /// <summary>片段结束后的额外水平间距。</summary>
        Int32 SpacingAfter = 0;
        /// <summary>超链接目标（空 = 普通文本）；非空时默认用链接色并加下划线。</summary>
        String Link;
    };

    /// <summary>多片段富文本块。</summary>
    class RichTextBlock final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "RichTextBlock"; }

        /// <summary>片段列表。</summary>
        std::vector<TextRun> Runs;
        /// <summary>默认前景色（片段颜色为 Empty 时使用）。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>链接颜色（片段未显式指定颜色时使用）。</summary>
        Drawing::Color LinkColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>链接点击回调（参数为 TextRun::Link）。</summary>
        std::function<void(const String&)> LinkClicked;
        /// <summary>是否按内容宽度自动换行。</summary>
        bool Wrap = true;
        /// <summary>行间距。</summary>
        Int32 LineSpacing = 2;

        /// <summary>主题前景色（只改默认色，保留片段显式颜色）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>追加片段。</summary>
        /// <param name="text">文本。</param>
        /// <param name="color">前景色。</param>
        /// <param name="scale">缩放。</param>
        /// <param name="underline">是否下划线。</param>
        /// <param name="highlight">高亮背景色（默认透明）。</param>
        void AddRun(const String& text, const Drawing::Color& color,
                    Int32 scale = 1, bool underline = false,
                    const Drawing::Color& highlight = Drawing::Color::Transparent)
        {
            TextRun run;
            run.Text = text;
            run.Foreground = color;
            run.Scale = scale < 1 ? 1 : scale;
            run.Underline = underline;
            run.Highlight = highlight;
            Runs.push_back(std::move(run));
            InvalidateMeasure();
        }

        /// <summary>追加链接片段（链接色 + 下划线，点击回调 LinkClicked）。</summary>
        /// <param name="text">显示文本。</param>
        /// <param name="link">链接目标。</param>
        void AddLinkRun(const String& text, const String& link)
        {
            TextRun run;
            run.Text = text;
            run.Link = link;
            run.Underline = true;
            Runs.push_back(std::move(run));
            InvalidateMeasure();
        }

        /// <summary>清空片段。</summary>
        void Clear()
        {
            Runs.clear();
            InvalidateMeasure();
        }

        /// <summary>测量：按可用宽度排布并返回内容尺寸（含内边距）。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 contentWidth = available.Width;
            if (contentWidth <= 0 || contentWidth >= 2147483647)
            {
                contentWidth = 0;
            }
            else
            {
                contentWidth -= Padding.Horizontal();
                if (contentWidth < 0) { contentWidth = 0; }
            }
            const LayoutResult content = Layout(contentWidth, nullptr, 0, 0);
            return UiSize(content.Width + Padding.Horizontal(),
                          content.Height + Padding.Vertical());
        }

        /// <summary>渲染全部片段。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            Int32 contentWidth = finalRect.Width - Padding.Horizontal();
            if (contentWidth < 0) { contentWidth = 0; }
            Layout(contentWidth, &context, finalRect.X + Padding.Left,
                   finalRect.Y + Padding.Top);
        }

        /// <summary>命中测试：返回坐标所在的链接目标（空 = 不在链接上）。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>链接目标。</returns>
        [[nodiscard]] String LinkAt(const UiPoint& point) const
        {
            LinkProbe probe;
            probe.Point = point;
            Int32 contentWidth = finalRect.Width - Padding.Horizontal();
            if (contentWidth < 0) { contentWidth = 0; }
            if (!Wrap) { contentWidth = 0; }
            (void)Layout(contentWidth, nullptr, finalRect.X + Padding.Left,
                         finalRect.Y + Padding.Top, &ProbeLink, &probe);
            return probe.Result;
        }

        /// <summary>点击链接时回调 LinkClicked；普通文本不消费事件。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left) { return false; }
            const String link = LinkAt(args.Position);
            if (link.IsEmpty()) { return false; }
            if (LinkClicked) { LinkClicked(link); }
            return true;
        }

    private:
        /// <summary>链接命中探针。</summary>
        struct LinkProbe final
        {
            /// <summary>字段 <c>Point</c>：保存所属类型的状态。</summary>
            UiPoint Point;
            /// <summary>字段 <c>Result</c>：保存所属类型的状态。</summary>
            String Result;
        };

        /// <summary>逐字形访问器。</summary>
        using GlyphVisitor = void (*)(void* user, const TextRun& run,
                                      const UiRect& cell);

        /// <summary>命中探针：记录包含点击位置的链接。</summary>
        static void ProbeLink(void* user, const TextRun& run, const UiRect& cell)
        {
            LinkProbe* probe = static_cast<LinkProbe*>(user);
            if (!run.Link.IsEmpty() && probe->Result.IsEmpty() &&
                cell.Contains(probe->Point))
            {
                probe->Result = run.Link;
            }
        }

        /// <summary>排布结果。</summary>
        struct LayoutResult final
        {
            /// <summary>最宽行宽。</summary>
            Int32 Width = 0;
            /// <summary>总高度。</summary>
            Int32 Height = 0;
        };

        /// <summary>排布片段；context 为空时只测量。</summary>
        /// <param name="maxWidth">最大行宽（0 = 不换行）。</param>
        /// <param name="context">渲染上下文或空。</param>
        /// <param name="originX">内容起点 X。</param>
        /// <param name="originY">内容起点 Y。</param>
        /// <param name="visitor">逐字形访问器（可为空）。</param>
        /// <param name="visitorUser">访问器上下文。</param>
        /// <returns>内容尺寸。</returns>
        LayoutResult Layout(Int32 maxWidth, RenderContext* context,
                            Int32 originX, Int32 originY,
                            GlyphVisitor visitor = nullptr,
                            void* visitorUser = nullptr) const
        {
            LayoutResult result;
            if (Runs.empty())
            {
                return result;
            }
            Int32 lineHeight = 0;
            for (const TextRun& run : Runs)
            {
                const Int32 height = GuiFontMetrics::MeasureHeight(run.Scale);
                if (height > lineHeight) { lineHeight = height; }
            }
            if (lineHeight <= 0) { lineHeight = 1; }
            const Int32 contentRight =
                (Wrap && maxWidth > 0) ? originX + maxWidth : 0;
            Int32 cursorX = originX;
            Int32 lineTop = originY;
            bool lineHasGlyph = false;
            for (const TextRun& run : Runs)
            {
                const StringView view = run.Text.View();
                const char* characters = view.Data();
                const Int32 runHeight = GuiFontMetrics::MeasureHeight(run.Scale);
                const Drawing::Color runColor =
                    run.Foreground.IsEmpty()
                        ? (run.Link.IsEmpty() ? Foreground : LinkColor)
                        : run.Foreground;
                for (SizeType index = 0; index < view.Length(); ++index)
                {
                    const char character = characters[index];
                    if (character == '\n')
                    {
                        FinishLine(result, cursorX, originX, lineHasGlyph);
                        cursorX = originX;
                        lineTop += lineHeight + LineSpacing;
                        lineHasGlyph = false;
                        continue;
                    }
                    const StringView glyph(&characters[index], 1);
                    const Int32 glyphWidth = GuiFontMetrics::MeasureWidth(glyph,
                                                                  run.Scale);
                    if (contentRight > 0 && lineHasGlyph &&
                        cursorX + glyphWidth > contentRight)
                    {
                        FinishLine(result, cursorX, originX, lineHasGlyph);
                        cursorX = originX;
                        lineTop += lineHeight + LineSpacing;
                        lineHasGlyph = false;
                        if (character == ' ')
                        {
                            continue;
                        }
                    }
                    const Int32 glyphY = lineTop + (lineHeight - runHeight);
                    if (context != nullptr)
                    {
                        if (!run.Highlight.IsTransparent())
                        {
                            context->FillRectangle(
                                UiRect(cursorX, glyphY, glyphWidth, runHeight),
                                run.Highlight);
                        }
                        context->DrawText(glyph, cursorX, glyphY,
                                          runColor, run.Scale);
                        if (run.Underline || !run.Link.IsEmpty())
                        {
                            context->FillRectangle(
                                UiRect(cursorX, glyphY + runHeight + 1,
                                       glyphWidth, 1),
                                runColor);
                        }
                    }
                    if (visitor != nullptr)
                    {
                        visitor(visitorUser, run,
                                UiRect(cursorX, glyphY, glyphWidth, runHeight));
                    }
                    cursorX += glyphWidth;
                    lineHasGlyph = true;
                }
                if (run.SpacingAfter > 0)
                {
                    cursorX += run.SpacingAfter;
                }
            }
            if (lineHasGlyph)
            {
                FinishLine(result, cursorX, originX, true);
            }
            result.Height = lineTop - originY + (lineHasGlyph ? lineHeight
                                                              : 0);
            if (result.Height < 0) { result.Height = 0; }
            return result;
        }

        /// <summary>结算当前行宽。</summary>
        static void FinishLine(LayoutResult& result, Int32 cursorX,
                               Int32 originX, bool hasGlyph) noexcept
        {
            if (!hasGlyph)
            {
                return;
            }
            const Int32 width = cursorX - originX;
            if (width > result.Width) { result.Width = width; }
        }
    };

    /// <summary>单行省略标签。</summary>
    class EllipsisLabel final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "EllipsisLabel"; }

        /// <summary>完整文本。</summary>
        String Text;
        /// <summary>省略号文本。</summary>
        String Ellipsis = String("...");
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>字体缩放。</summary>
        Int32 Scale = 1;

        /// <summary>主题前景色。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>按可用宽度组合显示文本（不含内边距扣除）。</summary>
        /// <param name="availableWidth">可用宽度。</param>
        /// <returns>显示文本；完全放不下时返回空串。</returns>
        [[nodiscard]] String Compose(Int32 availableWidth) const
        {
            const StringView text = Text.View();
            if (availableWidth <= 0 || text.IsEmpty())
            {
                return String();
            }
            if (GuiFontMetrics::MeasureWidth(text, Scale) <= availableWidth)
            {
                return Text;
            }
            const Int32 ellipsisWidth =
                GuiFontMetrics::MeasureWidth(Ellipsis.View(), Scale);
            if (ellipsisWidth > availableWidth)
            {
                return String();
            }
            SizeType keep = 0;
            Int32 used = 0;
            const char* characters = text.Data();
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const Int32 glyphWidth = GuiFontMetrics::MeasureWidth(
                    StringView(&characters[index], 1), Scale);
                if (used + glyphWidth + ellipsisWidth > availableWidth)
                {
                    break;
                }
                used += glyphWidth;
                ++keep;
            }
            String result;
            for (SizeType index = 0; index < keep; ++index)
            {
                result.PushBack(characters[index]);
            }
            const StringView suffix = Ellipsis.View();
            for (SizeType index = 0; index < suffix.Length(); ++index)
            {
                result.PushBack(suffix.Data()[index]);
            }
            return result;
        }

        /// <summary>测量：宽度取文本宽度但不超过可用宽度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = GuiFontMetrics::MeasureWidth(Text.View(), Scale);
            if (available.Width > 0)
            {
                const Int32 limit = available.Width - Padding.Horizontal();
                if (width > limit) { width = limit > 0 ? limit : 0; }
            }
            return UiSize(width + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(Scale) + Padding.Vertical());
        }

        /// <summary>渲染组合后的单行文本。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            Int32 contentWidth = finalRect.Width - Padding.Horizontal();
            if (contentWidth < 0) { contentWidth = 0; }
            const String composed = Compose(contentWidth);
            if (composed.IsEmpty())
            {
                return;
            }
            context.DrawText(composed.View(), finalRect.X + Padding.Left,
                             finalRect.Y + Padding.Top, Foreground, Scale);
        }
    };

    /// <summary>水平跑马灯文本。</summary>
    class MarqueeText final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "MarqueeText"; }

        /// <summary>文本。</summary>
        String Text;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>字体缩放。</summary>
        Int32 Scale = 1;
        /// <summary>滚动速度（像素/秒）。</summary>
        double Speed = 40.0;
        /// <summary>两段文本之间的间隔。</summary>
        Int32 Gap = 24;
        /// <summary>是否暂停。</summary>
        bool Paused = false;

        /// <summary>构造：默认 160×16。</summary>
        MarqueeText()
        {
            DesiredWidth = 160;
            DesiredHeight = 16;
        }

        /// <summary>主题前景色。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>当前滚动偏移。</summary>
        [[nodiscard]] double Offset() const noexcept { return offset; }

        /// <summary>回到起点。</summary>
        void Reset() noexcept { offset = 0.0; }

        /// <summary>按秒推进偏移并在一个周期内回绕。</summary>
        /// <param name="deltaSeconds">增量（秒，负值忽略）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (Paused || deltaSeconds <= 0.0 || Speed <= 0.0)
            {
                return;
            }
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), Scale);
            const double period = static_cast<double>(textWidth + Gap);
            if (period <= 0.0)
            {
                return;
            }
            offset += Speed * deltaSeconds;
            while (offset >= period)
            {
                offset -= period;
            }
        }

        /// <summary>测量：默认 160×16，并受文本高度约束。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = 160;
            if (available.Width > 0 && available.Width < width)
            {
                width = available.Width;
            }
            return UiSize(width + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(Scale) + Padding.Vertical());
        }

        /// <summary>渲染跑马灯；文本放得下时静态显示。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Text.IsEmpty())
            {
                return;
            }
            const Int32 contentX = finalRect.X + Padding.Left;
            const Int32 contentY = finalRect.Y + Padding.Top;
            const Int32 contentWidth = finalRect.Width - Padding.Horizontal();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), Scale);
            if (textWidth <= contentWidth)
            {
                context.DrawText(Text.View(), contentX, contentY, Foreground,
                                 Scale);
                return;
            }
            const double period = static_cast<double>(textWidth + Gap);
            Int32 firstX = contentX - static_cast<Int32>(offset);
            context.DrawText(Text.View(), firstX, contentY, Foreground, Scale);
            const Int32 secondX = firstX + static_cast<Int32>(period);
            if (secondX < contentX + contentWidth)
            {
                context.DrawText(Text.View(), secondX, contentY, Foreground,
                                 Scale);
            }
        }

    private:
        /// <summary>滚动偏移（像素）。</summary>
        double offset = 0.0;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_TEXT_MORE_H
