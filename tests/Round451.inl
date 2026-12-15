// ============================================================================
//  第 451 批：圆弧与扇形
//  oracle：扇形按角度填充对应象限；负扫掠反向；圆弧只描边不填充；
//  FillPolygon/Stroke 的像素位置与中心/半径一致。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiShapes.h"

static void TestRound451()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体451 / 扇形填充");
    {
        UiSurface surface(100, 100);
        auto* pie = new PieShape();
        pie->StartAngle = 0.0;
        pie->SweepAngle = 90.0;
        pie->Fill = Drawing::Color::FromArgb(0xFFFF0000u);
        surface.SetRoot(pie);
        surface.Render();
        CHECK(surface.Frame().Row(75)[75] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(25)[25] == 0xFF202020u);
        CHECK(surface.Frame().Row(50)[50] == 0xFFFF0000u);   // 中心

        // 负扫掠：填充右上象限
        pie->StartAngle = 0.0;
        pie->SweepAngle = -90.0;
        pie->Fill = Drawing::Color::FromArgb(0xFF0000FFu);
        surface.Render();
        CHECK(surface.Frame().Row(25)[75] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(75)[75] == 0xFF202020u);
    }

    CHECK_SECTION("本体451 / 圆弧描边");
    {
        UiSurface surface(100, 100);
        auto* arc = new ArcShape();
        arc->StartAngle = 0.0;
        arc->SweepAngle = 90.0;
        arc->Stroke = Drawing::Color::FromArgb(0xFF00FF00u);
        arc->StrokeThickness = 1;
        surface.SetRoot(arc);
        surface.Render();

        bool greenFound = false;
        for (Int32 y = 80; y <= 90 && !greenFound; ++y)
        {
            for (Int32 x = 80; x <= 90; ++x)
            {
                if (surface.Frame().Row(y)[x] == 0xFF00FF00u)
                {
                    greenFound = true;
                    break;
                }
            }
        }
        CHECK(greenFound);
        // 对侧象限没有描边
        bool outsideFound = false;
        for (Int32 y = 10; y <= 20 && !outsideFound; ++y)
        {
            for (Int32 x = 10; x <= 20; ++x)
            {
                if (surface.Frame().Row(y)[x] == 0xFF00FF00u)
                {
                    outsideFound = true;
                }
            }
        }
        CHECK(!outsideFound);
    }
}
