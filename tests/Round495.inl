// ============================================================================
//  第 495 批：ComboBox 非编辑态 type-ahead
//  oracle：字母累积前缀并跳转条目、Backspace 缩短、方向键清空、大小写
//  不敏感、无匹配保持选中、SelectByPrefix 直接调用。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound495()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体495 / 字母跳转与回退");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        const char* items[5] = {"Apple", "Apricot", "Banana", "Blueberry", "Cherry"};
        for (const char* item : items) { combo->Items.PushBack(String(item)); }
        surface.SetRoot(combo);
        surface.SetFocusedElement(combo);

        CHECK(surface.HandleKey(UiKey::None, 'c'));
        CHECK(combo->SelectedIndex == 4);
        CHECK(combo->TypeAheadBuffer == String("c"));

        CHECK(surface.HandleKey(UiKey::None, 'h'));
        CHECK(combo->TypeAheadBuffer == String("ch"));
        CHECK(combo->SelectedIndex == 4);   // 当前项仍匹配

        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(combo->TypeAheadBuffer == String("c"));
        CHECK(combo->SelectedIndex == 4);

        // 方向键清空前缀
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(combo->TypeAheadBuffer.IsEmpty());
        CHECK(combo->SelectedIndex == 4);
    }

    CHECK_SECTION("本体495 / 从选中项之后查找");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        const char* items[5] = {"Apple", "Apricot", "Banana", "Blueberry", "Cherry"};
        for (const char* item : items) { combo->Items.PushBack(String(item)); }
        surface.SetRoot(combo);
        surface.SetFocusedElement(combo);

        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(combo->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::None, 'b'));
        CHECK(combo->SelectedIndex == 2);   // Banana
        CHECK(surface.HandleKey(UiKey::None, 'l'));
        CHECK(combo->SelectedIndex == 3);   // Blueberry
        CHECK(combo->TypeAheadBuffer == String("bl"));

        // 再输入 B：从当前项之后循环回 Banana
        CHECK(surface.HandleKey(UiKey::None, 'b'));
        CHECK(combo->SelectedIndex == 2);
    }

    CHECK_SECTION("本体495 / 无匹配与直接查询");
    {
        UiSurface surface(240, 120);
        auto* combo = new ComboBox();
        const char* items[5] = {"Apple", "Apricot", "Banana", "Blueberry", "Cherry"};
        for (const char* item : items) { combo->Items.PushBack(String(item)); }
        surface.SetRoot(combo);
        surface.SetFocusedElement(combo);

        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(combo->TypeAheadBuffer.IsEmpty());
        CHECK(combo->SelectedIndex == -1);

        CHECK(combo->SelectByPrefix(String("CH")));   // 大小写不敏感
        CHECK(combo->SelectedIndex == 4);
        CHECK(!combo->SelectByPrefix(String("zzz")));
        CHECK(combo->SelectedIndex == 4);
        CHECK(!combo->SelectByPrefix(String()));
    }
}
