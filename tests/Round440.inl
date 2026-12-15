// ============================================================================
//  第 440 批：上下文菜单键盘高亮与激活
//  oracle：展开后默认高亮首项；上下循环跳过分隔线；Home/End 到首尾；
//  回车/空格激活高亮项并关闭；Esc/点击面板外关闭并清除高亮。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound440()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体440 / 高亮移动");
    {
        ContextMenu menu;
        auto* cut = new MenuItem();
        auto* copy = new MenuItem();
        auto* separator = new MenuItem();
        auto* paste = new MenuItem();
        cut->Text = String("Cut");
        copy->Text = String("Copy");
        separator->IsSeparator = true;
        paste->Text = String("Paste");
        menu.AddItem(cut);
        menu.AddItem(copy);
        menu.AddItem(separator);
        menu.AddItem(paste);

        menu.ShowAt(UiPoint(10, 10));
        CHECK(menu.IsOpen());
        CHECK(menu.IsFocusable());
        CHECK(menu.HighlightIndex == 0);
        CHECK(cut->IsHighlighted);

        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Down, '\0'}));
        CHECK(menu.HighlightIndex == 1);
        CHECK(copy->IsHighlighted);
        CHECK(!cut->IsHighlighted);

        // 跳过分隔线直接到 Paste
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Down, '\0'}));
        CHECK(menu.HighlightIndex == 3);
        CHECK(paste->IsHighlighted);

        // 循环回第一项，再向上循环回最后一项
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Down, '\0'}));
        CHECK(menu.HighlightIndex == 0);
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Up, '\0'}));
        CHECK(menu.HighlightIndex == 3);

        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::End, '\0'}));
        CHECK(menu.HighlightIndex == 3);
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Home, '\0'}));
        CHECK(menu.HighlightIndex == 0);
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Up, '\0'}));
        CHECK(menu.HighlightIndex == 3);
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Up, '\0'}));
        CHECK(menu.HighlightIndex == 1);   // 跳过 separator
    }

    CHECK_SECTION("本体440 / 激活与关闭");
    {
        ContextMenu menu;
        auto* cut = new MenuItem();
        auto* copy = new MenuItem();
        cut->Text = String("Cut");
        copy->Text = String("Copy");
        menu.AddItem(cut);
        menu.AddItem(copy);

        Int32 invoked = 0;
        String last;
        cut->Clicked = [&invoked, &last](MenuItem&) { ++invoked; last = String("Cut"); };
        copy->Clicked = [&invoked, &last](MenuItem&) { ++invoked; last = String("Copy"); };
        Int32 closed = 0;
        menu.Closed = [&closed](ContextMenu&) { ++closed; };

        menu.ShowAt(UiPoint(10, 10));
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Down, '\0'}));
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Enter, '\0'}));
        CHECK(invoked == 1);
        CHECK(last == String("Copy"));
        CHECK(!menu.IsOpen());
        CHECK(menu.HighlightIndex == -1);
        CHECK(!cut->IsHighlighted);
        CHECK(!copy->IsHighlighted);
        CHECK(closed == 1);

        menu.ShowAt(UiPoint(10, 10));
        CHECK(menu.HighlightIndex == 0);
        CHECK(menu.OnKeyPressed(KeyEventArgs{UiKey::Escape, '\0'}));
        CHECK(!menu.IsOpen());
        CHECK(closed == 2);
        CHECK(invoked == 1);
    }

    CHECK_SECTION("本体440 / 点击面板外关闭");
    {
        ContextMenu menu;
        auto* item = new MenuItem();
        item->Text = String("Open");
        menu.AddItem(item);
        menu.ShowAt(UiPoint(20, 20));
        CHECK(menu.HighlightIndex == 0);

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(300, 300);
        CHECK(!menu.OnMousePressed(args));
        CHECK(!menu.IsOpen());
        CHECK(menu.HighlightIndex == -1);
        CHECK(!item->IsHighlighted);
    }
}
