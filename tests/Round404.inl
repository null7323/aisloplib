// ============================================================================
//  第 404 批：ItemsControl 与虚拟化
//  检查点：内容高度/滚动上限、虚拟化只实例化可视区、滚动重建窗口、
//  点击选中与键盘导航、ItemTemplate 生成的容器参与绘制、清空复位。
// ============================================================================
#include "../ASL/Gui/GuiItemsControl.h"

static void TestRound404()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体404 / 内容高度与滚动上限");
    {
        ItemsControl list;
        list.ItemHeight = 20;
        list.ItemSpacing = 0;
        list.ViewportRows = 5;
        for (int i = 0; i < 100; ++i) { list.AddItem(String("row")); }
        CHECK(list.ContentHeight() == 2000);
        CHECK(list.MaxScrollOffset() == 1900);   // 2000 - 5*20

        list.ClearItems();
        CHECK(list.ContentHeight() == 0);
        CHECK(list.MaxScrollOffset() == 0);
        CHECK(list.SelectedIndex == -1);
        CHECK(list.RealizedCount() == 0);
    }

    CHECK_SECTION("本体404 / 虚拟化窗口");
    {
        UiSurface surface(200, 100);
        auto* list = new ItemsControl();
        list->ItemHeight = 20;
        list->ViewportRows = 5;
        for (int i = 0; i < 1000; ++i)
        {
            char buffer[24];
            std::snprintf(buffer, sizeof(buffer), "item %d", i);
            list->AddItem(String(buffer));
        }
        surface.SetRoot(list);
        surface.Render();

        // 1000 条数据只应实例化可视区 + overscan 的十几行
        CHECK(list->RealizedCount() > 0);
        CHECK(list->RealizedCount() <= 24);
        CHECK(list->FirstRealizedIndex() == 0);

        list->SetScrollOffset(400);
        CHECK(list->ScrollOffset == 400);
        CHECK(list->FirstRealizedIndex() >= 1);
        CHECK(list->RealizedCount() <= 24);

        // 滚到底：夹到最大偏移且窗口不越界
        list->SetScrollOffset(100000);
        CHECK(list->ScrollOffset == list->MaxScrollOffset());
        CHECK(list->FirstRealizedIndex() + static_cast<Int32>(list->RealizedCount()) <= 1000);
    }

    CHECK_SECTION("本体404 / 点击与键盘导航");
    {
        UiSurface surface(200, 120);
        auto* list = new ItemsControl();
        list->ItemHeight = 20;
        for (int i = 0; i < 50; ++i)
        {
            char buffer[24];
            std::snprintf(buffer, sizeof(buffer), "item %d", i);
            list->AddItem(String(buffer));
        }
        surface.SetRoot(list);
        surface.Render();

        // 点第 2 行（y = 30）
        surface.HandleMousePressed(30, 30, UiMouseButton::Left);
        surface.HandleMouseReleased(30, 30, UiMouseButton::Left);
        CHECK(list->SelectedIndex == 1);
        CHECK(list->SelectedItem() == String("item 1"));

        // 键盘：Down 两次到第 3 行
        surface.HandleKey(UiKey::Down, '\0');
        surface.HandleKey(UiKey::Down, '\0');
        CHECK(list->SelectedIndex == 3);

        surface.HandleKey(UiKey::Home, '\0');
        CHECK(list->SelectedIndex == 0);
        surface.HandleKey(UiKey::End, '\0');
        CHECK(list->SelectedIndex == 49);

        // 键盘移动后选中项必须在视野内
        surface.HandleKey(UiKey::Home, '\0');
        for (int i = 0; i < 30; ++i) { surface.HandleKey(UiKey::Down, '\0'); }
        CHECK(list->SelectedIndex == 30);
        CHECK(list->ScrollOffset > 0);
        const Int32 top = list->SelectedIndex * 20;
        CHECK(top >= list->ScrollOffset);
        CHECK(top + 20 <= list->ScrollOffset + 120);
    }

    CHECK_SECTION("本体404 / ItemTemplate 容器");
    {
        UiSurface surface(160, 80);
        auto* list = new ItemsControl();
        list->ItemHeight = 20;
        list->SetItemTemplate([](SizeType, const String& text) -> UiElement* {
            auto* border = new Border();
            border->Background = ASL::Drawing::Color::FromArgb(0xFF22AA22u);
            auto* label = new TextBlock();
            label->Text = text;
            border->AddChild(label);
            return border;
        });
        list->AddItem(String("alpha"));
        list->AddItem(String("beta"));
        surface.SetRoot(list);
        surface.Render();
        CHECK(list->RealizedCount() == 2);
        CHECK(surface.Frame().Row(10)[10] == 0xFF22AA22u);

        // 生效于滚动窗口：继续加很多行后仍只保留可视区
        for (int i = 0; i < 200; ++i) { list->AddItem(String("more")); }
        surface.Render();
        CHECK(list->RealizedCount() <= 24);
    }

    CHECK_SECTION("本体404 / 选中回调");
    {
        ItemsControl list;
        list.ItemHeight = 20;
        for (int i = 0; i < 10; ++i) { list.AddItem(String("x")); }
        Int32 lastIndex = -2;
        int calls = 0;
        list.SelectionChanged = [&](ItemsControl&, Int32 index) {
            lastIndex = index;
            ++calls;
        };
        list.SetSelectedIndex(4);
        CHECK(lastIndex == 4);
        CHECK(calls == 1);
        list.SetSelectedIndex(4);       // 相同值不重复通知
        CHECK(calls == 1);
        list.SetSelectedIndex(99);      // 越界按清空处理
        CHECK(list.SelectedIndex == -1);
        CHECK(lastIndex == -1);
        CHECK(calls == 2);
    }
}
