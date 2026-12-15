// ============================================================================
//  第 489 批：ComboBox 可编辑模式
//  oracle：BeginEdit 装入选中项、字符/退格/光标编辑、Enter 提交并精确匹配
//  条目、未匹配时清空选中但保留文本、只读拒绝改写、非编辑态行为不变。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound489()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体489 / 编辑与提交匹配项");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        combo->Items.PushBack(String("Apple"));
        combo->Items.PushBack(String("Banana"));
        combo->SetSelectedIndex(0);
        combo->BeginEdit();
        CHECK(combo->EditText == String("Apple"));
        CHECK(combo->CaretIndex() == 5);

        surface.SetRoot(combo);
        surface.SetFocusedElement(combo);
        CHECK(combo->HasFocus);

        int selected = -2;
        String submitted;
        combo->SelectionChanged = [&](ComboBox&, Int32 index) { selected = index; };
        combo->TextSubmitted = [&](ComboBox&, const String& text) { submitted = text; };

        // 全选替换：先退格清空，再输入 Banana
        for (int i = 0; i < 5; ++i) { CHECK(surface.HandleKey(UiKey::Backspace, '\0')); }
        CHECK(combo->EditText.IsEmpty());
        CHECK(combo->CaretIndex() == 0);
        const char* word = "Banana";
        for (int i = 0; i < 6; ++i) { CHECK(surface.HandleKey(UiKey::None, word[i])); }
        CHECK(combo->EditText == String("Banana"));
        CHECK(combo->CaretIndex() == 6);

        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(combo->SelectedIndex == 1);
        CHECK(submitted == String("Banana"));
        CHECK(!combo->IsDropDownOpen);
        CHECK(selected == 1);
    }

    CHECK_SECTION("本体489 / 自定义文本与光标编辑");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        combo->Items.PushBack(String("Apple"));
        combo->BeginEdit();
        surface.SetRoot(combo);
        surface.SetFocusedElement(combo);

        String submitted;
        combo->TextSubmitted = [&](ComboBox&, const String& text) { submitted = text; };

        CHECK(surface.HandleKey(UiKey::None, 'X'));
        CHECK(surface.HandleKey(UiKey::None, 'Y'));
        CHECK(combo->EditText == String("XY"));
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(combo->CaretIndex() == 1);
        CHECK(surface.HandleKey(UiKey::None, 'Z'));
        CHECK(combo->EditText == String("XZY"));
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(combo->CaretIndex() == 0);
        CHECK(surface.HandleKey(UiKey::Delete, '\0'));
        CHECK(combo->EditText == String("ZY"));
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(combo->CaretIndex() == 2);

        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(combo->SelectedIndex == -1);
        CHECK(submitted == String("ZY"));
        CHECK(combo->EditText == String("ZY"));   // 未匹配仍保留输入
    }

    CHECK_SECTION("本体489 / 只读与非编辑态");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        combo->Items.PushBack(String("Apple"));
        combo->SetSelectedIndex(0);
        combo->BeginEdit();
        combo->IsReadOnly = true;
        surface.SetRoot(combo);
        surface.SetFocusedElement(combo);

        CHECK(!surface.HandleKey(UiKey::None, 'x'));
        CHECK(combo->EditText == String("Apple"));
        CHECK(!surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(combo->EditText == String("Apple"));

        auto* plain = new ComboBox();
        plain->Items.PushBack(String("One"));
        plain->Items.PushBack(String("Two"));
        plain->SetSelectedIndex(0);
        UiSurface second(240, 60);
        second.SetRoot(plain);
        second.SetFocusedElement(plain);
        // 非编辑态现在有 type-ahead：字母被消费但不改变选中
        CHECK(second.HandleKey(UiKey::None, 'q'));
        CHECK(plain->SelectedIndex == 0);
        CHECK(plain->TypeAheadBuffer.IsEmpty());
        CHECK(!plain->IsEditable);
    }

    CHECK_SECTION("本体489 / 点击定位编辑光标");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        combo->Items.PushBack(String("Apple"));
        combo->BeginEdit();
        combo->SetEditText(String("abcdef"));
        surface.SetRoot(combo);
        surface.Render();

        const UiRect rect = combo->GetFinalRect();
        const Int32 textX = rect.X + combo->Padding.Left;
        CHECK(surface.HandleMousePressed(textX + 20, rect.Y + 4, UiMouseButton::Left));
        CHECK(combo->CaretIndex() > 0);
        CHECK(combo->CaretIndex() < combo->EditText.Length());
    }
}
