// ============================================================================
//  第 527 批：分裂按钮与下拉按钮
//  oracle：主区域点击/箭头展开、下拉条目命中与选中回调、点外关闭、
//  上下键展开与移动、回车选中、Esc 关闭、显示文本切换、浮层着色。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiWidgets.h"

static void TestRound527()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto anyColorIn = [](UiSurface& surface, const UiRect& rect, UInt32 color)
    {
        const SizeType frameWidth = surface.Frame().Width();
        const SizeType frameHeight = surface.Frame().Height();
        for (Int32 y = rect.Y; y < rect.Y + rect.Height && y < static_cast<Int32>(frameHeight); ++y)
        {
            for (Int32 x = rect.X; x < rect.X + rect.Width && x < static_cast<Int32>(frameWidth); ++x)
            {
                if (x < 0 || y < 0) { continue; }
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] == color)
                {
                    return true;
                }
            }
        }
        return false;
    };

    CHECK_SECTION("本体527 / SplitButton 布局与点击");
    {
        UiSurface surface(300, 200);
        auto* button = new SplitButton();
        button->SetText(String("Run"));
        button->Items.PushBack(String("One"));
        button->Items.PushBack(String("Two"));
        button->Items.PushBack(String("Three"));
        button->DropDownWidth = 120;
        button->ItemHeight = 22;
        surface.SetRoot(button);
        surface.Render();

        CHECK(button->GetFinalRect().Width > 22);
        const UiRect arrow = button->GetArrowRect();
        CHECK(arrow.Width == 22);
        CHECK(arrow.X == button->GetFinalRect().X + button->GetFinalRect().Width - 22);

        Int32 clicks = 0;
        Int32 chosen = -1;
        button->Clicked = [&clicks](SplitButton&) { ++clicks; };
        button->SelectionChanged = [&chosen](SplitButton&, Int32 index) { chosen = index; };

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(button->GetFinalRect().X + 10,
                                button->GetFinalRect().Y + 10);
        CHECK(button->OnMousePressed(args));
        CHECK(clicks == 1);
        CHECK(!button->IsDropDownOpen);

        args.Position = UiPoint(arrow.X + arrow.Width / 2, arrow.Y + arrow.Height / 2);
        CHECK(button->OnMousePressed(args));
        CHECK(button->IsDropDownOpen);
        const UiRect area = button->GetDropDownRect();
        CHECK(area.Width == 120);
        CHECK(area.Height == 3 * 22 + 4);
        CHECK(button->GetItemRect(1).Y == area.Y + 2 + 22);
        CHECK(button->GetItemRect(3).Width == 0);

        const UiRect item = button->GetItemRect(1);
        args.Position = UiPoint(item.X + 4, item.Y + 4);
        CHECK(button->OnMousePressed(args));
        CHECK(button->SelectedIndex == 1);
        CHECK(chosen == 1);
        CHECK(!button->IsDropDownOpen);
    }

    CHECK_SECTION("本体527 / SplitButton 点外关闭与键盘");
    {
        UiSurface surface(300, 200);
        auto* button = new SplitButton();
        button->SetText(String("Go"));
        button->Items.PushBack(String("A"));
        button->Items.PushBack(String("B"));
        surface.SetRoot(button);
        surface.Render();

        Int32 chosen = -1;
        button->SelectionChanged = [&chosen](SplitButton&, Int32 index) { chosen = index; };
        button->IsDropDownOpen = true;
        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(280, 190);
        CHECK(button->OnMousePressed(args));
        CHECK(!button->IsDropDownOpen);
        CHECK(chosen == -1);

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == button);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(button->IsDropDownOpen);
        CHECK(button->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(button->SelectedIndex == 1);
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(button->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!button->IsDropDownOpen);
    }

    CHECK_SECTION("本体527 / SplitButton 着色");
    {
        UiSurface surface(300, 200);
        auto* panel = new StackPanel();
        auto* button = new SplitButton();
        button->SetText(String("Menu"));
        button->Items.PushBack(String("X"));
        button->Items.PushBack(String("Y"));
        button->SelectedBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        button->Foreground = Drawing::Color::FromArgb(0xFF00FF00u);
        button->SelectedIndex = 1;
        button->IsDropDownOpen = true;
        panel->AddChild(button);
        surface.SetRoot(panel);
        surface.Render();

        const UiRect selected = button->GetItemRect(1);
        CHECK(button->IsDropDownOpen);
        CHECK(button->Items.Count() == 2);
        CHECK(button->GetDropDownRect().Width > 0);
        CHECK(button->GetFinalRect().Height < 100);
        CHECK(selected.Y + selected.Height <= 200);
        CHECK(selected.X >= 0 && selected.Y >= 0);
        CHECK(anyColorIn(surface, button->GetFinalRect(), 0xFF4F8CFFu));
        CHECK(anyColorIn(surface, button->GetDropDownRect(), 0xFFFFFFFFu));
        CHECK(anyColorIn(surface, selected, 0xFFFF00FFu));
        const UiRect arrow = button->GetArrowRect();
        CHECK(anyColorIn(surface, arrow, 0xFF00FF00u));
    }

    CHECK_SECTION("本体527 / DropdownButton 显示与选择");
    {
        UiSurface surface(300, 200);
        auto* button = new DropdownButton();
        button->Text = String("Choose");
        button->Items.PushBack(String("Alpha"));
        button->Items.PushBack(String("Beta"));
        button->DropDownWidth = 100;
        surface.SetRoot(button);
        surface.Render();

        CHECK(button->DisplayText() == String("Choose"));
        Int32 chosen = -1;
        button->SelectionChanged = [&chosen](DropdownButton&, Int32 index)
        {
            chosen = index;
        };

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(button->GetFinalRect().X + 10,
                                button->GetFinalRect().Y + 10);
        CHECK(button->OnMousePressed(args));
        CHECK(button->IsDropDownOpen);
        const UiRect item = button->GetItemRect(0);
        CHECK(item.Width == 96);
        args.Position = UiPoint(item.X + 4, item.Y + 4);
        CHECK(button->OnMousePressed(args));
        CHECK(button->SelectedIndex == 0);
        CHECK(chosen == 0);
        CHECK(!button->IsDropDownOpen);
        CHECK(button->DisplayText() == String("Alpha"));

        // 再次点击按钮：展开后点击按钮本身应关闭而不是重新打开
        args.Position = UiPoint(button->GetFinalRect().X + 10,
                                button->GetFinalRect().Y + 10);
        CHECK(button->OnMousePressed(args));
        CHECK(button->IsDropDownOpen);
        CHECK(button->OnMousePressed(args));
        CHECK(!button->IsDropDownOpen);
    }

    CHECK_SECTION("本体527 / DropdownButton 键盘");
    {
        UiSurface surface(300, 200);
        auto* button = new DropdownButton();
        button->Text = String("Pick");
        button->Items.PushBack(String("A"));
        button->Items.PushBack(String("B"));
        button->Items.PushBack(String("C"));
        surface.SetRoot(button);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == button);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(button->IsDropDownOpen);
        CHECK(button->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(button->SelectedIndex == 1);
        Int32 chosen = -1;
        button->SelectionChanged = [&chosen](DropdownButton&, Int32 index)
        {
            chosen = index;
        };
        CHECK(surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(!button->IsDropDownOpen);
        CHECK(button->SelectedIndex == 1);
        CHECK(chosen == 1);
        CHECK(button->DisplayText() == String("B"));
    }
}
