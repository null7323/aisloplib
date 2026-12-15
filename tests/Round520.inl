// ============================================================================
//  第 520 批：ListBox 禁用行
//  oracle：SetItemEnabled 维护禁用集合并在禁用时移出选中；选择入口
//  （SelectOnly/Toggle/SelectRange/SelectAll/鼠标）全部跳过禁用行；
//  键盘导航沿方向跳过禁用行、无可用行时保持选中；禁用行用
//  DisabledForeground 渲染。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound520()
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
    };

    CHECK_SECTION("本体520 / 禁用集合维护");
    {
        ListBox box;
        fill(box);
        CHECK(box.IsItemEnabled(0));
        box.SetItemEnabled(1, false);
        CHECK(!box.IsItemEnabled(1));
        CHECK(box.DisabledIndices.Count() == 1);
        // 越界与重复禁用都是无害的
        box.SetItemEnabled(-1, false);
        box.SetItemEnabled(99, false);
        box.SetItemEnabled(1, false);
        CHECK(box.DisabledIndices.Count() == 1);

        // 禁用已选中行：移出选中集合并通知
        Int32 notified = -99;
        box.SelectionChanged = [&notified](ListBox&, Int32 index) { notified = index; };
        box.SelectOnly(1);          // 禁用行不可选中
        CHECK(box.SelectedIndex == -1);
        box.SetItemEnabled(1, true);
        box.SelectOnly(1);
        CHECK(box.SelectedIndex == 1);
        box.SetItemEnabled(1, false);
        CHECK(box.SelectedIndex == -1);
        CHECK(box.SelectedCount() == 0);
        CHECK(notified == -1);

        // 重新启用后可再次选中
        box.SetItemEnabled(1, true);
        CHECK(box.IsItemEnabled(1));
        CHECK(box.DisabledIndices.Count() == 0);
        box.SelectOnly(1);
        CHECK(box.SelectedIndex == 1);
    }

    CHECK_SECTION("本体520 / 选择入口跳过禁用行");
    {
        ListBox box;
        fill(box);
        box.SelectionMode = ListBox::SelectionModeType::Extended;
        box.SetItemEnabled(1, false);
        box.SetItemEnabled(3, false);

        box.SelectOnly(2);
        CHECK(box.SelectedIndex == 2);
        box.SelectOnly(3);          // 禁用：不改变
        CHECK(box.SelectedIndex == 2);
        CHECK(box.SelectedCount() == 1);

        box.Toggle(1);              // 禁用：不改变
        CHECK(!box.IsSelected(1));
        box.Toggle(4);
        CHECK(box.IsSelected(4));

        // 范围选择过滤禁用行，活动端落在可用行上
        box.SelectRange(0, 4);
        CHECK(box.SelectedIndex == 4);
        CHECK(box.SelectedCount() == 3);
        CHECK(box.IsSelected(0) && box.IsSelected(2) && box.IsSelected(4));
        CHECK(!box.IsSelected(1) && !box.IsSelected(3));

        // 活动端被禁用时整体不落地
        box.SelectRange(0, 3);
        CHECK(box.SelectedCount() == 3);
        CHECK(box.SelectedIndex == 4);

        box.SelectAll();
        CHECK(box.SelectedCount() == 3);
        CHECK(box.SelectedIndex == 4);
    }

    CHECK_SECTION("本体520 / 鼠标点击禁用行");
    {
        UiSurface surface(160, 120);
        auto* box = new ListBox();
        fill(*box);
        box->VisibleRows = 5;
        surface.SetRoot(box);
        surface.Render();

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        box->SelectOnly(0);
        args.Position = UiPoint(10, box->Padding.Top + GuiFont::LineHeight + 1);
        box->SetItemEnabled(1, false);
        // 禁用行上的点击被吞掉但不改变选中
        CHECK(box->OnMousePressed(args));
        CHECK(box->SelectedIndex == 0);
        CHECK(box->SelectedCount() == 1);
    }

    CHECK_SECTION("本体520 / 键盘跳过");
    {
        UiSurface surface(160, 120);
        auto* box = new ListBox();
        fill(*box);
        box->VisibleRows = 5;
        surface.SetRoot(box);
        surface.Render();
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == box);

        box->SetItemEnabled(1, false);
        box->SetItemEnabled(2, false);
        box->SelectOnly(0);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(box->SelectedIndex == 3);     // 跳过 1、2
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(box->SelectedIndex == 0);     // 反向同样跳过

        // 下方再无可用行：保持选中且事件已被消费
        box->SetItemEnabled(4, false);
        box->SelectOnly(3);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(box->SelectedIndex == 3);
        CHECK(box->SelectedCount() == 1);

        // End 落在禁用行时向后查找最近的可用行
        box->SelectOnly(0);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(box->SelectedIndex == 3);

        // Home 落在禁用行时向前查找
        box->SetItemEnabled(0, false);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(box->SelectedIndex == 3);     // 0/1/2 全禁用，保持
    }

    CHECK_SECTION("本体520 / 禁用行着色");
    {
        UiSurface surface(160, 120);
        auto* box = new ListBox();
        box->Items.PushBack(String("AB"));
        box->Items.PushBack(String("CD"));
        box->VisibleRows = 2;
        box->Foreground = Drawing::Color::FromArgb(0xFFFF0000u);
        box->DisabledForeground = Drawing::Color::FromArgb(0xFF00FF00u);
        surface.SetRoot(box);
        surface.Render();

        auto rowHasColor = [&surface](Int32 top, Int32 height, UInt32 color)
        {
            const SizeType frameHeight = surface.Frame().Height();
            const SizeType frameWidth = surface.Frame().Width();
            for (Int32 y = top; y < top + height && y < static_cast<Int32>(frameHeight); ++y)
            {
                for (SizeType x = 0; x < frameWidth; ++x)
                {
                    if (surface.Frame().Row(y)[x] == color) { return true; }
                }
            }
            return false;
        };
        const Int32 firstTop = box->GetFinalRect().Y + box->Padding.Top;
        CHECK(rowHasColor(firstTop, GuiFont::LineHeight, 0xFFFF0000u));
        CHECK(!rowHasColor(firstTop, GuiFont::LineHeight, 0xFF00FF00u));

        box->SetItemEnabled(0, false);
        surface.Render();
        CHECK(rowHasColor(firstTop, GuiFont::LineHeight, 0xFF00FF00u));
        CHECK(!rowHasColor(firstTop, GuiFont::LineHeight, 0xFFFF0000u));

        const Int32 secondTop = firstTop + GuiFont::LineHeight;
        CHECK(rowHasColor(secondTop, GuiFont::LineHeight, 0xFFFF0000u));
    }
}
