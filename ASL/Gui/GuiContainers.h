#pragma once

// ============================================================================
//  ASL/Gui/GuiContainers.h
//  容器类控件（第五轮）：分组框、折叠面板、标签页、等分网格
//
//    * GroupBox   —— 带标题的分组框（边框在标题处留缺口）
//    * Expander   —— 可折叠面板（标题行 + 三角箭头 + 内容区）
//    * TabItem    —— 标签页（只承载内容，标签头由 TabControl 统一绘制）
//    * TabControl —— 标签容器（顶部标签条 + 下方选中页内容区）
//    * UniformGrid —— 等分格面板（行列均分，行优先填充）
//
//  设计说明
//  --------------------------------------------------------------------------
//  1. 布局完全走 UiElement 的两趟协议：Measure 只产出期望尺寸（不含 Margin），
//     Arrange 才确定子元素的绝对矩形；所有尺寸都是整数像素，与
//     GuiPrimitives.h 的软件光栅器配套，测量结果可逐像素复现。
//  2. 标题带（HeaderHeight）是这几个控件的共有概念：标题占顶部一条固定高度，
//     子元素从这条带下方开始排布，因此控件的期望高度总是
//     “HeaderHeight + 内容高 + Padding”。
//  3. 可见性语义与基类一致：Collapsed 的子元素不参与测量与排列（不占格子、
//     不进标签条），Hidden 仍占位只是不绘制。
//  4. TabControl 只渲染选中页，但**不会**把未选中页的 Visibility 改成
//     Collapsed——那会丢失调用方设置的可见性状态。未选中页在 Arrange 时被
//     压成零矩形，并在 TabControl 自己覆写的 RenderSelfAndChildren 里跳过。
// ============================================================================

// Gui.h 已把公共依赖（Json / Collections / Memory）放在全局作用域展开，
// 这里只需包含它即可。
#ifndef ASL_GUI_BASE_H
    #include "Gui.h"
#endif


// 正文守卫：本头可能在 Gui.h 的末尾被包含一次，也可能被用户直接包含
// （此时上面的反向包含会先把 Gui.h 展开）。宏保证正文只展开一次。
#ifndef ASL_GUI_CONTAINERS_BODY
#define ASL_GUI_CONTAINERS_BODY 1

namespace ASL::Gui
{
    // ========================================================================
    //  内部工具
    // ========================================================================

    /// <summary>本头内部使用的小工具（不对外承诺稳定性，仅服务于容器布局）。</summary>
    namespace GuiContainersDetail
    {
        /// <summary>把可能为负的剩余尺寸钳到 0，避免负宽高传进 Measure/Arrange。</summary>
        /// <param name="value">原始尺寸（可用空间减去已占用部分后可能为负）。</param>
        /// <returns>不小于 0 的尺寸。</returns>
        [[nodiscard]] inline Int32 NonNegative(Int32 value) noexcept
        {
            return (value > 0) ? value : 0;
        }

        /// <summary>取两值中较大者。</summary>
        /// <param name="left">候选值之一。</param>
        /// <param name="right">候选值之二。</param>
        /// <returns>较大的那个值。</returns>
        [[nodiscard]] inline Int32 MaxOf(Int32 left, Int32 right) noexcept
        {
            return (left > right) ? left : right;
        }
    }  // namespace GuiContainersDetail

    // ========================================================================
    //  GroupBox —— 带标题的分组框
    // ========================================================================

    /// <summary>
    /// 带标题的分组框。顶部 <c>HeaderHeight</c> 像素用于标题，子元素排在这条带
    /// 下方并四周留 <c>Padding</c>（默认 6）。边框画成闭合矩形，但顶部横线在
    /// 标题文字两侧各留 <c>HeaderGap</c> 像素的缺口，标题文字正好落在缺口里，
    /// 这是分组框区别于普通 Border 的视觉特征。
    /// </summary>
    /// <remarks>
    /// 语义上只有一个内容元素（与 WPF GroupBox 一致）：多个可见子元素会全部排到
    /// 同一个内容矩形里（视觉上互相覆盖），需要排列多个元素时在内部再套一层
    /// StackPanel/Grid。子元素的 HorizontalAlignment 不参与内容区内的二次对齐，
    /// 需要留白请用子元素自身的 Margin。
    /// </remarks>
    class GroupBox final : public Panel
    {
    public:
        /// <summary>标题文本；设为空串时顶部横线不再断开，画成完整矩形。</summary>
        String Header;
        /// <summary>标题带高度（像素）；负值按 0 处理，文字在这条带内垂直居中。</summary>
        Int32 HeaderHeight = 18;
        /// <summary>标题文字颜色。</summary>
        Drawing::Color HeaderForeground = Drawing::Color::Black;

        /// <summary>默认四周内边距 6 像素，可在构造后改写 <c>Padding</c>。</summary>
        GroupBox()
        {
            Padding = UiThickness(6);
        }

        /// <summary>
        /// 测量：子元素按“可用空间减去标题带与内边距”后的矩形测量，
        /// 宽取“子元素最大宽”与“标题所需宽”中的较大者，高为
        /// 标题带 + 子元素最大高 + 内边距。
        /// </summary>
        /// <param name="available">父容器给出的可用空间（含本元素的内边距区域）。</param>
        /// <returns>内容期望尺寸，不含本元素自身的 Margin。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 headerHeight = (HeaderHeight > 0) ? HeaderHeight : 0;
            const Int32 innerWidth =
                GuiContainersDetail::NonNegative(available.Width - Padding.Horizontal());
            const Int32 innerHeight = GuiContainersDetail::NonNegative(
                available.Height - headerHeight - Padding.Vertical());
            Int32 contentWidth = 0;
            Int32 contentHeight = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                child->Measure(UiSize(innerWidth, innerHeight));
                contentWidth = GuiContainersDetail::MaxOf(contentWidth,
                                                          child->GetDesiredSize().Width);
                contentHeight = GuiContainersDetail::MaxOf(contentHeight,
                                                           child->GetDesiredSize().Height);
            }
            const Int32 headerWidth = Header.IsEmpty() ? 0
                                                      : GuiFontMetrics::MeasureWidth(Header.View(), 1) +
                                                            HeaderIndentX + HeaderGap;
            return UiSize(GuiContainersDetail::MaxOf(contentWidth, headerWidth) +
                              Padding.Horizontal(),
                          headerHeight + contentHeight + Padding.Vertical());
        }

        /// <summary>
        /// 排列：所有可见子元素都铺进“标题带下方、四边内缩 Padding”的内容矩形。
        /// </summary>
        /// <param name="finalRect">本元素的最终矩形（含内边距，绝对坐标）。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            const Int32 headerHeight = (HeaderHeight > 0) ? HeaderHeight : 0;
            const UiRect content(finalRect.X + Padding.Left,
                                 finalRect.Y + headerHeight + Padding.Top,
                                 GuiContainersDetail::NonNegative(finalRect.Width -
                                                                  Padding.Horizontal()),
                                 GuiContainersDetail::NonNegative(finalRect.Height -
                                                                  headerHeight -
                                                                  Padding.Vertical()));
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Arrange(UiRect(finalRect.X, content.Y, 0, 0));
                    continue;
                }
                child->Arrange(content);
            }
        }

        /// <summary>
        /// 渲染：先铺背景，再逐层画边框。这里**不调用** <c>UiElement::OnRender</c>，
        /// 因为基类画的是闭合矩形，而分组框要求顶部横线在标题处断开；最后把标题
        /// 文字画进缺口，使缺口看起来是被文字“占据”的。
        /// </summary>
        /// <param name="context">渲染上下文（已裁剪到本元素矩形）。</param>
        void OnRender(RenderContext& context) override
        {
            context.FillRectangle(finalRect, Background);
            const Int32 headerHeight = (HeaderHeight > 0) ? HeaderHeight : 0;
            const Int32 titleX = finalRect.X + Padding.Left + HeaderIndentX;
            const Int32 titleWidth = GuiFontMetrics::MeasureWidth(Header.View(), 1);
            const Int32 gapLeft = titleX - HeaderGap;
            const Int32 gapRight = titleX + titleWidth + HeaderGap;
            if (BorderThickness > 0 && !BorderBrush.IsTransparent() && finalRect.Width > 0 &&
                finalRect.Height > 0)
            {
                for (Int32 layer = 0; layer < BorderThickness; ++layer)
                {
                    const UiRect outline(finalRect.X + layer, finalRect.Y + layer,
                                         finalRect.Width - 2 * layer,
                                         finalRect.Height - 2 * layer);
                    if (outline.Width <= 0 || outline.Height <= 0)
                    {
                        break;
                    }
                    const Int32 rightX = outline.X + outline.Width - 1;
                    const Int32 bottomY = outline.Y + outline.Height - 1;
                    // 左右竖线与底横线始终闭合，形状才有边框感。
                    context.FillRectangle(UiRect(outline.X, outline.Y, 1, outline.Height),
                                          BorderBrush);
                    context.FillRectangle(UiRect(rightX, outline.Y, 1, outline.Height),
                                          BorderBrush);
                    context.FillHorizontalLine(outline.X, bottomY, outline.Width, BorderBrush);
                    // 顶横线：标题两侧断开，缺口宽度 = 文字宽 + 两侧各 HeaderGap。
                    if (Header.IsEmpty() || gapLeft <= outline.X)
                    {
                        context.FillHorizontalLine(outline.X, outline.Y, outline.Width,
                                                   BorderBrush);
                    }
                    else
                    {
                        context.FillHorizontalLine(outline.X, outline.Y, gapLeft - outline.X,
                                                   BorderBrush);
                        if (gapRight < outline.X + outline.Width)
                        {
                            context.FillHorizontalLine(gapRight, outline.Y,
                                                       outline.X + outline.Width - gapRight,
                                                       BorderBrush);
                        }
                    }
                }
            }
            if (!Header.IsEmpty())
            {
                const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                Int32 textY = finalRect.Y + (headerHeight - textHeight) / 2;
                if (textY < finalRect.Y)
                {
                    textY = finalRect.Y;
                }
                context.DrawText(Header.View(), titleX, textY, HeaderForeground);
            }
        }

    private:
        /// <summary>标题相对内容左边缘的水平缩进（像素）。</summary>
        static constexpr Int32 HeaderIndentX = 4;
        /// <summary>顶横线在标题文字左右各让出的缺口宽度（像素）。</summary>
        static constexpr Int32 HeaderGap = 3;
    };

    // ========================================================================
    //  Expander —— 可折叠面板
    // ========================================================================

    /// <summary>
    /// 可折叠面板：顶部一条 <c>HeaderHeight</c> 高的标题行，左侧画展开箭头
    /// （展开为下向三角、折叠为右向三角，均为三笔轮廓线），右侧是标题文字；
    /// 标题行下方是内容区。
    /// </summary>
    /// <remarks>
    /// 只布局第一个子元素作为内容，其余子元素被忽略（不测量、不排列）。
    /// 折叠时内容元素既不测量也不排列（<c>finalRect</c> 被压成零宽高），
    /// 因此期望高度只剩标题带；展开时重新测量，内容尺寸可能随可用空间变化。
    /// 点击标题行任意位置切换展开状态（左键），内容区的点击不会冒泡触发切换。
    /// </remarks>
    class Expander final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Expander"; }
        /// <summary>标题行文本；为空时只显示箭头，标题行高度不变。</summary>
        String Header;
        /// <summary>内容区是否展开；直接改写不会触发 <c>ExpandedChanged</c>，请走 <c>SetExpanded</c>。</summary>
        bool IsExpanded = true;
        /// <summary>标题行高度（像素），也是折叠状态下整个控件的期望高度。</summary>
        Int32 HeaderHeight = 18;
        /// <summary>标题文字与箭头颜色。</summary>
        Drawing::Color HeaderForeground = Drawing::Color::Black;
        /// <summary>展开状态真正发生变化时触发（参数为状态已更新的本控件）。</summary>
        Delegate<void(Expander&)> ExpandedChanged;

        /// <summary>设置展开状态：值不变时直接返回，变化时使布局失效并触发回调。</summary>
        /// <param name="expanded">目标状态，true 为展开、false 为折叠。</param>
        void SetExpanded(bool expanded)
        {
            if (IsExpanded == expanded)
            {
                return;
            }
            IsExpanded = expanded;
            InvalidateMeasure();
            if (ExpandedChanged != nullptr)
            {
                ExpandedChanged(*this);
            }
        }

        /// <summary>设置内容元素：先释放已有子元素，再接管新元素的所有权。</summary>
        /// <param name="content">新内容元素；传 nullptr 表示只清空内容。</param>
        void SetContent(UiElement* content)
        {
            children.Clear();
            if (content != nullptr)
            {
                AddChild(content);
            }
            InvalidateMeasure();
        }

        /// <summary>当前内容元素（第一个子元素）。</summary>
        /// <returns>内容元素指针；没有子元素时返回 nullptr。</returns>
        [[nodiscard]] UiElement* GetContent() const
        {
            return (ChildCount() > 0) ? GetChildAt(0) : nullptr;
        }

        /// <summary>
        /// 测量：折叠时只报标题行高（<c>HeaderHeight</c>），内容元素完全不参与测量；
        /// 展开时内容按“可用空间减去标题行”测量，宽高取标题行需求与内容需求的较大者。
        /// </summary>
        /// <param name="available">父容器给出的可用空间。</param>
        /// <returns>内容期望尺寸，不含本元素自身的 Margin。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 headerHeight = (HeaderHeight > 0) ? HeaderHeight : 0;
            const Int32 headerWidth = ArrowWidth + ArrowGap +
                                      GuiFontMetrics::MeasureWidth(Header.View(), 1);
            Int32 contentWidth = 0;
            Int32 contentHeight = 0;
            if (IsExpanded && ChildCount() > 0)
            {
                UiElement* content = GetChildAt(0);
                if (content->Visibility != UiVisibility::Collapsed)
                {
                    content->Measure(UiSize(
                        GuiContainersDetail::NonNegative(available.Width - Padding.Horizontal()),
                        GuiContainersDetail::NonNegative(available.Height - headerHeight -
                                                        Padding.Vertical())));
                    contentWidth = content->GetDesiredSize().Width;
                    contentHeight = content->GetDesiredSize().Height;
                }
            }
            return UiSize(GuiContainersDetail::MaxOf(headerWidth, contentWidth) +
                              Padding.Horizontal(),
                          headerHeight + contentHeight + Padding.Vertical());
        }

        /// <summary>
        /// 排列：展开时内容铺进标题行下方、内缩 Padding 的矩形；折叠时内容被压成
        /// 零宽高的矩形（保留左上角坐标，便于调试时定位）。
        /// </summary>
        /// <param name="finalRect">本元素的最终矩形（绝对坐标）。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            if (ChildCount() == 0)
            {
                return;
            }
            UiElement* content = GetChildAt(0);
            const Int32 headerHeight = (HeaderHeight > 0) ? HeaderHeight : 0;
            if (!IsExpanded || content->Visibility == UiVisibility::Collapsed)
            {
                content->Arrange(UiRect(finalRect.X + Padding.Left, finalRect.Y + headerHeight,
                                        0, 0));
                return;
            }
            content->Arrange(UiRect(finalRect.X + Padding.Left,
                                    finalRect.Y + headerHeight + Padding.Top,
                                    GuiContainersDetail::NonNegative(finalRect.Width -
                                                                     Padding.Horizontal()),
                                    GuiContainersDetail::NonNegative(finalRect.Height -
                                                                     headerHeight -
                                                                     Padding.Vertical())));
        }

        /// <summary>
        /// 按下：左键落在标题行内则切换展开状态并消费事件；落在内容区或其它按键时
        /// 交给基类处理（继续冒泡）。
        /// </summary>
        /// <param name="args">按下参数，使用其中的位置与按键。</param>
        /// <returns>消费了切换动作返回 true，否则返回基类的处理结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button == UiMouseButton::Left)
            {
                const Int32 headerHeight = (HeaderHeight > 0) ? HeaderHeight : 0;
                const UiRect headerRect(finalRect.X, finalRect.Y, finalRect.Width, headerHeight);
                if (headerRect.Contains(args.Position))
                {
                    SetExpanded(!IsExpanded);
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>
        /// 渲染：基类画背景与边框，本类再补上左上角的箭头三角与标题文字。
        /// 箭头用三笔 <c>DrawLine</c> 围成轮廓（折叠为右向、展开为下向）。
        /// </summary>
        /// <param name="context">渲染上下文（已裁剪到本元素矩形）。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 headerHeight = (HeaderHeight > 0) ? HeaderHeight : 0;
            const Int32 arrowX = finalRect.X + Padding.Left + 2;
            const Int32 centerY = finalRect.Y + headerHeight / 2;
            if (IsExpanded)
            {
                // 下向三角：顶边一条横线 + 两条斜边收到底部中点
                context.DrawLine(arrowX, centerY - 3, arrowX + ArrowWidth - 1, centerY - 3,
                                 HeaderForeground);
                context.DrawLine(arrowX + ArrowWidth - 1, centerY - 3, arrowX + ArrowWidth / 2,
                                 centerY + 3, HeaderForeground);
                context.DrawLine(arrowX + ArrowWidth / 2, centerY + 3, arrowX, centerY - 3,
                                 HeaderForeground);
            }
            else
            {
                // 右向三角：左边一条竖线 + 两条斜边收到右侧中点
                context.DrawLine(arrowX, centerY - 4, arrowX, centerY + 4, HeaderForeground);
                context.DrawLine(arrowX, centerY + 4, arrowX + ArrowWidth - 2, centerY,
                                 HeaderForeground);
                context.DrawLine(arrowX + ArrowWidth - 2, centerY, arrowX, centerY - 4,
                                 HeaderForeground);
            }
            if (!Header.IsEmpty())
            {
                const Int32 textY =
                    finalRect.Y + (headerHeight - GuiFontMetrics::MeasureHeight(1)) / 2;
                context.DrawText(Header.View(), arrowX + ArrowWidth + ArrowGap,
                                 (textY < finalRect.Y) ? finalRect.Y : textY, HeaderForeground);
            }
        }

    private:
        /// <summary>箭头三角的宽度（像素）。</summary>
        static constexpr Int32 ArrowWidth = 8;
        /// <summary>箭头与标题文字之间的间隙（像素）。</summary>
        static constexpr Int32 ArrowGap = 4;
    };

    // ========================================================================
    //  TabItem —— 标签页
    // ========================================================================

    /// <summary>
    /// 标签页：只承载内容元素，标签头（<c>Header</c> 文本）由所属 TabControl 统一
    /// 测量、绘制与命中，因此本类的期望尺寸就是内容的尺寸，不含标签头。
    /// </summary>
    /// <remarks>
    /// <c>IsSelected</c> 由 TabControl 维护，调用方只应读取；直接改写不会同步到
    /// TabControl 的 <c>SelectedIndex</c>。内容元素铺满排列矩形（内缩 Padding）。
    /// </remarks>
    /// <summary>前置声明（TabItem 的助记符需要访问容器）。</summary>
    class TabControl;

    class TabItem final : public UiElement
    {
    public:
        /// <summary>标签头文本；宽度决定该标签在标签条上占多少像素。</summary>
        String Header;
        /// <summary>是否被 TabControl 选中（由容器写入，外部按只读语义使用）。</summary>
        bool IsSelected = false;
        /// <summary>是否允许通过标签条上的关闭按钮关闭本页。</summary>
        bool CanClose = true;

        /// <summary>可访问性名称：优先显式名称，其次标签头文本。</summary>
        /// <returns>可访问性名称。</returns>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Header : AutomationName;
        }

        /// <summary>Alt 助记符：选中所属 TabControl 中的本页（定义在 TabControl 之后）。</summary>
        /// <returns>找到容器并选中返回 true。</returns>
        bool OnAccessKey() override;

        /// <summary>设置内容元素：先释放已有子元素，再接管新元素的所有权。</summary>
        /// <param name="content">新内容元素；传 nullptr 表示只清空内容。</param>
        void SetContent(UiElement* content)
        {
            children.Clear();
            if (content != nullptr)
            {
                AddChild(content);
            }
            InvalidateMeasure();
        }

        /// <summary>当前内容元素（第一个子元素）。</summary>
        /// <returns>内容元素指针；没有子元素时返回 nullptr。</returns>
        [[nodiscard]] UiElement* GetContent() const
        {
            return (ChildCount() > 0) ? GetChildAt(0) : nullptr;
        }

        /// <summary>
        /// 测量：内容按可用空间测量，期望尺寸 = 内容期望尺寸 + 内边距；没有内容时为 0。
        /// 标签头的宽高不计入，避免与 TabControl 的标签条重复占用。
        /// </summary>
        /// <param name="available">TabControl 分配的内容区可用空间。</param>
        /// <returns>内容期望尺寸（含内边距，不含 Margin）。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            if (ChildCount() == 0)
            {
                return UiSize(Padding.Horizontal(), Padding.Vertical());
            }
            const UiSize inner(GuiContainersDetail::NonNegative(available.Width -
                                                               Padding.Horizontal()),
                               GuiContainersDetail::NonNegative(available.Height -
                                                               Padding.Vertical()));
            UiElement* content = GetChildAt(0);
            if (content->Visibility == UiVisibility::Collapsed)
            {
                return UiSize(Padding.Horizontal(), Padding.Vertical());
            }
            content->Measure(inner);
            return UiSize(content->GetDesiredSize().Width + Padding.Horizontal(),
                          content->GetDesiredSize().Height + Padding.Vertical());
        }

        /// <summary>
        /// 排列：内容铺满本页的最终矩形（内缩 Padding），忽略内容的对齐属性。
        /// </summary>
        /// <param name="finalRect">TabControl 分给本页的内容区矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            const UiRect content(finalRect.X + Padding.Left, finalRect.Y + Padding.Top,
                                 GuiContainersDetail::NonNegative(finalRect.Width -
                                                                  Padding.Horizontal()),
                                 GuiContainersDetail::NonNegative(finalRect.Height -
                                                                  Padding.Vertical()));
            for (SizeType index = 0; index < ChildCount(); ++index)
            {
                UiElement* child = GetChildAt(index);
                if (child->Visibility == UiVisibility::Collapsed) { continue; }
                const UiThickness& margin = child->Margin;
                Int32 width = content.Width - margin.Horizontal();
                Int32 height = content.Height - margin.Vertical();
                if (width < 0) { width = 0; }
                if (height < 0) { height = 0; }
                child->Arrange(UiRect(content.X + margin.Left, content.Y + margin.Top,
                                      width, height));
            }
        }
        /// <summary>主题表面色（页面底色、边框与圆角）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Background = surface;
            BorderBrush = border;
            BorderThickness = 1;
            CornerRadius = 6;
            Padding = UiThickness(8, 6, 8, 6);
        }

    };

    // ========================================================================
    //  TabControl —— 标签容器
    // ========================================================================

    /// <summary>
    /// 标签容器：顶部 <c>TabHeight</c> 高的标签条，每个标签宽度为
    /// “标题文本宽 + 2×<c>TabPaddingX</c>”，标签条下方是选中页的内容区。
    /// 点击标签头切换选中页；键盘 Left/Right 在可见标签间前后移动（跳过
    /// <c>Collapsed</c> 的标签，到两端后不再环绕）。
    /// </summary>
    /// <remarks>
    /// 只渲染选中页：未选中页的 <c>Visibility</c> 保持调用方设定的值，只是在
    /// Arrange 时被压成零矩形，并在覆写的 <c>RenderSelfAndChildren</c> 里被跳过。
    /// 标签必须用 <c>AddTab</c> 或 <c>AddChild(TabItem*)</c> 加入，两者等价；
    /// 通过基类的 <c>AddChild(UiElement*)</c> 加入的元素不会进入标签条。
    /// </remarks>
    class TabControl final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TabControl"; }
        /// <summary>类型查询（供 TabItem 助记符定位容器）。</summary>
        /// <returns>this。</returns>
        [[nodiscard]] UiElement* AsTabControl() noexcept override { return this; }
        /// <summary>可聚焦：参与 Tab 导航，并支持 Ctrl+Tab 翻页。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }
        /// <summary>当前选中页在标签列表中的下标；越界或指向折叠页时会在下一次布局时被纠正。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>标签条高度（像素），同时是内容区上方的偏移量。</summary>
        Int32 TabHeight = 20;
        /// <summary>每个标签头左右各留的内边距（像素），决定标签宽的加成。</summary>
        Int32 TabPaddingX = 8;
        /// <summary>未选中标签的背景色。</summary>
        Drawing::Color TabBackground = Drawing::Color::FromArgb(0xFFE4E4E4u);
        /// <summary>选中标签的背景色（与内容区同色，形成“连成一片”的视觉）。</summary>
        Drawing::Color SelectedTabBackground = Drawing::Color::FromArgb(0xFFF7F7F7u);
        /// <summary>标签头文字颜色。</summary>
        Drawing::Color TabForeground = Drawing::Color::Black;
        /// <summary>选中标签底部的高亮条颜色（固定 2 像素高）。</summary>
        Drawing::Color TabAccent = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>标签圆角（0 = 直角；Fluent 主题会设为 6）。</summary>
        Int32 TabCornerRadius = 0;
        /// <summary>悬停标签底色；透明表示沿用 TabBackground。</summary>
        Drawing::Color TabHoverBackground = Drawing::Color::FromArgb(0x00000000u);
        /// <summary>当前悬停标签下标（-1 = 无）。</summary>
        Int32 HoverIndex = -1;
        /// <summary>是否在标签头显示关闭按钮。</summary>
        bool ShowCloseButtons = false;
        /// <summary>关闭按钮边长（像素）。</summary>
        Int32 CloseButtonSize = 10;
        /// <summary>关闭按钮颜色。</summary>
        Drawing::Color CloseButtonColor = Drawing::Color::FromArgb(0xFF5A5A5Au);
        /// <summary>标签关闭前通知（在读表移除之前触发）。</summary>
        Delegate<void(TabControl&, TabItem*)> TabClosing;
        /// <summary>标签关闭后通知（参数为原下标）。</summary>
        Delegate<void(TabControl&, Int32)> TabClosed;

        /// <summary>鼠标移动：记录当前悬停的标签。</summary>
        /// <param name="args">鼠标事件。</param>
        /// <returns>交给基类继续处理。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            HoverIndex = -1;
            const Int32 stripTop = finalRect.Y + Padding.Top;
            const Int32 stripHeight = (TabHeight > 0) ? TabHeight : 0;
            Int32 cursor = finalRect.X + Padding.Left;
            for (SizeType index = 0; index < tabs.Count(); ++index)
            {
                if (tabs[index]->Visibility == UiVisibility::Collapsed) { continue; }
                const Int32 width = TabHeaderWidth(*tabs[index]);
                if (args.Position.X >= cursor && args.Position.X < cursor + width &&
                    args.Position.Y >= stripTop && args.Position.Y < stripTop + stripHeight)
                {
                    HoverIndex = static_cast<Int32>(index);
                }
                cursor += width;
            }
            return UiElement::OnMouseMove(args);
        }
        /// <summary>选中页真正改变时触发，第二个参数为新下标。</summary>
        Delegate<void(TabControl&, Int32)> SelectionChanged;

        /// <summary>加入一个标签页（等价于 <c>AddChild(TabItem*)</c>）。</summary>
        /// <param name="tab">标签页（所有权转移给本容器）；传 nullptr 时忽略。</param>
        void AddTab(TabItem* tab)
        {
            AddChild(tab);
        }

        /// <summary>加入标签页并登记到标签条；这是把元素放到标签条里的唯一入口。</summary>
        /// <param name="tab">标签页（所有权转移）；传 nullptr 时忽略。</param>
        void AddChild(TabItem* tab)
        {
            if (tab == nullptr)
            {
                return;
            }
            tabs.PushBack(tab);
            UiElement::AddChild(tab);
            SyncSelection();
            InvalidateMeasure();
        }

        /// <summary>保留基类的子元素入口，便于把非标签元素挂到容器上（它们不参与布局）。</summary>
        using UiElement::AddChild;

        /// <summary>移除子元素，并同步标签条索引表。</summary>
        /// <param name="index">子元素下标。</param>
        /// <returns>交还调用方的元素指针；越界返回 nullptr。</returns>
        /// <remarks>
        /// 基类只释放 UniquePointer，不知道 tabs 这份裸指针表的存在；不覆写这里，
        /// 移除后 GetTab / RenderSelfAndChildren 会继续解引用已释放的对象。
        /// </remarks>
        UiElement* RemoveChildAt(SizeType index) override
        {
            UiElement* released = UiElement::RemoveChildAt(index);
            if (released == nullptr)
            {
                return nullptr;
            }
            for (SizeType tabIndex = 0; tabIndex < tabs.Count(); ++tabIndex)
            {
                if (tabs[tabIndex] == released)
                {
                    tabs.RemoveAt(static_cast<Int32>(tabIndex));
                    break;
                }
            }
            SyncSelection();
            InvalidateMeasure();
            return released;
        }

        /// <summary>标签数量（含被设为 Collapsed 的标签）。</summary>
        /// <returns>登记在标签条里的页数。</returns>
        [[nodiscard]] SizeType TabCount() const noexcept
        {
            return tabs.Count();
        }

        /// <summary>按下标取标签页。</summary>
        /// <param name="index">标签下标，从 0 开始。</param>
        /// <returns>标签页指针；越界返回 nullptr。</returns>
        [[nodiscard]] TabItem* GetTab(SizeType index) const
        {
            return (index < tabs.Count()) ? tabs[index] : nullptr;
        }

        /// <summary>
        /// 切换选中页：下标非法或指向 <c>Collapsed</c> 的标签时不做任何事；
        /// 下标未变化时不触发 <c>SelectionChanged</c>。
        /// </summary>
        /// <param name="index">目标标签下标。</param>
        void SetSelectedIndex(Int32 index)
        {
            if (index < 0 || static_cast<SizeType>(index) >= tabs.Count())
            {
                return;
            }
            if (tabs[static_cast<SizeType>(index)]->Visibility == UiVisibility::Collapsed)
            {
                return;
            }
            if (SelectedIndex == index)
            {
                SyncSelection();
                return;
            }
            SelectedIndex = index;
            SyncSelection();
            InvalidateMeasure();
            if (SelectionChanged != nullptr)
            {
                SelectionChanged(*this, SelectedIndex);
            }
        }

        /// <summary>标签头的表面矩形；越界或折叠标签返回空矩形。</summary>
        /// <param name="tabIndex">标签下标。</param>
        /// <returns>标签头矩形。</returns>
        [[nodiscard]] UiRect GetTabRect(Int32 tabIndex) const noexcept
        {
            if (tabIndex < 0 || static_cast<SizeType>(tabIndex) >= tabs.Count())
            {
                return UiRect(0, 0, 0, 0);
            }
            const Int32 stripTop = finalRect.Y + Padding.Top;
            const Int32 stripHeight = (TabHeight > 0) ? TabHeight : 0;
            Int32 cursor = finalRect.X + Padding.Left;
            const SizeType tabsCount = tabs.Count();
            for (SizeType index = 0; index < tabsCount; ++index)
            {
                const TabItem* tab = tabs[index];
                if (tab->Visibility == UiVisibility::Collapsed) { continue; }
                const Int32 width = TabHeaderWidth(*tab);
                if (static_cast<Int32>(index) == tabIndex)
                {
                    return UiRect(cursor, stripTop, width, stripHeight);
                }
                cursor += width;
            }
            return UiRect(0, 0, 0, 0);
        }

        /// <summary>标签关闭按钮矩形；未显示关闭按钮或不可关闭时为空。</summary>
        /// <param name="tabIndex">标签下标。</param>
        /// <returns>关闭按钮矩形。</returns>
        [[nodiscard]] UiRect GetTabCloseRect(Int32 tabIndex) const noexcept
        {
            if (!ShowCloseButtons || CloseButtonSize <= 0)
            {
                return UiRect(0, 0, 0, 0);
            }
            if (tabIndex < 0 || static_cast<SizeType>(tabIndex) >= tabs.Count())
            {
                return UiRect(0, 0, 0, 0);
            }
            if (!tabs[static_cast<SizeType>(tabIndex)]->CanClose)
            {
                return UiRect(0, 0, 0, 0);
            }
            const UiRect header = GetTabRect(tabIndex);
            if (header.Width <= 0 || header.Height <= 0)
            {
                return UiRect(0, 0, 0, 0);
            }
            const Int32 size = CloseButtonSize < header.Height
                                   ? CloseButtonSize
                                   : (header.Height > 0 ? header.Height : 0);
            return UiRect(header.X + header.Width - size - 3,
                          header.Y + (header.Height - size) / 2, size, size);
        }

        /// <summary>关闭并释放一个标签页（触发 TabClosing / TabClosed）。</summary>
        /// <param name="tabIndex">标签下标。</param>
        /// <returns>关闭成功返回 true。</returns>
        bool CloseTab(Int32 tabIndex)
        {
            if (tabIndex < 0 || static_cast<SizeType>(tabIndex) >= tabs.Count())
            {
                return false;
            }
            TabItem* tab = tabs[static_cast<SizeType>(tabIndex)];
            if (!tab->CanClose) { return false; }
            if (TabClosing != nullptr) { TabClosing(*this, tab); }
            Int32 childIndex = -1;
            for (SizeType index = 0; index < ChildCount(); ++index)
            {
                if (GetChildAt(index) == tab)
                {
                    childIndex = static_cast<Int32>(index);
                    break;
                }
            }
            if (childIndex < 0) { return false; }
            TabItem* released = static_cast<TabItem*>(RemoveChildAt(
                static_cast<SizeType>(childIndex)));
            delete released;
            if (TabClosed != nullptr) { TabClosed(*this, tabIndex); }
            return true;
        }

        /// <summary>
        /// 测量：先纠正选中下标，再让每个可见标签页按内容区可用空间测量；
        /// 宽取“标签条总宽”与“各页最大宽”的较大者，高为标签条高 + 最大页高 + 内边距。
        /// </summary>
        /// <param name="available">父容器给出的可用空间。</param>
        /// <returns>内容期望尺寸，不含本元素自身的 Margin。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            SyncSelection();
            const Int32 stripHeight = (TabHeight > 0) ? TabHeight : 0;
            const UiSize pageAvailable(
                GuiContainersDetail::NonNegative(available.Width - Padding.Horizontal()),
                GuiContainersDetail::NonNegative(available.Height - stripHeight -
                                                 Padding.Vertical()));
            Int32 stripWidth = 0;
            Int32 pageWidth = 0;
            Int32 pageHeight = 0;
            for (SizeType index = 0; index < tabs.Count(); ++index)
            {
                TabItem* tab = tabs[index];
                if (tab->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                tab->Measure(pageAvailable);
                stripWidth += TabHeaderWidth(*tab);
                pageWidth = GuiContainersDetail::MaxOf(pageWidth, tab->GetDesiredSize().Width);
                pageHeight = GuiContainersDetail::MaxOf(pageHeight, tab->GetDesiredSize().Height);
            }
            return UiSize(GuiContainersDetail::MaxOf(stripWidth, pageWidth) +
                              Padding.Horizontal(),
                          stripHeight + pageHeight + Padding.Vertical());
        }

        /// <summary>
        /// 排列：选中页铺进标签条下方的内容区，其余页被压成零宽高矩形（坐标对齐到
        /// 内容区左上角），从而不影响命中测试——未选中页之后即使被渲染也不会
        /// 由于旧矩形残留在别处而误命中。
        /// </summary>
        /// <param name="finalRect">本元素的最终矩形（绝对坐标）。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            SyncSelection();
            const Int32 stripHeight = (TabHeight > 0) ? TabHeight : 0;
            const UiRect page(finalRect.X + Padding.Left,
                              finalRect.Y + stripHeight + Padding.Top,
                              GuiContainersDetail::NonNegative(finalRect.Width -
                                                               Padding.Horizontal()),
                              GuiContainersDetail::NonNegative(finalRect.Height - stripHeight -
                                                               Padding.Vertical()));
            for (SizeType index = 0; index < tabs.Count(); ++index)
            {
                TabItem* tab = tabs[index];
                if (static_cast<Int32>(index) == SelectedIndex &&
                    tab->Visibility != UiVisibility::Collapsed)
                {
                    tab->Arrange(page);
                }
                else
                {
                    tab->Arrange(UiRect(page.X, page.Y, 0, 0));
                }
            }
        }

        /// <summary>
        /// 按下：左键命中标签条时切换到对应页并消费事件；落在内容区或其它按键时
        /// 交给基类（内容区的事件继续冒泡）。
        /// </summary>
        /// <param name="args">按下参数，使用其中的位置与按键。</param>
        /// <returns>切换了标签返回 true，否则返回基类的处理结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button == UiMouseButton::Left)
            {
                const Int32 hit = TabIndexAt(args.Position);
                if (hit >= 0)
                {
                    if (ShowCloseButtons && tabs[static_cast<SizeType>(hit)]->CanClose &&
                        GetTabCloseRect(hit).Contains(args.Position))
                    {
                        (void)CloseTab(hit);
                        return true;
                    }
                    if (!tabs[static_cast<SizeType>(hit)]->IsEnabled) { return true; }
                    SetSelectedIndex(hit);
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>
        /// 键盘：Left/Right 在标签间移动选中页，跳过 <c>Collapsed</c> 的标签，
        /// 到达两端后保持不动；其它键交给基类继续冒泡。
        /// </summary>
        /// <param name="args">按键参数，仅使用 <c>Key</c>。</param>
        /// <returns>移动了选中页返回 true，否则返回基类的处理结果。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const bool control = HasModifier(args.Modifiers, GuiModifierKeys::Control);
            const bool shift = HasModifier(args.Modifiers, GuiModifierKeys::Shift);
            if (args.Key == UiKey::Left)
            {
                MoveSelection(-1);
                return true;
            }
            if (args.Key == UiKey::Right)
            {
                MoveSelection(1);
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                SelectFirstVisible();
                return true;
            }
            if (args.Key == UiKey::End)
            {
                SelectLastVisible();
                return true;
            }
            if (args.Key == UiKey::Tab && control)
            {
                Cycle(shift ? -1 : 1);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>主题表面色（页面底色、边框与圆角）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Background = surface;
            BorderBrush = border;
            BorderThickness = 1;
            CornerRadius = 6;
            Padding = UiThickness(8, 6, 8, 6);
        }

        /// <summary>
        /// 渲染：背景与外边框交给基类，随后画标签条（每页底色 + 居中文字 +
        /// 选中页底部高亮条）。标签条只在自身矩形内绘制，越界部分被裁剪掉。
        /// </summary>
        /// <param name="context">渲染上下文（已裁剪到本元素矩形）。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 stripTop = finalRect.Y + Padding.Top;
            const Int32 stripHeight = (TabHeight > 0) ? TabHeight : 0;
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            Int32 cursor = finalRect.X + Padding.Left;
            for (SizeType index = 0; index < tabs.Count(); ++index)
            {
                TabItem* tab = tabs[index];
                if (tab->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const Int32 width = TabHeaderWidth(*tab);
                const UiRect header(cursor, stripTop, width, stripHeight);
                const bool selected = (static_cast<Int32>(index) == SelectedIndex);
                const bool hovered = (static_cast<Int32>(index) == HoverIndex);
                Drawing::Color headerColor = selected ? SelectedTabBackground : TabBackground;
                if (hovered && !selected && TabHoverBackground.A > 0)
                {
                    headerColor = TabHoverBackground;
                }
                if (TabCornerRadius > 0)
                {
                    context.FillRoundedRectangle(header, headerColor, TabCornerRadius);
                }
                else
                {
                    context.FillRectangle(header, headerColor);
                }
                if (selected && header.Height >= 2)
                {
                    context.FillRectangle(UiRect(header.X, header.Y + header.Height - 2,
                                                 header.Width, 2),
                                          TabAccent);
                }
                const bool closable = ShowCloseButtons && tab->CanClose &&
                                      CloseButtonSize > 0;
                const Int32 contentWidth =
                    closable ? header.Width - CloseButtonSize - 4 : header.Width;
                const Int32 textWidth = GuiFontMetrics::MeasureWidth(tab->Header.View(), 1);
                const Int32 textX = header.X + (contentWidth - textWidth) / 2;
                const Int32 textY = header.Y + (header.Height - textHeight) / 2;
                context.DrawText(tab->Header.View(), textX,
                                 (textY < header.Y) ? header.Y : textY, TabForeground);
                if (closable)
                {
                    const UiRect close = GetTabCloseRect(static_cast<Int32>(index));
                    const StringView glyph("x", 1);
                    const Int32 glyphWidth = GuiFontMetrics::MeasureWidth(glyph, 1);
                    context.DrawText(glyph,
                                     close.X + (close.Width - glyphWidth) / 2,
                                     close.Y + (close.Height - textHeight) / 2,
                                     CloseButtonColor, 1);
                }
                cursor += width;
            }
        }

        /// <summary>
        /// 渲染自身与子树：压入裁剪后画自己（背景/边框/标签条），随后**只**递归
        /// 选中页，最后弹出裁剪。基类实现会递归全部子元素，所以这里必须覆写，
        /// 否则未选中页会盖在选中页上。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility == UiVisibility::Collapsed)
            {
                return;
            }
            context.PushClip(finalRect);
            if (Visibility == UiVisibility::Visible)
            {
                OnRender(context);
            }
            if (SelectedIndex >= 0 && static_cast<SizeType>(SelectedIndex) < tabs.Count())
            {
                TabItem* selected = tabs[static_cast<SizeType>(SelectedIndex)];
                if (selected->Visibility != UiVisibility::Collapsed)
                {
                    selected->RenderSelfAndChildren(context);
                }
            }
            context.PopClip();
        }

    private:
        /// <summary>
        /// 标签头宽度：标题文本宽 + 左右各 <c>TabPaddingX</c>，最小 2 像素，
        /// 保证空标题的标签仍然可点击。
        /// </summary>
        /// <param name="tab">标签页。</param>
        /// <returns>标签条上占用的像素宽度。</returns>
        [[nodiscard]] Int32 TabHeaderWidth(const TabItem& tab) const
        {
            const Int32 padX = (TabPaddingX > 0) ? TabPaddingX : 0;
            Int32 width = GuiFontMetrics::MeasureWidth(tab.Header.View(), 1) + padX * 2;
            if (ShowCloseButtons && tab.CanClose && CloseButtonSize > 0)
            {
                width += CloseButtonSize + 4;
            }
            return (width > 2) ? width : 2;
        }

        /// <summary>命中的标签下标：位置必须落在标签条的高度带内，再按累计宽度定位。</summary>
        /// <param name="position">表面坐标。</param>
        /// <returns>标签下标；未命中任何标签返回 -1。</returns>
        [[nodiscard]] Int32 TabIndexAt(const UiPoint& position) const
        {
            const Int32 stripTop = finalRect.Y + Padding.Top;
            const Int32 stripHeight = (TabHeight > 0) ? TabHeight : 0;
            if (position.Y < stripTop || position.Y >= stripTop + stripHeight)
            {
                return -1;
            }
            Int32 cursor = finalRect.X + Padding.Left;
            const SizeType tabsCount = tabs.Count();
            for (SizeType index = 0; index < tabsCount; ++index)
            {
                const TabItem* tab = tabs[index];
                if (tab->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const Int32 width = TabHeaderWidth(*tab);
                if (position.X >= cursor && position.X < cursor + width)
                {
                    return static_cast<Int32>(index);
                }
                cursor += width;
            }
            return -1;
        }

        /// <summary>按步长在可见标签间移动选中页；越界时保持原选中页不变。</summary>
        /// <param name="step">步长，-1 向前（左）、+1 向后（右）。</param>
        void MoveSelection(Int32 step)
        {
            const Int32 count = static_cast<Int32>(tabs.Count());
            if (count == 0)
            {
                return;
            }
            Int32 index = SelectedIndex;
            for (;;)
            {
                index += step;
                if (index < 0 || index >= count)
                {
                    return;
                }
                if (tabs[static_cast<SizeType>(index)]->IsEnabled &&
                    tabs[static_cast<SizeType>(index)]->Visibility != UiVisibility::Collapsed)
                {
                    SetSelectedIndex(index);
                    return;
                }
            }
        }

        /// <summary>循环切换可见标签（Ctrl+Tab 用，跳过折叠页并回绕）。</summary>
        /// <param name="step">+1 向后，-1 向前。</param>
        void Cycle(Int32 step)
        {
            const Int32 count = static_cast<Int32>(tabs.Count());
            if (count == 0) { return; }
            for (Int32 attempt = 1; attempt <= count; ++attempt)
            {
                Int32 index = (SelectedIndex + step * attempt) % count;
                if (index < 0) { index += count; }
                if (tabs[static_cast<SizeType>(index)]->IsEnabled &&
                    tabs[static_cast<SizeType>(index)]->Visibility != UiVisibility::Collapsed)
                {
                    SetSelectedIndex(index);
                    return;
                }
            }
        }

        /// <summary>选中第一个可见标签。</summary>
        void SelectFirstVisible()
        {
            for (SizeType index = 0; index < tabs.Count(); ++index)
            {
                if (tabs[index]->IsEnabled && tabs[index]->Visibility != UiVisibility::Collapsed)
                {
                    SetSelectedIndex(static_cast<Int32>(index));
                    return;
                }
            }
        }

        /// <summary>选中最后一个可见标签。</summary>
        void SelectLastVisible()
        {
            for (SizeType index = tabs.Count(); index > 0; --index)
            {
                if (tabs[index - 1]->IsEnabled &&
                    tabs[index - 1]->Visibility != UiVisibility::Collapsed)
                {
                    SetSelectedIndex(static_cast<Int32>(index - 1));
                    return;
                }
            }
        }

        /// <summary>
        /// 让 <c>SelectedIndex</c> 与各页的 <c>IsSelected</c> 保持一致：下标越界时
        /// 钳到最后一个可见标签，指向折叠页时向后（再向前）找第一个可见标签。
        /// 只修正状态，不触发 <c>SelectionChanged</c>——回调只由用户交互与
        /// <c>SetSelectedIndex</c> 触发。
        /// </summary>
        void SyncSelection()
        {
            if (tabs.IsEmpty())
            {
                SelectedIndex = 0;
                return;
            }
            const Int32 count = static_cast<Int32>(tabs.Count());
            if (SelectedIndex < 0 || SelectedIndex >= count ||
                tabs[static_cast<SizeType>(SelectedIndex)]->Visibility ==
                    UiVisibility::Collapsed)
            {
                Int32 fallback = -1;
                for (Int32 index = SelectedIndex; index < count && fallback < 0; ++index)
                {
                    if (index >= 0 && tabs[static_cast<SizeType>(index)]->Visibility !=
                                          UiVisibility::Collapsed)
                    {
                        fallback = index;
                    }
                }
                for (Int32 index = count - 1; index >= 0 && fallback < 0; --index)
                {
                    if (tabs[static_cast<SizeType>(index)]->Visibility != UiVisibility::Collapsed)
                    {
                        fallback = index;
                    }
                }
                SelectedIndex = (fallback >= 0) ? fallback : 0;
            }
            for (SizeType index = 0; index < tabs.Count(); ++index)
            {
                tabs[index]->IsSelected = (static_cast<Int32>(index) == SelectedIndex);
            }
        }

        /// <summary>按加入顺序排列的标签页（与 <c>children</c> 中的元素指向同一批对象）。</summary>
        Collections::List<TabItem*> tabs;
    };

    /// <summary>TabItem 的 Alt 助记符：沿父链找到 TabControl 并选中本页。</summary>
    /// <returns>找到容器并选中返回 true。</returns>
    inline bool TabItem::OnAccessKey()
    {
        UiElement* ancestor = GetParent();
        while (ancestor != nullptr)
        {
            UiElement* control = ancestor->AsTabControl();
            if (control != nullptr)
            {
                TabControl* tabs = static_cast<TabControl*>(control);
                for (SizeType index = 0; index < tabs->TabCount(); ++index)
                {
                    if (tabs->GetTab(index) == this)
                    {
                        tabs->SetSelectedIndex(static_cast<Int32>(index));
                        return true;
                    }
                }
            }
            ancestor = ancestor->GetParent();
        }
        return false;
    }

    // ========================================================================
    //  UniformGrid —— 等分格面板
    // ========================================================================

    /// <summary>
    /// 等分格面板：把可用区域切成 <c>Rows</c> × <c>Columns</c> 个等大的格子，子元素
    /// 按行优先依次填入（先填满第一行再换行）。行列都为 0 时按可见子元素数开方
    /// 自动取列数（向上取整），再由列数推出行数。
    /// </summary>
    /// <remarks>
    /// 每个格子大小完全相同：最后一行子元素不足时，剩余格子留空但仍占同样的宽高，
    /// 因此子元素不会被拉大。<c>Collapsed</c> 的子元素被跳过，也不占用格子。
    /// </remarks>
    class UniformGrid final : public Panel
    {
    public:
        /// <summary>行数；0 表示自动（由列数与子元素数推出，或两者都自动时按开方算）。</summary>
        Int32 Rows = 0;
        /// <summary>列数；0 表示自动（按可见子元素数开方向上取整）。</summary>
        Int32 Columns = 0;

        /// <summary>
        /// 测量：先按子元素数解析行列，再逐个测量子元素（约束为完整可用空间），
        /// 期望尺寸 = 单格最大子元素尺寸 × 行列数 + 内边距。
        /// </summary>
        /// <param name="available">父容器给出的可用空间。</param>
        /// <returns>内容期望尺寸，不含本元素自身的 Margin。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 columns = 0;
            Int32 rows = 0;
            ResolveGrid(CountPlaceable(), rows, columns);
            Int32 cellWidth = 0;
            Int32 cellHeight = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                child->Measure(available);
                cellWidth = GuiContainersDetail::MaxOf(cellWidth, child->GetDesiredSize().Width);
                cellHeight = GuiContainersDetail::MaxOf(cellHeight,
                                                        child->GetDesiredSize().Height);
            }
            return UiSize(cellWidth * columns + Padding.Horizontal(),
                          cellHeight * rows + Padding.Vertical());
        }

        /// <summary>
        /// 排列：内容区按行列等分（整除，余数留在右侧/下方），子元素按行优先填入
        /// 对应格子，并铺满整格。
        /// </summary>
        /// <param name="finalRect">本元素的最终矩形（绝对坐标）。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            Int32 columns = 0;
            Int32 rows = 0;
            ResolveGrid(CountPlaceable(), rows, columns);
            const Int32 contentX = finalRect.X + Padding.Left;
            const Int32 contentY = finalRect.Y + Padding.Top;
            const Int32 contentWidth =
                GuiContainersDetail::NonNegative(finalRect.Width - Padding.Horizontal());
            const Int32 contentHeight =
                GuiContainersDetail::NonNegative(finalRect.Height - Padding.Vertical());
            const Int32 cellWidth = (columns > 0) ? contentWidth / columns : contentWidth;
            const Int32 cellHeight = (rows > 0) ? contentHeight / rows : contentHeight;
            Int32 slot = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Arrange(UiRect(contentX, contentY, 0, 0));
                    continue;
                }
                const Int32 column = (columns > 0) ? (slot % columns) : 0;
                const Int32 row = (columns > 0) ? (slot / columns) : 0;
                child->Arrange(UiRect(contentX + column * cellWidth, contentY + row * cellHeight,
                                      cellWidth, cellHeight));
                ++slot;
            }
        }

    private:
        /// <summary>统计参与布局的子元素数（不计 <c>Collapsed</c>）。</summary>
        /// <returns>需要占格子的子元素数量。</returns>
        [[nodiscard]] SizeType CountPlaceable() const
        {
            SizeType count = 0;
            const SizeType childrenCount = children.Count();
            for (SizeType index = 0; index < childrenCount; ++index)
            {
                if (children[index]->Visibility != UiVisibility::Collapsed)
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>
        /// 解析实际使用的行列数：行列都给定则原样使用；只给其一时另一边按子元素数
        /// 向上取整推出；都没给时列数取子元素数开方后向上取整（4 个子元素 → 2 列）。
        /// 子元素数为 0 时按 1×1 处理，避免除零。
        /// </summary>
        /// <param name="visibleCount">参与布局的子元素数。</param>
        /// <param name="rows">输出行数，至少为 1。</param>
        /// <param name="columns">输出列数，至少为 1。</param>
        void ResolveGrid(SizeType visibleCount, Int32& rows, Int32& columns) const
        {
            const Int32 count = (visibleCount > 0) ? static_cast<Int32>(visibleCount) : 1;
            columns = (Columns > 0) ? Columns : 0;
            rows = (Rows > 0) ? Rows : 0;
            if (columns > 0 && rows > 0)
            {
                return;
            }
            if (columns > 0)
            {
                rows = (count + columns - 1) / columns;
                return;
            }
            if (rows > 0)
            {
                columns = (count + rows - 1) / rows;
                return;
            }
            Int32 square = 1;
            while (square * square < count)
            {
                ++square;
            }
            columns = square;
            rows = (count + columns - 1) / columns;
        }
    };
    /// <summary>RelativePanel：按「与面板对齐 / 相对兄弟元素」定位子元素（WinUI 同名面板）。</summary>
    /// <remarks>
    /// 支持 AlignLeft/Top/Right/BottomWithPanel，以及 RightOf / Below / LeftOf / Above
    /// 四种相对兄弟关系（按 Name 查找，间距 4 像素）。未命中关系的子元素退回
    /// 自身的 HorizontalAlignment / VerticalAlignment。
    /// </remarks>
    class RelativePanel final : public Panel
    {
    public:
        /// <summary>每个子元素的约束。</summary>
        struct Placement final
        {
            /// <summary>子元素。</summary>
            UiElement* Child = nullptr;
            /// <summary>与面板左/上/右/下对齐。</summary>
            bool AlignLeft = false;
            /// <summary>字段 <c>AlignTop</c>：保存所属类型的状态。</summary>
            bool AlignTop = false;
            /// <summary>字段 <c>AlignRight</c>：保存所属类型的状态。</summary>
            bool AlignRight = false;
            /// <summary>字段 <c>AlignBottom</c>：保存所属类型的状态。</summary>
            bool AlignBottom = false;
            /// <summary>相对兄弟元素的名字（空 = 未设置）。</summary>
            String RightOf;
            /// <summary>字段 <c>Below</c>：保存所属类型的状态。</summary>
            String Below;
            /// <summary>字段 <c>LeftOf</c>：保存所属类型的状态。</summary>
            String LeftOf;
            /// <summary>字段 <c>Above</c>：保存所属类型的状态。</summary>
            String Above;
            /// <summary>与兄弟元素对齐（按名字）。</summary>
            String AlignLeftWith;
            /// <summary>字段 <c>AlignTopWith</c>：保存所属类型的状态。</summary>
            String AlignTopWith;
            /// <summary>字段 <c>AlignRightWith</c>：保存所属类型的状态。</summary>
            String AlignRightWith;
            /// <summary>字段 <c>AlignBottomWith</c>：保存所属类型的状态。</summary>
            String AlignBottomWith;
            /// <summary>与兄弟元素中心对齐。</summary>
            String AlignHorizontalCenterWith;
            /// <summary>字段 <c>AlignVerticalCenterWith</c>：保存所属类型的状态。</summary>
            String AlignVerticalCenterWith;
        };

        /// <summary>元素间默认间距。</summary>
        Int32 Gap = 4;

        /// <summary>取得（必要时创建）子元素约束。</summary>
        /// <param name="child">子元素。</param>
        /// <returns>约束引用。</returns>
        Placement& PlacementOf(const UiElement* child)
        {
            for (SizeType index = 0; index < placements.Count(); ++index)
            {
                if (placements[index].Child == child) { return placements[index]; }
            }
            Placement entry;
            entry.Child = const_cast<UiElement*>(child);
            placements.PushBack(entry);
            return placements[placements.Count() - 1];
        }

        /// <summary>设置与面板边缘对齐（多次调用累加）。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="left">左对齐。</param>
        /// <param name="top">上对齐。</param>
        /// <param name="right">右对齐。</param>
        /// <param name="bottom">下对齐。</param>
        void SetPanelAlign(const UiElement* child, bool left, bool top, bool right, bool bottom)
        {
            Placement& placement = PlacementOf(child);
            placement.AlignLeft = placement.AlignLeft || left;
            placement.AlignTop = placement.AlignTop || top;
            placement.AlignRight = placement.AlignRight || right;
            placement.AlignBottom = placement.AlignBottom || bottom;
        }

        /// <summary>设置相对兄弟关系。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="kind">0=RightOf、1=Below、2=LeftOf、3=Above。</param>
        /// <param name="name">兄弟元素名。</param>
        void SetRelation(const UiElement* child, Int32 kind, String name)
        {
            Placement& placement = PlacementOf(child);
            if (kind == 0) { placement.RightOf = std::move(name); }
            else if (kind == 1) { placement.Below = std::move(name); }
            else if (kind == 2) { placement.LeftOf = std::move(name); }
            else { placement.Above = std::move(name); }
        }

        /// <summary>设置与兄弟元素边对齐。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="kind">0=Left、1=Top、2=Right、3=Bottom。</param>
        /// <param name="name">兄弟元素名。</param>
        void SetAlignWith(const UiElement* child, Int32 kind, String name)
        {
            Placement& placement = PlacementOf(child);
            if (kind == 0) { placement.AlignLeftWith = std::move(name); }
            else if (kind == 1) { placement.AlignTopWith = std::move(name); }
            else if (kind == 2) { placement.AlignRightWith = std::move(name); }
            else if (kind == 3) { placement.AlignBottomWith = std::move(name); }
            else if (kind == 4) { placement.AlignHorizontalCenterWith = std::move(name); }
            else { placement.AlignVerticalCenterWith = std::move(name); }
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = Padding.Horizontal();
            Int32 height = Padding.Vertical();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                children[index]->Measure(available);
                const UiSize& desired = children[index]->GetDesiredSize();
                if (desired.Width + Padding.Horizontal() > width)
                {
                    width = desired.Width + Padding.Horizontal();
                }
                if (desired.Height + Padding.Vertical() > height)
                {
                    height = desired.Height + Padding.Vertical();
                }
            }
            return UiSize(width, height);
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="finalRect">输入参数 <c>finalRect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            const UiRect area(finalRect.X + Padding.Left, finalRect.Y + Padding.Top,
                              finalRect.Width - Padding.Horizontal(),
                              finalRect.Height - Padding.Vertical());
            // 先把所有子元素按自身期望尺寸放置一遍（关系查找需要矩形）
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const UiSize& desired = children[index]->GetDesiredSize();
                children[index]->Arrange(UiRect(area.X, area.Y, desired.Width, desired.Height));
            }
            const auto rectOf = [this](const String& name, const UiElement* self)
            {
                for (SizeType index = 0; index < children.Count(); ++index)
                {
                    if (children[index].Get() != self && !name.IsEmpty() &&
                        children[index]->Name == name)
                    {
                        return children[index]->GetFinalRect();
                    }
                }
                return UiRect();
            };
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                const Placement& placement = PlacementOf(child);
                const UiSize& desired = child->GetDesiredSize();
                Int32 x = area.X;
                Int32 y = area.Y;
                if (placement.AlignLeft) { x = area.X; }
                else if (placement.AlignRight) { x = area.X + area.Width - desired.Width; }
                if (placement.AlignTop) { y = area.Y; }
                else if (placement.AlignBottom) { y = area.Y + area.Height - desired.Height; }

                const UiRect rightOf = rectOf(placement.RightOf, child);
                const UiRect leftOf = rectOf(placement.LeftOf, child);
                const UiRect below = rectOf(placement.Below, child);
                const UiRect above = rectOf(placement.Above, child);
                if (!placement.RightOf.IsEmpty() && rightOf.Width > 0)
                {
                    x = rightOf.X + rightOf.Width + Gap;
                }
                else if (!placement.LeftOf.IsEmpty() && leftOf.Width > 0)
                {
                    x = leftOf.X - desired.Width - Gap;
                }
                if (!placement.Below.IsEmpty() && below.Height > 0)
                {
                    y = below.Y + below.Height + Gap;
                }
                else if (!placement.Above.IsEmpty() && above.Height > 0)
                {
                    y = above.Y - desired.Height - Gap;
                }
                // 兄弟边对齐优先于面板对齐：与指定元素的边重合
                const UiRect alignLeft = rectOf(placement.AlignLeftWith, child);
                const UiRect alignTop = rectOf(placement.AlignTopWith, child);
                const UiRect alignRight = rectOf(placement.AlignRightWith, child);
                const UiRect alignBottom = rectOf(placement.AlignBottomWith, child);
                if (!placement.AlignLeftWith.IsEmpty() && alignLeft.Width > 0)
                {
                    x = alignLeft.X;
                }
                else if (!placement.AlignRightWith.IsEmpty() && alignRight.Width > 0)
                {
                    x = alignRight.X + alignRight.Width - desired.Width;
                }
                if (!placement.AlignTopWith.IsEmpty() && alignTop.Height > 0)
                {
                    y = alignTop.Y;
                }
                else if (!placement.AlignBottomWith.IsEmpty() && alignBottom.Height > 0)
                {
                    y = alignBottom.Y + alignBottom.Height - desired.Height;
                }
                const UiRect centerX = rectOf(placement.AlignHorizontalCenterWith, child);
                const UiRect centerY = rectOf(placement.AlignVerticalCenterWith, child);
                if (!placement.AlignHorizontalCenterWith.IsEmpty() && centerX.Width > 0)
                {
                    x = centerX.X + (centerX.Width - desired.Width) / 2;
                }
                if (!placement.AlignVerticalCenterWith.IsEmpty() && centerY.Height > 0)
                {
                    y = centerY.Y + (centerY.Height - desired.Height) / 2;
                }
                child->Arrange(UiRect(x, y, desired.Width, desired.Height));
            }
        }

    private:
        Collections::List<Placement> placements;
    };

}  // namespace ASL::Gui

#endif  // ASL_GUI_CONTAINERS_BODY
