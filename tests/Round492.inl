// ============================================================================
//  第 492 批：TreeView 键盘 type-ahead
//  oracle：可打印字符累积前缀并选中匹配节点、Backspace 缩短前缀、方向键
//  清空前缀、大小写不敏感、无匹配保持选中、折叠子节点不参与匹配。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound492()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体492 / 前缀累积与回退");
    {
        UiSurface surface(220, 200);
        auto* tree = new TreeView();
        const char* names[5] = {"Apple", "Apricot", "Banana", "Blueberry", "Cherry"};
        for (const char* name : names)
        {
            auto* item = new TreeViewItem();
            item->Text = String(name);
            tree->AddItem(item);
        }
        surface.SetRoot(tree);
        surface.SetFocusedElement(tree);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::None, 'b'));
        CHECK(tree->SelectedItem != nullptr);
        CHECK(tree->SelectedItem->Text == String("Banana"));
        CHECK(tree->TypeAheadBuffer == String("b"));

        CHECK(surface.HandleKey(UiKey::None, 'l'));
        CHECK(tree->SelectedItem->Text == String("Blueberry"));
        CHECK(tree->TypeAheadBuffer == String("bl"));

        CHECK(surface.HandleKey(UiKey::Backspace, '\0'));
        CHECK(tree->TypeAheadBuffer == String("b"));
        CHECK(tree->SelectedItem->Text == String("Blueberry"));  // 当前项仍以 b 开头

        // 方向键清空前缀，再输入新字母重新开始
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(tree->TypeAheadBuffer.IsEmpty());
        CHECK(tree->SelectedItem->Text == String("Cherry"));
        CHECK(surface.HandleKey(UiKey::None, 'c'));
        CHECK(tree->SelectedItem->Text == String("Cherry"));
    }

    CHECK_SECTION("本体492 / 大小写与无匹配");
    {
        UiSurface surface(220, 200);
        auto* tree = new TreeView();
        tree->AddItem(new TreeViewItem());
        tree->AddItem(new TreeViewItem());
        tree->ItemAt(0)->Text = String("Alpha");
        tree->ItemAt(1)->Text = String("Beta");
        surface.SetRoot(tree);
        surface.SetFocusedElement(tree);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::None, 'A'));
        CHECK(tree->SelectedItem->Text == String("Alpha"));

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(surface.HandleKey(UiKey::None, 'z'));
        CHECK(tree->SelectedItem->Text == String("Beta"));
        CHECK(tree->TypeAheadBuffer.IsEmpty());
        CHECK(!tree->FindByPrefix(String()));
    }

    CHECK_SECTION("本体492 / 折叠子节点不参与匹配");
    {
        UiSurface surface(220, 240);
        auto* tree = new TreeView();
        auto* parent = new TreeViewItem();
        parent->Text = String("Fruit");
        auto* child = new TreeViewItem();
        child->Text = String("Fig");
        parent->AddItem(child);
        tree->AddItem(parent);
        auto* other = new TreeViewItem();
        other->Text = String("Grape");
        tree->AddItem(other);
        surface.SetRoot(tree);
        surface.SetFocusedElement(tree);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::None, 'f'));
        CHECK(tree->SelectedItem == parent);

        // 展开后 "fi" 才能命中 Fig
        parent->ToggleExpanded();
        surface.Render();
        CHECK(surface.HandleKey(UiKey::None, 'i'));
        CHECK(tree->SelectedItem == child);
        CHECK(tree->TypeAheadBuffer == String("fi"));
    }
}
