// ============================================================================
//  ASL/Gui/GuiWizard.h
//  Wizard —— 多步骤向导：步骤指示器 + 内容区 + 上一步/下一步/取消。
//
//    * 步骤可自带标题、描述与"是否允许前进"标记；
//    * 首步不能再后退，末步点"下一步"触发 Finished；
//    * 键盘：Left/PageUp 后退，Right/PageDown/Enter 前进，Escape 取消；
//    * 点击底部按钮同键盘语义；步骤圆点显示已完成/当前状态。
// ============================================================================
#ifndef ASL_GUI_WIZARD_H
#define ASL_GUI_WIZARD_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>向导中的一个步骤。</summary>
    struct WizardStep
    {
        /// <summary>步骤标题。</summary>
        String Title;
        /// <summary>步骤描述。</summary>
        String Description;
        /// <summary>是否允许点击"下一步"（可由校验逻辑更新）。</summary>
        bool CanAdvance = true;
    };

    /// <summary>向导控件。</summary>
    class Wizard final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Wizard"; }

        /// <summary>步骤列表。</summary>
        Collections::List<WizardStep> Steps;
        /// <summary>当前步骤下标。</summary>
        Int32 CurrentIndex = 0;
        /// <summary>顶部步骤指示器高度。</summary>
        Int32 StepHeaderHeight = 56;
        /// <summary>底部按钮栏高度。</summary>
        Int32 FooterHeight = 56;
        /// <summary>按钮宽度。</summary>
        Int32 ButtonWidth = 96;
        /// <summary>按钮高度。</summary>
        Int32 ButtonHeight = 36;
        /// <summary>控件首选宽度。</summary>
        Int32 PreferredWidth = 560;
        /// <summary>控件首选高度。</summary>
        Int32 PreferredHeight = 360;
        /// <summary>背景色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>顶部指示器底色。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF5F7FAu);
        /// <summary>已完成步骤圆点颜色。</summary>
        Drawing::Color CompletedColor = Drawing::Color::FromArgb(0xFF1E8E3Eu);
        /// <summary>当前步骤圆点颜色。</summary>
        Drawing::Color CurrentColor = Drawing::Color::FromArgb(0xFF1A73E8u);
        /// <summary>未到达步骤圆点颜色。</summary>
        Drawing::Color PendingColor = Drawing::Color::FromArgb(0xFFD0D4D9u);
        /// <summary>标题文字颜色。</summary>
        Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFF202124u);
        /// <summary>描述文字颜色。</summary>
        Drawing::Color DescriptionColor = Drawing::Color::FromArgb(0xFF5F6368u);
        /// <summary>主按钮底色。</summary>
        Drawing::Color PrimaryColor = Drawing::Color::FromArgb(0xFF1A73E8u);
        /// <summary>次按钮底色。</summary>
        Drawing::Color SecondaryColor = Drawing::Color::FromArgb(0xFFE8EAEDu);
        /// <summary>禁用按钮底色。</summary>
        Drawing::Color DisabledColor = Drawing::Color::FromArgb(0xFFF1F3F4u);
        /// <summary>步骤切换通知。</summary>
        DelegateList<void(Wizard&, Int32)> StepChanged;
        /// <summary>完成（末步前进）通知。</summary>
        DelegateList<void(Wizard&)> Finished;
        /// <summary>取消通知。</summary>
        DelegateList<void(Wizard&)> Cancelled;

        /// <summary>构造：默认裁剪内容区。</summary>
        Wizard() { ClipToBounds = true; }

        /// <summary>步骤数量。</summary>
        /// <returns>步骤数。</returns>
        [[nodiscard]] Int32 StepCount() const noexcept
        {
            return static_cast<Int32>(Steps.Count());
        }

        /// <summary>是否处于最后一步。</summary>
        /// <returns>最后一步返回 true。</returns>
        [[nodiscard]] bool IsLastStep() const noexcept
        {
            return StepCount() > 0 && CurrentIndex == StepCount() - 1;
        }

        /// <summary>是否处于第一步。</summary>
        /// <returns>第一步返回 true。</returns>
        [[nodiscard]] bool IsFirstStep() const noexcept { return CurrentIndex <= 0; }

        /// <summary>当前步骤。</summary>
        /// <returns>步骤指针；无步骤返回 nullptr。</returns>
        [[nodiscard]] const WizardStep* CurrentStep() const
        {
            if (CurrentIndex < 0 || CurrentIndex >= StepCount()) { return nullptr; }
            return &Steps[CurrentIndex];
        }

        /// <summary>追加一个步骤。</summary>
        /// <param name="title">标题。</param>
        /// <param name="description">描述。</param>
        /// <returns>新步骤下标。</returns>
        Int32 AddStep(StringView title, StringView description = StringView())
        {
            WizardStep step;
            step.Title = String(title);
            step.Description = String(description);
            Steps.PushBack(std::move(step));
            InvalidateMeasure();
            return StepCount() - 1;
        }

        /// <summary>跳转到指定步骤。</summary>
        /// <param name="index">目标下标。</param>
        /// <returns>发生切换返回 true。</returns>
        bool GoTo(Int32 index)
        {
            if (index < 0 || index >= StepCount()) { return false; }
            if (index == CurrentIndex) { return false; }
            CurrentIndex = index;
            InvalidateVisual();
            (void)StepChanged.Invoke(*this, CurrentIndex);
            return true;
        }

        /// <summary>前进一步；末步触发 Finished。</summary>
        /// <returns>已处理返回 true。</returns>
        bool Next()
        {
            const WizardStep* current = CurrentStep();
            if (current == nullptr || !current->CanAdvance) { return false; }
            if (CurrentIndex + 1 < StepCount()) { return GoTo(CurrentIndex + 1); }
            (void)Finished.Invoke(*this);
            return true;
        }

        /// <summary>后退一步。</summary>
        /// <returns>发生切换返回 true。</returns>
        bool Back()
        {
            if (CurrentIndex <= 0) { return false; }
            return GoTo(CurrentIndex - 1);
        }

        /// <summary>触发取消通知。</summary>
        void Cancel() { (void)Cancelled.Invoke(*this); }

        /// <summary>回到第一步。</summary>
        void Reset()
        {
            CurrentIndex = 0;
            NormalizeIndex();
            InvalidateVisual();
        }

        /// <summary>顶部指示器矩形。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] UiRect HeaderRect() const noexcept
        {
            return UiRect(finalRect.X, finalRect.Y, finalRect.Width, StepHeaderHeight);
        }

        /// <summary>底部按钮栏矩形。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] UiRect FooterRect() const noexcept
        {
            return UiRect(finalRect.X, finalRect.Y + finalRect.Height - FooterHeight,
                          finalRect.Width, FooterHeight);
        }

        /// <summary>内容区矩形。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] UiRect ContentRect() const noexcept
        {
            return UiRect(finalRect.X, finalRect.Y + StepHeaderHeight, finalRect.Width,
                          finalRect.Height - StepHeaderHeight - FooterHeight);
        }

        /// <summary>步骤圆点矩形。</summary>
        /// <param name="index">步骤下标。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect DotRect(Int32 index) const noexcept
        {
            const Int32 count = StepCount();
            if (index < 0 || index >= count || finalRect.Width <= 0) { return UiRect(); }
            const Int32 slot = finalRect.Width / (count + 1);
            const Int32 center = finalRect.X + (index + 1) * slot;
            return UiRect(center - 8, finalRect.Y + StepHeaderHeight / 2 - 8, 16, 16);
        }

        /// <summary>底部按钮矩形。</summary>
        /// <param name="slot">0 = 取消，1 = 上一步，2 = 下一步。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ButtonRect(Int32 slot) const noexcept
        {
            if (slot < 0 || slot > 2) { return UiRect(); }
            const Int32 bottom = finalRect.Y + finalRect.Height - FooterHeight +
                                 (FooterHeight - ButtonHeight) / 2;
            const Int32 offset = finalRect.X + finalRect.Width - 16 -
                                 (3 - slot) * (ButtonWidth + 8);
            return UiRect(offset, bottom, ButtonWidth, ButtonHeight);
        }

        /// <summary>测量：返回首选尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 width = PreferredWidth > 0 ? PreferredWidth : 0;
            const Int32 height = PreferredHeight > 0 ? PreferredHeight : 0;
            return UiSize(width, height);
        }

        /// <summary>排列：记录矩形并钳制当前步骤。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            NormalizeIndex();
        }

        /// <summary>命中测试：控件范围内命中自身。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            return finalRect.Contains(point) ? this : nullptr;
        }

        /// <summary>渲染：背景、步骤指示器、内容与底部按钮。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
            context.FillRoundedRectangle(finalRect, Background, 8);
            const UiRect header = HeaderRect();
            context.FillRectangle(header, HeaderBackground);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            for (Int32 index = 0; index < StepCount(); ++index)
            {
                const UiRect dot = DotRect(index);
                const Drawing::Color color = index < CurrentIndex
                                                 ? CompletedColor
                                                 : (index == CurrentIndex ? CurrentColor
                                                                          : PendingColor);
                context.FillRoundedRectangle(dot, color, 8);
                const StringView title = StringView(Steps[index].Title);
                if (!title.IsEmpty())
                {
                    const Int32 titleWidth = static_cast<Int32>(title.Length()) * 6;
                    context.DrawText(title, dot.X + 8 - titleWidth / 2,
                                     dot.Y + dot.Height + 4,
                                     index == CurrentIndex ? TitleColor : DescriptionColor,
                                     1);
                }
            }
            const WizardStep* step = CurrentStep();
            const UiRect content = ContentRect();
            if (step != nullptr)
            {
                context.DrawText(step->Title.View(), content.X + 24, content.Y + 20,
                                 TitleColor, 2);
                if (!step->Description.IsEmpty())
                {
                    context.DrawText(step->Description.View(), content.X + 24,
                                     content.Y + 20 + textHeight * 2 + 8,
                                     DescriptionColor, 1);
                }
            }
            const UiRect footer = FooterRect();
            context.FillRectangle(UiRect(footer.X, footer.Y, footer.Width, 1),
                                  PendingColor);
            // 取消
            const UiRect cancel = ButtonRect(0);
            context.FillRoundedRectangle(cancel, SecondaryColor, 4);
            DrawCenteredText(context, StringView("取消"), cancel, TitleColor, textHeight);
            // 上一步
            const UiRect back = ButtonRect(1);
            const bool canBack = !IsFirstStep();
            context.FillRoundedRectangle(back, canBack ? SecondaryColor : DisabledColor, 4);
            DrawCenteredText(context, StringView("上一步"), back,
                             canBack ? TitleColor : DescriptionColor, textHeight);
            // 下一步/完成
            const UiRect next = ButtonRect(2);
            const bool canNext = step != nullptr && step->CanAdvance;
            context.FillRoundedRectangle(next, canNext ? PrimaryColor : DisabledColor, 4);
            const StringView nextText(IsLastStep() ? "完成" : "下一步");
            DrawCenteredText(context, nextText, next,
                             canNext ? Drawing::Color::FromArgb(0xFFFFFFFFu)
                                     : DescriptionColor,
                             textHeight);
        }

        /// <summary>鼠标点击：底部三个按钮。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left) { return false; }
            if (!finalRect.Contains(args.Position)) { return false; }
            if (ButtonRect(0).Contains(args.Position))
            {
                Cancel();
                return true;
            }
            if (ButtonRect(1).Contains(args.Position))
            {
                if (!IsFirstStep()) { (void)Back(); }
                return true;
            }
            if (ButtonRect(2).Contains(args.Position))
            {
                (void)Next();
                return true;
            }
            return true;
        }

        /// <summary>键盘：左/PageUp 后退，右/PageDown/Enter 前进，Escape 取消。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || StepCount() == 0) { return false; }
            switch (args.Key)
            {
                case UiKey::Left:
                case UiKey::PageUp:
                    if (IsFirstStep()) { return false; }
                    return Back();
                case UiKey::Right:
                case UiKey::PageDown:
                case UiKey::Enter:
                    return Next();
                case UiKey::Escape:
                    Cancel();
                    return true;
                default:
                    return false;
            }
        }

    private:
        /// <summary>把当前步骤钳制到合法范围。</summary>
        void NormalizeIndex()
        {
            if (StepCount() == 0)
            {
                CurrentIndex = 0;
                return;
            }
            if (CurrentIndex < 0) { CurrentIndex = 0; }
            if (CurrentIndex >= StepCount()) { CurrentIndex = StepCount() - 1; }
        }

        /// <summary>在矩形内居中绘制文本。</summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="text">文本。</param>
        /// <param name="rect">目标矩形。</param>
        /// <param name="color">颜色。</param>
        /// <param name="textHeight">文本高度。</param>
        static void DrawCenteredText(RenderContext& context, StringView text,
                                     const UiRect& rect, const Drawing::Color& color,
                                     Int32 textHeight)
        {
            const Int32 width = static_cast<Int32>(text.Length()) * 6;
            context.DrawText(text, rect.X + (rect.Width - width) / 2,
                             rect.Y + (rect.Height - textHeight) / 2, color, 1);
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WIZARD_H
