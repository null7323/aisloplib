// ============================================================================
//  ASL/Gui/GuiDocking.h
//
//  DockingManager / DockPane：Visual Studio 风格四边停靠 + 中央内容区。
//  * 四个边缘可独立显示/隐藏、调整尺寸（拖动分隔条）；
//  * 每次点击窗格更新 ActivePane；关闭按钮触发 Closing 通知后隐藏窗格；
//  * 全部自绘，不依赖 DragDrop / 子 UiElement 树之外的机制。
// ============================================================================
#ifndef ASL_GUI_DOCKING_H
#define ASL_GUI_DOCKING_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>可停靠窗格：标题条 + 单一内容元素（内容所有权归本窗格）。</summary>
    class DockPane final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "DockPane"; }

        /// <summary>标题。</summary>
        String Title;
        /// <summary>是否显示标题条。</summary>
        bool ShowHeader = true;
        /// <summary>是否显示关闭按钮。</summary>
        bool ShowCloseButton = true;
        /// <summary>标题条高度。</summary>
        Int32 HeaderHeight = 24;
        /// <summary>标题条底色。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFF2D2D30u);
        /// <summary>激活时标题条底色。</summary>
        Drawing::Color ActiveHeaderBackground = Drawing::Color::FromArgb(0xFF094771u);
        /// <summary>标题文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u);
        /// <summary>边框色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>是否被激活（由 DockingManager 写入）。</summary>
        bool IsActive = false;
        /// <summary>关闭请求（在隐藏之前触发）。</summary>
        DelegateList<void(DockPane&)> Closing;

        /// <summary>设置内容（接管所有权；重复调用忽略）。</summary>
        /// <param name="content">内容元素。</param>
        void SetContent(UiElement* content)
        {
            if (content == nullptr || ChildCount() > 0) { return; }
            AddChild(content);
        }

        /// <summary>内容元素。</summary>
        [[nodiscard]] UiElement* Content() const noexcept
        {
            return ChildCount() > 0 ? GetChildAt(0) : nullptr;
        }

        /// <summary>请求关闭（不直接隐藏，由宿主决定）。</summary>
        void RequestClose() { (void)Closing.Invoke(*this); }

        /// <summary>期望尺寸：内容高度加标题条高度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            UiElement* content = Content();
            const Int32 header = ShowHeader ? (HeaderHeight > 0 ? HeaderHeight : 1) : 0;
            if (content == nullptr)
            {
                return UiSize(available.Width, header);
            }
            content->Measure(UiSize(available.Width,
                                    available.Height > header ? available.Height - header : 0));
            const UiSize desired = content->GetDesiredSize();
            return UiSize(desired.Width, desired.Height + header);
        }

        /// <summary>把内容排到标题条下方。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            const Int32 header = ShowHeader ? (HeaderHeight > 0 ? HeaderHeight : 1) : 0;
            if (UiElement* content = Content())
            {
                content->Arrange(UiRect(rect.X, rect.Y + header, rect.Width,
                                        rect.Height > header ? rect.Height - header : 0));
            }
        }

        /// <summary>标题条矩形。</summary>
        [[nodiscard]] UiRect HeaderRect() const noexcept
        {
            return ShowHeader ? UiRect(finalRect.X, finalRect.Y, finalRect.Width,
                                       HeaderHeight > 0 ? HeaderHeight : 1)
                              : UiRect();
        }

        /// <summary>关闭按钮矩形。</summary>
        [[nodiscard]] UiRect CloseButtonRect() const noexcept
        {
            const UiRect header = HeaderRect();
            return UiRect(header.X + header.Width - header.Height, header.Y,
                          header.Height, header.Height);
        }

        /// <summary>绘制标题条并渲染内容。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect header = HeaderRect();
            if (!header.IsEmpty())
            {
                const UiRect visible = header.Intersect(finalRect);
                if (!visible.IsEmpty())
                {
                    context.FillRectangle(visible, IsActive ? ActiveHeaderBackground
                                                            : HeaderBackground);
                    const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                    context.DrawText(Title.View(), header.X + 6,
                                     header.Y + (header.Height - textHeight) / 2,
                                     Foreground, 1);
                    if (ShowCloseButton)
                    {
                        context.DrawText(StringView("x"), CloseButtonRect().X + 5,
                                         CloseButtonRect().Y + (header.Height - textHeight) / 2,
                                         Foreground, 1);
                    }
                }
            }
            if (UiElement* content = Content()) { content->RenderSelfAndChildren(context); }
        }

        /// <summary>命中测试：内容优先，其次窗格自身。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中的元素。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (!finalRect.Contains(point)) { return nullptr; }
            if (UiElement* content = Content())
            {
                if (UiElement* hit = content->HitTest(point)) { return hit; }
            }
            return this;
        }

        /// <summary>点击关闭按钮时发出 Closing 通知。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button == UiMouseButton::Left && ShowCloseButton &&
                CloseButtonRect().Contains(args.Position))
            {
                RequestClose();
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>主题表面色写入背景、标题条与边框。</summary>
        /// <param name="surface">表面色。</param>
        /// <param name="border">边框色。</param>
        /// <param name="accent">强调色（未使用）。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Background = surface;
            HeaderBackground = surface;
            BorderBrush = border;
        }
    };

    /// <summary>四边停靠管理器：左/上/右/下窗格 + 中央内容。</summary>
    class DockingManager final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override
        {
            return "DockingManager";
        }

        /// <summary>停靠边；“Center” 表示中央内容。</summary>
        enum class Edge : UInt8
        {
            /// <summary>左侧。</summary>
            Left,
            /// <summary>顶部。</summary>
            Top,
            /// <summary>右侧。</summary>
            Right,
            /// <summary>底部。</summary>
            Bottom,
            /// <summary>中央。</summary>
            Center
        };

        /// <summary>类型名。</summary>
        [[nodiscard]] static Edge ParseEdge(StringView text)
        {
            if (text == StringView("Top")) { return Edge::Top; }
            if (text == StringView("Right")) { return Edge::Right; }
            if (text == StringView("Bottom")) { return Edge::Bottom; }
            if (text == StringView("Left")) { return Edge::Left; }
            return Edge::Center;
        }

        /// <summary>分隔条厚度。</summary>
        Int32 SplitterThickness = 4;
        /// <summary>是否绘制分隔条。</summary>
        bool ShowSplitters = true;
        /// <summary>分隔条底色。</summary>
        Drawing::Color SplitterBrush = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>分隔条悬停/拖动底色。</summary>
        Drawing::Color SplitterActiveBrush = Drawing::Color::FromArgb(0xFF007ACCu);
        /// <summary>激活窗格变化。</summary>
        DelegateList<void(DockingManager&, DockPane*)> ActivePaneChanged;

        /// <summary>设置指定边的窗格（同类重复设置忽略）。</summary>
        /// <param name="edge">停靠边。</param>
        /// <param name="pane">窗格（所有权转移）。</param>
        void SetPane(Edge edge, DockPane* pane)
        {
            if (pane == nullptr) { return; }
            const Int32 slot = static_cast<Int32>(edge);
            if (slots[slot] == nullptr)
            {
                AddChild(pane);
                slots[slot] = pane;
                InvalidateMeasure();
            }
        }

        /// <summary>指定边的窗格。</summary>
        /// <param name="edge">停靠边。</param>
        /// <returns>不存在返回空指针。</returns>
        [[nodiscard]] DockPane* Pane(Edge edge) const noexcept
        {
            return slots[static_cast<SizeType>(edge)];
        }

        /// <summary>设置边缘尺寸。</summary>
        /// <param name="edge">停靠边（Center 忽略）。</param>
        /// <param name="size">像素尺寸。</param>
        void SetEdgeSize(Edge edge, Int32 size)
        {
            if (edge == Edge::Center) { return; }
            const Int32 value = size < 0 ? 0 : size;
            edgeSizes[static_cast<SizeType>(edge)] = value;
            InvalidateMeasure();
        }

        /// <summary>边缘尺寸。</summary>
        [[nodiscard]] Int32 EdgeSize(Edge edge) const noexcept
        {
            return edge == Edge::Center ? 0 : edgeSizes[static_cast<SizeType>(edge)];
        }

        /// <summary>隐藏/显示指定边。</summary>
        /// <param name="edge">停靠边。</param>
        /// <param name="visible">是否显示。</param>
        void SetEdgeVisible(Edge edge, bool visible)
        {
            if (edge == Edge::Center) { return; }
            visibleEdges[static_cast<SizeType>(edge)] = visible;
            InvalidateMeasure();
        }

        /// <summary>边缘是否显示。</summary>
        [[nodiscard]] bool IsEdgeVisible(Edge edge) const noexcept
        {
            return edge == Edge::Center || visibleEdges[static_cast<SizeType>(edge)];
        }

        /// <summary>当前激活窗格。</summary>
        [[nodiscard]] DockPane* ActivePane() const noexcept { return activePane; }

        /// <summary>设置激活窗格。</summary>
        /// <param name="pane">窗格指针。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetActivePane(DockPane* pane)
        {
            if (activePane == pane) { return false; }
            if (activePane != nullptr) { activePane->IsActive = false; }
            activePane = pane;
            if (activePane != nullptr) { activePane->IsActive = true; }
            (void)ActivePaneChanged.Invoke(*this, activePane);
            return true;
        }

        /// <summary>中央内容矩形。</summary>
        [[nodiscard]] UiRect CenterRect() const noexcept
        {
            return RectFor(Edge::Center);
        }

        /// <summary>边缘矩形。</summary>
        /// <param name="edge">停靠边。</param>
        /// <returns>矩形（隐藏时宽高为 0）。</returns>
        [[nodiscard]] UiRect RectFor(Edge edge) const noexcept
        {
            const UiRect rect = GetFinalRect();
            const Int32 splitter = ShowSplitters ? (SplitterThickness > 0 ? SplitterThickness : 1)
                                                 : 0;
            const bool hasLeft = IsEdgeVisible(Edge::Left);
            const bool hasTop = IsEdgeVisible(Edge::Top);
            const bool hasRight = IsEdgeVisible(Edge::Right);
            const bool hasBottom = IsEdgeVisible(Edge::Bottom);
            const Int32 left = hasLeft ? EdgeSize(Edge::Left) + splitter : 0;
            const Int32 top = hasTop ? EdgeSize(Edge::Top) + splitter : 0;
            const Int32 right = hasRight ? EdgeSize(Edge::Right) + splitter : 0;
            const Int32 bottom = hasBottom ? EdgeSize(Edge::Bottom) + splitter : 0;
            switch (edge)
            {
            case Edge::Left:
                return UiRect(rect.X, rect.Y, hasLeft ? EdgeSize(Edge::Left) : 0,
                              rect.Height);
            case Edge::Right:
                return UiRect(rect.X + rect.Width - (hasRight ? EdgeSize(Edge::Right) : 0),
                              rect.Y, hasRight ? EdgeSize(Edge::Right) : 0, rect.Height);
            case Edge::Top:
                return UiRect(rect.X + left, rect.Y,
                              GuiContainersDetail::NonNegative(rect.Width - left - right),
                              hasTop ? EdgeSize(Edge::Top) : 0);
            case Edge::Bottom:
                return UiRect(rect.X + left,
                              rect.Y + rect.Height - (hasBottom ? EdgeSize(Edge::Bottom) : 0),
                              GuiContainersDetail::NonNegative(rect.Width - left - right),
                              hasBottom ? EdgeSize(Edge::Bottom) : 0);
            case Edge::Center:
            default:
                return UiRect(rect.X + left, rect.Y + top,
                              GuiContainersDetail::NonNegative(rect.Width - left - right),
                              GuiContainersDetail::NonNegative(rect.Height - top - bottom));
            }
        }

        /// <summary>分隔条矩形。</summary>
        /// <param name="edge">停靠边。</param>
        /// <returns>矩形。</returns>
        [[nodiscard]] UiRect SplitterRect(Edge edge) const noexcept
        {
            const UiRect rect = GetFinalRect();
            const Int32 splitter = ShowSplitters ? (SplitterThickness > 0 ? SplitterThickness : 1)
                                                 : 0;
            const Int32 size = EdgeSize(edge);
            switch (edge)
            {
            case Edge::Left:
                return UiRect(rect.X + size, rect.Y, splitter, rect.Height);
            case Edge::Top:
                return UiRect(rect.X, rect.Y + size, rect.Width, splitter);
            case Edge::Right:
                return UiRect(rect.X + rect.Width - size - splitter, rect.Y,
                              splitter, rect.Height);
            case Edge::Bottom:
                return UiRect(rect.X, rect.Y + rect.Height - size - splitter,
                              rect.Width, splitter);
            case Edge::Center:
            default:
                return UiRect();
            }
        }

        /// <summary>期望尺寸等于可用空间（边缘尺寸由调用方指定）。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 splitter = ShowSplitters ?
                (SplitterThickness > 0 ? SplitterThickness : 1) : 0;
            const Int32 left = IsEdgeVisible(Edge::Left) ? EdgeSize(Edge::Left) + splitter : 0;
            const Int32 top = IsEdgeVisible(Edge::Top) ? EdgeSize(Edge::Top) + splitter : 0;
            const Int32 right = IsEdgeVisible(Edge::Right) ? EdgeSize(Edge::Right) + splitter : 0;
            const Int32 bottom = IsEdgeVisible(Edge::Bottom)
                                     ? EdgeSize(Edge::Bottom) + splitter : 0;
            if (DockPane* pane = Pane(Edge::Center))
            {
                pane->Measure(UiSize(
                    GuiContainersDetail::NonNegative(available.Width - left - right),
                    GuiContainersDetail::NonNegative(available.Height - top - bottom)));
            }
            return UiSize(available.Width, available.Height);
        }

        /// <summary>按五区域计算并排列窗格。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            for (Int32 edge = 0; edge <= static_cast<Int32>(Edge::Center); ++edge)
            {
                if (DockPane* pane = slots[static_cast<SizeType>(edge)])
                {
                    pane->Arrange(RectFor(static_cast<Edge>(edge)));
                }
            }
        }

        /// <summary>渲染边框、分隔条与窗格。</summary>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible) { return; }
            UiElement::OnRender(context);
            for (Int32 edge = 0; edge <= static_cast<Int32>(Edge::Center); ++edge)
            {
                if (DockPane* pane = slots[static_cast<SizeType>(edge)])
                {
                    pane->RenderSelfAndChildren(context);
                }
            }
            if (!ShowSplitters) { return; }
            for (Int32 edge = 0; edge < 4; ++edge)
            {
                const Edge current = static_cast<Edge>(edge);
                if (!IsEdgeVisible(current)) { continue; }
                const UiRect bar = SplitterRect(current);
                if (bar.IsEmpty()) { continue; }
                context.FillRectangle(bar, draggingEdge == static_cast<Int32>(current) ||
                                              hoverEdge == static_cast<Int32>(current)
                                                  ? SplitterActiveBrush
                                                  : SplitterBrush);
            }
        }

        /// <summary>命中测试：分隔条优先，其次窗格。</summary>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            for (Int32 edge = 0; edge < 4; ++edge)
            {
                const Edge current = static_cast<Edge>(edge);
                if (IsEdgeVisible(current) && SplitterRect(current).Contains(point))
                {
                    return this;
                }
            }
            for (Int32 edge = 4; edge >= 0; --edge)
            {
                if (DockPane* pane = slots[static_cast<SizeType>(edge)])
                {
                    if (UiElement* hit = pane->HitTest(point)) { return hit; }
                }
            }
            return nullptr;
        }

        /// <summary>拖动中改变边缘尺寸；否则更新分隔条悬停状态。</summary>
        /// <param name="args">鼠标移动参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            if (draggingEdge >= 0)
            {
                return ResizeEdge(static_cast<Edge>(draggingEdge), args.Position) ||
                       UiElement::OnMouseMove(args);
            }
            hoverEdge = -1;
            for (Int32 edge = 0; edge < 4; ++edge)
            {
                const Edge current = static_cast<Edge>(edge);
                if (IsEdgeVisible(current) && SplitterRect(current).Contains(args.Position))
                {
                    hoverEdge = edge;
                    break;
                }
            }
            return UiElement::OnMouseMove(args);
        }

        /// <summary>按下分隔条开始拖动；点击窗格更新 ActivePane。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left) { return UiElement::OnMousePressed(args); }
            for (Int32 edge = 0; edge < 4; ++edge)
            {
                const Edge current = static_cast<Edge>(edge);
                if (IsEdgeVisible(current) && SplitterRect(current).Contains(args.Position))
                {
                    draggingEdge = edge;
                    return true;
                }
            }
            for (Int32 edge = 4; edge >= 0; --edge)
            {
                if (DockPane* pane = slots[static_cast<SizeType>(edge)])
                {
                    if (RectFor(static_cast<Edge>(edge)).Contains(args.Position))
                    {
                        SetActivePane(pane);
                    }
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>释放左键结束分隔条拖动。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>基类处理结果。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseReleased(args);
            if (args.Button == UiMouseButton::Left) { draggingEdge = -1; }
            return handled;
        }

        /// <summary>按鼠标位置调整边缘尺寸。</summary>
        /// <param name="edge">停靠边。</param>
        /// <param name="point">鼠标位置。</param>
        /// <returns>尺寸发生变化返回 true。</returns>
        bool ResizeEdge(Edge edge, const UiPoint& point)
        {
            const UiRect rect = GetFinalRect();
            Int32 size = 0;
            if (edge == Edge::Left) { size = point.X - rect.X; }
            else if (edge == Edge::Right) { size = rect.X + rect.Width - point.X; }
            else if (edge == Edge::Top) { size = point.Y - rect.Y; }
            else if (edge == Edge::Bottom) { size = rect.Y + rect.Height - point.Y; }
            else { return false; }
            const Int32 limit = (edge == Edge::Left || edge == Edge::Right)
                                    ? rect.Width / 2
                                    : rect.Height / 2;
            if (size < 0) { size = 0; }
            if (size > limit) { size = limit; }
            if (size == EdgeSize(edge)) { return false; }
            SetEdgeSize(edge, size);
            return true;
        }

    private:
        DockPane* slots[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
        Int32 edgeSizes[4] = {120, 80, 160, 80};
        bool visibleEdges[4] = {true, true, true, true};
        DockPane* activePane = nullptr;
        Int32 hoverEdge = -1;
        Int32 draggingEdge = -1;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_DOCKING_H
