// ============================================================================
//  第 543 批：ListView 键盘导航
//  oracle：Tab 聚焦、上下移动与首末行、PageUp/PageDown 步长、Esc 清除、
//  边缘不重复回调、SelectRow 钳制、空表与禁用态、鼠标选中仍走同一路径。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound543()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto buildList = []()
    {
        auto* list = new ListView();
        ListViewColumn name;
        name.Header = String("Name");
        name.Width = 80;
        ListViewColumn value;
        value.Header = String("Value");
        value.Width = 60;
        list->AddColumn(name);
        list->AddColumn(value);
        for (Int32 row = 0; row < 10; ++row)
        {
            Collections::List<String> cells;
            cells.PushBack(String("row"));
            cells.PushBack(String("0"));
            list->AddRow(cells);
        }
        return list;
    };

    CHECK_SECTION("本体543 / 键盘选择");
    {
        UiSurface surface(200, 100);
        auto* list = buildList();
        surface.SetRoot(list);
        surface.Render();

        CHECK(list->IsFocusable());
        // 100 高、表头 18、行高 16 → 一页 5 行
        CHECK(list->PageRows() == 5);

        Int32 callbacks = 0;
        Int32 lastIndex = -2;
        list->SelectionChanged = [&callbacks, &lastIndex](ListView&, Int32 index)
        {
            ++callbacks;
            lastIndex = index;
        };

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == list);

        // 未选中时按下键选第一行
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(list->SelectedIndex == 0);
        CHECK(callbacks == 1 && lastIndex == 0);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(list->SelectedIndex == 1);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(list->SelectedIndex == 2);
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(list->SelectedIndex == 1);
        CHECK(callbacks == 4 && lastIndex == 1);

        // 同一行重复选中不回调
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(list->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(list->SelectedIndex == 0);
        CHECK(callbacks == 5 && lastIndex == 0);

        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(list->SelectedIndex == 9);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(list->SelectedIndex == 9);
        CHECK(callbacks == 6 && lastIndex == 9);
    }

    CHECK_SECTION("本体543 / 翻页与清除");
    {
        UiSurface surface(200, 100);
        auto* list = buildList();
        surface.SetRoot(list);
        surface.Render();

        Int32 lastIndex = -2;
        list->SelectionChanged = [&lastIndex](ListView&, Int32 index)
        {
            lastIndex = index;
        };

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(list->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(list->SelectedIndex == 5);
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(list->SelectedIndex == 0);
        // 页首再翻页保持 0
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(list->SelectedIndex == 0);

        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(list->SelectedIndex == -1);
        CHECK(lastIndex == -1);
        // 已无选中时 Esc 不重复回调
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(lastIndex == -1);
    }

    CHECK_SECTION("本体543 / SelectRow 与鼠标");
    {
        UiSurface surface(200, 240);
        auto* list = buildList();
        surface.SetRoot(list);
        surface.Render();

        Int32 callbacks = 0;
        Int32 lastIndex = -2;
        list->SelectionChanged = [&callbacks, &lastIndex](ListView&, Int32 index)
        {
            ++callbacks;
            lastIndex = index;
        };

        CHECK(list->SelectRow(3));
        CHECK(list->SelectedIndex == 3);
        CHECK(callbacks == 1 && lastIndex == 3);
        CHECK(!list->SelectRow(3));
        CHECK(callbacks == 1);

        // 越界钳制
        CHECK(list->SelectRow(99));
        CHECK(list->SelectedIndex == 9);
        CHECK(list->SelectRow(-4));
        CHECK(list->SelectedIndex == 0);

        // 鼠标点击第 5 行
        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(10, list->GetFinalRect().Y + list->HeaderHeight +
                                       4 * list->RowHeight + 1);
        CHECK(list->OnMousePressed(args));
        CHECK(list->SelectedIndex == 4);
        CHECK(lastIndex == 4);

        // 点空白区（行区之下）清除
        args.Position = UiPoint(10, 200);
        CHECK(list->OnMousePressed(args));
        CHECK(list->SelectedIndex == -1);
        CHECK(lastIndex == -1);
    }

    CHECK_SECTION("本体543 / 空表与禁用");
    {
        UiSurface surface(200, 100);
        auto* empty = new ListView();
        ListViewColumn column;
        column.Header = String("Only");
        column.Width = 40;
        empty->AddColumn(column);
        surface.SetRoot(empty);
        surface.Render();

        CHECK(empty->PageRows() == 5);
        // 行高超过可视高度时页步长仍为 1
        empty->RowHeight = 200;
        CHECK(empty->PageRows() == 1);
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(empty->SelectedIndex == -1);
        CHECK(!empty->ClearSelection());
        CHECK(!empty->SelectRow(0));
        CHECK(empty->SelectedIndex == -1);

        auto* list = buildList();
        list->IsEnabled = false;
        KeyEventArgs key;
        key.Key = UiKey::Down;
        CHECK(!list->OnKeyPressed(key));
        CHECK(list->SelectedIndex == -1);
    }
}
