// ============================================================================
//  第 385 批：统计卡、时间线与图例
//  oracle：像素检查卡片背景/趋势线/涨跌色、时间线圆点与连接线、
//  图例色块位置与空集合行为。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound385()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体385 / 统计卡");
    {
        UiSurface surface(200, 100);
        auto* card = new StatCard();
        card->Background = Drawing::Color::FromArgb(0xFF252526u);
        card->Title = String("Revenue");
        card->Value = String("42");
        card->Delta = String("+8%");
        card->DeltaPositive = true;
        card->Trend = {0.0, 1.0, 0.4, 0.8};
        card->TrendColor = Drawing::Color::FromArgb(0xFF00FF00u);
        surface.SetRoot(card);
        surface.Render();

        CHECK(std::string(card->GetTypeName()) == "StatCard");
        CHECK(surface.Frame().Row(0)[0] == 0xFF252526u);
        SizeType valuePixels = 0;
        SizeType trendPixels = 0;
        SizeType positivePixels = 0;
        for (SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFF5F5F5u) { ++valuePixels; }
                if (row[x] == 0xFF00FF00u) { ++trendPixels; }
                if (row[x] == 0xFF22C55Eu && x > 140 && y < 30)
                {
                    ++positivePixels;
                }
            }
        }
        CHECK(valuePixels > 20);
        CHECK(trendPixels > 10);
        CHECK(positivePixels > 3);

        UiSurface negative(200, 100);
        auto* falling = new StatCard();
        falling->Background = Drawing::Color::FromArgb(0xFF252526u);
        falling->Title = String("Errors");
        falling->Value = String("7");
        falling->Delta = String("-4%");
        falling->DeltaPositive = false;
        negative.SetRoot(falling);
        negative.Render();
        SizeType negativePixels = 0;
        for (SizeType y = 0; y < negative.Frame().Height(); ++y)
        {
            const UInt32* row = negative.Frame().Row(y);
            for (SizeType x = 0; x < negative.Frame().Width(); ++x)
            {
                if (row[x] == 0xFFEF4444u) { ++negativePixels; }
            }
        }
        CHECK(negativePixels > 3);
    }

    CHECK_SECTION("本体385 / 时间线");
    {
        UiSurface surface(260, 160);
        auto* timeline = new Timeline();
        timeline->ItemHeight = 46;
        timeline->DotRadius = 5;
        timeline->LineColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        timeline->TitleColor = Drawing::Color::White;
        timeline->DetailColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        timeline->TimeColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        timeline->AddItem(String("Build"), String("ok"), String("10:00"),
                          Drawing::Color::FromArgb(0xFFFF0000u));
        timeline->AddItem(String("Deploy"), String("done"), String("10:05"),
                          Drawing::Color::FromArgb(0xFF00FF00u));
        timeline->AddItem(String("Verify"), String(), String("10:09"));
        surface.SetRoot(timeline);
        surface.Render();

        CHECK(std::string(timeline->GetTypeName()) == "Timeline");
        CHECK(timeline->Items.size() == 3);
        CHECK(surface.Frame().Row(12)[13] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(58)[13] == 0xFF00FF00u);
        CHECK(surface.Frame().Row(104)[13] == 0xFF4F8CFFu);
        CHECK(surface.Frame().Row(35)[13] == 0xFF3F3F46u);
        SizeType titlePixels = 0;
        SizeType timePixels = 0;
        for (SizeType y = 0; y < 12; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 26; x < 120; ++x)
            {
                if (row[x] == 0xFFFFFFFFu) { ++titlePixels; }
            }
        }
        for (SizeType y = 6; y < 16; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 220; x < 254; ++x)
            {
                if (row[x] == 0xFFB0B0B0u) { ++timePixels; }
            }
        }
        CHECK(titlePixels > 0);
        CHECK(timePixels > 0);

        timeline->Clear();
        CHECK(timeline->Items.empty());
        surface.Render();
        CHECK(surface.Frame().Row(60)[60] == 0xFF202020u);
    }

    CHECK_SECTION("本体385 / 时间线主题强调色");
    {
        UiSurface surface(120, 80);
        auto* timeline = new Timeline();
        timeline->DotRadius = 4;
        timeline->ApplyThemeAccent(Drawing::Color::FromArgb(0xFFFF8800u));
        timeline->AddItem(String("Themed"));
        surface.SetRoot(timeline);
        surface.Render();
        // 圆点中心：x = 8 + 4 = 12，y = 12
        CHECK(surface.Frame().Row(12)[12] == 0xFFFF8800u);
    }

    CHECK_SECTION("本体385 / 水平图例");
    {
        UiSurface surface(300, 40);
        auto* legend = new Legend();
        legend->MarkerWidth = 10;
        legend->MarkerHeight = 10;
        legend->MarkerRadius = 0;
        legend->Spacing = 10;
        legend->LabelColor = Drawing::Color::White;
        legend->Add(String("A"), Drawing::Color::FromArgb(0xFFFF0000u));
        legend->Add(String("B"), Drawing::Color::FromArgb(0xFF00FF00u));
        surface.SetRoot(legend);
        surface.Render();

        CHECK(std::string(legend->GetTypeName()) == "Legend");
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF0000u);
        const Int32 firstWidth =
            GuiFont::MeasureWidth(ASL::StringView("A"), 1);
        const Int32 secondX = 10 + 6 + firstWidth + 10;
        CHECK(surface.Frame().Row(5)[secondX + 5] == 0xFF00FF00u);
        const UiSize measured = legend->MeasureOverride(UiSize(300, 40));
        const Int32 secondWidth =
            GuiFont::MeasureWidth(ASL::StringView("B"), 1);
        CHECK(measured.Width == secondX + 10 + 6 + secondWidth);
    }

    CHECK_SECTION("本体385 / 竖直图例与空集合");
    {
        UiSurface surface(80, 80);
        auto* legend = new Legend();
        legend->Orientation = UiOrientation::Vertical;
        legend->MarkerWidth = 10;
        legend->MarkerHeight = 10;
        legend->MarkerRadius = 0;
        legend->Spacing = 10;
        legend->LabelColor = Drawing::Color::White;
        legend->Add(String("On"), Drawing::Color::FromArgb(0xFFFF0000u));
        legend->Add(String("Off"), Drawing::Color::FromArgb(0xFF0000FFu));
        surface.SetRoot(legend);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(25)[5] == 0xFF0000FFu);
        const UiSize measured = legend->MeasureOverride(UiSize(80, 80));
        CHECK(measured.Height == 30);
        CHECK(measured.Width >= 10);

        UiSurface blank(40, 40);
        auto* emptyLegend = new Legend();
        blank.SetRoot(emptyLegend);
        blank.Render();
        CHECK(emptyLegend->MeasureOverride(UiSize(40, 40)).Width == 0);
        CHECK(emptyLegend->MeasureOverride(UiSize(40, 40)).Height == 0);
        CHECK(blank.Frame().Row(20)[20] == 0xFF202020u);
    }
}
