// ============================================================================
//  第 454 批：Calendar 月历
//  oracle：公历星期/天数换算、6×7 网格定位、选中与悬停高亮、点击选日、
//  导航按钮翻月、方向键/PageUp/PageDown/Home/End 跨月跨年、闰年钳制。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInputControls.h"

static void TestRound454()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体454 / 网格与默认选中");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        surface.SetRoot(calendar);
        surface.Render();

        CHECK(calendar->MeasureOverride(UiSize(0, 0)).Width == 168);   // 7 × 24
        CHECK(calendar->MeasureOverride(UiSize(0, 0)).Height == 156);  // 22 + 14 + 120
        CHECK(calendar->DaysInDisplayedMonth() == 31);

        // 2024-01-01 是周一：第 1 列、第 0 行
        const UiRect first = calendar->GetDayRect(1);
        CHECK(first.X == 24);
        CHECK(first.Y == 36);
        CHECK(first.Width == 24 && first.Height == 20);
        CHECK(calendar->GetDayRect(8).Y == 56);    // 下一周同一列
        CHECK(calendar->GetDayRect(0).Width == 0);
        CHECK(calendar->GetDayRect(32).Width == 0);
        CHECK(calendar->SelectedDateText() == String("2024-01-01"));
        CHECK(calendar->MonthTitle() == String("2024-01"));

        // 选中日期底色：单元格内缩 2 像素，取字形左侧像素
        CHECK(surface.Frame().Row(40)[28] == 0xFF0078D7u);
        CHECK(surface.Frame().Row(40)[48] == 0xFFFFFFFFu);  // 非选中格为日历底色
    }

    CHECK_SECTION("本体454 / 点击选日与导航");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        int changes = 0;
        calendar->SelectedDateChanged = [&](Calendar&) { ++changes; };
        surface.SetRoot(calendar);
        surface.Render();

        const UiRect day15 = calendar->GetDayRect(15);
        CHECK(surface.HandleMousePressed(day15.X + 4, day15.Y + 4, UiMouseButton::Left));
        CHECK(calendar->SelectedDay == 15);
        CHECK(calendar->SelectedDateText() == String("2024-01-15"));
        CHECK(changes == 1);

        // 点击导航按钮只翻月，不改变选中日期
        const UiRect next = calendar->GetNavigationRect(true);
        CHECK(surface.HandleMousePressed(next.X + 2, next.Y + 2, UiMouseButton::Left));
        CHECK(calendar->Month == 2);
        CHECK(calendar->SelectedDay == 15);
        CHECK(changes == 1);

        const UiRect previous = calendar->GetNavigationRect(false);
        CHECK(surface.HandleMousePressed(previous.X + 2, previous.Y + 2,
                                         UiMouseButton::Left));
        CHECK(calendar->Month == 1);

        // 空白格（当月第一天之前的列）不改变选中
        CHECK(!surface.HandleMousePressed(0, calendar->GetDayRect(1).Y + 4,
                                          UiMouseButton::Left));
        CHECK(calendar->SelectedDay == 15);
    }

    CHECK_SECTION("本体454 / 键盘逐日与翻月");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        surface.SetRoot(calendar);
        surface.SetFocusedElement(calendar);
        surface.Render();

        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(calendar->SelectedDay == 2);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(calendar->SelectedDay == 9);
        CHECK(surface.HandleKey(UiKey::Left, '\0'));
        CHECK(calendar->SelectedDay == 8);
        CHECK(surface.HandleKey(UiKey::Up, '\0'));
        CHECK(calendar->SelectedDay == 1);

        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(calendar->Month == 2);
        CHECK(calendar->SelectedDay == 1);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(calendar->SelectedDay == 29);   // 2024 闰年
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(calendar->SelectedDay == 1);
        CHECK(surface.HandleKey(UiKey::PageUp, '\0'));
        CHECK(calendar->Month == 1);

        // 31 日翻到 2 月自动钳制到 29 日
        calendar->SetSelectedDate(2024, 1, 31);
        CHECK(surface.HandleKey(UiKey::PageDown, '\0'));
        CHECK(calendar->Month == 2);
        CHECK(calendar->SelectedDay == 29);
        CHECK(calendar->SelectedDateText() == String("2024-02-29"));
    }

    CHECK_SECTION("本体454 / 跨年与闰年边界");
    {
        Calendar calendar;
        calendar.SetSelectedDate(2024, 12, 31);
        calendar.MoveSelectionDays(1);
        CHECK(calendar.SelectedDateText() == String("2025-01-01"));
        CHECK(calendar.Year == 2025 && calendar.Month == 1);

        calendar.MoveSelectionDays(-1);
        CHECK(calendar.SelectedDateText() == String("2024-12-31"));

        calendar.SetSelectedDate(2023, 2, 31);
        CHECK(calendar.SelectedDay == 28);   // 平年 2 月
        calendar.SetSelectedDate(2024, 2, 31);
        CHECK(calendar.SelectedDay == 29);
        CHECK(calendar.DaysInDisplayedMonth() == 29);

        calendar.ClearSelection();
        CHECK(calendar.SelectedDateText().IsEmpty());
        calendar.SetSelectedDate(2024, 3, 1);
        CHECK(calendar.HasSelection);
        CHECK(calendar.SelectedDateText() == String("2024-03-01"));
    }

    CHECK_SECTION("本体454 / 主题色与悬停");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        surface.SetRoot(calendar);
        surface.Render();
        CHECK(surface.Frame().Row(40)[28] == 0xFF0078D7u);

        calendar->ApplyThemeAccent(Drawing::Color::FromArgb(0xFF22C55Eu));
        surface.Render();
        CHECK(surface.Frame().Row(40)[28] == 0xFF22C55Eu);

        // 悬停第 2 天：底色替换；移到标题区后消失
        const UiRect cell = calendar->GetDayRect(2);
        surface.HandleMouseMove(cell.X + 4, cell.Y + 4);
        surface.Render();
        CHECK(surface.Frame().Row(cell.Y + 4)[cell.X + 4] == 0xFFE8F0FEu);
        surface.HandleMouseMove(10, 5);
        surface.Render();
        CHECK(surface.Frame().Row(cell.Y + 4)[cell.X + 4] == 0xFFFFFFFFu);
    }
}
