// ============================================================================
//  第 383 批：GUI 图标/徽章/头像、图表控件与动画工具
//  oracle：像素检查图标/圆环/柱状/折线；动画检查端点、中点与时钟回绕。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cmath>
#include <cstddef>
#include <vector>

static void TestRound383()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体383 / 图标与徽章");
    {
        UiSurface icons(20, 20);
        auto* icon = new Icon();
        icon->Kind = GuiIconKind::Plus;
        icon->Foreground = Drawing::Color::White;
        icons.SetRoot(icon);
        icons.Render();
        SizeType whitePixels = 0;
        for (SizeType y = 0; y < icons.Frame().Height(); ++y)
        {
            const UInt32* row = icons.Frame().Row(y);
            for (SizeType x = 0; x < icons.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFFFFFFu)
                {
                    ++whitePixels;
                }
            }
        }
        CHECK(whitePixels > 20);
        CHECK(icons.Frame().Row(0)[0] == 0xFF202020u);

        UiSurface badge(70, 30);
        auto* tag = new Badge();
        tag->Text = String("NEW");
        tag->Background = Drawing::Color::FromArgb(0xFF7C3AEDu);
        tag->Foreground = Drawing::Color::White;
        badge.SetRoot(tag);
        badge.Render();
        CHECK(badge.Frame().Row(15)[8] == 0xFF7C3AEDu);
        SizeType textPixels = 0;
        for (SizeType y = 0; y < badge.Frame().Height(); ++y)
        {
            const UInt32* row = badge.Frame().Row(y);
            for (SizeType x = 0; x < badge.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFFFFFFu)
                {
                    ++textPixels;
                }
            }
        }
        CHECK(textPixels > 10);
    }

    CHECK_SECTION("本体383 / 头像与圆形裁剪");
    {
        UiSurface avatar(48, 48);
        auto* user = new Avatar();
        user->Fill = Drawing::Color::FromArgb(0xFF22C55Eu);
        user->Initials = String("AB");
        avatar.SetRoot(user);
        avatar.Render();
        CHECK(avatar.Frame().Row(0)[0] == 0xFF202020u);
        CHECK(avatar.Frame().Row(2)[2] == 0xFF202020u);
        CHECK(avatar.Frame().Row(24)[10] == 0xFF22C55Eu);
        bool hasWhite = false;
        for (SizeType y = 18; y < 30; ++y)
        {
            const UInt32* row = avatar.Frame().Row(y);
            for (SizeType x = 12; x < 36; ++x)
            {
                if (row[x] == 0xFFFFFFFFu)
                {
                    hasWhite = true;
                }
            }
        }
        CHECK(hasWhite);
    }

    CHECK_SECTION("本体383 / 折线、柱状与环图");
    {
        UiSurface spark(120, 40);
        auto* line = new Sparkline();
        line->Values = {0.0, 10.0, 5.0, 20.0, 15.0};
        line->Stroke = Drawing::Color::White;
        line->Fill = Drawing::Color::Transparent;
        spark.SetRoot(line);
        spark.Render();
        SizeType strokePixels = 0;
        for (SizeType y = 0; y < spark.Frame().Height(); ++y)
        {
            const UInt32* row = spark.Frame().Row(y);
            for (SizeType x = 0; x < spark.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFFFFFFFu)
                {
                    ++strokePixels;
                }
            }
        }
        CHECK(strokePixels > 40);

        UiSurface bars(120, 60);
        auto* chart = new BarChart();
        chart->Values = {1.0, 2.0, 3.0};
        chart->BarColor = Drawing::Color::FromArgb(0xFFEF4444u);
        chart->Gap = 4;
        bars.SetRoot(chart);
        bars.Render();
        CHECK(bars.Frame().Row(55)[8] == 0xFFEF4444u);
        CHECK(bars.Frame().Row(20)[90] == 0xFFEF4444u);

        UiSurface donut(120, 120);
        auto* ring = new DonutChart();
        ring->Values = {1.0, 1.0, 1.0, 1.0};
        ring->Colors = {Drawing::Color::Red, Drawing::Color::Green,
                        Drawing::Color::Blue, Drawing::Color::White};
        ring->Thickness = 12;
        donut.SetRoot(ring);
        donut.Render();
        CHECK(donut.Frame().Row(60)[60] == 0xFF202020u);
        CHECK(donut.Frame().Row(10)[60] != 0xFF202020u);
    }

    CHECK_SECTION("本体383 / 样式表与图表颜色");
    {
        GuiTheme theme = GuiTheme::Light();
        StyleSheet sheet;
        StyleRule rule;
        rule.Selector.Type = String("Sparkline");
        rule.Setters.StrokeColor = Drawing::Color::FromArgb(0xFF7C3AEDu);
        sheet.Add(rule);
        auto* spark = new Sparkline();
        spark->Values = {1.0, 2.0};
        theme.Apply(*spark);
        CHECK(spark->Stroke == theme.Palette.Accent);
        sheet.Apply(*spark);
        CHECK(spark->Stroke == Drawing::Color::FromArgb(0xFF7C3AEDu));

        auto* badge = new Badge();
        badge->Text = String("9");
        theme.Apply(*badge);
        CHECK(badge->Background == theme.Palette.Accent);
        CHECK(badge->Foreground == Drawing::Color::White);
    }

    CHECK_SECTION("本体383 / 缓动与动画时钟");
    {
        CHECK(EaseLinear(-1.0f) == 0.0f);
        CHECK(EaseLinear(0.5f) == 0.5f);
        CHECK(EaseLinear(2.0f) == 1.0f);
        CHECK(std::fabs(EaseInOutCubic(0.5f) - 0.5f) < 1e-6f);
        CHECK(EaseInOutCubic(0.0f) == 0.0f);
        CHECK(EaseInOutCubic(1.0f) == 1.0f);
        CHECK(std::fabs(EaseOutBack(0.0f)) < 1e-6f);
        CHECK(std::fabs(EaseOutBack(1.0f) - 1.0f) < 1e-6f);

        ColorTween colors;
        colors.From = Drawing::Color::Red;
        colors.To = Drawing::Color::Blue;
        const Drawing::Color middle = colors.Sample(0.5f);
        CHECK(middle.R == 128 && middle.G == 0 && middle.B == 128);
        CHECK(middle.A == 255);
        CHECK(colors.Sample(-1.0f) == Drawing::Color::Red);
        CHECK(colors.Sample(2.0f) == Drawing::Color::Blue);

        FloatTween floats;
        floats.From = 10.0f;
        floats.To = 20.0f;
        CHECK(floats.Sample(0.25f) == 12.5f);

        AnimationClock clock(1.0);
        CHECK(!clock.Finished());
        CHECK(clock.Progress() == 0.0f);
        clock.Advance(0.5);
        CHECK(std::fabs(clock.Progress() - 0.5f) < 1e-6f);
        CHECK(!clock.Finished());
        clock.Advance(0.6);
        CHECK(clock.Finished());
        CHECK(clock.Progress() == 1.0f);
        clock.Advance(0.5);
        CHECK(clock.Progress() == 1.0f);

        AnimationClock loop(0.5, true);
        loop.Advance(0.75);
        CHECK(std::fabs(loop.Progress() - 0.5f) < 1e-6f);
        CHECK(!loop.Finished());
        CHECK(loop.Sample(EaseLinear) == 0.5f);

        AnimationClock instant(0.0);
        CHECK(instant.Finished());
        CHECK(instant.Progress() == 1.0f);
    }
}
