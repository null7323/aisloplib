// ============================================================================
//  第 578 批：ItemsView 虚拟化网格
//  oracle：列数/行数/内容高度、单元格矩形、滚动钳制、选中与鼠标键盘、
//  渲染取样与 XAML 接入。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound578()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体578 / 网格布局");
    {
        auto* view = new ItemsView();
        view->ItemCount = 10;
        view->ItemWidth = 100;
        view->ItemHeight = 80;
        view->ColumnSpacing = 10;
        view->RowSpacing = 10;
        view->Arrange(UiRect(0, 0, 400, 200));
        CHECK(view->Columns() == 3);
        CHECK(view->RowCount() == 4);
        CHECK(view->ContentHeight() == 350);
        CHECK(view->MaxScroll() == 150);
        CHECK(view->ItemRect(0).X == 0 && view->ItemRect(0).Y == 0);
        CHECK(view->ItemRect(1).X == 110);
        CHECK(view->ItemRect(2).X == 220);
        CHECK(view->ItemRect(3).Y == 90);
        CHECK(view->ItemRect(10).IsEmpty());
        delete view;
    }

    CHECK_SECTION("本体578 / 滚动与选中");
    {
        auto* view = new ItemsView();
        view->ItemCount = 10;
        view->ItemWidth = 100;
        view->ItemHeight = 80;
        view->ColumnSpacing = 10;
        view->RowSpacing = 10;
        view->Arrange(UiRect(0, 0, 400, 200));
        Int32 calls = 0;
        Int32 last = -1;
        view->SelectionChanged.Add([&calls, &last](ItemsView&, Int32 index)
        {
            ++calls;
            last = index;
        });
        CHECK(view->SetSelectedIndex(4));
        CHECK(calls == 1 && last == 4);
        CHECK(!view->SetSelectedIndex(4));
        CHECK(!view->SetSelectedIndex(99));
        CHECK(view->SetSelectedIndex(-1));
        CHECK(last == -1);

        CHECK(view->SetScrollOffset(100));
        CHECK(view->ItemRect(3).Y == -10);
        CHECK(view->SetScrollOffset(999));
        CHECK(view->ScrollOffset == 150);

        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        view->SetScrollOffset(0);
        const UiRect cell = view->ItemRect(5);
        press.Position = UiPoint(cell.X + 10, cell.Y + 10);
        CHECK(view->OnMousePressed(press));
        CHECK(last == 5);
        delete view;
    }

    CHECK_SECTION("本体578 / 键盘");
    {
        auto* view = new ItemsView();
        view->ItemCount = 12;
        view->ItemWidth = 100;
        view->ItemHeight = 80;
        view->ColumnSpacing = 10;
        view->RowSpacing = 10;
        view->Arrange(UiRect(0, 0, 400, 200));
        CHECK(view->SetSelectedIndex(0));
        KeyEventArgs key;
        key.Key = UiKey::Right;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->SelectedIndex == 1);
        key.Key = UiKey::Down;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->SelectedIndex == 4);
        key.Key = UiKey::Left;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->SelectedIndex == 3);
        key.Key = UiKey::Up;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->SelectedIndex == 0);
        key.Key = UiKey::End;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->SelectedIndex == 11);
        key.Key = UiKey::Home;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->SelectedIndex == 0);
        key.Key = UiKey::PageDown;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->SelectedIndex > 0);
        delete view;
    }

    CHECK_SECTION("本体578 / 渲染与 XAML");
    {
        UiSurface surface(400, 200);
        auto* view = new ItemsView();
        view->ItemCount = 10;
        view->ItemWidth = 100;
        view->ItemHeight = 80;
        view->ColumnSpacing = 10;
        view->RowSpacing = 10;
        view->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        view->SelectedBackground = Drawing::Color::FromArgb(0xFF00FFFFu);
        view->SelectedIndex = 0;
        surface.SetRoot(view);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFF00FFFFu);
        CHECK(surface.Frame().Row(5)[static_cast<SizeType>(110 + 5)] == 0xFFFF00FFu);

        XamlContext context;
        UiSurface xamlSurface(500, 300);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel><ItemsView ItemCount=\"6\" ItemWidth=\"80\" ItemHeight=\"60\" "
            "ColumnSpacing=\"4\" RowSpacing=\"4\" SelectedIndex=\"2\"/></StackPanel>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* panel = dynamic_cast<StackPanel*>(xamlSurface.GetRoot());
        CHECK(panel != nullptr && panel->ChildCount() == 1);
        if (panel != nullptr)
        {
            auto* grid = dynamic_cast<ItemsView*>(panel->GetChildAt(0));
            CHECK(grid != nullptr && grid->ItemCount == 6);
            CHECK(grid != nullptr && grid->ItemWidth == 80);
            CHECK(grid != nullptr && grid->ItemHeight == 60);
            CHECK(grid != nullptr && grid->SelectedIndex == 2);
        }
    }
}
