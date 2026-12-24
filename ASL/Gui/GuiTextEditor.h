#pragma once

// ============================================================================
//  ASL/Gui/GuiTextEditor.h
//  多行文本编辑器：插入点、选区、内建剪贴板、硬换行滚动
//
//  与 WPF TextBox（AcceptsReturn=True）的对应
//  --------------------------------------------------------------------------
//  * CaretIndex        ≈ SelectionStart + CaretIndex（这里是字节偏移，UTF-8 安全）
//  * SelectionAnchor   ≈ 选区锚点；-1 表示没有选区
//  * Ctrl+C/X/V/A      ≈ 复制/剪切/粘贴/全选；剪贴板为进程内共享
//  * Home/End          ≈ 行首/行尾；Ctrl+Home/End ≈ 全文首尾
//  * Up/Down           ≈ 按硬换行移动（不做软换行，避免列位置漂移）
//
//  边界
//  --------------------------------------------------------------------------
//  * 只做硬换行（'\n'），不做自动折行；超宽行用水平滚动查看（ScrollX）；
//  * 不支持富文本、双向文本、输入法组合串（IME 组合需要宿主消息配合）；
//  * 光标按字节索引移动，但始终停在 UTF-8 码点边界。
// ============================================================================

#include "Gui.h"
#include "GuiTextLayout.h"
#include "GuiFontFamily.h"

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Gui
{
    /// <summary>多行文本编辑器。</summary>
    class TextEditor : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TextEditor"; }

        /// <summary>文本内容。</summary>
        String Text;
        /// <summary>插入点（字节偏移，0..Text.Length()）。</summary>
        Int32 CaretIndex = 0;
        /// <summary>选区锚点；-1 表示没有选区。</summary>
        Int32 SelectionAnchor = -1;
        /// <summary>只读。</summary>
        bool IsReadOnly = false;
        /// <summary>是否记录撤销历史（对应 WPF IsUndoEnabled）。</summary>
        bool IsUndoEnabled = true;
        /// <summary>整数倍缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>显式字体；为空时用 RenderContext 的字体源。</summary>
        const IGuiFontFace* Font = nullptr;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>选区底色。</summary>
        Drawing::Color SelectionBackground = Drawing::Color::FromArgb(0xFF264F78u);
        /// <summary>内边距。</summary>
        Int32 Padding = 6;
        /// <summary>垂直滚动行数（以硬换行行的整行为单位）。</summary>
        Int32 ScrollLines = 0;
        /// <summary>水平滚动像素。</summary>
        Int32 ScrollX = 0;
        /// <summary>进程内剪贴板（跨编辑器共享，模拟系统剪贴板）。</summary>
        static inline String ClipboardText;

        /// <summary>获得焦点（可编辑控件需要）。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>焦点变化：记录状态用于绘制插入点。</summary>
        /// <param name="focused">是否获得焦点。</param>
        void OnFocusChanged(bool focused) override { hasFocus = focused; }

        /// <summary>计算行数（硬换行）。</summary>
        [[nodiscard]] Int32 LineCount() const
        {
            Int32 count = 1;
            const SizeType TextLength = Text.Length();
            for (SizeType i = 0; i < TextLength; ++i)
            {
                if (Text[i] == '\n') { ++count; }
            }
            return count;
        }

        /// <summary>取选区文本（无序锚点也能正确返回）。</summary>
        [[nodiscard]] String SelectedText() const
        {
            if (!HasSelection()) { return String(); }
            const Int32 start = SelectionStart();
            const Int32 end = SelectionEnd();
            return String(StringView(Text.Data() + static_cast<SizeType>(start),
                                     static_cast<SizeType>(end - start)));
        }

        /// <summary>是否有选区。</summary>
        [[nodiscard]] bool HasSelection() const noexcept
        {
            return SelectionAnchor >= 0 && SelectionAnchor != CaretIndex;
        }

        /// <summary>选区起点（较小的一端）。</summary>
        [[nodiscard]] Int32 SelectionStart() const noexcept
        {
            return SelectionAnchor < CaretIndex ? SelectionAnchor : CaretIndex;
        }

        /// <summary>选区终点（较大的一端）。</summary>
        [[nodiscard]] Int32 SelectionEnd() const noexcept
        {
            return SelectionAnchor < CaretIndex ? CaretIndex : SelectionAnchor;
        }

        /// <summary>全选。</summary>
        void SelectAll()
        {
            SelectionAnchor = 0;
            CaretIndex = static_cast<Int32>(Text.Length());
        }

        /// <summary>清空选区（插入点留在原处）。</summary>
        void ClearSelection() noexcept { SelectionAnchor = -1; }

        /// <summary>删除选区（记录撤销历史），返回是否删除了内容。</summary>
        bool DeleteSelection()
        {
            if (!HasSelection()) { return false; }
            RecordHistory();
            return DeleteSelectionCore();
        }

        /// <summary>在插入点插入文本（有选区时先替换）。</summary>
        /// <param name="value">待插入文本。</param>
        void InsertText(const StringView& value)
        {
            if (IsReadOnly || value.IsEmpty()) { return; }
            RecordHistory();
            (void)DeleteSelectionCore();
            const SizeType offset = ClampIndex(CaretIndex);
            String result;
            result.Append(StringView(Text.Data(), offset));
            result.Append(value);
            result.Append(StringView(Text.Data() + offset, Text.Length() - offset));
            Text = std::move(result);
            CaretIndex = static_cast<Int32>(offset + value.Length());
            SelectionAnchor = -1;
            InvalidateMeasure();
        }

        /// <summary>插入换行。</summary>
        void InsertNewLine() { InsertText(StringView("\n")); }

        /// <summary>删除插入点前的一个码点（或选区）。</summary>
        void Backspace()
        {
            if (IsReadOnly) { return; }
            if (HasSelection())
            {
                RecordHistory();
                (void)DeleteSelectionCore();
                return;
            }
            if (CaretIndex <= 0) { return; }
            RecordHistory();
            const Int32 previous = PreviousIndex(CaretIndex);
            RemoveRange(previous, CaretIndex);
            CaretIndex = previous;
            InvalidateMeasure();
        }

        /// <summary>删除插入点后的一个码点（或选区）。</summary>
        void DeleteForward()
        {
            if (IsReadOnly) { return; }
            if (HasSelection())
            {
                RecordHistory();
                (void)DeleteSelectionCore();
                return;
            }
            if (CaretIndex >= static_cast<Int32>(Text.Length())) { return; }
            RecordHistory();
            const Int32 next = NextIndex(CaretIndex);
            RemoveRange(CaretIndex, next);
            InvalidateMeasure();
        }

        /// <summary>复制选区到内建剪贴板。</summary>
        /// <returns>有选区返回 true。</returns>
        bool Copy()
        {
            if (!HasSelection()) { return false; }
            ClipboardText = SelectedText();
            return true;
        }

        /// <summary>剪切选区。</summary>
        /// <returns>有选区返回 true。</returns>
        bool Cut()
        {
            if (IsReadOnly || !Copy()) { return false; }
            RecordHistory();
            (void)DeleteSelectionCore();
            return true;
        }

        /// <summary>粘贴内建剪贴板。</summary>
        /// <returns>剪贴板非空且成功插入返回 true。</returns>
        bool Paste()
        {
            if (IsReadOnly || ClipboardText.IsEmpty()) { return false; }
            InsertText(ClipboardText.View());
            return true;
        }

        // ---- 撤销 / 重做（对应 WPF TextBoxBase.Undo/Redo/CanUndo/CanRedo） ----

        /// <summary>是否有可撤销的编辑。</summary>
        [[nodiscard]] bool CanUndo() const noexcept { return IsUndoEnabled && history.CanUndo(); }

        /// <summary>是否有可重做的编辑。</summary>
        [[nodiscard]] bool CanRedo() const noexcept { return IsUndoEnabled && history.CanRedo(); }

        /// <summary>撤销一步，恢复文本与插入点。</summary>
        /// <returns>发生恢复返回 true。</returns>
        bool Undo()
        {
            if (!IsUndoEnabled) { return false; }
            SizeType caret = CaretIndex < 0 ? 0 : static_cast<SizeType>(CaretIndex);
            if (!history.Undo(Text, caret)) { return false; }
            CaretIndex = static_cast<Int32>(caret);
            SelectionAnchor = -1;
            InvalidateMeasure();
            return true;
        }

        /// <summary>重做一步，恢复文本与插入点。</summary>
        /// <returns>发生恢复返回 true。</returns>
        bool Redo()
        {
            if (!IsUndoEnabled) { return false; }
            SizeType caret = CaretIndex < 0 ? 0 : static_cast<SizeType>(CaretIndex);
            if (!history.Redo(Text, caret)) { return false; }
            CaretIndex = static_cast<Int32>(caret);
            SelectionAnchor = -1;
            InvalidateMeasure();
            return true;
        }

        /// <summary>清空撤销与重做历史。</summary>
        void ClearUndoHistory() noexcept { history.Clear(); }

        /// <summary>当前可撤销步数。</summary>
        [[nodiscard]] SizeType UndoCount() const noexcept { return history.UndoCount(); }

        /// <summary>当前可重做步数。</summary>
        [[nodiscard]] SizeType RedoCount() const noexcept { return history.RedoCount(); }

        /// <summary>测量：按硬换行行数 × 行高，宽度取最宽行。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 lineHeight = GuiTextMeasure::LineHeight(ResolveFace(), FontScale);
            return UiSize(DesiredWidth > 0 ? DesiredWidth : (available.Width > 0 ? available.Width : 200),
                          static_cast<Int32>(LineCount()) * lineHeight + Padding * 2);
        }

        /// <summary>
        /// 当前生效字体：显式字体 + 界面字体回退。
        /// </summary>
        /// <returns>字体；两者都没有时为空（调用方回退到内嵌点阵）。</returns>
        /// <remarks>
        /// 编辑器常用等宽字体，而等宽字体通常没有中文；不挂回退的话
        /// 中文会变成 '?'，测量和绘制也会各用一套宽度。
        /// </remarks>
        [[nodiscard]] const IGuiFontFace* ResolveFace() const
        {
            const IGuiFontFace* fallback = GuiFontMetrics::Face();
            if (Font == nullptr || Font == fallback) { return fallback; }
            effectiveChain.Clear();
            effectiveChain.Add(Font);
            effectiveChain.Add(fallback);
            return effectiveChain.Count() > 0 ? &effectiveChain : nullptr;
        }

        /// <summary>渲染：选区底色 + 文本 + 插入点。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const IGuiFontFace* face = ResolveFace() != nullptr ? ResolveFace()
                                                              : context.LogicalFontFace();
            const Int32 lineHeight = GuiTextMeasure::LineHeight(face, FontScale);
            const Int32 originX = finalRect.X + Padding - ScrollX;
            const Int32 originY = finalRect.Y + Padding;
            const Int32 visibleLines = finalRect.Height > 0 ? (finalRect.Height - Padding * 2) / lineHeight
                                                           : 1;

            context.PushClip(UiRect(finalRect.X + Padding, finalRect.Y + Padding,
                                    finalRect.Width - Padding * 2,
                                    finalRect.Height - Padding * 2));

            // 逐行绘制（从 ScrollLines 开始）
            Int32 lineIndex = 0;
            SizeType lineStart = 0;
            for (SizeType i = 0; i <= Text.Length(); ++i)
            {
                const bool last = i == Text.Length();
                if (!last && Text[i] != '\n') { continue; }
                const SizeType lineEnd = i;
                if (lineIndex >= ScrollLines && lineIndex - ScrollLines < visibleLines)
                {
                    const Int32 y = originY + (lineIndex - ScrollLines) * lineHeight;
                    const Int32 x = originX;
                    const SizeType length = lineEnd - lineStart;
                    const StringView lineText(Text.Data() + lineStart, length);

                    // 选区：与本行求交后画底色
                    if (HasSelection())
                    {
                        const Int32 selectionStart = SelectionStart();
                        const Int32 selectionEnd = SelectionEnd();
                        const Int32 from = static_cast<Int32>(lineStart) > selectionStart
                                               ? static_cast<Int32>(lineStart)
                                               : selectionStart;
                        const Int32 to = static_cast<Int32>(lineEnd) < selectionEnd
                                             ? static_cast<Int32>(lineEnd)
                                             : selectionEnd;
                        if (from < to)
                        {
                            const Int32 before = GuiTextMeasure::Width(
                                face, StringView(Text.Data() + lineStart,
                                                 static_cast<SizeType>(from - static_cast<Int32>(lineStart))),
                                FontScale);
                            const Int32 width = GuiTextMeasure::Width(
                                face, StringView(Text.Data() + from, static_cast<SizeType>(to - from)),
                                FontScale);
                            context.FillRectangle(UiRect(x + before, y, width, lineHeight),
                                                  SelectionBackground);
                        }
                    }
                    context.DrawTextWith(face, lineText, x, y, Foreground, FontScale);
                }
                lineIndex += 1;
                lineStart = i + 1;
                if (lineIndex - ScrollLines >= visibleLines && i + 1 < Text.Length()) { break; }
            }

            // 插入点
            if (hasFocus)
            {
                const Int32 caretLine = LineOfIndex(CaretIndex);
                if (caretLine >= ScrollLines && caretLine - ScrollLines < visibleLines)
                {
                    const SizeType caretStart = LineStartOf(caretLine);
                    const Int32 caretX = originX + GuiTextMeasure::Width(
                        face, StringView(Text.Data() + caretStart,
                                         static_cast<SizeType>(CaretIndex) - caretStart),
                        FontScale);
                    const Int32 caretY = originY + (caretLine - ScrollLines) * lineHeight;
                    context.FillRectangle(UiRect(caretX, caretY, 1, lineHeight), Foreground);
                }
            }
            context.PopClip();
        }

        /// <summary>鼠标按下：按位置定位插入点；Shift 扩展选区。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const IGuiFontFace* face = ResolveFace();
            const Int32 lineHeight = GuiTextMeasure::LineHeight(face, FontScale);
            const Int32 localY = args.Position.Y - finalRect.Y - Padding;
            Int32 line = ScrollLines + (lineHeight > 0 ? localY / lineHeight : 0);
            if (line < 0) { line = 0; }
            if (line >= LineCount()) { line = LineCount() - 1; }
            const Int32 index = IndexAt(line, args.Position.X - finalRect.X - Padding + ScrollX, face);
            if (HasModifier(args.Modifiers, GuiModifierKeys::Shift))
            {
                if (SelectionAnchor < 0) { SelectionAnchor = CaretIndex; }
            }
            else
            {
                SelectionAnchor = -1;
            }
            CaretIndex = index;
            selecting = true;
            return true;
        }

        /// <summary>鼠标移动：拖选。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            if (!selecting) { return false; }
            const IGuiFontFace* face = ResolveFace();
            const Int32 lineHeight = GuiTextMeasure::LineHeight(face, FontScale);
            const Int32 localY = args.Position.Y - finalRect.Y - Padding;
            Int32 line = ScrollLines + (lineHeight > 0 ? localY / lineHeight : 0);
            if (line < 0) { line = 0; }
            if (line >= LineCount()) { line = LineCount() - 1; }
            if (SelectionAnchor < 0) { SelectionAnchor = CaretIndex; }
            CaretIndex = IndexAt(line, args.Position.X - finalRect.X - Padding + ScrollX, face);
            return true;
        }

        /// <summary>鼠标释放：结束拖选。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            (void)args;
            selecting = false;
            if (SelectionAnchor == CaretIndex) { SelectionAnchor = -1; }
            return true;
        }

        /// <summary>键盘编辑与导航。</summary>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            const bool shift = HasModifier(args.Modifiers, GuiModifierKeys::Shift);
            const bool control = HasModifier(args.Modifiers, GuiModifierKeys::Control);
            const auto extend = [&](Int32 target)
            {
                if (shift)
                {
                    if (SelectionAnchor < 0) { SelectionAnchor = CaretIndex; }
                }
                else
                {
                    SelectionAnchor = -1;
                }
                CaretIndex = static_cast<Int32>(ClampIndex(target));
            };

            if (control)
            {
                if (args.Character == 'c' || args.Character == 'C') { return Copy(); }
                if (args.Character == 'x' || args.Character == 'X') { return Cut(); }
                if (args.Character == 'v' || args.Character == 'V') { return Paste(); }
                if (args.Character == 'a' || args.Character == 'A') { SelectAll(); return true; }
                if (args.Character == 'z' || args.Character == 'Z') { return shift ? Redo() : Undo(); }
                if (args.Character == 'y' || args.Character == 'Y') { return Redo(); }
            }

            switch (args.Key)
            {
            case UiKey::Backspace: Backspace(); return true;
            case UiKey::Delete: DeleteForward(); return true;
            case UiKey::Left: extend(PreviousIndex(CaretIndex)); return true;
            case UiKey::Right: extend(NextIndex(CaretIndex)); return true;
            case UiKey::Home:
                extend(control ? 0 : static_cast<Int32>(LineStartOf(LineOfIndex(CaretIndex))));
                return true;
            case UiKey::End:
                extend(control ? static_cast<Int32>(Text.Length())
                               : static_cast<Int32>(LineEndOf(LineOfIndex(CaretIndex))));
                return true;
            case UiKey::Up:
            {
                const Int32 line = LineOfIndex(CaretIndex);
                if (line <= 0) { extend(0); return true; }
                const SizeType start = LineStartOf(line - 1);
                const SizeType end = LineEndOf(line - 1);
                const Int32 column = CaretIndex - static_cast<Int32>(LineStartOf(line));
                const Int32 target = static_cast<Int32>(start) +
                                     (column < static_cast<Int32>(end - start) ? column
                                                                               : static_cast<Int32>(end - start));
                extend(target);
                EnsureCaretVisible();
                return true;
            }
            case UiKey::Down:
            {
                const Int32 line = LineOfIndex(CaretIndex);
                if (line + 1 >= LineCount()) { extend(static_cast<Int32>(Text.Length())); return true; }
                const SizeType start = LineStartOf(line + 1);
                const SizeType end = LineEndOf(line + 1);
                const Int32 column = CaretIndex - static_cast<Int32>(LineStartOf(line));
                const Int32 target = static_cast<Int32>(start) +
                                     (column < static_cast<Int32>(end - start) ? column
                                                                               : static_cast<Int32>(end - start));
                extend(target);
                EnsureCaretVisible();
                return true;
            }
            case UiKey::Enter:
                if (IsReadOnly) { return false; }
                InsertNewLine();
                EnsureCaretVisible();
                return true;
            default:
                break;
            }

            if (args.Character != '\0' && !control)
            {
                char buffer[5] = {args.Character, '\0', '\0', '\0', '\0'};
                InsertText(StringView(buffer, 1));
                EnsureCaretVisible();
                return true;
            }
            return false;
        }

    private:
        /// <summary>把字节索引夹到 [0, Length] 的码点边界。</summary>
        [[nodiscard]] SizeType ClampIndex(Int32 index) const noexcept
        {
            if (index < 0) { return 0; }
            const SizeType length = Text.Length();
            if (static_cast<SizeType>(index) >= length) { return length; }
            return static_cast<SizeType>(index);
        }

        /// <summary>当前修饰键（由 UiSurface 在派发前写入）。</summary>
        GuiModifierKeys inputModifiers = GuiModifierKeys::None;

    public:
        /// <summary>设置当前修饰键（UiSurface 在按键前调用）。</summary>
        /// <param name="value">修饰键。</param>
        void SetInputModifiers(GuiModifierKeys value) noexcept { inputModifiers = value; }

    private:
        /// <summary>删除选区（不记录历史）。</summary>
        /// <returns>删除了内容返回 true。</returns>
        bool DeleteSelectionCore()
        {
            if (!HasSelection()) { return false; }
            const Int32 start = SelectionStart();
            const Int32 end = SelectionEnd();
            RemoveRange(start, end);
            CaretIndex = start;
            SelectionAnchor = -1;
            InvalidateMeasure();
            return true;
        }

        /// <summary>记录修改前的状态（IsUndoEnabled 关闭时跳过）。</summary>
        void RecordHistory()
        {
            if (!IsUndoEnabled) { return; }
            history.Record(Text, CaretIndex < 0 ? 0 : static_cast<SizeType>(CaretIndex));
        }

        /// <summary>删除 [start, end) 字节区间。</summary>
        void RemoveRange(Int32 start, Int32 end)
        {
            const SizeType from = ClampIndex(start);
            const SizeType to = ClampIndex(end);
            if (to <= from) { return; }
            String result;
            result.Append(StringView(Text.Data(), from));
            result.Append(StringView(Text.Data() + to, Text.Length() - to));
            Text = std::move(result);
        }

        /// <summary>前一个码点的字节位置。</summary>
        [[nodiscard]] Int32 PreviousIndex(Int32 index) const noexcept
        {
            if (index <= 0) { return 0; }
            SizeType position = static_cast<SizeType>(index) - 1;
            while (position > 0 &&
                   (static_cast<unsigned char>(Text[position]) & 0xC0u) == 0x80u)
            {
                --position;
            }
            return static_cast<Int32>(position);
        }

        /// <summary>后一个码点的字节位置。</summary>
        [[nodiscard]] Int32 NextIndex(Int32 index) const noexcept
        {
            const SizeType length = Text.Length();
            if (index < 0) { return 0; }
            SizeType position = static_cast<SizeType>(index);
            if (position >= length) { return static_cast<Int32>(length); }
            ++position;
            while (position < length && (static_cast<unsigned char>(Text[position]) & 0xC0u) == 0x80u)
            {
                ++position;
            }
            return static_cast<Int32>(position);
        }

        /// <summary>字节索引所在行号。</summary>
        [[nodiscard]] Int32 LineOfIndex(Int32 index) const noexcept
        {
            const SizeType limit = ClampIndex(index);
            Int32 line = 0;
            for (SizeType i = 0; i < limit && i < Text.Length(); ++i)
            {
                if (Text[i] == '\n') { ++line; }
            }
            return line;
        }

        /// <summary>某行的起始字节。</summary>
        [[nodiscard]] SizeType LineStartOf(Int32 line) const noexcept
        {
            if (line <= 0) { return 0; }
            Int32 current = 0;
            const SizeType TextLength = Text.Length();
            for (SizeType i = 0; i < TextLength; ++i)
            {
                if (Text[i] != '\n') { continue; }
                ++current;
                if (current == line) { return i + 1; }
            }
            return Text.Length();
        }

        /// <summary>某行的结束字节（不含换行符）。</summary>
        [[nodiscard]] SizeType LineEndOf(Int32 line) const noexcept
        {
            const SizeType start = LineStartOf(line);
            for (SizeType i = start; i < Text.Length(); ++i)
            {
                if (Text[i] == '\n') { return i; }
            }
            return Text.Length();
        }

        /// <summary>按行与行内 X 像素求最近插入点。</summary>
        [[nodiscard]] Int32 IndexAt(Int32 line, Int32 localX, const IGuiFontFace* face) const
        {
            const SizeType start = LineStartOf(line);
            const SizeType end = LineEndOf(line);
            Int32 bestIndex = static_cast<Int32>(start);
            Int32 bestDistance = localX < 0 ? -localX : localX;
            SizeType index = start;
            while (index <= end)
            {
                const Int32 width = GuiTextMeasure::Width(
                    face, StringView(Text.Data() + start, index - start), FontScale);
                const Int32 distance = width > localX ? width - localX : localX - width;
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    bestIndex = static_cast<Int32>(index);
                }
                if (index >= end) { break; }
                index = static_cast<SizeType>(NextIndex(static_cast<Int32>(index)));
            }
            return bestIndex;
        }

        /// <summary>让插入点所在行进入可视区。</summary>
        void EnsureCaretVisible()
        {
            const Int32 line = LineOfIndex(CaretIndex);
            if (line < ScrollLines) { ScrollLines = line; }
            const Int32 lineHeight = GuiTextMeasure::LineHeight(Font, FontScale);
            const Int32 visible = finalRect.Height > 0
                                      ? (finalRect.Height - Padding * 2) / (lineHeight > 0 ? lineHeight : 1)
                                      : 1;
            if (line - ScrollLines >= visible && visible > 0)
            {
                ScrollLines = line - visible + 1;
            }
        }

        bool selecting = false;
        bool hasFocus = false;
        /// <summary>撤销历史（记录修改前文本与插入点）。</summary>
        TextEditHistory history;
        /// <summary>显式字体 + 界面字体的临时回退链（渲染/测量时重建）。</summary>
        mutable FontFallbackChain effectiveChain;
    };
}  // namespace ASL::Gui
