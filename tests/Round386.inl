// ============================================================================
//  第 386 批：散点图、堆叠柱状图与瀑布图
//  oracle：像素检查网格交点、散点坐标、堆叠段颜色/位置与瀑布图
//  正负增量及总计柱。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound386()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体386 / 散点图");
    {
        UiSurface surface(120, 80);
        auto* plot = new ScatterPlot();
        plot->Points = {ScatterPoint{0.0, 0.0}, ScatterPoint{1.0, 1.0},
                        ScatterPoint{0.5, 0.5}};
        plot->AutoRange = false;
        plot->MinX = 0.0;
        plot->MaxX = 1.0;
        plot->MinY = 0.0;
        plot->MaxY = 1.0;
        plot->PointSize = 2;
        plot->PointColor = Drawing::Color::FromArgb(0xFFFF0000u);
        plot->GridColor = Drawing::Color::FromArgb(0xFF102030u);
        plot->GridDivisions = 4;
        surface.SetRoot(plot);
        surface.Render();

        CHECK(std::string(plot->GetTypeName()) == "ScatterPlot");
        CHECK(surface.Frame().Row(71)[8] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(8)[111] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(40)[59] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(8)[20] == 0xFF102030u);
        CHECK(surface.Frame().Row(20)[8] == 0xFF102030u);
        CHECK(surface.Frame().Row(0)[0] == 0xFF202020u);

        // 自动值域：单点也能落在网格内且不除零
        UiSurface single(80, 60);
        auto* one = new ScatterPlot();
        one->AutoRange = true;
        one->Points = {ScatterPoint{7.0, 9.0}};
        one->PointColor = Drawing::Color::White;
        single.SetRoot(one);
        single.Render();
        CHECK(single.Frame().Row(51)[8] == 0xFFFFFFFFu);
    }

    CHECK_SECTION("本体386 / 堆叠柱状图");
    {
        UiSurface surface(100, 100);
        auto* chart = new StackedBarChart();
        chart->Series = {{1.0, 1.0}, {1.0, 3.0}};
        chart->Colors = {Drawing::Color::FromArgb(0xFF0000FFu),
                         Drawing::Color::FromArgb(0xFF00FF00u)};
        chart->Gap = 6;
        chart->CornerRadius = 0;
        surface.SetRoot(chart);
        surface.Render();

        CHECK(std::string(chart->GetTypeName()) == "StackedBarChart");
        // 第一组 x=4..46，第二组 x=53..95
        CHECK(surface.Frame().Row(88)[25] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(60)[25] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(88)[74] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(40)[74] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(0)[0] == 0xFF202020u);

        // 空数据与非正值不绘制
        UiSurface blank(80, 60);
        auto* empty = new StackedBarChart();
        empty->Series = {{0.0}, {-2.0}};
        blank.SetRoot(empty);
        blank.Render();
        CHECK(blank.Frame().Row(30)[40] == 0xFF202020u);
    }

    CHECK_SECTION("本体386 / 瀑布图");
    {
        UiSurface surface(160, 100);
        auto* chart = new WaterfallChart();
        chart->Deltas = {3.0, -1.0, 2.0};
        chart->Start = 0.0;
        chart->ShowTotal = true;
        chart->Gap = 4;
        chart->CornerRadius = 0;
        chart->PositiveColor = Drawing::Color::FromArgb(0xFF00FF00u);
        chart->NegativeColor = Drawing::Color::FromArgb(0xFFFF0000u);
        chart->TotalColor = Drawing::Color::FromArgb(0xFF0000FFu);
        surface.SetRoot(chart);
        surface.Render();

        CHECK(std::string(chart->GetTypeName()) == "WaterfallChart");
        // 四根柱：增量 3、-1、+2 与总计 4；x 起点 4/43/82/121，宽度 35
        CHECK(surface.Frame().Row(60)[21] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(35)[60] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(20)[99] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(50)[138] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(0)[0] == 0xFF202020u);

        UiSurface withoutTotal(120, 80);
        auto* plain = new WaterfallChart();
        plain->Deltas = {2.0};
        plain->ShowTotal = false;
        plain->PositiveColor = Drawing::Color::FromArgb(0xFF00FF00u);
        plain->CornerRadius = 0;
        withoutTotal.SetRoot(plain);
        withoutTotal.Render();
        // 单柱，居中区域为正向色
        CHECK(withoutTotal.Frame().Row(60)[60] == 0xFF00FF00u);

        UiSurface empty(60, 40);
        auto* blank = new WaterfallChart();
        empty.SetRoot(blank);
        empty.Render();
        CHECK(empty.Frame().Row(20)[30] == 0xFF202020u);
    }

    CHECK_SECTION("本体386 / 主题钩子与起始柱");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        WaterfallChart waterfall;
        waterfall.ApplyThemeAccent(accent);
        CHECK(waterfall.TotalColor == accent);

        ScatterPlot scatter;
        scatter.ApplyThemeAccent(accent);
        CHECK(scatter.PointColor == accent);

        StackedBarChart stacked;
        stacked.ApplyThemeAccent(accent);
        CHECK(stacked.Colors.size() == 1);
        CHECK(stacked.Colors[0] == accent);
        stacked.ApplyThemeAccent(Drawing::Color::White);
        CHECK(stacked.Colors.size() == 1);
        CHECK(stacked.Colors[0] == Drawing::Color::White);

        // Start 非 0 时首柱为起始柱，颜色使用总计色
        UiSurface surface(140, 80);
        auto* chart = new WaterfallChart();
        chart->Deltas = {1.0};
        chart->Start = 3.0;
        chart->ShowTotal = false;
        chart->TotalColor = Drawing::Color::FromArgb(0xFF0000FFu);
        chart->PositiveColor = Drawing::Color::FromArgb(0xFF00FF00u);
        chart->CornerRadius = 0;
        surface.SetRoot(chart);
        surface.Render();
        // 两根柱：起始柱（蓝）与增量柱（绿）
        CHECK(surface.Frame().Row(30)[20] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(10)[90] == 0xFF00FF00u);
    }
}
