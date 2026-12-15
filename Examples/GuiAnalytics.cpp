// ============================================================================
//  Examples/GuiAnalytics.cpp
//  散点图 / 堆叠柱状图 / 瀑布图组合示例
//
//  输出：
//    Examples/output/gui_analytics.png
//    Examples/output/analytics.html
// ============================================================================

#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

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

        StyleRule hero;
        hero.Selector.Key = String("hero");
        hero.Setters.Foreground = theme.Palette.TextPrimary;
        hero.Setters.FontScale = 2;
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
        heading->AddChild(Text("Analytics", 3, "hero"));
        heading->AddChild(Text("Scatter, stacked bars and waterfall",
                               1, "muted"));
        column->AddChild(heading);

        auto* row = new StackPanel();
        row->Orientation = UiOrientation::Horizontal;
        row->Spacing = 12;
        row->DesiredHeight = 330;

        auto* scatterCard = Card(280, 330);
        auto* scatterStack = new StackPanel();
        scatterStack->Spacing = 8;
        scatterStack->AddChild(Text("Latency vs size", 2, "hero"));
        auto* scatter = new ScatterPlot();
        scatter->DesiredHeight = 230;
        scatter->PointColor = theme.Palette.Accent;
        for (Int32 index = 0; index < 48; ++index)
        {
            ScatterPoint point;
            point.X = static_cast<double>(index % 12);
            point.Y = static_cast<double>((index * 7 + index % 5 * 3) % 17);
            scatter->Points.push_back(point);
        }
        scatterStack->AddChild(scatter);
        scatterStack->AddChild(Text("48 samples", 1, "muted"));
        scatterCard->AddChild(scatterStack);
        row->AddChild(scatterCard);

        auto* stackedCard = Card(280, 330);
        auto* stackedStack = new StackPanel();
        stackedStack->Spacing = 8;
        stackedStack->AddChild(Text("Requests by tier", 2, "hero"));
        auto* stacked = new StackedBarChart();
        stacked->Series = {{12.0, 16.0, 14.0, 20.0, 18.0},
                           {6.0, 8.0, 7.0, 10.0, 9.0},
                           {3.0, 2.0, 4.0, 3.0, 5.0}};
        stacked->Colors = {
            theme.Palette.Accent,
            Drawing::Color::FromArgb(0xFF7C3AEDu),
            Drawing::Color::FromArgb(0xFF22C55Eu)};
        stacked->Gap = 10;
        stacked->DesiredHeight = 230;
        stackedStack->AddChild(stacked);
        auto* legend = new Legend();
        legend->Spacing = 10;
        legend->MarkerWidth = 9;
        legend->MarkerHeight = 9;
        legend->LabelColor = theme.Palette.TextSecondary;
        legend->Add(String("free"), theme.Palette.Accent);
        legend->Add(String("pro"), Drawing::Color::FromArgb(0xFF7C3AEDu));
        legend->Add(String("team"), Drawing::Color::FromArgb(0xFF22C55Eu));
        stackedStack->AddChild(legend);
        stackedCard->AddChild(stackedStack);
        row->AddChild(stackedCard);

        auto* waterfallCard = Card(280, 330);
        auto* waterfallStack = new StackPanel();
        waterfallStack->Spacing = 8;
        waterfallStack->AddChild(Text("Net revenue", 2, "hero"));
        auto* waterfall = new WaterfallChart();
        waterfall->Start = 20.0;
        waterfall->Deltas = {12.0, 7.0, -4.0, 9.0, -6.0, 5.0};
        waterfall->ShowTotal = true;
        waterfall->DesiredHeight = 230;
        waterfall->ApplyThemeAccent(theme.Palette.Accent);
        waterfallStack->AddChild(waterfall);
        waterfallStack->AddChild(Text("start, deltas and total", 1, "muted"));
        waterfallCard->AddChild(waterfallStack);
        row->AddChild(waterfallCard);

        column->AddChild(row);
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
        std::ofstream html(directory + "/analytics.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Analytics</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Analytics</h1>"
             << "<p>Scatter plot, stacked bar chart and waterfall chart.</p>"
             << "<img src=\"gui_analytics.png\">"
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
    UiSurface surface(872, 466, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_analytics.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_analytics.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
