// ============================================================================
//  第 431 批：TextBox 词级编辑
//  oracle：Ctrl+Left/Right 按词跳跃（先词后空白）、Shift+Ctrl 扩展选区、
//  Ctrl+Backspace/Delete 删除整词并进入撤销历史、只读时拒绝、边界钳制。
// ============================================================================
#include "../ASL/Gui/Gui.h"

static void TestRound431()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体431 / Ctrl+方向词级移动");
    {
        UiSurface surface(240, 60);
        auto* box = new TextBox();
        box->Text = String("hello world foo_bar");
        box->SetCaretIndex(0);
        surface.SetRoot(box);
        surface.SetFocusedElement(box);

        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(box->CaretIndex() == 6);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(box->CaretIndex() == 12);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(box->CaretIndex() == 19);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(box->CaretIndex() == 12);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(box->CaretIndex() == 6);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(box->CaretIndex() == 0);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));   // 已在最左
        CHECK(box->CaretIndex() == 0);

        // Shift+Ctrl 按词扩展选区
        box->SetCaretIndex(12);
        surface.SetInputModifiers(GuiModifierKeys::Control | GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(box->CaretIndex() == 6);
        CHECK(box->SelectionStart() == 6);
        CHECK(box->SelectionLength() == 6);
        CHECK(box->SelectedText() == String("world "));
        surface.SetInputModifiers(GuiModifierKeys::None);
    }

    CHECK_SECTION("本体431 / Ctrl+退格与 Ctrl+删除");
    {
        UiSurface surface(240, 60);
        auto* box = new TextBox();
        box->Text = String("hello world foo_bar");
        surface.SetRoot(box);
        surface.SetFocusedElement(box);

        box->SetCaretIndex(19);
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("hello world "));
        CHECK(box->CaretIndex() == 12);

        CHECK(box->Undo());
        CHECK(box->Text == String("hello world foo_bar"));
        CHECK(box->CaretIndex() == 19);

        box->SetCaretIndex(0);
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::Delete, '\0'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("world foo_bar"));
        CHECK(box->CaretIndex() == 0);

        // 只读：词删除被拒绝
        box->IsReadOnly = true;
        box->SetCaretIndex(box->Text.Length());
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("world foo_bar"));
    }

    CHECK_SECTION("本体431 / 标点与空白边界");
    {
        UiSurface surface(240, 60);
        auto* box = new TextBox();
        box->Text = String("a,b  c");
        box->SetCaretIndex(0);
        surface.SetRoot(box);
        surface.SetFocusedElement(box);

        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(box->CaretIndex() == 2);    // 跳过 "a," 落在 "b"
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(box->CaretIndex() == 5);    // 跳过 "b  " 落在 "c"
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(box->CaretIndex() == 6);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(box->CaretIndex() == 5);
        surface.SetInputModifiers(GuiModifierKeys::None);
    }
}
