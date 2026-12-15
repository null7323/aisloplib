// ============================================================================
//  Examples/GuiMetrics.cpp
//  统计卡 / 时间线 / 图例与既有柱状图的组合示例
//
//  输出：
//    Examples/output/gui_metrics.png
//    Examples/output/metrics.html
// ============================================================================

#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace ASL;
using namespace ASL::Gui;

namespace
{
    TextBlock* Text(const char* value, Int32 scale, const char* key)
    {
        auto* block = new TextBlock();
        block->Text = String(value);
        block->FontScale = scale;
        block->StyleKey = String(key);
        return block;
    }

    Border* Card(Int32 width, Int32 height)
    {
        auto* card = new Border();
        card->DesiredWidth = width;
        card->DesiredHeight = height;
        card->Padding = UiThickness(14);
        card->CornerRadius = 14;
        card->StyleKey = String("card");
        return card;
    }

    StatCard* Metric(const char* title, const char* value, const char* delta,
                     bool positive, std::vector<double> trend,
                     const Drawing::Color& accent)
    {
        auto* card = new StatCard();
        card->DesiredWidth = 226;
        card->DesiredHeight = 100;
        card->Title = String(title);
        card->Value = String(value);
        card->Delta = String(delta);
        card->DeltaPositive = positive;
        card->Trend = std::move(trend);
        card->TrendColor = accent;
        card->StyleKey = String("metric");
        return card;
    }

    StyleSheet MakeStyles(const GuiTheme& theme)
    {
        StyleSheet sheet;
        StyleRule card;
        card.Selector.Key = String("card");
        card.Setters.Background = theme.Palette.Surface;
        card.Setters.BorderBrush = theme.Palette.Border;
        card.Setters.BorderThickness = 1;
        card.Setters.CornerRadius = 14;
        card.Setters.ShadowColor = theme.Palette.Shadow;
        sheet.Add(card);

        StyleRule metric;
        metric.Selector.Key = String("metric");
        metric.Setters.Background = theme.Palette.SurfaceAlt;
        metric.Setters.BorderBrush = theme.Palette.Border;
        metric.Setters.BorderThickness = 1;
        metric.Setters.CornerRadius = 12;
        sheet.Add(metric);

        StyleRule hero;
        hero.Selector.Key = String("hero");
        hero.Setters.Foreground = theme.Palette.TextPrimary;
        hero.Setters.FontScale = 3;
        sheet.Add(hero);

        StyleRule muted;
        muted.Selector.Key = String("muted");
        muted.Setters.Foreground = theme.Palette.TextSecondary;
        muted.Setters.FontScale = 1;
        sheet.Add(muted);
        return sheet;
    }

    UiElement* BuildScene(const GuiTheme& theme)
    {
        auto* root = new Border();
        root->Padding = UiThickness(18);
        auto* column = new StackPanel();
        column->Spacing = 12;

        auto* heading = new StackPanel();
        heading->Spacing = 2;
        heading->DesiredHeight = 54;
        heading->AddChild(Text("Service metrics", 3, "hero"));
        heading->AddChild(Text("Stat cards, timeline and legend",
                               1, "muted"));
        column->AddChild(heading);

        auto* stats = new StackPanel();
        stats->Orientation = UiOrientation::Horizontal;
        stats->Spacing = 12;
        stats->DesiredHeight = 100;
        stats->AddChild(Metric("Requests", "18.2k", "+12%", true,
                               {3.0, 5.0, 4.0, 7.0, 6.0, 9.0, 8.0},
                               theme.Palette.Accent));
        stats->AddChild(Metric("Errors", "37", "-8%", false,
                               {9.0, 7.0, 8.0, 5.0, 6.0, 4.0, 3.0},
                               Drawing::Color::FromArgb(0xFFEF4444u)));
        stats->AddChild(Metric("Latency", "84ms", "-3%", false,
                               {8.0, 8.5, 7.0, 7.5, 6.0, 6.4, 5.8},
                               Drawing::Color::FromArgb(0xFF22C55Eu)));
        column->AddChild(stats);

        auto* body = new StackPanel();
        body->Orientation = UiOrientation::Horizontal;
        body->Spacing = 12;
        body->DesiredHeight = 300;

        auto* timelineCard = Card(380, 300);
        auto* timelineStack = new StackPanel();
        timelineStack->Spacing = 8;
        timelineStack->AddChild(Text("Deployment timeline", 2, "hero"));
        auto* timeline = new Timeline();
        timeline->ItemHeight = 46;
        timeline->DotRadius = 5;
        timeline->TitleColor = theme.Palette.TextPrimary;
        timeline->DetailColor = theme.Palette.TextSecondary;
        timeline->TimeColor = theme.Palette.TextSecondary;
        timeline->ApplyThemeAccent(theme.Palette.Accent);
        timeline->AddItem(String("Build 4821"), String("all targets green"),
                          String("09:12"),
                          Drawing::Color::FromArgb(0xFF22C55Eu));
        timeline->AddItem(String("Unit tests"), String("1,284 passed"),
                          String("09:18"),
                          Drawing::Color::FromArgb(0xFF22C55Eu));
        timeline->AddItem(String("Staging deploy"), String("rollout 100%"),
                          String("09:26"));
        timeline->AddItem(String("Canary"), String("2 warnings"),
                          String("09:41"),
                          Drawing::Color::FromArgb(0xFFF59E0Bu));
        timeline->AddItem(String("Production"), String("awaiting approval"),
                          String("10:02"),
                          Drawing::Color::FromArgb(0xFFEF4444u));
        timelineStack->AddChild(timeline);
        timelineCard->AddChild(timelineStack);
        body->AddChild(timelineCard);

        auto* chartCard = Card(380, 300);
        auto* chartStack = new StackPanel();
        chartStack->Spacing = 8;
        chartStack->AddChild(Text("Builds per day", 2, "hero"));
        auto* bars = new BarChart();
        bars->Values = {6.0, 9.0, 7.0, 12.0, 10.0, 14.0, 11.0};
        bars->Gap = 8;
        bars->CornerRadius = 5;
        bars->DesiredHeight = 150;
        bars->ApplyThemeAccent(theme.Palette.Accent);
        chartStack->AddChild(bars);
        auto* legend = new Legend();
        legend->Spacing = 14;
        legend->MarkerWidth = 10;
        legend->MarkerHeight = 10;
        legend->LabelColor = theme.Palette.TextSecondary;
        legend->Add(String("succeeded"),
                    Drawing::Color::FromArgb(0xFF22C55Eu));
        legend->Add(String("retried"), theme.Palette.Accent);
        legend->Add(String("failed"), Drawing::Color::FromArgb(0xFFEF4444u));
        chartStack->AddChild(legend);
        chartStack->AddChild(Text("Last 7 days", 1, "muted"));
        chartCard->AddChild(chartStack);
        body->AddChild(chartCard);
        column->AddChild(body);

        root->AddChild(column);
        return root;
    }

    void SavePng(UiSurface& surface, const std::string& path)
    {
        auto& frame = surface.Frame();
        Collections::List<Byte> encoded;
        Drawing::Codecs::PngCodec::Encode(
            static_cast<Int32>(frame.Width()),
            static_cast<Int32>(frame.Height()),
            Collections::Span<const UInt32>(
                frame.Data(), frame.Width() * frame.Height()),
            encoded);
        std::ofstream file(path, std::ios::binary);
        for (SizeType index = 0; index < encoded.Count(); ++index)
        {
            file.put(static_cast<char>(encoded[index]));
        }
    }

    void WriteGallery(const std::string& directory)
    {
        std::ofstream html(directory + "/metrics.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Metrics</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Metrics</h1>"
             << "<p>Stat cards with sparklines, a deployment timeline and a chart legend.</p>"
             << "<img src=\"gui_metrics.png\">"
             << "</body></html>";
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    const GuiTheme theme = GuiTheme::Dark();
    const StyleSheet styles = MakeStyles(theme);
    // High DPI：逻辑布局不变，帧缓冲按 2x 物理像素出图，文字与线条更锐利。
    UiSurface surface(820, 540, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_metrics.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_metrics.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
