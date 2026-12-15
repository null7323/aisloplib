// ============================================================================
//  第 395 批：漏斗图、矩形树图与子弹图
//  oracle：像素检查漏斗阶段宽度/居中、矩形树图四分与权重切分、
//  子弹图区间底/值条/目标线位置。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound395()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体395 / 漏斗图");
    {
        UiSurface surface(200, 150);
        auto* funnel = new FunnelChart();
        funnel->Values = {100.0, 50.0, 25.0};
        funnel->Colors = {Drawing::Color::FromArgb(0xFFFF0000u),
                          Drawing::Color::FromArgb(0xFF00FF00u),
                          Drawing::Color::FromArgb(0xFF0000FFu)};
        funnel->Gap = 4;
        funnel->CornerRadius = 0;
        funnel->AutoScale = true;
        surface.SetRoot(funnel);
        surface.Render();

        CHECK(std::string(funnel->GetTypeName()) == "FunnelChart");
        CHECK(surface.Frame().Row(20)[10] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(70)[100] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(120)[100] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(70)[10] == 0xFF202020u);
        CHECK(funnel->MeasureOverride(UiSize(200, 150)).Width == 240);

        UiSurface empty(100, 60);
        auto* blank = new FunnelChart();
        empty.SetRoot(blank);
        empty.Render();
        CHECK(empty.Frame().Row(30)[50] == 0xFF202020u);
    }

    CHECK_SECTION("本体395 / 矩形树图");
    {
        UiSurface surface(240, 160);
        auto* treemap = new Treemap();
        treemap->Values = {1.0, 1.0, 1.0, 1.0};
        treemap->Colors = {Drawing::Color::FromArgb(0xFFFF0000u),
                           Drawing::Color::FromArgb(0xFF00FF00u),
                           Drawing::Color::FromArgb(0xFF0000FFu),
                           Drawing::Color::FromArgb(0xFFFFFF00u)};
        treemap->Gap = 0;
        treemap->CornerRadius = 0;
        surface.SetRoot(treemap);
        surface.Render();

        CHECK(std::string(treemap->GetTypeName()) == "Treemap");
        CHECK(surface.Frame().Row(40)[60] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(120)[60] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(40)[180] == 0xFF0000FFu);
        CHECK(surface.Frame().Row(120)[180] == 0xFFFFFF00u);

        treemap->Values = {3.0, 1.0};
        surface.Render();
        CHECK(surface.Frame().Row(80)[100] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(80)[200] == 0xFF00FF00u);

        treemap->Values = {0.0, 0.0};
        surface.Render();
        CHECK(surface.Frame().Row(80)[60] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(80)[180] == 0xFF00FF00u);

        UiSurface empty(80, 40);
        auto* blank = new Treemap();
        empty.SetRoot(blank);
        empty.Render();
        CHECK(empty.Frame().Row(20)[40] == 0xFF202020u);
    }

    CHECK_SECTION("本体395 / 子弹图");
    {
        UiSurface surface(200, 40);
        auto* bullet = new BulletChart();
        bullet->Ranges = {40.0, 70.0, 100.0};
        bullet->BandColors = {Drawing::Color::FromArgb(0xFF303030u),
                              Drawing::Color::FromArgb(0xFF404040u),
                              Drawing::Color::FromArgb(0xFF505050u)};
        bullet->Value = 65.0;
        bullet->Target = 85.0;
        bullet->ValueColor = Drawing::Color::FromArgb(0xFF00FF00u);
        bullet->TargetColor = Drawing::Color::FromArgb(0xFFFF0000u);
        bullet->CornerRadius = 0;
        surface.SetRoot(bullet);
        surface.Render();

        CHECK(std::string(bullet->GetTypeName()) == "BulletChart");
        CHECK(surface.Frame().Row(10)[20] == 0xFF303030u);
        CHECK(surface.Frame().Row(10)[90] == 0xFF404040u);
        CHECK(surface.Frame().Row(10)[150] == 0xFF505050u);
        CHECK(surface.Frame().Row(20)[100] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(10)[167] == 0xFFFF0000u);
        CHECK(bullet->MeasureOverride(UiSize(200, 40)).Width == 200);

        bullet->Value = 200.0;
        bullet->Target = -10.0;
        surface.Render();
        CHECK(surface.Frame().Row(20)[190] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(10)[4] == 0xFFFF0000u);

        UiSurface noRanges(120, 30);
        auto* plain = new BulletChart();
        plain->Ranges.clear();
        plain->MaxValue = 50.0;
        plain->Value = 25.0;
        plain->Target = 40.0;
        plain->BandColors = {Drawing::Color::FromArgb(0xFF606060u)};
        plain->ValueColor = Drawing::Color::FromArgb(0xFF00FF00u);
        plain->TargetColor = Drawing::Color::FromArgb(0xFFFF0000u);
        plain->CornerRadius = 0;
        noRanges.SetRoot(plain);
        noRanges.Render();
        CHECK(noRanges.Frame().Row(5)[50] == 0xFF606060u);
        CHECK(noRanges.Frame().Row(15)[50] == 0xFF00FF00u);
    }

    CHECK_SECTION("本体395 / 主题钩子");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        FunnelChart funnel;
        funnel.ApplyThemeAccent(accent);
        CHECK(funnel.Colors.size() == 1);
        CHECK(funnel.Colors[0] == accent);

        Treemap treemap;
        treemap.ApplyThemeAccent(accent);
        CHECK(treemap.Colors.size() == 1);
        CHECK(treemap.Colors[0] == accent);

        BulletChart bullet;
        bullet.ApplyThemeAccent(accent);
        CHECK(bullet.ValueColor == accent);
    }
}
