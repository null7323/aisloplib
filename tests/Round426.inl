// ============================================================================
//  第 426 批：TextBox 选区/剪贴板/只读/占位提示 + PasswordBox 焦点
//  oracle：选区钳制与替换插入、Shift 扩展、Ctrl+A/C/X/V、MaxLength 截断、
//  只读不改写、鼠标按字符边界定位；PasswordBox 参与 Tab 导航并可编辑。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInputControls.h"

static void TestRound426()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体426 / 选区 API");
    {
        TextBox box;
        box.Text = String("hello world");
        box.SetCaretIndex(5);
        CHECK(box.CaretIndex() == 5);
        CHECK(!box.HasSelection());

        box.Select(0, 5);
        CHECK(box.SelectionStart() == 0);
        CHECK(box.SelectionLength() == 5);
        CHECK(box.SelectedText() == String("hello"));

        box.SetCaretIndex(99);
        CHECK(box.CaretIndex() == 11);
        CHECK(!box.HasSelection());

        // 越界钳制到串尾
        box.Select(8, 99);
        CHECK(box.SelectionStart() == 8);
        CHECK(box.SelectionLength() == 3);

        box.SelectAll();
        CHECK(box.SelectionLength() == 11);
        box.ClearSelection();
        CHECK(!box.HasSelection());
        CHECK(box.CaretIndex() == 11);
    }

    CHECK_SECTION("本体426 / 键盘选区与剪贴板");
    {
        TextBox::ClipboardText.Clear();
        UiSurface surface(200, 80);
        auto* box = new TextBox();
        box->Text = String("abcdef");
        surface.SetRoot(box);
        surface.SetFocusedElement(box);
        CHECK(box->HasFocus);

        // Shift+Right 从 0 扩展到 2
        box->SetCaretIndex(0);
        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->SelectionLength() == 2);
        CHECK(box->CaretIndex() == 2);

        // 输入字符替换选区
        CHECK(surface.HandleKey(UiKey::None, 'X'));
        CHECK(box->Text == String("Xcdef"));
        CHECK(box->CaretIndex() == 1);
        CHECK(!box->HasSelection());

        // Ctrl+A 全选
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'a'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->SelectionLength() == 5);

        // Ctrl+C 复制；End 收拢选区；Ctrl+V 粘贴
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'c'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(TextBox::ClipboardText == String("Xcdef"));

        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(!box->HasSelection());
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'v'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("XcdefXcdef"));
        CHECK(box->CaretIndex() == 10);

        // Ctrl+X 剪切选区
        box->Select(0, 5);
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'x'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->Text == String("Xcdef"));
        CHECK(TextBox::ClipboardText == String("Xcdef"));
        CHECK(box->CaretIndex() == 0);

        // Backspace 优先删除选区
        box->Select(0, 5);
        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(box->Text.IsEmpty());
        CHECK(!box->HasSelection());
    }

    CHECK_SECTION("本体426 / 只读与 MaxLength");
    {
        TextBox::ClipboardText.Clear();
        UiSurface surface(200, 80);
        auto* box = new TextBox();
        box->Text = String("abc");
        box->IsReadOnly = true;
        surface.SetRoot(box);
        surface.SetFocusedElement(box);

        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(box->Text == String("abc"));
        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(box->Text == String("abc"));
        CHECK(surface.HandleKey(UiKey::Delete, '\0'));
        CHECK(box->Text == String("abc"));

        // 只读仍可复制
        box->SelectAll();
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'c'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(TextBox::ClipboardText == String("abc"));

        // 选区替换在 MaxLength 内按“替换后的长度”判断
        box->IsReadOnly = false;
        box->MaxLength = 3;
        box->SelectAll();
        CHECK(surface.HandleKey(UiKey::None, 'Q'));
        CHECK(box->Text == String("Q"));
        CHECK(box->CaretIndex() == 1);

        box->SetText(String("QRS"));
        CHECK(surface.HandleKey(UiKey::None, 'T'));
        CHECK(box->Text == String("QRS"));
    }

    CHECK_SECTION("本体426 / 占位提示与粘贴截断");
    {
        TextBox::ClipboardText.Clear();
        TextBox solo;
        solo.Placeholder = String("Search");
        const UiSize measured = solo.MeasureOverride(UiSize(500, 100));
        CHECK(measured.Width >= 60 + solo.Padding.Horizontal());
        CHECK(measured.Height > 0);

        UiSurface surface(200, 80);
        auto* target = new TextBox();
        target->MaxLength = 4;
        surface.SetRoot(target);
        surface.SetFocusedElement(target);
        TextBox::ClipboardText = String("abcdef");
        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'v'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(target->Text == String("abcd"));
        CHECK(target->CaretIndex() == 4);
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(target->Text == String("abcd"));
    }

    CHECK_SECTION("本体426 / 鼠标定位与拖拽选择");
    {
        UiSurface surface(200, 60);
        auto* box = new TextBox();
        box->Text = String("abc");
        surface.SetRoot(box);
        surface.Render();

        const UiRect rect = box->GetFinalRect();
        const Int32 textX = rect.X + box->Padding.Left;
        // 点阵字体前进量 6："abc" 的边界为 0/5/10/16
        CHECK(surface.HandleMousePressed(textX + 10, rect.Y + 6, UiMouseButton::Left));
        CHECK(box->CaretIndex() == 2);
        CHECK(box->HasFocus);

        // 向左拖到起点附近：选区 [0,2)
        CHECK(surface.HandleMouseMove(textX + 1, rect.Y + 6));
        CHECK(box->SelectionStart() == 0);
        CHECK(box->SelectionLength() == 2);
        CHECK(surface.HandleMouseReleased(textX + 1, rect.Y + 6, UiMouseButton::Left));
    }

    CHECK_SECTION("本体426 / PasswordBox 焦点与占位提示");
    {
        UiSurface surface(200, 80);
        auto* panel = new StackPanel();
        auto* box = new PasswordBox();
        box->Placeholder = String("Password");
        panel->AddChild(box);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(box->IsFocusable());
        CHECK(box->MeasureOverride(UiSize(300, 80)).Width >= 60 + box->Padding.Horizontal());

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == box);
        CHECK(box->HasFocus);
        CHECK(box->BorderBrush == box->FocusBorder);

        CHECK(surface.HandleKey(UiKey::None, 'x'));
        CHECK(box->Text == String("x"));
        CHECK(box->CaretIndex() == 1);

        surface.SetFocusedElement(nullptr);
        CHECK(!box->HasFocus);
    }
}
