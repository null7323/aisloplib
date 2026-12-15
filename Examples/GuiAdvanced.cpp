// ============================================================================
//  Examples/GuiAdvanced.cpp
//  ASL GUI 进阶布局与图表展示：
//    * OverlayPanel / AspectRatioPanel / PercentPanel 三种布局；
//    * LineChart / Heatmap / GaugeChart 三种图表；
//    * Storyboard 驱动的三帧仪表动画。
//
//  输出：
//    Examples/output/gui_advanced.png
//    Examples/output/gui_story_0.png / 1 / 2
//    Examples/output/advanced.html
// ============================================================================

#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <cmath>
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

        StyleRule title;
        title.Selector.Key = String("title");
        title.Setters.Foreground = theme.Palette.TextPrimary;
        title.Setters.FontScale = 2;
        sheet.Add(title);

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
        heading->AddChild(Text("Advanced layout & charts", 3, "hero"));
        heading->AddChild(Text("Overlay, aspect ratio, percent slots, heatmap, gauge",
                               1, "muted"));
        column->AddChild(heading);

        auto* topRow = new StackPanel();
        topRow->Orientation = UiOrientation::Horizontal;
        topRow->Spacing = 12;
        topRow->DesiredHeight = 310;

        // ---- 折线图 + 百分比堆叠条 ----
        auto* revenueCard = Card(280, 310);
        auto* revenueStack = new StackPanel();
        revenueStack->Spacing = 8;
        revenueStack->AddChild(Text("Revenue", 2, "title"));
        auto* chart = new LineChart();
        chart->Name = String("trend");
        chart->Values = {12.0, 18.0, 16.0, 24.0, 22.0, 30.0, 28.0, 36.0,
                         34.0, 42.0};
        chart->AutoRange = false;
        chart->Minimum = 0.0;
        chart->Maximum = 48.0;
        chart->DesiredHeight = 180;
        chart->ApplyThemeAccent(theme.Palette.Accent);
        revenueStack->AddChild(chart);
        revenueStack->AddChild(Text("Last 10 days", 1, "muted"));

        auto* shares = new PercentPanel();
        shares->DesiredHeight = 34;
        const Drawing::Color segments[3] = {
            theme.Palette.Accent,
            Drawing::Color::FromArgb(0xFF22C55Eu),
            Drawing::Color::FromArgb(0xFFF59E0Bu)};
        const PercentSlot slots[3] = {
            PercentSlot{0.0, 0.0, 0.46, 1.0},
            PercentSlot{0.46, 0.0, 0.30, 1.0},
            PercentSlot{0.76, 0.0, 0.24, 1.0}};
        for (Int32 index = 0; index < 3; ++index)
        {
            auto* segment = new Border();
            segment->CornerRadius = 6;
            segment->Background = segments[index];
            shares->AddChild(segment);
            shares->SetSlot(static_cast<SizeType>(index), slots[index]);
        }
        revenueStack->AddChild(shares);
        revenueCard->AddChild(revenueStack);
        topRow->AddChild(revenueCard);

        // ---- 热力图 ----
        auto* loadCard = Card(280, 310);
        auto* loadStack = new StackPanel();
        loadStack->Spacing = 8;
        loadStack->AddChild(Text("Weekly load", 2, "title"));
        auto* heatmap = new Heatmap();
        heatmap->Name = String("heat");
        heatmap->Columns = 7;
        heatmap->Values = {2.0, 3.0, 5.0, 8.0, 6.0, 4.0, 3.0,
                           4.0, 6.0, 9.0, 12.0, 10.0, 7.0, 5.0,
                           3.0, 5.0, 7.0, 11.0, 9.0, 6.0, 4.0,
                           1.0, 2.0, 4.0, 6.0, 5.0, 3.0, 2.0};
        heatmap->Gap = 4;
        heatmap->DesiredHeight = 190;
        heatmap->LowColor = Drawing::Color::FromArgb(0xFF1E293Bu);
        heatmap->HighColor = Drawing::Color::FromArgb(0xFFF59E0Bu);
        loadStack->AddChild(heatmap);
        loadStack->AddChild(Text("Mon - Sun, 4 weeks", 1, "muted"));
        auto* legend = new Badge();
        legend->Text = String("peak 12");
        legend->Background = theme.Palette.SurfaceAlt;
        legend->Foreground = theme.Palette.TextSecondary;
        loadStack->AddChild(legend);
        loadCard->AddChild(loadStack);
        topRow->AddChild(loadCard);

        // ---- 半圆仪表 ----
        auto* gaugeCard = Card(280, 310);
        auto* gaugeStack = new StackPanel();
        gaugeStack->Spacing = 8;
        gaugeStack->AddChild(Text("CPU", 2, "title"));
        auto* gauge = new GaugeChart();
        gauge->Name = String("gauge");
        gauge->Value = 0.68f;
        gauge->Thickness = 12;
        gauge->Caption = String("68 percent");
        gauge->CaptionScale = 1;
        gauge->DesiredHeight = 160;
        gauge->ApplyThemeAccent(theme.Palette.Accent);
        gaugeStack->AddChild(gauge);
        gaugeStack->AddChild(Text("Storyboard drives the value", 1, "muted"));
        auto* hint = new Badge();
        hint->Text = String("animated");
        hint->Background = Drawing::Color::FromArgb(0xFF7C3AEDu);
        hint->Foreground = Drawing::Color::White;
        gaugeStack->AddChild(hint);
        gaugeCard->AddChild(gaugeStack);
        topRow->AddChild(gaugeCard);
        column->AddChild(topRow);

        auto* bottomRow = new StackPanel();
        bottomRow->Orientation = UiOrientation::Horizontal;
        bottomRow->Spacing = 12;
        bottomRow->DesiredHeight = 180;

        // ---- 比例约束 ----
        auto* previewCard = Card(280, 180);
        auto* previewStack = new StackPanel();
        previewStack->Spacing = 6;
        previewStack->AddChild(Text("16:9 preview", 2, "title"));
        auto* aspect = new AspectRatioPanel();
        aspect->AspectRatio = 16.0 / 9.0;
        aspect->DesiredHeight = 112;
        auto* screen = new Border();
        screen->CornerRadius = 10;
        screen->GradientTop = theme.Palette.Accent;
        screen->GradientBottom = Drawing::Color::FromArgb(0xFF7C3AEDu);
        aspect->AddChild(screen);
        previewStack->AddChild(aspect);
        previewCard->AddChild(previewStack);
        bottomRow->AddChild(previewCard);

        // ---- 叠放与角标 ----
        auto* overlayCard = Card(280, 180);
        auto* overlayStack = new StackPanel();
        overlayStack->Spacing = 6;
        overlayStack->AddChild(Text("Overlay", 2, "title"));
        auto* overlay = new OverlayPanel();
        overlay->DesiredHeight = 112;
        auto* base = new Border();
        base->CornerRadius = 10;
        base->Background = theme.Palette.SurfaceAlt;
        base->BorderBrush = theme.Palette.Border;
        base->BorderThickness = 1;
        overlay->AddChild(base);
        auto* live = new Badge();
        live->Text = String("LIVE");
        live->Background = Drawing::Color::FromArgb(0xFFEF4444u);
        live->Foreground = Drawing::Color::White;
        live->HorizontalAlignment = UiHorizontalAlignment::Right;
        live->VerticalAlignment = UiVerticalAlignment::Top;
        overlay->AddChild(live);
        overlayStack->AddChild(overlay);
        overlayCard->AddChild(overlayStack);
        bottomRow->AddChild(overlayCard);

        // ---- 带面积折线 ----
        auto* areaCard = Card(280, 180);
        auto* areaStack = new StackPanel();
        areaStack->Spacing = 6;
        areaStack->AddChild(Text("Sessions", 2, "title"));
        auto* area = new LineChart();
        area->Values = {4.0, 9.0, 7.0, 13.0, 11.0, 16.0, 14.0, 19.0};
        area->MarkerSize = 2;
        area->DesiredHeight = 112;
        area->ApplyThemeAccent(Drawing::Color::FromArgb(0xFF22C55Eu));
        areaStack->AddChild(area);
        areaCard->AddChild(areaStack);
        bottomRow->AddChild(areaCard);
        column->AddChild(bottomRow);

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
        std::ofstream html(directory + "/advanced.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Advanced GUI</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Advanced GUI</h1>"
             << "<p>Overlay panel, aspect ratio panel, percent slots, line chart, "
             << "heatmap, gauge and a storyboard-driven animation.</p>"
             << "<img src=\"gui_advanced.png\">"
             << "<h2>Storyboard frames</h2>"
             << "<img src=\"gui_story_0.png\">"
             << "<img src=\"gui_story_1.png\">"
             << "<img src=\"gui_story_2.png\">"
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
    UiSurface surface(900, 604, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_advanced.png");

    UiElement* found = root->FindName(StringView("gauge"));
    if (found != nullptr)
    {
        auto* gauge = static_cast<GaugeChart*>(found);
        Storyboard board;
        StoryboardStep fill;
        fill.Duration = 1.0;
        fill.Easing = EaseInOutCubic;
        fill.Numbers.From = 0.15f;
        fill.Numbers.To = 0.95f;
        fill.Colors.From = theme.Palette.Accent;
        fill.Colors.To = Drawing::Color::FromArgb(0xFFEF4444u);
        fill.AnimateColor = true;
        StoryboardStep settle;
        settle.Duration = 1.0;
        settle.Easing = EaseOutCubic;
        settle.Numbers.From = 0.95f;
        settle.Numbers.To = 0.62f;
        settle.Colors.From = Drawing::Color::FromArgb(0xFFEF4444u);
        settle.Colors.To = Drawing::Color::FromArgb(0xFF22C55Eu);
        settle.AnimateColor = true;
        board.Steps.push_back(fill);
        board.Steps.push_back(settle);
        for (Int32 frame = 0; frame < 3; ++frame)
        {
            board.Advance(0.6);
            gauge->Value = board.SampleNumber();
            gauge->IndicatorColor = board.SampleColor();
            const std::string percent =
                std::to_string(static_cast<Int32>(gauge->Value * 100.0f + 0.5f))
                + " percent";
            gauge->Caption = String(percent.c_str());
            surface.Render();
            SavePng(surface, outputDirectory + "/gui_story_"
                                  + std::to_string(frame) + ".png");
        }
    }

    WriteGallery(outputDirectory);
    std::cout << "gui_advanced.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
