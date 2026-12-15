// ============================================================================
//  第 442 批：箱线图、甘特图与帕累托图
//  oracle：箱线图须线/箱体/中位数按轴映射；甘特图条形按时间比例定位；
//  帕累托图柱高与累计折线顶点正确；空数据/零总量安全返回。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiChartsExtra.h"

static void TestRound442()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体442 / 箱线图");
    {
        UiSurface surface(120, 100);
        auto* chart = new BoxPlotChart();
        chart->LineColor = Drawing::Color::FromArgb(0xFF404040u);
        chart->DefaultFill = Drawing::Color::FromArgb(0xFF4F8CFFu);
        BoxPlotDatum box;
        box.Minimum = 0.0;
        box.Q1 = 25.0;
        box.Median = 50.0;
        box.Q3 = 75.0;
        box.Maximum = 100.0;
        chart->Boxes.push_back(box);
        surface.SetRoot(chart);
        surface.Render();

        CHECK(surface.Frame().Row(10)[60] == 0xFF404040u);   // 上须
        CHECK(surface.Frame().Row(40)[60] == 0xFF4F8CFFu);   // 箱体填充
        CHECK(surface.Frame().Row(50)[60] == 0xFF404040u);   // 中位数线
        CHECK(surface.Frame().Row(90)[60] == 0xFF404040u);   // 下须
        CHECK(surface.Frame().Row(6)[56] == 0xFF404040u);    // 上端帽

        // 固定轴：0..200 时同一点位下移
        chart->AutoScale = false;
        chart->AxisMinimum = 0.0;
        chart->AxisMaximum = 200.0;
        surface.Render();
        CHECK(surface.Frame().Row(70)[60] == 0xFF4F8CFFu);   // 75 在 200 轴中约为 61..83
    }

    CHECK_SECTION("本体442 / 甘特图");
    {
        UiSurface surface(120, 100);
        auto* chart = new GanttChart();
        chart->TrackColor = Drawing::Color::FromArgb(0xFFE6E6E6u);
        chart->DefaultFill = Drawing::Color::FromArgb(0xFF4F8CFFu);
        GanttTask first;
        first.Start = 10.0;
        first.Duration = 20.0;
        GanttTask second;
        second.Start = 0.0;
        second.Duration = 10.0;
        chart->Tasks.push_back(first);
        chart->Tasks.push_back(second);
        surface.SetRoot(chart);
        surface.Render();

        CHECK(surface.Frame().Row(10)[50] == 0xFF4F8CFFu);   // 第一条 [42,114)
        CHECK(surface.Frame().Row(10)[10] == 0xFFE6E6E6u);   // 轨道空白
        CHECK(surface.Frame().Row(30)[20] == 0xFF4F8CFFu);   // 第二条 [6,42)
        CHECK(chart->MeasureOverride(UiSize(0, 0)).Height == 40);

        chart->Tasks.clear();
        surface.Render();
        CHECK(surface.Frame().Row(10)[50] == 0xFF202020u);   // 空数据不出图
    }

    CHECK_SECTION("本体442 / 帕累托图");
    {
        UiSurface surface(106, 100);
        auto* chart = new ParetoChart();
        chart->DefaultBar = Drawing::Color::FromArgb(0xFF4F8CFFu);
        chart->LineColor = Drawing::Color::FromArgb(0xFFD97706u);
        chart->Values.push_back(50.0);
        chart->Values.push_back(30.0);
        chart->Values.push_back(20.0);
        surface.SetRoot(chart);
        surface.Render();

        CHECK(surface.Frame().Row(50)[10] == 0xFF4F8CFFu);   // 第一柱 100%
        CHECK(surface.Frame().Row(80)[80] == 0xFF4F8CFFu);   // 第三柱 40%
        CHECK(surface.Frame().Row(50)[19] == 0xFFD97706u);   // 累计 50% 顶点
        CHECK(surface.Frame().Row(22)[52] == 0xFFD97706u);   // 累计 80% 顶点

        chart->Values.clear();
        surface.Render();
        CHECK(surface.Frame().Row(50)[10] == 0xFF202020u);
    }
}
