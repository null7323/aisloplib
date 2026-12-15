// ============================================================================
//  第 457 批：DatePicker 与 TimePicker
//  oracle：ISO 日期格式化与闰年钳制、浮层开合与选日采用、键盘导航、
//  时间字段步进与回绕、按钮点击与焦点反馈。
// ============================================================================
#include "../ASL/Gui/GuiDatePicker.h"

static void TestRound457()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体457 / 日期格式化与钳制");
    {
        DatePicker picker;
        CHECK(picker.DisplayText() == String("2026-01-01"));
        CHECK(picker.SetDate(2024, 2, 29));
        CHECK(picker.DisplayText() == String("2024-02-29"));

        Int32 changes = 0;
        picker.DateChanged = [&changes](DatePicker&) { ++changes; };
        CHECK(picker.SetDate(2023, 2, 29));           // 非闰年钳到 28 日
        CHECK(picker.DisplayText() == String("2023-02-28"));
        CHECK(changes == 1);
        CHECK(!picker.SetDate(2023, 2, 28));          // 同值不触发回调
        CHECK(changes == 1);

        picker.SetDate(2025, 13, 0);                  // 月/日越界
        CHECK(picker.DisplayText() == String("2025-12-01"));
        picker.SetDate(0, -5, 9999);
        CHECK(picker.DisplayText() == String("0001-01-31"));
    }

    CHECK_SECTION("本体457 / 浮层开合与布局");
    {
        UiSurface surface(240, 160);
        auto* panel = new StackPanel();
        auto* picker = new DatePicker();
        panel->AddChild(picker);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(picker->GetDropDownRect().Width == 0);
        CHECK(picker->GetToggleRect().Width > 0);
        CHECK(picker->GetToggleRect().X + picker->GetToggleRect().Width ==
              picker->GetFinalRect().X + picker->GetFinalRect().Width);

        CHECK(picker->OpenDropDown());
        CHECK(!picker->OpenDropDown());
        surface.Render();
        const UiRect drop = picker->GetDropDownRect();
        CHECK(drop.Width == picker->GetFinalRect().Width);
        CHECK(drop.Y == picker->GetFinalRect().Y + picker->GetFinalRect().Height);
        CHECK(drop.Height > 60);

        // 点击箭头收起，再点展开
        const UiRect toggle = picker->GetToggleRect();
        const UiPoint center(toggle.X + toggle.Width / 2, toggle.Y + toggle.Height / 2);
        CHECK(surface.HandleMousePressed(center.X, center.Y, UiMouseButton::Left));
        CHECK(!picker->IsDropDownOpen);
        CHECK(surface.HandleMousePressed(center.X, center.Y, UiMouseButton::Left));
        CHECK(picker->IsDropDownOpen);
    }

    CHECK_SECTION("本体457 / 浮层点击选日");
    {
        UiSurface surface(280, 200);
        auto* panel = new StackPanel();
        auto* picker = new DatePicker();
        picker->SetDate(2024, 3, 1);
        panel->AddChild(picker);
        surface.SetRoot(panel);
        picker->OpenDropDown();
        surface.Render();

        // 2024-03-01 是周五：col=5, row=0；点第 15 日（col=5, row=2）
        const UiRect drop = picker->GetDropDownRect();
        const Int32 x = drop.X + 5 * picker->PopupCalendar.CellWidth +
                        picker->PopupCalendar.CellWidth / 2;
        const Int32 y = drop.Y + picker->PopupCalendar.HeaderHeight +
                        picker->PopupCalendar.WeekdayHeight +
                        2 * picker->PopupCalendar.CellHeight +
                        picker->PopupCalendar.CellHeight / 2;
        CHECK(surface.HandleMousePressed(x, y, UiMouseButton::Left));
        CHECK(picker->DisplayText() == String("2024-03-15"));
        CHECK(!picker->IsDropDownOpen);
    }

    CHECK_SECTION("本体457 / 键盘选日与取消");
    {
        UiSurface surface(240, 160);
        auto* panel = new StackPanel();
        auto* picker = new DatePicker();
        picker->SetDate(2024, 1, 10);
        panel->AddChild(picker);
        surface.SetRoot(panel);
        surface.SetFocusedElement(picker);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Down, '\0'));  // 展开
        CHECK(picker->IsDropDownOpen);
        CHECK(surface.HandleKey(UiKey::Right, '\0')); // 日历里右移一天
        CHECK(surface.HandleKey(UiKey::Enter, '\0')); // 采用并收起
        CHECK(!picker->IsDropDownOpen);
        CHECK(picker->DisplayText() == String("2024-01-11"));

        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(surface.HandleKey(UiKey::Escape, '\0'));
        CHECK(!picker->IsDropDownOpen);
        CHECK(picker->DisplayText() == String("2024-01-11"));
    }

    CHECK_SECTION("本体457 / 时间步进与回绕");
    {
        TimePicker picker;
        CHECK(picker.DisplayText() == String("09:30"));
        Int32 changes = 0;
        picker.TimeChanged = [&changes](TimePicker&) { ++changes; };

        CHECK(picker.SetTime(24, 60));                // 回绕成 00:00
        CHECK(picker.DisplayText() == String("00:00"));
        CHECK(changes == 1);
        CHECK(picker.SetTime(-1, -1));                // 回绕成 23:59
        CHECK(picker.DisplayText() == String("23:59"));
        CHECK(changes == 2);

        picker.SetActiveField(1);
        CHECK(picker.Step(1));
        CHECK(picker.DisplayText() == String("23:00"));
        picker.SetActiveField(0);
        CHECK(picker.Step(1));
        CHECK(picker.DisplayText() == String("00:00"));
        CHECK(!picker.SetTime(0, 0));
        CHECK(changes == 4);
    }

    CHECK_SECTION("本体457 / 时间键盘与按钮");
    {
        UiSurface surface(240, 80);
        auto* panel = new StackPanel();
        auto* picker = new TimePicker();
        picker->SetTime(10, 20);
        panel->AddChild(picker);
        surface.SetRoot(panel);
        surface.SetFocusedElement(picker);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(picker->ActiveField == 1);
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(picker->DisplayText() == String("10:21"));
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(picker->DisplayText() == String("09:21"));
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(picker->DisplayText() == String("23:59"));
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(picker->DisplayText() == String("00:00"));

        // 上按钮把小时加一
        const UiRect up = picker->GetButtonRect(true);
        CHECK(up.Width > 0);
        CHECK(surface.HandleMousePressed(up.X + up.Width / 2, up.Y + up.Height / 2,
                                         UiMouseButton::Left));
        CHECK(picker->DisplayText() == String("01:00"));

        // 焦点边框切换
        const Drawing::Color focused = picker->BorderBrush;
        surface.SetFocusedElement(nullptr);
        CHECK(picker->BorderBrush != focused);
    }
}
