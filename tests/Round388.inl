// ============================================================================
//  第 388 批：分段选择、开关与星级评分
//  oracle：像素检查选中/悬停/轨道/旋钮/星星；鼠标输入驱动选择、切换与评分，
//  并核对 DelegateList 回调次数与参数。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound388()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体388 / 分段选择器");
    {
        UiSurface surface(240, 32);
        auto* segmented = new SegmentedControl();
        segmented->Segments = {String("Day"), String("Week"), String("Month")};
        segmented->SelectedIndex = 0;
        segmented->BackgroundColor = Drawing::Color::FromArgb(0xFF2D2D30u);
        segmented->SelectedBackground = Drawing::Color::FromArgb(0xFF4F8CFFu);
        segmented->HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u);
        segmented->BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        segmented->CornerRadius = 8;
        Int32 lastSelected = -1;
        (void)segmented->AddSelectionHandler(
            [&lastSelected](SegmentedControl&, Int32 index)
            { lastSelected = index; });
        surface.SetRoot(segmented);
        surface.Render();

        CHECK(std::string(segmented->GetTypeName()) == "SegmentedControl");
        CHECK(surface.Frame().Row(16)[20] == 0xFF4F8CFFu);
        CHECK(surface.Frame().Row(16)[220] == 0xFF2D2D30u);

        CHECK(surface.HandleMousePressed(200, 16, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(200, 16, UiMouseButton::Left));
        CHECK(segmented->SelectedIndex == 2);
        CHECK(lastSelected == 2);
        surface.Render();
        CHECK(surface.Frame().Row(16)[220] == 0xFF4F8CFFu);
        CHECK(surface.Frame().Row(16)[20] == 0xFF2D2D30u);

        CHECK(surface.HandleMouseMove(120, 16));
        surface.Render();
        CHECK(surface.Frame().Row(16)[90] == 0xFF3E3E42u);

        segmented->SetSelected(99);
        CHECK(segmented->SelectedIndex == 2);
        CHECK(lastSelected == 2);
        segmented->SetSelected(1);
        CHECK(segmented->SelectedIndex == 1);
        CHECK(lastSelected == 1);
    }

    CHECK_SECTION("本体388 / 开关");
    {
        UiSurface surface(80, 40);
        auto* toggle = new Switch();
        toggle->OffColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        toggle->OnColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        toggle->KnobColor = Drawing::Color::White;
        toggle->Duration = 0.15;
        Int32 toggles = 0;
        bool lastState = false;
        (void)toggle->AddToggleHandler(
            [&toggles, &lastState](Switch&, bool value)
            { ++toggles; lastState = value; });
        surface.SetRoot(toggle);
        surface.Render();

        CHECK(std::string(toggle->GetTypeName()) == "Switch");
        CHECK(surface.Frame().Row(20)[30] == 0xFFFFFFFFu);
        CHECK(surface.Frame().Row(20)[50] == 0xFF3E3E42u);
        CHECK(toggle->Progress() == 0.0);

        CHECK(surface.HandleMousePressed(40, 20, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(40, 20, UiMouseButton::Left));
        CHECK(toggle->IsOn);
        CHECK(toggles == 1);
        CHECK(lastState);
        CHECK(toggle->Progress() == 0.0);

        toggle->Advance(0.075);
        CHECK(toggle->Progress() > 0.49 && toggle->Progress() < 0.51);
        surface.Render();
        CHECK(surface.Frame().Row(20)[40] == 0xFFFFFFFFu);

        toggle->Advance(1.0);
        CHECK(toggle->Progress() == 1.0);
        surface.Render();
        CHECK(surface.Frame().Row(20)[55] == 0xFFFFFFFFu);
        CHECK(surface.Frame().Row(20)[25] == 0xFF4F8CFFu);

        toggle->SetIsOn(false, false);
        CHECK(!toggle->IsOn);
        CHECK(toggle->Progress() == 0.0);
        CHECK(toggles == 2);
        toggle->SetIsOn(false, false);
        CHECK(toggles == 2);
        toggle->Advance(-1.0);
        CHECK(toggle->Progress() == 0.0);
    }

    CHECK_SECTION("本体388 / 星级评分");
    {
        UiSurface surface(140, 30);
        auto* rating = new RatingControl();
        rating->Max = 5;
        rating->Value = 3;
        rating->StarColor = Drawing::Color::FromArgb(0xFFF59E0Bu);
        rating->EmptyColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        rating->HoverColor = Drawing::Color::FromArgb(0xFFFBBF24u);
        Int32 lastValue = -1;
        (void)rating->AddRateHandler(
            [&lastValue](RatingControl&, Int32 value)
            { lastValue = value; });
        surface.SetRoot(rating);
        surface.Render();

        CHECK(std::string(rating->GetTypeName()) == "RatingControl");
        CHECK(surface.Frame().Row(15)[14] == 0xFFF59E0Bu);
        CHECK(surface.Frame().Row(15)[70] == 0xFFF59E0Bu);
        CHECK(surface.Frame().Row(15)[98] == 0xFF3E3E42u);

        CHECK(surface.HandleMousePressed(98, 15, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(98, 15, UiMouseButton::Left));
        CHECK(rating->Value == 4);
        CHECK(lastValue == 4);
        surface.Render();
        CHECK(surface.Frame().Row(15)[98] == 0xFFF59E0Bu);

        CHECK(surface.HandleMousePressed(98, 15, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(98, 15, UiMouseButton::Left));
        CHECK(rating->Value == 0);
        CHECK(lastValue == 0);
        surface.Render();
        CHECK(surface.Frame().Row(15)[14] == 0xFF3E3E42u);

        CHECK(surface.HandleMousePressed(42, 15, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(42, 15, UiMouseButton::Left));
        CHECK(rating->Value == 2);

        CHECK(surface.HandleMouseMove(70, 15));
        surface.Render();
        CHECK(surface.Frame().Row(15)[70] == 0xFFFBBF24u);

        CHECK(surface.HandleMousePressed(135, 15, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(135, 15, UiMouseButton::Left));
        CHECK(rating->Value == 5);

        rating->SetValue(99);
        CHECK(rating->Value == 5);
        rating->SetValue(-3);
        CHECK(rating->Value == 0);

        UiSurface zeroSurface(60, 20);
        auto* zero = new RatingControl();
        zero->Max = 0;
        zero->Value = 2;
        zeroSurface.SetRoot(zero);
        zeroSurface.Render();
        CHECK(zeroSurface.Frame().Row(10)[30] == 0xFF202020u);
        zero->SetValue(3);
        CHECK(zero->Value == 0);
    }

    CHECK_SECTION("本体388 / 主题钩子");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        SegmentedControl segmented;
        segmented.ApplyThemeAccent(accent);
        CHECK(segmented.SelectedBackground == accent);

        Switch toggle;
        toggle.ApplyThemeAccent(accent);
        CHECK(toggle.OnColor == accent);

        RatingControl rating;
        rating.ApplyThemeAccent(accent);
        CHECK(rating.StarColor == accent);
    }
}
