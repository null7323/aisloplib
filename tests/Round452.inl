// ============================================================================
//  第 452 批：桑基图、流图与极区图
//  oracle：桑基图节点高度/连边带按流量比例映射；流图以中心线为基线堆叠；
//  极区图半径按数值比例映射且扇区之间留出间隔；空数据/全零安全返回。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiChartsExtra.h"

static void TestRound452()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体452 / 桑基图");
    {
        UiSurface surface(200, 120);
        auto* chart = new SankeyChart();
        chart->DefaultNode = Drawing::Color::FromArgb(0xFF4F8CFFu);
        chart->Nodes.push_back(String("A"));
        chart->Nodes.push_back(String("B"));
        chart->Nodes.push_back(String("C"));
        chart->Layers.push_back(0);
        chart->Layers.push_back(0);
        chart->Layers.push_back(1);
        SankeyLink first;
        first.Source = 0;
        first.Target = 2;
        first.Value = 30.0;
        first.Color = Drawing::Color::FromArgb(0xFF00C000u);
        SankeyLink second;
        second.Source = 1;
        second.Target = 2;
        second.Value = 10.0;
        second.Color = Drawing::Color::FromArgb(0xFFC00000u);
        chart->Links.push_back(first);
        chart->Links.push_back(second);
        surface.SetRoot(chart);
        surface.Render();

        // A：y 4..84；B：y 90..117；C：y 4..110
        CHECK(surface.Frame().Row(10)[6] == 0xFF4F8CFFu);    // A 节点
        CHECK(surface.Frame().Row(100)[6] == 0xFF4F8CFFu);   // B 节点
        CHECK(surface.Frame().Row(20)[190] == 0xFF4F8CFFu);  // C 节点
        CHECK(surface.Frame().Row(20)[100] == 0xFF00C000u);  // A→C 连边
        CHECK(surface.Frame().Row(100)[100] == 0xFFC00000u); // B→C 连边
        CHECK(surface.Frame().Row(85)[100] == 0xFF202020u);  // 两条连边之间留白
        CHECK(chart->MeasureOverride(UiSize(0, 0)).Width == 280);
    }

    CHECK_SECTION("本体452 / 桑基图边界");
    {
        UiSurface surface(120, 100);
        auto* chart = new SankeyChart();
        chart->Nodes.push_back(String("A"));
        chart->Nodes.push_back(String("B"));
        chart->Layers.push_back(0);
        chart->Layers.push_back(0);
        SankeyLink link;
        link.Source = 0;
        link.Target = 1;
        link.Value = 10.0;
        chart->Links.push_back(link);
        surface.SetRoot(chart);
        surface.Render();
        CHECK(surface.Frame().Row(10)[6] == 0xFF4F8CFFu);   // 同层节点等分高度
        CHECK(surface.Frame().Row(70)[6] == 0xFF4F8CFFu);   // 第二个节点
        CHECK(surface.Frame().Row(50)[60] == 0xFF202020u);  // 同层连边不绘制

        chart->Nodes.clear();
        chart->Layers.clear();
        surface.Render();
        CHECK(surface.Frame().Row(50)[50] == 0xFF202020u);  // 空数据不出图
    }

    CHECK_SECTION("本体452 / 流图");
    {
        UiSurface surface(100, 100);
        auto* chart = new StreamGraph();
        chart->Series.push_back(std::vector<double>{10.0, 10.0});
        chart->Series.push_back(std::vector<double>{10.0, 10.0});
        chart->Colors.push_back(Drawing::Color::FromArgb(0xFFFF0000u));
        chart->Colors.push_back(Drawing::Color::FromArgb(0xFF00FF00u));
        surface.SetRoot(chart);
        surface.Render();

        // 两个序列各占上下半区：中心线 50，上带 4..50，下带 50..96
        CHECK(surface.Frame().Row(20)[50] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(80)[50] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(1)[50] == 0xFF202020u);   // 顶部留白
        CHECK(chart->MeasureOverride(UiSize(0, 0)).Height == 160);

        chart->Series.clear();
        surface.Render();
        CHECK(surface.Frame().Row(50)[50] == 0xFF202020u);
    }

    CHECK_SECTION("本体452 / 流图不等长序列");
    {
        UiSurface surface(100, 100);
        auto* chart = new StreamGraph();
        chart->Series.push_back(std::vector<double>{10.0});
        chart->Series.push_back(std::vector<double>{10.0, 10.0, 10.0});
        chart->Colors.push_back(Drawing::Color::FromArgb(0xFFFF0000u));
        chart->Colors.push_back(Drawing::Color::FromArgb(0xFF00FF00u));
        surface.SetRoot(chart);
        surface.Render();
        // 首个采样点两个序列各占一半：上红下绿，缺失点按 0 向后收窄
        CHECK(surface.Frame().Row(20)[6] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(80)[6] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(10)[92] == 0xFF202020u);  // 尾部只剩单序列且居中收窄
    }

    CHECK_SECTION("本体452 / 极区图");
    {
        UiSurface surface(100, 100);
        auto* chart = new PolarAreaChart();
        chart->GapDegrees = 20;
        chart->Values.push_back(100.0);
        chart->Values.push_back(100.0);
        chart->Colors.push_back(Drawing::Color::FromArgb(0xFFFF0000u));
        chart->Colors.push_back(Drawing::Color::FromArgb(0xFF00FF00u));
        surface.SetRoot(chart);
        surface.Render();

        CHECK(surface.Frame().Row(30)[60] == 0xFFFF0000u);  // 右半扇区
        CHECK(surface.Frame().Row(30)[40] == 0xFF00FF00u);  // 左半扇区
        CHECK(surface.Frame().Row(30)[50] == 0xFF202020u);  // 间隔留白
        CHECK(chart->MeasureOverride(UiSize(0, 0)).Width == 160);

        // 半径按数值比例：25 约为 100 的四分之一
        chart->GapDegrees = 0;
        chart->Values[1] = 25.0;
        surface.Render();
        CHECK(surface.Frame().Row(50)[10] == 0xFF202020u);  // 左扇区半径仅 12
        CHECK(surface.Frame().Row(50)[42] == 0xFF00FF00u);  // 靠近圆心仍为绿色

        chart->Values.clear();
        surface.Render();
        CHECK(surface.Frame().Row(50)[50] == 0xFF202020u);
    }

    CHECK_SECTION("本体452 / 极区图零值");
    {
        UiSurface surface(100, 100);
        auto* chart = new PolarAreaChart();
        chart->Values.push_back(0.0);
        chart->Values.push_back(0.0);
        surface.SetRoot(chart);
        surface.Render();
        CHECK(surface.Frame().Row(50)[50] == 0xFF202020u);  // 全零不出图
    }
}
