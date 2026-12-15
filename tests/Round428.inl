// ============================================================================
//  第 428 批：文本编辑撤销/重做
//  oracle：TextBox/TextEditor 的编辑与删除进入历史、Ctrl+Z/Y/Shift+Z 生效、
//  新编辑清空重做栈、SetText 清空历史、只读时键盘撤销不改写、IsUndoEnabled=false 不记录。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiTextEditor.h"

static void TestRound428()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体428 / TextBox 撤销重做");
    {
        UiSurface surface(240, 80);
        auto* box = new TextBox();
        box->Text = String("abc");
        surface.SetRoot(box);
        surface.SetFocusedElement(box);

        CHECK(!box->CanUndo());
        CHECK(!box->CanRedo());
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(surface.HandleKey(UiKey::None, 'd'));
        CHECK(box->Text == String("abcd"));
        CHECK(box->UndoCount() == 1);

        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(box->Text == String("abc"));
        CHECK(box->UndoCount() == 2);

        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(box->Text == String("abcd"));
        CHECK(box->CaretIndex() == 4);
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(box->Text == String("abc"));
        CHECK(box->CaretIndex() == 3);
        CHECK(box->CanRedo());

        CHECK(surface.HandleKey(UiKey::None, 'y'));
        CHECK(box->Text == String("abcd"));
        CHECK(surface.HandleKey(UiKey::None, 'z'));

        // Ctrl+Shift+Z 也是重做
        surface.SetInputModifiers(GuiModifierKeys::Control | GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("abcd"));

        // 撤销后新编辑清空重做栈
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("abc"));
        CHECK(box->CanRedo());
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(surface.HandleKey(UiKey::None, 'e'));
        CHECK(box->Text == String("abce"));
        CHECK(!box->CanRedo());

        // SetText 清空历史
        box->SetText(String("xyz"));
        CHECK(!box->CanUndo());
        CHECK(!box->CanRedo());
    }

    CHECK_SECTION("本体428 / TextBox 只读与禁用历史");
    {
        UiSurface surface(240, 80);
        auto* box = new TextBox();
        box->Text = String("abc");
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        box->SetCaretIndex(3);
        CHECK(surface.HandleKey(UiKey::None, 'd'));
        CHECK(box->CanUndo());

        box->IsReadOnly = true;
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'z'));   // 消费按键但不改写
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("abcd"));
        box->IsReadOnly = false;

        // 程序化撤销仍可用
        CHECK(box->Undo());
        CHECK(box->Text == String("abc"));
        CHECK(box->Redo());
        CHECK(box->Text == String("abcd"));

        box->IsUndoEnabled = false;
        box->ClearUndoHistory();
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(box->Text == String("abcdz"));
        CHECK(box->UndoCount() == 0);
        CHECK(!box->CanUndo());
        CHECK(!box->Undo());
    }

    CHECK_SECTION("本体428 / TextEditor 撤销重做");
    {
        UiSurface surface(240, 100);
        auto* editor = new TextEditor();
        editor->Text = String("ab");
        editor->CaretIndex = 2;
        surface.SetRoot(editor);
        surface.SetFocusedElement(editor);

        CHECK(!editor->CanUndo());
        CHECK(surface.HandleKey(UiKey::None, 'c'));
        CHECK(editor->Text == String("abc"));
        CHECK(editor->UndoCount() == 1);

        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(editor->Text == String("ab"));
        CHECK(editor->UndoCount() == 2);

        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(editor->Text == String("abc"));
        CHECK(editor->CaretIndex == 3);
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(editor->Text == String("ab"));
        CHECK(editor->CanRedo());
        CHECK(surface.HandleKey(UiKey::None, 'y'));
        CHECK(editor->Text == String("abc"));
        surface.SetInputModifiers(GuiModifierKeys::None);

        // 选区删除入栈
        editor->SelectAll();
        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(editor->Text.IsEmpty());
        CHECK(editor->Undo());
        CHECK(editor->Text == String("abc"));

        // 新编辑清空重做
        editor->CaretIndex = 3;
        editor->SelectionAnchor = -1;
        CHECK(surface.HandleKey(UiKey::None, 'd'));
        CHECK(editor->Text == String("abcd"));
        CHECK(!editor->CanRedo());

        // 公开 DeleteSelection 也记录历史
        editor->SelectAll();
        CHECK(editor->DeleteSelection());
        CHECK(editor->Text.IsEmpty());
        CHECK(editor->Undo());
        CHECK(editor->Text == String("abcd"));

        // 禁用历史后不再记录
        editor->ClearUndoHistory();
        editor->IsUndoEnabled = false;
        CHECK(surface.HandleKey(UiKey::None, 'e'));
        CHECK(editor->Text == String("abcde"));
        CHECK(!editor->CanUndo());
        CHECK(!editor->Undo());
    }
}
