#pragma once

// ============================================================================
//  ASL/Graphics/Ui/UiControls.h
//  WPF 风格的控件集：面板 + 常用交互控件
//
//    UiRoot         —— 根元素（持有主题与目标尺寸，驱动整棵树的两趟布局）
//    StackPanel     —— 横/纵堆叠
//    Grid           —— 行列表格（像素 / 自动 / 星号 三种尺寸）
//    Border         —— 单子元素包裹 + 内边距 + 边框 + 圆角
//    TextBlock      —— 文本（可选换行）
//    Button         —— 按钮（悬停/按下/禁用三态 + Click 事件）
//    CheckBox       —— 复选框
//    TextBox        —— 单行文本编辑（光标、退格、Home/End、左右移动）
//    Slider         —— 数值滑块（拖动）
//    ProgressBar    —— 进度条
//    ScrollViewer   —— 裁剪 + 滚轮滚动
//
//  控件状态（悬停/按下/焦点）由宿主 UiWindow 驱动；控件自身只负责把状态
//  画出来并触发事件。这样同一套控件也能在无窗口的离屏渲染里用（测试就
//  是这样验证的）。
// ============================================================================

#include "UiElement.h"
// Image 控件需要 ITexture（纹理是"借用"指针，不需要完整设备实现，
// 但类型定义在 GraphicsDevice.h 里）。
#include "../GraphicsDevice.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace ASL::Graphics::Ui
{
    // ========================================================================
    //  根元素
    // ========================================================================

    /// <summary>根元素：持有主题，驱动整棵树的布局。</summary>
    class UiRoot final : public UiElement
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="theme">主题（拷贝一份，生命周期与根一致）。</param>
        explicit UiRoot(const UiTheme& theme = UiTheme())
            : theme(theme)
        {
            SetThemeOverride(&this->theme);
        }

        /// <summary>主题。</summary>
        /// <returns>主题。</returns>
        [[nodiscard]] const UiTheme& Theme() const override { return theme; }

        /// <summary>可修改主题（例如切换浅色/深色）。</summary>
        /// <returns>主题引用。</returns>
        UiTheme& MutableTheme() noexcept { return theme; }

        /// <summary>用给定尺寸重新布局整棵树。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        void Layout(Float32 width, Float32 height)
        {
            Measure(SizeF(width, height));
            Arrange(RectF(0.0f, 0.0f, width, height));
        }

        /// <summary>绘制整棵树。</summary>
        /// <param name="context">上下文。</param>
        void RenderAll(UiDrawContext& context)
        {
            Render(context);
            context.Finish();
        }

    protected:
        /// <summary>根元素的尺寸跟随可用空间。</summary>
        SizeF MeasureOverride(const SizeF& available) override
        {
            for (auto& child : children) { child->Measure(available); }
            return available;
        }

        /// <summary>把每个子元素铺满根。</summary>
        void ArrangeOverride(const RectF& finalRect) override
        {
            for (auto& child : children) { child->Arrange(finalRect); }
        }

        /// <summary>根默认不画背景（宿主负责清屏）。</summary>
        void OnRender(UiDrawContext&) override {}

    private:
        UiTheme theme;
    };

    // ========================================================================
    //  面板
    // ========================================================================

    /// <summary>堆叠面板。</summary>
    class StackPanel final : public UiElement
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="orientation">方向。</param>
        explicit StackPanel(Orientation orientation = Orientation::Vertical)
            : orientation(orientation)
        {}

        /// <summary>设置间距。</summary>
        /// <param name="value">像素。</param>
        void SetSpacing(Float32 value)
        {
            spacing = value;
            InvalidateMeasure();
        }

        /// <summary>设置内边距。</summary>
        /// <param name="value">厚度。</param>
        void SetPadding(const Thickness& value)
        {
            padding = value;
            InvalidateMeasure();
        }

        /// <summary>方向。</summary>
        /// <returns>方向。</returns>
        [[nodiscard]] Orientation Direction() const noexcept { return orientation; }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            const Float32 innerWidth = std::max(0.0f, available.Width - padding.Horizontal());
            const Float32 innerHeight = std::max(0.0f, available.Height - padding.Vertical());
            Float32 main = 0.0f;
            Float32 cross = 0.0f;
            bool first = true;

            for (auto& child : children)
            {
                const SizeF slot = orientation == Orientation::Vertical
                                       ? SizeF(innerWidth, innerHeight)
                                       : SizeF(innerWidth, innerHeight);
                child->Measure(slot);
                const SizeF desired = child->DesiredSize();
                if (orientation == Orientation::Vertical)
                {
                    main += desired.Height + (first ? 0.0f : spacing);
                    cross = std::max(cross, desired.Width);
                }
                else
                {
                    main += desired.Width + (first ? 0.0f : spacing);
                    cross = std::max(cross, desired.Height);
                }
                first = false;
            }

            return orientation == Orientation::Vertical
                       ? SizeF(cross + padding.Horizontal(), main + padding.Vertical())
                       : SizeF(main + padding.Horizontal(), cross + padding.Vertical());
        }

        void ArrangeOverride(const RectF& finalRect) override
        {
            const Float32 innerWidth = std::max(0.0f, finalRect.Width - padding.Horizontal());
            const Float32 innerHeight = std::max(0.0f, finalRect.Height - padding.Vertical());
            Float32 cursor = orientation == Orientation::Vertical
                                 ? finalRect.Y + padding.Top
                                 : finalRect.X + padding.Left;
            bool first = true;

            for (auto& child : children)
            {
                if (!first) { cursor += spacing; }
                first = false;
                if (orientation == Orientation::Vertical)
                {
                    const Float32 height = child->DesiredSize().Height;
                    child->Arrange(RectF(finalRect.X + padding.Left, cursor, innerWidth, height));
                    cursor += height;
                }
                else
                {
                    const Float32 width = child->DesiredSize().Width;
                    child->Arrange(RectF(cursor, finalRect.Y + padding.Top, width, innerHeight));
                    cursor += width;
                }
            }
        }

    private:
        Orientation orientation = Orientation::Vertical;
        Float32 spacing = 0.0f;
        Thickness padding;
    };

    /// <summary>网格尺寸类型。</summary>
    enum class GridUnit : UInt8
    {
        /// <summary>固定像素。</summary>
        Pixel = 0,
        /// <summary>自动（取内容）。</summary>
        Auto,
        /// <summary>按权重分配剩余空间。</summary>
        Star,
    };

    /// <summary>网格的行/列定义。</summary>
    struct GridLength
    {
        /// <summary>字段 <c>Unit</c>：保存所属类型的状态。</summary>
        GridUnit Unit = GridUnit::Star;
        /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
        Float32 Value = 1.0f;

        /// <summary>像素长度。</summary>
        /// <param name="value">像素。</param>
        /// <returns>定义。</returns>
        static GridLength Pixels(Float32 value) { return GridLength{GridUnit::Pixel, value}; }
        /// <summary>自动长度。</summary>
        /// <returns>定义。</returns>
        static GridLength Auto() { return GridLength{GridUnit::Auto, 0.0f}; }
        /// <summary>星号长度。</summary>
        /// <param name="weight">权重。</param>
        /// <returns>定义。</returns>
        static GridLength Star(Float32 weight = 1.0f) { return GridLength{GridUnit::Star, weight}; }
    };

    /// <summary>网格面板。</summary>
    class Grid final : public UiElement
    {
    public:
        /// <summary>设置列定义。</summary>
        /// <param name="lengths">列。</param>
        void SetColumns(std::vector<GridLength> lengths)
        {
            columns = std::move(lengths);
            InvalidateMeasure();
        }

        /// <summary>设置行定义。</summary>
        /// <param name="lengths">行。</param>
        void SetRows(std::vector<GridLength> lengths)
        {
            rows = std::move(lengths);
            InvalidateMeasure();
        }

        /// <summary>按行列添加子元素。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="row">行号。</param>
        /// <param name="column">列号。</param>
        /// <returns>子元素裸指针。</returns>
        UiElement* AddChildAt(std::unique_ptr<UiElement> child, int row, int column)
        {
            UiElement* raw = AddChild(std::move(child));
            placements.push_back(Placement{raw, row, column});
            return raw;
        }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            const SizeType columnCount = columns.empty() ? 1 : columns.size();
            const SizeType rowCount = rows.empty() ? 1 : rows.size();
            columnWidths.assign(columnCount, 0.0f);
            rowHeights.assign(rowCount, 0.0f);

            // 1) 像素与自动列先测；自动列取该列所有子元素的最大期望宽度。
            for (const auto& placement : placements)
            {
                if (placement.element == nullptr) { continue; }
                placement.element->Measure(SizeF(available.Width, available.Height));
                const SizeF desired = placement.element->DesiredSize();
                if (placement.column >= 0 && static_cast<SizeType>(placement.column) < columnCount &&
                    columns[static_cast<SizeType>(placement.column)].Unit == GridUnit::Auto)
                {
                    columnWidths[static_cast<SizeType>(placement.column)] =
                        std::max(columnWidths[static_cast<SizeType>(placement.column)], desired.Width);
                }
                if (placement.row >= 0 && static_cast<SizeType>(placement.row) < rowCount &&
                    rows[static_cast<SizeType>(placement.row)].Unit == GridUnit::Auto)
                {
                    rowHeights[static_cast<SizeType>(placement.row)] =
                        std::max(rowHeights[static_cast<SizeType>(placement.row)], desired.Height);
                }
            }

            // 2) 像素列直接落值；星号列按权重分剩余空间。
            Float32 usedWidth = 0.0f;
            Float32 starWeightWidth = 0.0f;
            for (SizeType i = 0; i < columnCount; ++i)
            {
                if (columns.empty()) { break; }
                switch (columns[i].Unit)
                {
                case GridUnit::Pixel: columnWidths[i] = columns[i].Value; usedWidth += columns[i].Value; break;
                case GridUnit::Auto:  usedWidth += columnWidths[i]; break;
                case GridUnit::Star:
                default:              starWeightWidth += columns[i].Value; break;
                }
            }
            const Float32 remainingWidth = std::max(0.0f, available.Width - usedWidth);
            for (SizeType i = 0; i < columnCount && !columns.empty(); ++i)
            {
                if (columns[i].Unit == GridUnit::Star)
                {
                    const Float32 share = starWeightWidth > 0.0f
                                              ? remainingWidth * (columns[i].Value / starWeightWidth)
                                              : 0.0f;
                    columnWidths[i] = share;
                }
            }

            Float32 usedHeight = 0.0f;
            Float32 starWeightHeight = 0.0f;
            for (SizeType i = 0; i < rowCount; ++i)
            {
                if (rows.empty()) { break; }
                switch (rows[i].Unit)
                {
                case GridUnit::Pixel: rowHeights[i] = rows[i].Value; usedHeight += rows[i].Value; break;
                case GridUnit::Auto:  usedHeight += rowHeights[i]; break;
                case GridUnit::Star:
                default:              starWeightHeight += rows[i].Value; break;
                }
            }
            const Float32 remainingHeight = std::max(0.0f, available.Height - usedHeight);
            for (SizeType i = 0; i < rowCount && !rows.empty(); ++i)
            {
                if (rows[i].Unit == GridUnit::Star)
                {
                    rowHeights[i] = starWeightHeight > 0.0f
                                        ? remainingHeight * (rows[i].Value / starWeightHeight)
                                        : 0.0f;
                }
            }

            Float32 totalWidth = 0.0f;
            for (Float32 value : columnWidths) { totalWidth += value; }
            Float32 totalHeight = 0.0f;
            for (Float32 value : rowHeights) { totalHeight += value; }
            return SizeF(totalWidth, totalHeight);
        }

        void ArrangeOverride(const RectF& finalRect) override
        {
            // 累积偏移
            std::vector<Float32> offsetsX(columnWidths.size() + 1, 0.0f);
            for (SizeType i = 0; i < columnWidths.size(); ++i)
            {
                offsetsX[i + 1] = offsetsX[i] + columnWidths[i];
            }
            std::vector<Float32> offsetsY(rowHeights.size() + 1, 0.0f);
            for (SizeType i = 0; i < rowHeights.size(); ++i)
            {
                offsetsY[i + 1] = offsetsY[i] + rowHeights[i];
            }

            for (const auto& placement : placements)
            {
                if (placement.element == nullptr) { continue; }
                const SizeType column = placement.column < 0 ? 0u
                                                             : static_cast<SizeType>(placement.column);
                const SizeType row = placement.row < 0 ? 0u : static_cast<SizeType>(placement.row);
                if (column + 1 >= offsetsX.size() || row + 1 >= offsetsY.size()) { continue; }
                placement.element->Arrange(RectF(finalRect.X + offsetsX[column],
                                                 finalRect.Y + offsetsY[row],
                                                 offsetsX[column + 1] - offsetsX[column],
                                                 offsetsY[row + 1] - offsetsY[row]));
            }
        }

    private:
        /// <summary>类型 <c>Placement</c>：职责与用法见下列公开成员。</summary>
        struct Placement
        {
            /// <summary>字段 <c>element</c>：保存所属类型的状态。</summary>
            UiElement* element = nullptr;
            /// <summary>字段 <c>row</c>：保存所属类型的状态。</summary>
            int row = 0;
            /// <summary>字段 <c>column</c>：保存所属类型的状态。</summary>
            int column = 0;
        };

        std::vector<GridLength> columns;
        std::vector<GridLength> rows;
        std::vector<Placement> placements;
        std::vector<Float32> columnWidths;
        std::vector<Float32> rowHeights;
    };

    /// <summary>带边框与圆角的单子元素容器。</summary>
    class Border final : public UiElement
    {
    public:
        /// <summary>设置内边距。</summary>
        /// <param name="value">厚度。</param>
        void SetPadding(const Thickness& value)
        {
            padding = value;
            InvalidateMeasure();
        }

        /// <summary>设置边框宽度。</summary>
        /// <param name="value">像素。</param>
        void SetBorderThickness(Float32 value)
        {
            borderThickness = value;
            InvalidateMeasure();
        }

        /// <summary>设置边框颜色。</summary>
        /// <param name="value">颜色。</param>
        void SetBorderBrush(const Color& value)
        {
            borderBrush = value;
            InvalidateVisual();
        }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            if (children.empty()) { return SizeF(); }
            const Float32 inset = borderThickness * 2.0f;
            children[0]->Measure(SizeF(std::max(0.0f, available.Width - padding.Horizontal() - inset),
                                       std::max(0.0f, available.Height - padding.Vertical() - inset)));
            const SizeF desired = children[0]->DesiredSize();
            return SizeF(desired.Width + padding.Horizontal() + inset,
                         desired.Height + padding.Vertical() + inset);
        }

        void ArrangeOverride(const RectF& finalRect) override
        {
            if (children.empty()) { return; }
            const Float32 inset = borderThickness;
            children[0]->Arrange(RectF(finalRect.X + inset + padding.Left,
                                       finalRect.Y + inset + padding.Top,
                                       std::max(0.0f, finalRect.Width - padding.Horizontal() - inset * 2.0f),
                                       std::max(0.0f, finalRect.Height - padding.Vertical() - inset * 2.0f)));
        }

        void OnRender(UiDrawContext& context) override
        {
            if (bounds.Width <= 0.0f || bounds.Height <= 0.0f) { return; }
            if (background.A > 0.0f)
            {
                context.FillRoundedRect(bounds, background, cornerRadius);
            }
            if (borderThickness > 0.0f && borderBrush.A > 0.0f)
            {
                // 用"外框 + 内框"两块圆角矩形画边框：内框颜色是背景色，
                // 这样在圆角处也不会出现直角的接缝。
                context.FillRoundedRect(bounds, borderBrush, cornerRadius);
                const RectF inner(bounds.X + borderThickness, bounds.Y + borderThickness,
                                  bounds.Width - borderThickness * 2.0f,
                                  bounds.Height - borderThickness * 2.0f);
                context.FillRoundedRect(inner, background.A > 0.0f ? background
                                                                   : context.Theme().PanelBackground,
                                        std::max(0.0f, cornerRadius - borderThickness));
            }
        }

    private:
        Thickness padding;
        Float32 borderThickness = 0.0f;
        Color borderBrush = Colors::Transparent;
    };

    // ========================================================================
    //  文本
    // ========================================================================

    /// <summary>文本块。</summary>
    class TextBlock final : public UiElement
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="text">文本。</param>
        explicit TextBlock(String text = String())
            : text(std::move(text))
        {}

        /// <summary>设置文本。</summary>
        /// <param name="value">新文本。</param>
        void SetText(String value)
        {
            if (text == value) { return; }
            text = std::move(value);
            InvalidateMeasure();
        }

        /// <summary>文本。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] const String& Text() const noexcept { return text; }

        /// <summary>设置前景色。</summary>
        /// <param name="value">颜色。</param>
        void SetForeground(const Color& value)
        {
            foreground = value;
            hasForeground = true;
            InvalidateVisual();
        }

        /// <summary>设置字号倍数。</summary>
        /// <param name="value">倍数。</param>
        void SetFontScale(Int32 value)
        {
            fontScale = value < 1 ? 1 : value;
            InvalidateMeasure();
        }

        /// <summary>是否自动换行。</summary>
        /// <param name="value">true 表示换行。</param>
        void SetWrap(bool value)
        {
            wrap = value;
            InvalidateMeasure();
        }

        /// <summary>设置文本对齐。</summary>
        /// <param name="value">对齐。</param>
        void SetTextAlignment(TextAlignment value)
        {
            alignment = value;
            InvalidateVisual();
        }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            const Int32 scale = EffectiveScale();
            if (!wrap || available.Width <= 0.0f)
            {
                return SizeF(UiFont::MeasureWidth(text, scale), UiFont::MeasureHeight(scale));
            }
            const int lines = CountLines(available.Width, scale);
            return SizeF(std::min(available.Width, UiFont::MeasureWidth(text, scale)),
                         static_cast<Float32>(lines) * UiFont::MeasureHeight(scale) +
                             static_cast<Float32>(lines - 1) * static_cast<Float32>(scale));
        }

        void OnRender(UiDrawContext& context) override
        {
            if (text.IsEmpty()) { return; }
            const Int32 scale = EffectiveScale();
            const Color color = hasForeground ? foreground : context.Theme().Foreground;
            if (!wrap)
            {
                context.DrawTextInRect(text, bounds, scale, color, alignment);
                return;
            }

            // 逐行居中：先按可用宽度切行，再每行各自对齐。
            Float32 y = bounds.Y;
            const Float32 lineHeight = UiFont::MeasureHeight(scale) + static_cast<Float32>(scale);
            SizeType start = 0;
            const SizeType length = text.Length();
            while (start < length)
            {
                const SizeType count = LineLength(start, bounds.Width, scale);
                if (count == 0) { break; }
                const String line = text.SubString(start, count);
                context.DrawTextInRect(line, RectF(bounds.X, y, bounds.Width, lineHeight),
                                       scale, color, alignment);
                y += lineHeight;
                start += count;
            }
        }

    private:
        /// <summary>有效字号：显式设置优先，否则取主题。</summary>
        Int32 EffectiveScale() const
        {
            if (fontScale > 0) { return fontScale; }
            return Theme().FontScale;
        }

        /// <summary>计算一行能放多少字符（按像素宽度）。</summary>
        SizeType LineLength(SizeType start, Float32 width, Int32 scale) const
        {
            const Float32 advance = static_cast<Float32>(UiFont::Advance * scale);
            if (advance <= 0.0f) { return 0; }
            const SizeType capacity = static_cast<SizeType>(width / advance);
            if (capacity == 0) { return 0; }
            const SizeType remaining = text.Length() - start;
            return std::min(capacity, remaining);
        }

        /// <summary>总行数。</summary>
        int CountLines(Float32 width, Int32 scale) const
        {
            if (text.IsEmpty()) { return 1; }
            const Float32 advance = static_cast<Float32>(UiFont::Advance * scale);
            const SizeType capacity = advance > 0.0f ? static_cast<SizeType>(width / advance) : 1;
            if (capacity == 0) { return static_cast<int>(text.Length()); }
            return static_cast<int>((text.Length() + capacity - 1) / capacity);
        }

        String text;
        Color foreground = Colors::White;
        bool hasForeground = false;
        Int32 fontScale = 0;
        bool wrap = false;
        TextAlignment alignment = TextAlignment::Left;
    };

    // ========================================================================
    //  按钮
    // ========================================================================

    /// <summary>按钮。</summary>
    class Button final : public UiElement
    {
    public:
        /// <summary>点击事件。</summary>
        Event<> Click;

        /// <summary>构造。</summary>
        /// <param name="text">按钮文字。</param>
        explicit Button(String text = String())
            : label(std::move(text))
        {
            SetIsHitTestVisible(true);
        }

        /// <summary>设置文字。</summary>
        /// <param name="value">文本。</param>
        void SetText(String value)
        {
            label = std::move(value);
            InvalidateMeasure();
        }

        /// <summary>文字。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] const String& Text() const noexcept { return label; }

        /// <summary>设置启用状态。</summary>
        /// <param name="value">false 表示禁用。</param>
        void SetEnabled(bool value)
        {
            if (enabled == value) { return; }
            enabled = value;
            hovered = false;
            pressed = false;
            InvalidateVisual();
        }

        /// <summary>是否启用。</summary>
        /// <returns>启用返回 true。</returns>
        [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

        /// <summary>是否处于悬停。</summary>
        /// <returns>悬停返回 true。</returns>
        [[nodiscard]] bool IsHovered() const noexcept { return hovered; }

        /// <summary>函数 <c>OnPointerEnter</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerEnter() override
        {
            hovered = true;
            InvalidateVisual();
        }

        /// <summary>函数 <c>OnPointerLeave</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerLeave() override
        {
            hovered = false;
            pressed = false;
            InvalidateVisual();
        }

        /// <summary>函数 <c>OnPointerDown</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const PointerInfo&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        void OnPointerDown(const PointerInfo&) override
        {
            if (!enabled) { return; }
            pressed = true;
            InvalidateVisual();
        }

        /// <summary>函数 <c>OnPointerUp</c>：按参数完成对应操作。</summary>
        /// <param name="info">输入参数 <c>info</c>。</param>
        /// <returns>操作结果。</returns>
        void OnPointerUp(const PointerInfo& info) override
        {
            if (!enabled) { return; }
            const bool wasPressed = pressed;
            pressed = false;
            InvalidateVisual();
            // 只有"按下后仍在按钮内抬起"才算点击（与 WPF 的 ClickMode.Release 一致）。
            if (wasPressed && HitTest(info.X, info.Y))
            {
                Click.Raise();
            }
        }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            (void)available;   // 按钮尺寸只由文字与主题决定，不吸收父给的可用空间
            const UiTheme& theme = Theme();
            const Int32 scale = theme.FontScale;
            const Float32 textWidth = UiFont::MeasureWidth(label, scale);
            const Float32 textHeight = UiFont::MeasureHeight(scale);
            return SizeF(textWidth + theme.ControlPadding.Horizontal() + 8.0f,
                         std::max(theme.ControlHeight, textHeight + theme.ControlPadding.Vertical()));
        }

        void OnRender(UiDrawContext& context) override
        {
            const UiTheme& theme = context.Theme();
            // 显式设置的 Background 优先（与 WPF 的 Control.Background 语义一致）；
            // 未设置时退回主题的三态颜色。悬停/按下的明度微调只在自定义背景上做，
            // 否则主题色本身已经区分了三种状态。
            const bool custom = background.A > 0.0f;
            Color fill;
            if (!enabled)
            {
                fill = custom ? Shade(background, 0.55f) : theme.ControlDisabled;
            }
            else if (pressed)
            {
                fill = custom ? Shade(background, 0.85f) : theme.ControlPressed;
            }
            else if (hovered)
            {
                fill = custom ? Shade(background, 1.15f) : theme.ControlHover;
            }
            else
            {
                fill = custom ? background : theme.ControlBackground;
            }

            context.FillRoundedRect(bounds, fill, cornerRadius > 0.0f ? cornerRadius
                                                                      : theme.CornerRadius);
            const Color textColor = enabled ? theme.Foreground : theme.ForegroundMuted;
            context.DrawTextInRect(label, bounds, theme.FontScale, textColor, TextAlignment::Center);
        }

        /// <summary>按系数调整颜色明度（保留 alpha）。</summary>
        /// <param name="color">原色。</param>
        /// <param name="factor">系数（&lt;1 变暗，&gt;1 变亮）。</param>
        /// <returns>新颜色。</returns>
        static Color Shade(const Color& color, Float32 factor) noexcept
        {
            const auto clamp01 = [](Float32 value) noexcept
            {
                return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
            };
            return Color(clamp01(color.R * factor), clamp01(color.G * factor),
                         clamp01(color.B * factor), color.A);
        }

    private:
        String label;
        bool enabled = true;
        bool hovered = false;
        bool pressed = false;
    };

    // ========================================================================
    //  复选框
    // ========================================================================

    /// <summary>复选框。</summary>
    class CheckBox final : public UiElement
    {
    public:
        /// <summary>选中状态变化（参数为新的 IsChecked）。</summary>
        Event<bool> Changed;

        /// <summary>构造。</summary>
        /// <param name="text">文字。</param>
        /// <param name="isChecked">初始选中。</param>
        explicit CheckBox(String text = String(), bool isChecked = false)
            : label(std::move(text))
            , isChecked(isChecked)
        {}

        /// <summary>选中状态。</summary>
        /// <returns>选中返回 true。</returns>
        [[nodiscard]] bool IsChecked() const noexcept { return isChecked; }

        /// <summary>设置选中状态（会触发 Changed）。</summary>
        /// <param name="value">状态。</param>
        void SetIsChecked(bool value)
        {
            if (isChecked == value) { return; }
            isChecked = value;
            InvalidateVisual();
            Changed.Raise(isChecked);
        }

        /// <summary>文字。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] const String& Text() const noexcept { return label; }

        /// <summary>函数 <c>OnPointerEnter</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerEnter() override
        {
            hovered = true;
            InvalidateVisual();
        }

        /// <summary>函数 <c>OnPointerLeave</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerLeave() override
        {
            hovered = false;
            InvalidateVisual();
        }

        /// <summary>函数 <c>OnPointerUp</c>：按参数完成对应操作。</summary>
        /// <param name="info">输入参数 <c>info</c>。</param>
        /// <returns>操作结果。</returns>
        void OnPointerUp(const PointerInfo& info) override
        {
            if (HitTest(info.X, info.Y)) { SetIsChecked(!isChecked); }
        }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            (void)available;
            const Int32 scale = Theme().FontScale;
            const Float32 box = static_cast<Float32>(BoxSize);
            return SizeF(box + 8.0f + UiFont::MeasureWidth(label, scale),
                         std::max(box, UiFont::MeasureHeight(scale)));
        }

        void OnRender(UiDrawContext& context) override
        {
            const UiTheme& theme = context.Theme();
            const Float32 box = static_cast<Float32>(BoxSize);
            const RectF boxRect(bounds.X, bounds.Y + (bounds.Height - box) * 0.5f, box, box);

            context.FillRoundedRect(boxRect,
                                    isChecked ? theme.Accent
                                              : (hovered ? theme.ControlHover : theme.ControlBackground),
                                    theme.CornerRadius * 0.6f);
            if (!isChecked)
            {
                // 未选中的边框：画一圈细线（外框主色 + 内框背景）
                context.FillRoundedRect(boxRect, theme.Border, theme.CornerRadius * 0.6f);
                context.FillRoundedRect(RectF(boxRect.X + 1.0f, boxRect.Y + 1.0f,
                                              boxRect.Width - 2.0f, boxRect.Height - 2.0f),
                                        theme.PanelBackground, theme.CornerRadius * 0.5f);
            }
            else
            {
                // 对勾
                const Float32 unit = box / 8.0f;
                const RectF first(boxRect.X + 2.0f * unit, boxRect.Y + 4.2f * unit, 2.0f * unit, 1.4f * unit);
                const RectF second(boxRect.X + 3.2f * unit, boxRect.Y + 2.4f * unit, 1.4f * unit, 3.4f * unit);
                context.FillRect(first, Colors::White);
                context.FillRect(second, Colors::White);
            }

            const RectF textRect(boxRect.Right() + 8.0f, bounds.Y,
                                 bounds.Width - box - 8.0f, bounds.Height);
            context.DrawTextInRect(label, textRect, theme.FontScale, theme.Foreground);
        }

    private:
        static constexpr int BoxSize = 14;

        String label;
        bool isChecked = false;
        bool hovered = false;
    };

    // ========================================================================
    //  文本框
    // ========================================================================

    /// <summary>单行文本框。</summary>
    class TextBox final : public UiElement
    {
    public:
        /// <summary>文本变化。</summary>
        Event<const String&> TextChanged;

        /// <summary>构造。</summary>
        /// <param name="text">初始文本。</param>
        explicit TextBox(String text = String())
            : text(std::move(text))
        {
            caret = this->text.Length();
        }

        /// <summary>文本。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] const String& Text() const noexcept { return text; }

        /// <summary>设置文本。</summary>
        /// <param name="value">新文本。</param>
        void SetText(String value)
        {
            if (text == value) { return; }
            text = std::move(value);
            caret = std::min(caret, text.Length());
            InvalidateMeasure();
            TextChanged.Raise(text);
        }

        /// <summary>占位提示。</summary>
        /// <param name="value">提示文本。</param>
        void SetPlaceholder(String value)
        {
            placeholder = std::move(value);
            InvalidateVisual();
        }

        /// <summary>获得/失去焦点。</summary>
        /// <param name="value">是否聚焦。</param>
        void SetFocused(bool value)
        {
            if (focused == value) { return; }
            focused = value;
            InvalidateVisual();
        }

        /// <summary>是否聚焦。</summary>
        /// <returns>聚焦返回 true。</returns>
        [[nodiscard]] bool IsFocused() const noexcept { return focused; }

        /// <summary>文本框总是可聚焦。</summary>
        /// <returns>true。</returns>
        [[nodiscard]] bool Focusable() const noexcept override { return true; }

        /// <summary>函数 <c>OnPointerEnter</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerEnter() override
        {
            hovered = true;
            InvalidateVisual();
        }

        /// <summary>函数 <c>OnPointerLeave</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerLeave() override
        {
            hovered = false;
            InvalidateVisual();
        }

        /// <summary>函数 <c>OnTextInput</c>：按参数完成对应操作。</summary>
        /// <param name="character">输入参数 <c>character</c>。</param>
        /// <returns>操作结果。</returns>
        void OnTextInput(char character) override
        {
            if (character < 0x20 || character > 0x7E) { return; }
            String next = text.SubString(0, caret) + String(&character, 1) + text.SubString(caret);
            text = std::move(next);
            ++caret;
            InvalidateMeasure();
            TextChanged.Raise(text);
        }

        /// <summary>函数 <c>OnKeyDown</c>：按参数完成对应操作。</summary>
        /// <param name="virtualKey">输入参数 <c>virtualKey</c>。</param>
        /// <param name="shift">输入参数 <c>shift</c>。</param>
        /// <returns>操作结果。</returns>
        void OnKeyDown(Int32 virtualKey, bool shift) override
        {
            (void)shift;
            switch (virtualKey)
            {
            case 0x08:   // VK_BACK
                if (caret > 0)
                {
                    text = text.SubString(0, caret - 1) + text.SubString(caret);
                    --caret;
                    InvalidateMeasure();
                    TextChanged.Raise(text);
                }
                break;
            case 0x2E:   // VK_DELETE
                if (caret < text.Length())
                {
                    text = text.SubString(0, caret) + text.SubString(caret + 1);
                    InvalidateMeasure();
                    TextChanged.Raise(text);
                }
                break;
            case 0x25:   // VK_LEFT
                if (caret > 0) { --caret; }
                InvalidateVisual();
                break;
            case 0x27:   // VK_RIGHT
                if (caret < text.Length()) { ++caret; }
                InvalidateVisual();
                break;
            case 0x24:   // VK_HOME
                caret = 0;
                InvalidateVisual();
                break;
            case 0x23:   // VK_END
                caret = text.Length();
                InvalidateVisual();
                break;
            default:
                break;
            }
        }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            (void)available;
            const UiTheme& theme = Theme();
            const Float32 height = std::max(theme.ControlHeight,
                                            UiFont::MeasureHeight(theme.FontScale) + 10.0f);
            return SizeF(160.0f, height);
        }

        void OnRender(UiDrawContext& context) override
        {
            const UiTheme& theme = context.Theme();
            const Color fill = hovered ? theme.ControlHover : theme.ControlBackground;
            context.FillRoundedRect(bounds, fill, theme.CornerRadius);
            const Color border = focused ? theme.FocusBorder : theme.Border;
            context.FillRoundedRect(bounds, border, theme.CornerRadius);
            context.FillRoundedRect(RectF(bounds.X + 1.0f, bounds.Y + 1.0f,
                                          bounds.Width - 2.0f, bounds.Height - 2.0f),
                                    fill, std::max(0.0f, theme.CornerRadius - 1.0f));

            const Float32 padding = 6.0f;
            const RectF textRect(bounds.X + padding, bounds.Y,
                                 std::max(0.0f, bounds.Width - padding * 2.0f), bounds.Height);
            if (text.IsEmpty() && !placeholder.IsEmpty())
            {
                context.DrawTextInRect(placeholder, textRect, theme.FontScale, theme.ForegroundMuted);
            }
            else
            {
                context.DrawTextInRect(text, textRect, theme.FontScale, theme.Foreground);
            }

            if (focused)
            {
                // 光标：用文本前缀宽度定位，并闪烁（按时间片）。
                const Float32 caretX = bounds.X + padding +
                                       UiFont::MeasureWidth(text.SubString(0, caret), theme.FontScale) +
                                       static_cast<Float32>(theme.FontScale);
                const Float32 caretHeight = UiFont::MeasureHeight(theme.FontScale);
                const Float32 caretY = bounds.Y + (bounds.Height - caretHeight) * 0.5f;
                context.FillRect(RectF(caretX, caretY, static_cast<Float32>(theme.FontScale), caretHeight),
                                 theme.Caret);
            }
        }

    private:
        String text;
        String placeholder;
        SizeType caret = 0;
        bool focused = false;
        bool hovered = false;
    };

    // ========================================================================
    //  滑块
    // ========================================================================

    /// <summary>数值滑块。</summary>
    class Slider final : public UiElement
    {
    public:
        /// <summary>值变化。</summary>
        Event<Float32> ValueChanged;

        /// <summary>构造。</summary>
        /// <param name="minimum">最小值。</param>
        /// <param name="maximum">最大值。</param>
        /// <param name="value">初始值。</param>
        Slider(Float32 minimum = 0.0f, Float32 maximum = 1.0f, Float32 value = 0.0f)
            : minimum(minimum)
            , maximum(maximum)
            , value(value)
        {}

        /// <summary>当前值。</summary>
        /// <returns>值。</returns>
        [[nodiscard]] Float32 Value() const noexcept { return value; }

        /// <summary>设置值（会触发 ValueChanged）。</summary>
        /// <param name="next">新值。</param>
        void SetValue(Float32 next)
        {
            const Float32 clamped = next < minimum ? minimum : (next > maximum ? maximum : next);
            if (clamped == value) { return; }
            value = clamped;
            InvalidateVisual();
            ValueChanged.Raise(value);
        }

        /// <summary>函数 <c>OnPointerDown</c>：按参数完成对应操作。</summary>
        /// <param name="info">输入参数 <c>info</c>。</param>
        /// <returns>操作结果。</returns>
        void OnPointerDown(const PointerInfo& info) override
        {
            dragging = true;
            ApplyDrag(info.X);
        }

        /// <summary>函数 <c>OnPointerMove</c>：按参数完成对应操作。</summary>
        /// <param name="info">输入参数 <c>info</c>。</param>
        /// <returns>操作结果。</returns>
        void OnPointerMove(const PointerInfo& info) override
        {
            if (dragging) { ApplyDrag(info.X); }
        }

        /// <summary>函数 <c>OnPointerUp</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const PointerInfo&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        void OnPointerUp(const PointerInfo&) override { dragging = false; }

        /// <summary>函数 <c>OnPointerEnter</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerEnter() override { hovered = true; InvalidateVisual(); }
        /// <summary>函数 <c>OnPointerLeave</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void OnPointerLeave() override { hovered = false; InvalidateVisual(); }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            (void)available;
            return SizeF(140.0f, 22.0f);
        }

        void OnRender(UiDrawContext& context) override
        {
            const UiTheme& theme = context.Theme();
            const Float32 trackHeight = 4.0f;
            const Float32 trackY = bounds.Y + (bounds.Height - trackHeight) * 0.5f;
            const RectF track(bounds.X, trackY, bounds.Width, trackHeight);
            context.FillRoundedRect(track, theme.Border, trackHeight * 0.5f);

            const Float32 ratio = maximum > minimum ? (value - minimum) / (maximum - minimum) : 0.0f;
            const RectF filled(track.X, track.Y, track.Width * ratio, track.Height);
            context.FillRoundedRect(filled, theme.Accent, trackHeight * 0.5f);

            const Float32 thumbRadius = 7.0f;
            const Float32 thumbX = track.X + track.Width * ratio;
            const RectF thumb(thumbX - thumbRadius, bounds.Y + (bounds.Height - thumbRadius * 2.0f) * 0.5f,
                              thumbRadius * 2.0f, thumbRadius * 2.0f);
            context.FillRoundedRect(thumb, hovered || dragging ? theme.AccentHover : theme.Accent,
                                    thumbRadius);
        }

    private:
        /// <summary>把鼠标 X 映射成值。</summary>
        void ApplyDrag(Float32 x)
        {
            if (bounds.Width <= 0.0f) { return; }
            const Float32 ratio = (x - bounds.X) / bounds.Width;
            SetValue(minimum + (maximum - minimum) * (ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio)));
        }

        Float32 minimum = 0.0f;
        Float32 maximum = 1.0f;
        Float32 value = 0.0f;
        bool dragging = false;
        bool hovered = false;
    };

    // ========================================================================
    //  进度条
    // ========================================================================

    /// <summary>进度条。</summary>
    class ProgressBar final : public UiElement
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="value">进度 0..1。</param>
        explicit ProgressBar(Float32 value = 0.0f)
            : value(value)
        {}

        /// <summary>设置进度。</summary>
        /// <param name="next">0..1。</param>
        void SetValue(Float32 next)
        {
            const Float32 clamped = next < 0.0f ? 0.0f : (next > 1.0f ? 1.0f : next);
            if (clamped == value) { return; }
            value = clamped;
            InvalidateVisual();
        }

        /// <summary>当前进度。</summary>
        /// <returns>0..1。</returns>
        [[nodiscard]] Float32 Value() const noexcept { return value; }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            (void)available;
            return SizeF(160.0f, 8.0f);
        }

        void OnRender(UiDrawContext& context) override
        {
            const UiTheme& theme = context.Theme();
            context.FillRoundedRect(bounds, theme.Border, bounds.Height * 0.5f);
            if (value > 0.0f)
            {
                const RectF filled(bounds.X, bounds.Y, bounds.Width * value, bounds.Height);
                context.FillRoundedRect(filled, theme.Accent, bounds.Height * 0.5f);
            }
        }

    private:
        Float32 value = 0.0f;
    };

    // ========================================================================
    //  滚动容器
    // ========================================================================

    /// <summary>滚动容器（裁剪 + 滚轮）。</summary>
    class ScrollViewer final : public UiElement
    {
    public:
        /// <summary>设置内容。</summary>
        /// <param name="child">单子元素。</param>
        void SetContent(std::unique_ptr<UiElement> child)
        {
            ClearChildren();
            AddChild(std::move(child));
            InvalidateMeasure();
        }

        /// <summary>滚动偏移。</summary>
        /// <returns>Y 偏移。</returns>
        [[nodiscard]] Float32 VerticalOffset() const noexcept { return offsetY; }

        /// <summary>函数 <c>OnPointerWheel</c>：按参数完成对应操作。</summary>
        /// <param name="delta">输入参数 <c>delta</c>。</param>
        /// <returns>操作结果。</returns>
        void OnPointerWheel(Float32 delta) override
        {
            const Float32 maxOffset = std::max(0.0f, contentHeight - bounds.Height);
            Float32 next = offsetY - delta * 40.0f;
            next = next < 0.0f ? 0.0f : (next > maxOffset ? maxOffset : next);
            if (next != offsetY)
            {
                offsetY = next;
                InvalidateVisual();
            }
        }

    protected:
        SizeF MeasureOverride(const SizeF& available) override
        {
            if (children.empty()) { return available; }
            // 内容按"宽度受限、高度不限"测量，才能得到真实内容高度。
            children[0]->Measure(SizeF(available.Width, 1.0e7f));
            const SizeF desired = children[0]->DesiredSize();
            contentHeight = desired.Height;
            return SizeF(available.Width, std::min(desired.Height, available.Height));
        }

        void ArrangeOverride(const RectF& finalRect) override
        {
            if (children.empty()) { return; }
            children[0]->Arrange(RectF(finalRect.X, finalRect.Y - offsetY,
                                       finalRect.Width, contentHeight));
            contentHeight = std::max(contentHeight, finalRect.Height);
        }

        void RenderContent(UiDrawContext& context) override
        {
            context.PushClip(bounds);
            for (auto& child : children) { child->Render(context); }
            context.PopClip();
        }

    private:
        Float32 offsetY = 0.0f;
        Float32 contentHeight = 0.0f;
    };



    /// <summary>
    /// 分页容器：顶部标签条 + 内容区，同一时刻只显示一页。
    /// </summary>
    /// <remarks>
    /// 非当前页的内容被置为 <c>Visibility::Collapsed</c>：既不参与绘制，
    /// 也不参与命中测试——否则点击会穿透到看不见的页面上，这是自研 UI 里
    /// 最常见的一类"幽灵点击"。布局上只测量当前页，符合 WPF TabControl 的行为。
    /// </remarks>
    class TabControl final : public UiElement
    {
    public:
        /// <summary>新增一页。</summary>
        /// <param name="header">标签文字。</param>
        /// <param name="content">内容（所有权转移）。</param>
        /// <returns>内容元素指针（借用）。</returns>
        UiElement* AddTab(const String& header, std::unique_ptr<UiElement> content)
        {
            if (!content) { return nullptr; }
            UiElement* raw = content.get();
            headers.push_back(header);
            AddChild(std::move(content));
            if (selected >= headers.size()) { selected = 0; }
            UpdateVisibility();
            InvalidateMeasure();
            return raw;
        }

        /// <summary>页数。</summary>
        /// <returns>页数。</returns>
        [[nodiscard]] SizeType TabCount() const noexcept { return headers.size(); }

        /// <summary>标签文字。</summary>
        /// <param name="index">序号。</param>
        /// <returns>文字；越界返回空。</returns>
        [[nodiscard]] const String& Header(SizeType index) const noexcept
        {
            static const String empty;
            return index < headers.size() ? headers[index] : empty;
        }

        /// <summary>当前页序号。</summary>
        /// <returns>序号（无页时返回 InvalidIndex）。</returns>
        [[nodiscard]] SizeType SelectedIndex() const noexcept
        {
            return headers.empty() ? InvalidIndex : selected;
        }

        /// <summary>切换当前页。</summary>
        /// <param name="index">序号（越界忽略）。</param>
        void Select(SizeType index)
        {
            if (index >= headers.size() || index == selected) { return; }
            selected = index;
            UpdateVisibility();
            InvalidateMeasure();
        }

        /// <summary>标签条高度（像素）。</summary>
        /// <returns>高度。</returns>
        [[nodiscard]] Float32 HeaderHeight() const noexcept
        {
            return static_cast<Float32>(UiFont::GlyphHeight * (Theme().FontScale < 1 ? 1 : Theme().FontScale)) + 10.0f;
        }

    protected:
        /// <summary>测量：标签条 + 当前页。</summary>
        /// <param name="available">可用尺寸。</param>
        /// <returns>期望尺寸。</returns>
        SizeF MeasureOverride(const SizeF& available) override
        {
            const Float32 strip = HeaderHeight();
            const Float32 contentHeight = available.Height > strip ? available.Height - strip : 0.0f;

            Float32 contentWidth = 0.0f;
            Float32 measuredHeight = 0.0f;
            if (selected < children.size())
            {
                children[selected]->Measure(SizeF(available.Width, contentHeight));
                const SizeF desired = children[selected]->DesiredSize();
                contentWidth = desired.Width;
                measuredHeight = desired.Height;
            }

            // 标签条自身也需要宽度：所有标签文字 + 内边距之和
            const Int32 scale = Theme().FontScale < 1 ? 1 : Theme().FontScale;
            Float32 stripWidth = 0.0f;
            for (const String& header : headers)
            {
                stripWidth += UiFont::MeasureWidth(header, scale) + 16.0f;
            }
            return SizeF(std::max(contentWidth, stripWidth), strip + measuredHeight);
        }

        /// <summary>排布：内容区放在标签条下方。</summary>
        /// <param name="finalRect">自身矩形。</param>
        void ArrangeOverride(const RectF& finalRect) override
        {
            const Float32 strip = HeaderHeight();
            const Float32 contentHeight = finalRect.Height > strip ? finalRect.Height - strip : 0.0f;
            if (selected < children.size())
            {
                children[selected]->Arrange(RectF(finalRect.X, finalRect.Y + strip,
                                                  finalRect.Width, contentHeight));
            }
        }

        /// <summary>绘制标签条与当前页。</summary>
        /// <param name="context">上下文。</param>
        void RenderContent(UiDrawContext& context) override
        {
            const UiTheme& theme = context.Theme();
            const Int32 scale = theme.FontScale < 1 ? 1 : theme.FontScale;
            const Float32 strip = HeaderHeight();

            // 标签条底色与整体边框
            context.FillRect(RectF(bounds.X, bounds.Y, bounds.Width, strip), theme.PanelBackground);
            context.FillRect(RectF(bounds.X, bounds.Y + strip - 1.0f, bounds.Width, 1.0f), theme.Border);

            Float32 penX = bounds.X;
            for (SizeType index = 0; index < headers.size(); ++index)
            {
                const Float32 width = UiFont::MeasureWidth(headers[index], scale) + 16.0f;
                const bool isSelected = index == selected;
                if (isSelected)
                {
                    context.FillRect(RectF(penX, bounds.Y, width, strip), theme.ControlBackground);
                    // 选中态用 2 像素强调条压在底边上（WPF 的经典观感）
                    context.FillRect(RectF(penX, bounds.Y + strip - 2.0f, width, 2.0f), theme.Accent);
                }
                context.DrawTextInRect(headers[index], RectF(penX, bounds.Y, width, strip), scale,
                                       isSelected ? theme.Foreground : theme.ForegroundMuted,
                                       TextAlignment::Center);
                penX += width;
            }

            if (selected < children.size())
            {
                children[selected]->Render(context);
            }
        }

        /// <summary>点击标签条切换页面。</summary>
        /// <param name="info">指针信息。</param>
        void OnPointerUp(const PointerInfo& info) override
        {
            const Float32 strip = HeaderHeight();
            if (info.Y < bounds.Y || info.Y > bounds.Y + strip) { return; }
            const Int32 scale = Theme().FontScale < 1 ? 1 : Theme().FontScale;
            Float32 penX = bounds.X;
            for (SizeType index = 0; index < headers.size(); ++index)
            {
                const Float32 width = UiFont::MeasureWidth(headers[index], scale) + 16.0f;
                if (info.X >= penX && info.X < penX + width)
                {
                    Select(index);
                    return;
                }
                penX += width;
            }
        }

    private:
        /// <summary>只让当前页可见（其余置 Collapsed，避免幽灵点击）。</summary>
        void UpdateVisibility()
        {
            for (SizeType index = 0; index < children.size(); ++index)
            {
                children[index]->SetVisibility(index == selected ? Visibility::Visible
                                                                 : Visibility::Collapsed);
            }
        }

        std::vector<String> headers;
        SizeType selected = 0;
    };

    /// <summary>图片缩放模式。</summary>
    enum class StretchMode : UInt8
    {
        /// <summary>按纹理原始像素尺寸绘制（左上对齐，超出部分裁掉）。</summary>
        None = 0,
        /// <summary>铺满整个矩形（不保持宽高比）。</summary>
        Fill,
        /// <summary>等比缩放到矩形内（留空白）。</summary>
        Uniform,
        /// <summary>等比缩放到覆盖矩形（超出部分裁掉）。</summary>
        UniformToFill,
    };

    /// <summary>
    /// 图片控件。
    /// </summary>
    /// <remarks>
    /// 纹理是<b>借用</b>指针（不持有引用）：典型用法是宿主持有
    /// <c>Ref&lt;ITexture&gt;</c>，控件只引用它。这样同一张纹理可以同时被多个
    /// Image 使用，也不会出现"控件与纹理互相引用"的所有权歧义。
    /// 纹理可以通过 <c>Graphics/TextureLoader.h</c> 从 PNG 上传。
    /// </remarks>
    class Image final : public UiElement
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="source">纹理（可为空，稍后 SetSource）。</param>
        explicit Image(ITexture* source = nullptr) noexcept
            : source(source)
        {}

        /// <summary>设置纹理。</summary>
        /// <param name="value">纹理（借用）。</param>
        void SetSource(ITexture* value) noexcept
        {
            if (source == value) { return; }
            source = value;
            InvalidateMeasure();
        }

        /// <summary>当前纹理。</summary>
        /// <returns>纹理（可能为空）。</returns>
        [[nodiscard]] ITexture* Source() const noexcept { return source; }

        /// <summary>设置缩放模式。</summary>
        /// <param name="value">模式。</param>
        void SetStretch(StretchMode value) noexcept
        {
            if (stretch == value) { return; }
            stretch = value;
            InvalidateMeasure();
        }

        /// <summary>当前缩放模式。</summary>
        /// <returns>模式。</returns>
        [[nodiscard]] StretchMode Stretch() const noexcept { return stretch; }

        /// <summary>设置着色（与纹理相乘）。</summary>
        /// <param name="value">颜色。</param>
        void SetTint(const Color& value) noexcept { tint = value; }

        /// <summary>当前着色。</summary>
        /// <returns>颜色。</returns>
        [[nodiscard]] const Color& Tint() const noexcept { return tint; }

    protected:
        /// <summary>测量：有纹理时按原始像素尺寸，无纹理时为 0。</summary>
        /// <param name="available">可用尺寸。</param>
        /// <returns>期望尺寸。</returns>
        SizeF MeasureOverride(const SizeF& available) override
        {
            (void)available;
            if (source == nullptr) { return SizeF(); }
            const TextureDesc& desc = source->Desc();
            if (stretch == StretchMode::Fill || stretch == StretchMode::UniformToFill)
            {
                // 铺满类模式由父给的槽位决定，没有内容固有尺寸。
                return SizeF();
            }
            return SizeF(static_cast<Float32>(desc.Width), static_cast<Float32>(desc.Height));
        }

        /// <summary>绘制图片。</summary>
        /// <param name="context">上下文。</param>
        void OnRender(UiDrawContext& context) override
        {
            UiElement::OnRender(context);
            if (source == nullptr || bounds.Width <= 0.0f || bounds.Height <= 0.0f) { return; }

            const TextureDesc& desc = source->Desc();
            const Float32 naturalWidth = static_cast<Float32>(desc.Width);
            const Float32 naturalHeight = static_cast<Float32>(desc.Height);
            if (naturalWidth <= 0.0f || naturalHeight <= 0.0f) { return; }

            RectF target = bounds;
            switch (stretch)
            {
            case StretchMode::None:
                target = RectF(bounds.X, bounds.Y, naturalWidth, naturalHeight);
                break;
            case StretchMode::Uniform:
            case StretchMode::UniformToFill:
            {
                const Float32 scaleX = bounds.Width / naturalWidth;
                const Float32 scaleY = bounds.Height / naturalHeight;
                const Float32 scale = stretch == StretchMode::Uniform
                                          ? std::min(scaleX, scaleY)
                                          : std::max(scaleX, scaleY);
                const Float32 width = naturalWidth * scale;
                const Float32 height = naturalHeight * scale;
                // 居中；UniformToFill 超出部分靠裁剪处理。
                target = RectF(bounds.X + (bounds.Width - width) * 0.5f,
                               bounds.Y + (bounds.Height - height) * 0.5f, width, height);
                break;
            }
            case StretchMode::Fill:
            default:
                target = bounds;
                break;
            }

            if (stretch == StretchMode::UniformToFill)
            {
                context.PushClip(bounds);
                context.DrawImage(target, source, tint);
                context.PopClip();
            }
            else
            {
                context.DrawImage(target, source, tint);
            }
        }

    private:
        ITexture* source = nullptr;
        StretchMode stretch = StretchMode::None;
        Color tint = Colors::White;
    };

}  // namespace ASL::Graphics::Ui
