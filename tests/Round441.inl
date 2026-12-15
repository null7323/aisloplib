// ============================================================================
//  第 441 批：MenuBar 键盘导航
//  oracle：下/回车展开首个菜单并高亮首项；上下循环跳过分隔线；左右切换顶级
//  并同步展开；回车激活高亮项后关闭；Esc 关闭；关闭后左右仍可切换顶级高亮。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiNavigation.h"

static void TestRound441()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto makeMenu = [](const char* text)
    {
        auto* menu = new MenuItem();
        menu->Text = String(text);
        return menu;
    };
    auto makeItem = [](const char* text, Int32* counter, String* last)
    {
        auto* item = new MenuItem();
        item->Text = String(text);
        item->Clicked = [counter, last, text](MenuItem&)
        {
            ++(*counter);
            *last = String(text);
        };
        return item;
    };

    CHECK_SECTION("本体441 / 展开与下拉高亮");
    {
        UiSurface surface(240, 120);
        auto* bar = new MenuBar();
        auto* file = makeMenu("File");
        auto* edit = makeMenu("Edit");
        Int32 invoked = 0;
        String last;
        file->AddItem(makeItem("New", &invoked, &last));
        file->AddItem(makeItem("Open", &invoked, &last));
        auto* separator = new MenuItem();
        separator->IsSeparator = true;
        file->AddItem(separator);
        file->AddItem(makeItem("Exit", &invoked, &last));
        edit->AddItem(makeItem("Undo", &invoked, &last));
        edit->AddItem(makeItem("Redo", &invoked, &last));
        bar->AddMenu(file);
        bar->AddMenu(edit);
        surface.SetRoot(bar);
        surface.Render();

        CHECK(bar->IsFocusable());
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == bar);
        CHECK(!bar->IsOpen());

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(bar->OpenIndex == 0);
        CHECK(bar->HighlightedIndex == 0);
        CHECK(bar->DropHighlight == 0);
        CHECK(file->ItemAt(0)->IsHighlighted);
        CHECK(!file->ItemAt(1)->IsHighlighted);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(bar->DropHighlight == 1);
        CHECK(file->ItemAt(1)->IsHighlighted);
        CHECK(!file->ItemAt(0)->IsHighlighted);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(bar->DropHighlight == 3);   // 跳过分隔线
        CHECK(file->ItemAt(3)->IsHighlighted);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(bar->DropHighlight == 0);   // 回绕
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(bar->DropHighlight == 3);
    }

    CHECK_SECTION("本体441 / 顶级切换与激活");
    {
        UiSurface surface(240, 120);
        auto* bar = new MenuBar();
        auto* file = makeMenu("File");
        auto* edit = makeMenu("Edit");
        Int32 invoked = 0;
        String last;
        file->AddItem(makeItem("New", &invoked, &last));
        edit->AddItem(makeItem("Undo", &invoked, &last));
        edit->AddItem(makeItem("Redo", &invoked, &last));
        bar->AddMenu(file);
        bar->AddMenu(edit);
        surface.SetRoot(bar);
        surface.Render();
        surface.SetFocusedElement(bar);

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(bar->OpenIndex == 0);
        CHECK(file->ItemAt(0)->IsHighlighted);

        // 右切换到 Edit 并展开其首项
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(bar->HighlightedIndex == 1);
        CHECK(bar->OpenIndex == 1);
        CHECK(bar->DropHighlight == 0);
        CHECK(edit->ItemAt(0)->IsHighlighted);
        CHECK(!file->ItemAt(0)->IsHighlighted);

        // 回车激活 Undo 并关闭
        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(invoked == 1);
        CHECK(last == String("Undo"));
        CHECK(!bar->IsOpen());
        CHECK(bar->DropHighlight == -1);
        CHECK(!edit->ItemAt(0)->IsHighlighted);
        CHECK(!edit->ItemAt(1)->IsHighlighted);

        // 关闭后回车重新展开当前顶级
        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(bar->OpenIndex == 1);
        CHECK(bar->DropHighlight == 0);
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!bar->IsOpen());

        // 关闭状态左右仍然切换顶级高亮并回绕
        CHECK(bar->HighlightedIndex == 1);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(bar->HighlightedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(bar->HighlightedIndex == 1);
    }
}
