// ============================================================================
//  第 433 批：ListBox 多选、键盘导航与滚动
//  oracle：Single/Multiple/Extended 三种模式的点击语义；Shift 范围与 Ctrl 切换；
//  上下/翻页/Home/End 移动并保持可见；Ctrl+A 全选、Esc 清空；滚轮与滚动条。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound433()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto fill = [](ListBox& box)
    {
        box.Items.PushBack(String("one"));
        box.Items.PushBack(String("two"));
        box.Items.PushBack(String("three"));
        box.Items.PushBack(String("four"));
        box.Items.PushBack(String("five"));
        box.Items.PushBack(String("six"));
    };

    CHECK_SECTION("本体433 / 选中集合与模式");
    {
        UiSurface surface(140, 60);
        auto* box = new ListBox();
        fill(*box);
        box->VisibleRows = 3;
        box->SelectionMode = ListBox::SelectionModeType::Extended;
        surface.SetRoot(box);
        surface.Render();
        CHECK(box->IsFocusable());

        box->SelectOnly(2);
        CHECK(box->SelectedIndex == 2);
        CHECK(box->SelectedCount() == 1);
        CHECK(box->IsSelected(2));
        CHECK(!box->IsSelected(1));

        // 锚点 2，范围到 5：4 项
        MouseButtonEventArgs args;
        args.Position = UiPoint(10, box->Padding.Top + 4 * GuiFont::LineHeight + 1);
        args.Button = UiMouseButton::Left;
        args.Modifiers = GuiModifierKeys::Shift;
        CHECK(box->OnMousePressed(args));
        CHECK(box->SelectedIndex == 4);
        CHECK(box->SelectedCount() == 3);    // [2,4]
        CHECK(box->IsSelected(2) && box->IsSelected(3) && box->IsSelected(4));

        // Ctrl 点击切换 1：加入
        args.Modifiers = GuiModifierKeys::Control;
        args.Position = UiPoint(10, box->Padding.Top + GuiFont::LineHeight + 1);
        CHECK(box->OnMousePressed(args));
        CHECK(box->SelectedCount() == 4);
        CHECK(box->IsSelected(1));
        // 再次 Ctrl 点击 1：移出
        CHECK(box->OnMousePressed(args));
        CHECK(!box->IsSelected(1));
        CHECK(box->SelectedCount() == 3);

        box->ClearSelection();
        CHECK(box->SelectedIndex == -1);
        CHECK(box->SelectedCount() == 0);
    }

    CHECK_SECTION("本体433 / Multiple 切换与清空");
    {
        UiSurface surface(140, 60);
        auto* box = new ListBox();
        fill(*box);
        box->SelectionMode = ListBox::SelectionModeType::Multiple;
        surface.SetRoot(box);
        surface.Render();

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(10, box->Padding.Top + 1);
        CHECK(box->OnMousePressed(args));
        CHECK(box->SelectedCount() == 1);
        args.Position = UiPoint(10, box->Padding.Top + 3 * GuiFont::LineHeight + 1);
        CHECK(box->OnMousePressed(args));
        CHECK(box->SelectedCount() == 2);
        CHECK(box->IsSelected(0) && box->IsSelected(3));

        surface.SetFocusedElement(box);
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(box->SelectedCount() == 0);
        CHECK(box->SelectedIndex == -1);
    }

    CHECK_SECTION("本体433 / 键盘导航与可见性");
    {
        UiSurface surface(140, 30);
        auto* box = new ListBox();
        fill(*box);
        box->VisibleRows = 3;
        box->SelectionMode = ListBox::SelectionModeType::Extended;
        surface.SetRoot(box);
        surface.Render();
        CHECK(box->MaxOffsetY() == 6 * GuiFont::LineHeight - 30);

        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == box);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(box->SelectedIndex == 0);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(box->SelectedIndex == 1);

        // Shift+Down 从锚点 1 扩展到 2
        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->SelectedIndex == 2);
        CHECK(box->SelectedCount() == 2);
        CHECK(box->IsSelected(1) && box->IsSelected(2));

        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(box->SelectedIndex == 5);
        CHECK(box->ScrollOffsetY == box->MaxOffsetY());   // 末行进入可视区

        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(box->SelectedIndex == 0);
        CHECK(box->ScrollOffsetY == 0);

        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(box->SelectedIndex == 3);
        CHECK(box->ScrollOffsetY > 0);

        // 空格在 Extended 下切换当前行
        CHECK(box->SelectedCount() == 1);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));
        CHECK(box->SelectedCount() == 0);
        CHECK(box->SelectedIndex == -1);

        surface.SetInputModifiers(GuiModifierKeys::Control);
        CHECK(surface.HandleKey(UiKey::None, 'a'));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(box->SelectedCount() == 6);
        CHECK(box->SelectedIndex == 5);
    }

    CHECK_SECTION("本体433 / 滚轮与滚动条");
    {
        UiSurface surface(140, 30);
        auto* box = new ListBox();
        fill(*box);
        box->VisibleRows = 3;
        box->TrackColor = Drawing::Color::FromArgb(0xFF101010u);
        box->ThumbColor = Drawing::Color::FromArgb(0xFF808080u);
        surface.SetRoot(box);
        surface.Render();

        CHECK(box->HasScrollBar());
        const UiRect thumb = box->GetThumbRect();
        CHECK(thumb.Width == 4);
        CHECK(thumb.Y == 0);
        CHECK(surface.Frame().Row(10)[137] == 0xFF808080u);
        CHECK(surface.Frame().Row(25)[139] == 0xFF101010u);

        CHECK(surface.HandleMouseWheel(50, 10, -120));
        CHECK(box->ScrollOffsetY == 3 * GuiFont::LineHeight);
        CHECK(surface.HandleMouseWheel(50, 10, -120));
        CHECK(box->ScrollOffsetY == box->MaxOffsetY());
        CHECK(surface.HandleMouseWheel(50, 10, 120));
        CHECK(box->ScrollOffsetY == box->MaxOffsetY() - 3 * GuiFont::LineHeight);

        // 悬停行更新
        CHECK(box->OnMouseMove(MouseMoveEventArgs{UiPoint(10, 11)}));
        CHECK(box->HoverIndex >= 0);
        (void)box->OnMouseMove(MouseMoveEventArgs{UiPoint(-5, 11)});
        CHECK(box->HoverIndex == -1);
    }
}
