// ============================================================================
//  第 435 批：ProgressBar 不确定态、垂直、条纹与圆角
//  oracle：进度按 [Minimum, Maximum] 映射；垂直方向自底向上；不确定态按相位
//  滑动 30% 块；条纹随相位移动；圆角轨道不覆盖四角。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiControls.h"

static void TestRound435()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体435 / 区间与水平填充");
    {
        UiSurface surface(104, 16);
        auto* bar = new ProgressBar();
        bar->Value = 50.0;
        bar->TrackColor = Drawing::Color::FromArgb(0xFFC0C0C0u);
        bar->Fill = Drawing::Color::FromArgb(0xFF008000u);
        surface.SetRoot(bar);
        surface.Render();
        CHECK(surface.Frame().Row(8)[10] == 0xFF008000u);
        CHECK(surface.Frame().Row(8)[70] == 0xFFC0C0C0u);

        bar->Minimum = 20.0;
        bar->Maximum = 80.0;
        bar->Value = 20.0;
        surface.Render();
        CHECK(surface.Frame().Row(8)[10] == 0xFFC0C0C0u);   // 0%
        bar->Value = 80.0;
        surface.Render();
        CHECK(surface.Frame().Row(8)[70] == 0xFF008000u);   // 100%
    }

    CHECK_SECTION("本体435 / 垂直方向");
    {
        UiSurface surface(16, 104);
        auto* bar = new ProgressBar();
        bar->Orientation = ProgressBar::OrientationType::Vertical;
        bar->Value = 25.0;
        bar->TrackColor = Drawing::Color::FromArgb(0xFFC0C0C0u);
        bar->Fill = Drawing::Color::FromArgb(0xFF008000u);
        surface.SetRoot(bar);
        surface.Render();
        CHECK(bar->MeasureOverride(UiSize(200, 200)).Width == 16);
        CHECK(surface.Frame().Row(90)[8] == 0xFF008000u);   // 底部 25%
        CHECK(surface.Frame().Row(10)[8] == 0xFFC0C0C0u);
    }

    CHECK_SECTION("本体435 / 不确定态滑动");
    {
        UiSurface surface(104, 16);
        auto* bar = new ProgressBar();
        bar->IsIndeterminate = true;
        bar->TrackColor = Drawing::Color::FromArgb(0xFFC0C0C0u);
        bar->Fill = Drawing::Color::FromArgb(0xFF008000u);
        surface.SetRoot(bar);
        surface.Render();
        CHECK(surface.Frame().Row(8)[10] == 0xFFC0C0C0u);   // 相位 0 时块在左侧外

        bar->Advance(600);                                   // 周期 1200 → 0.5
        CHECK(bar->Phase > 0.49 && bar->Phase < 0.51);
        surface.Render();
        CHECK(surface.Frame().Row(8)[40] == 0xFF008000u);   // 块在 35%..65%
        CHECK(surface.Frame().Row(8)[10] == 0xFFC0C0C0u);

        bar->Advance(900);                                   // 回绕到 0.25
        CHECK(bar->Phase > 0.24 && bar->Phase < 0.26);
        bar->Advance(2000);
        CHECK(bar->Phase >= 0.0 && bar->Phase < 1.0);
    }

    CHECK_SECTION("本体435 / 条纹与圆角");
    {
        UiSurface surface(104, 16);
        auto* bar = new ProgressBar();
        bar->Value = 100.0;
        bar->ShowStripes = true;
        bar->TrackColor = Drawing::Color::FromArgb(0xFFC0C0C0u);
        bar->Fill = Drawing::Color::FromArgb(0xFF008000u);
        bar->StripeColor = Drawing::Color::FromArgb(0xFFFF0000u);
        surface.SetRoot(bar);
        surface.Render();
        CHECK(surface.Frame().Row(8)[2] == 0xFFFF0000u);    // 条纹起点
        CHECK(surface.Frame().Row(8)[9] == 0xFF008000u);    // 7 像素后回到填充色

        UiSurface rounded(104, 16);
        auto* roundBar = new ProgressBar();
        roundBar->Value = 0.0;
        roundBar->CornerRadius = 8;
        roundBar->TrackColor = Drawing::Color::FromArgb(0xFF008000u);
        rounded.SetRoot(roundBar);
        rounded.Render();
        CHECK(rounded.Frame().Row(2)[2] == 0xFF202020u);    // 圆角外仍是背景
        CHECK(rounded.Frame().Row(2)[52] == 0xFF008000u);   // 顶边中心被轨道覆盖
    }
}
