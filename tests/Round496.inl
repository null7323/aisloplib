// ============================================================================
//  第 496 批：Calendar 日期区间选择
//  oracle：区间自动排序并选中较晚一天、IsDayInRange 边界、区间底色渲染、
//  Shift+点击扩展、普通点击清除区间、跨月区间、ClearRange。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInputControls.h"

static void TestRound496()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体496 / 区间设置与判定");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        calendar->AllowRangeSelection = true;
        surface.SetRoot(calendar);
        surface.Render();

        calendar->SetSelectedRange(2024, 1, 10, 2024, 1, 20);
        CHECK(calendar->HasRange);
        CHECK(calendar->SelectedDay == 20);
        CHECK(calendar->IsDayInRange(10));
        CHECK(calendar->IsDayInRange(15));
        CHECK(calendar->IsDayInRange(20));
        CHECK(!calendar->IsDayInRange(9));
        CHECK(!calendar->IsDayInRange(21));

        // 反向参数自动排序，选中较晚的一天
        calendar->SetSelectedRange(2024, 1, 25, 2024, 1, 15);
        CHECK(calendar->SelectedDay == 25);
        CHECK(calendar->IsDayInRange(20));
        CHECK(!calendar->IsDayInRange(14));
        CHECK(calendar->RangeStartDay == 15);
        CHECK(calendar->RangeEndDay == 25);
    }

    CHECK_SECTION("本体496 / 区间底色");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        surface.SetRoot(calendar);
        calendar->SetSelectedRange(2024, 1, 10, 2024, 1, 20);
        surface.Render();

        const UiRect middle = calendar->GetDayRect(15);
        CHECK(surface.Frame().Row(middle.Y + 3)[middle.X + 3] ==
              calendar->RangeBackground.ToArgb());
        const UiRect outside = calendar->GetDayRect(21);
        CHECK(surface.Frame().Row(outside.Y + 3)[outside.X + 3] == 0xFFFFFFFFu);

        calendar->ClearRange();
        surface.Render();
        CHECK(!calendar->HasRange);
        CHECK(surface.Frame().Row(middle.Y + 3)[middle.X + 3] == 0xFFFFFFFFu);
    }

    CHECK_SECTION("本体496 / Shift 点击扩展与普通点击清除");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        calendar->AllowRangeSelection = true;
        surface.SetRoot(calendar);
        surface.Render();

        calendar->SetSelectedDate(2024, 1, 25);
        const UiRect fifth = calendar->GetDayRect(5);
        surface.SetInputModifiers(GuiModifierKeys::Shift);
        CHECK(surface.HandleMousePressed(fifth.X + 4, fifth.Y + 4,
                                         UiMouseButton::Left));
        surface.SetInputModifiers(GuiModifierKeys::None);
        CHECK(calendar->HasRange);
        CHECK(calendar->SelectedDay == 25);
        CHECK(calendar->IsDayInRange(10));

        const UiRect eighth = calendar->GetDayRect(8);
        CHECK(surface.HandleMousePressed(eighth.X + 4, eighth.Y + 4,
                                         UiMouseButton::Left));
        CHECK(!calendar->HasRange);
        CHECK(calendar->SelectedDay == 8);
    }

    CHECK_SECTION("本体496 / 跨月区间");
    {
        UiSurface surface(200, 180);
        auto* calendar = new Calendar();
        surface.SetRoot(calendar);
        calendar->SetSelectedRange(2024, 1, 28, 2024, 2, 3);
        CHECK(calendar->Month == 2);
        CHECK(calendar->SelectedDay == 3);
        CHECK(calendar->IsDayInRange(1));

        calendar->SetDisplayedMonth(2024, 1);
        CHECK(calendar->IsDayInRange(28));
        CHECK(calendar->IsDayInRange(30));
        CHECK(!calendar->IsDayInRange(27));
    }
}
