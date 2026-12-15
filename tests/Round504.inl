// ============================================================================
//  第 504 批：TreeView 多选（Ctrl 切换 / Shift 区间）
//  oracle：普通点击单选、Ctrl 点击加入与移除、Shift 点击按显示顺序区间选择、
//  Shift+方向键扩展、ClearSelection 通知空选中、关闭多选后退回单选、
//  移除子树时同步清理多选集合。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound504()
{
    using namespace ASL;
    using namespace ASL::Gui;

    UiSurface surface(240, 240);
    auto* tree = new TreeView();
    tree->AllowMultiSelect = true;
    const char* names[5] = {"Alpha", "Bravo", "Charlie", "Delta", "Echo"};
    for (const char* name : names)
    {
        auto* item = new TreeViewItem();
        item->Text = String(name);
        tree->AddItem(item);
    }
    surface.SetRoot(tree);
    surface.SetFocusedElement(tree);
    surface.Render();

    auto click = [&surface, tree](SizeType index, GuiModifierKeys modifiers) {
        const UiRect rect = tree->ItemAt(index)->GetFinalRect();
        surface.SetInputModifiers(modifiers);
        surface.HandleMousePressed(rect.X + 2, rect.Y + 2, UiMouseButton::Left);
        surface.SetInputModifiers(GuiModifierKeys::None);
    };

    CHECK_SECTION("本体504 / 单选与 Ctrl 切换");
    {
        click(1, GuiModifierKeys::None);
        CHECK(tree->SelectedCount() == 1);
        CHECK(tree->IsItemSelected(tree->ItemAt(1)));
        CHECK(tree->SelectedItem == tree->ItemAt(1));

        click(3, GuiModifierKeys::Control);
        CHECK(tree->SelectedCount() == 2);
        CHECK(tree->IsItemSelected(tree->ItemAt(1)));
        CHECK(tree->IsItemSelected(tree->ItemAt(3)));
        CHECK(tree->SelectedItem == tree->ItemAt(3));

        click(3, GuiModifierKeys::Control);   // 再次 Ctrl 点击取消该项
        CHECK(tree->SelectedCount() == 1);
        CHECK(!tree->IsItemSelected(tree->ItemAt(3)));
        CHECK(tree->SelectedItem == tree->ItemAt(1));   // 回退到集合末项
    }

    CHECK_SECTION("本体504 / Shift 区间");
    {
        click(0, GuiModifierKeys::None);
        click(2, GuiModifierKeys::Shift);
        CHECK(tree->SelectedCount() == 3);
        CHECK(tree->IsItemSelected(tree->ItemAt(0)));
        CHECK(tree->IsItemSelected(tree->ItemAt(1)));
        CHECK(tree->IsItemSelected(tree->ItemAt(2)));
        CHECK(tree->SelectedItem == tree->ItemAt(2));

        // 反向区间：从锚点 Alpha 到 Echo 仍在同一区间语义内
        click(4, GuiModifierKeys::Shift);
        CHECK(tree->SelectedCount() == 5);
        CHECK(tree->IsItemSelected(tree->ItemAt(4)));
    }

    CHECK_SECTION("本体504 / 键盘扩展与清空");
    {
        click(0, GuiModifierKeys::None);
        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(tree->SelectedCount() == 2);
        CHECK(tree->SelectedItem == tree->ItemAt(1));

        int cleared = 0;
        tree->SelectionChanged = [&cleared](TreeView&, TreeViewItem* item) {
            if (item == nullptr) { ++cleared; }
        };
        tree->ClearSelection();
        CHECK(tree->SelectedCount() == 0);
        CHECK(tree->SelectedItem == nullptr);
        CHECK(tree->SelectedIndex == -1);
        CHECK(cleared == 1);
    }

    CHECK_SECTION("本体504 / 关闭多选与移除节点");
    {
        tree->AllowMultiSelect = false;
        click(1, GuiModifierKeys::Control);
        CHECK(tree->SelectedCount() == 1);
        CHECK(tree->IsItemSelected(tree->ItemAt(1)));

        tree->AllowMultiSelect = true;
        click(0, GuiModifierKeys::None);
        click(2, GuiModifierKeys::Shift);
        CHECK(tree->SelectedCount() == 3);

        UiElement* removed = tree->RemoveChildAt(1);
        CHECK(removed != nullptr);
        delete removed;
        surface.Render();
        CHECK(tree->SelectedCount() == 2);
        bool sawBravo = false;
        for (SizeType i = 0; i < tree->SelectedCount(); ++i)
        {
            if (tree->SelectedItemAt(i)->Text == String("Bravo")) { sawBravo = true; }
        }
        CHECK(!sawBravo);
        CHECK(tree->IsItemSelected(tree->ItemAt(0)));   // Alpha 保留
        CHECK(tree->IsItemSelected(tree->ItemAt(1)));   // Charlie 保留
    }
}
