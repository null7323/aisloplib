// ============================================================================
//  第 420 批：雷达图、气泡图与 K 线图
//  oracle：雷达图数据多边形覆盖中心；气泡图坐标映射与半径权重正确；
//  K 线阴阳色、影线与实体高度正确；空数据/零跨度为安全 no-op。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiChartsExtra.h"

static void TestRound420()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体420 / 雷达图");
    {
        UiSurface surface(200, 200);
        auto* chart = new RadarChart();
        chart->Values = {100.0, 50.0, 100.0};
        chart->Maximum = 100.0;
        chart->AutoScale = false;
        chart->FillColor = Drawing::Color::FromArgb(0xFFFF0000u);
        chart->StrokeColor = Drawing::Color::FromArgb(0xFFFF0000u);
        chart->GridColor = Drawing::Color::FromArgb(0xFF303030u);
        surface.SetRoot(chart);
        surface.Render();
        CHECK(surface.Frame().Row(100)[100] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(2)[2] == 0xFF202020u);

        // 空数据与不足三个轴都是安全 no-op。
        chart->Values.clear();
        surface.Render();
        CHECK(surface.Frame().Row(100)[100] == 0xFF202020u);
    }

    CHECK_SECTION("本体420 / 气泡图坐标与半径");
    {
        UiSurface surface(200, 200);
        auto* chart = new BubbleChart();
        chart->Xs = {0.0, 1.0};
        chart->Ys = {0.0, 1.0};
        chart->Sizes = {10.0, 10.0};
        chart->AutoScale = false;
        chart->MinX = 0.0;
        chart->MaxX = 1.0;
        chart->MinY = 0.0;
        chart->MaxY = 1.0;
        chart->MinRadius = 3;
        chart->MaxRadius = 18;
        chart->PaddingPixels = 10;
        chart->FillColor = Drawing::Color::FromArgb(0xFFFF0000u);
        surface.SetRoot(chart);
        surface.Render();
        // (0,0) 在左下角，(1,1) 在右上角，半径均为 18。
        CHECK(surface.Frame().Row(190)[10] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(10)[190] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(100)[100] == 0xFF202020u);

        chart->Xs.clear();
        chart->Ys.clear();
        chart->Sizes.clear();
        surface.Render();
        CHECK(surface.Frame().Row(100)[100] == 0xFF202020u);
    }

    CHECK_SECTION("本体420 / K 线阴阳色与影线");
    {
        UiSurface surface(120, 100);
        auto* chart = new CandlestickChart();
        Candlestick candle;
        candle.Open = 10.0;
        candle.High = 30.0;
        candle.Low = 0.0;
        candle.Close = 20.0;
        chart->Candles.push_back(candle);
        chart->AutoScale = false;
        chart->MinValue = 0.0;
        chart->MaxValue = 30.0;
        chart->Gap = 0;
        chart->UpColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        chart->DownColor = Drawing::Color::FromArgb(0xFFEF4444u);
        chart->WickColor = Drawing::Color::FromArgb(0xFF9CA3AFu);
        surface.SetRoot(chart);
        surface.Render();
        CHECK(surface.Frame().Row(50)[60] == 0xFF22C55Eu);   // 实体：阳线
        CHECK(surface.Frame().Row(10)[60] == 0xFF9CA3AFu);   // 上影线
        CHECK(surface.Frame().Row(90)[60] == 0xFF9CA3AFu);   // 下影线

        // 收盘低于开盘 → 阴线色。
        chart->Candles[0].Close = 5.0;
        surface.Render();
        CHECK(surface.Frame().Row(70)[60] == 0xFFEF4444u);

        chart->Candles.clear();
        surface.Render();
        CHECK(surface.Frame().Row(50)[60] == 0xFF202020u);
    }
}
