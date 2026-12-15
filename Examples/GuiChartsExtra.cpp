// ============================================================================
//  Examples/GuiChartsExtra.cpp
//  漏斗图 / 矩形树图 / 子弹图示例
//
//  输出：
//    Examples/output/gui_charts_extra.png
//    Examples/output/charts_extra.html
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
        heading->AddChild(Text("Conversion", 3, "hero"));
        heading->AddChild(Text("Funnel, treemap and bullet charts", 1, "muted"));
        column->AddChild(heading);

        auto* row = new StackPanel();
        row->Orientation = UiOrientation::Horizontal;
        row->Spacing = 12;
        row->DesiredHeight = 300;

        auto* funnelCard = Card(280, 300);
        auto* funnelStack = new StackPanel();
        funnelStack->Spacing = 8;
        funnelStack->AddChild(Text("Signup funnel", 2, "hero"));
        auto* funnel = new FunnelChart();
        funnel->Values = {1000.0, 640.0, 320.0, 180.0, 96.0};
        funnel->Colors = {
            theme.Palette.Accent,
            Drawing::Color::FromArgb(0xFF5B8DEFu),
            Drawing::Color::FromArgb(0xFF22C55Eu),
            Drawing::Color::FromArgb(0xFFF59E0Bu),
            Drawing::Color::FromArgb(0xFFEF4444u)};
        funnel->Gap = 6;
        funnel->CornerRadius = 4;
        funnel->DesiredHeight = 220;
        funnelStack->AddChild(funnel);
        funnelStack->AddChild(Text("visits to trials", 1, "muted"));
        funnelCard->AddChild(funnelStack);
        row->AddChild(funnelCard);

        auto* treemapCard = Card(280, 300);
        auto* treemapStack = new StackPanel();
        treemapStack->Spacing = 8;
        treemapStack->AddChild(Text("Traffic mix", 2, "hero"));
        auto* treemap = new Treemap();
        treemap->Values = {42.0, 26.0, 16.0, 9.0, 5.0, 2.0};
        treemap->Colors = {
            theme.Palette.Accent,
            Drawing::Color::FromArgb(0xFF7C3AEDu),
            Drawing::Color::FromArgb(0xFF22C55Eu),
            Drawing::Color::FromArgb(0xFFF59E0Bu),
            Drawing::Color::FromArgb(0xFFEF4444u),
            Drawing::Color::FromArgb(0xFF14B8A6u)};
        treemap->Gap = 3;
        treemap->CornerRadius = 4;
        treemap->Labels = {String("web"), String("mobile"), String("api"),
                           String("cdn"), String("mail"), String("other")};
        treemap->DesiredHeight = 220;
        treemapStack->AddChild(treemap);
        treemapStack->AddChild(Text("share of requests", 1, "muted"));
        treemapCard->AddChild(treemapStack);
        row->AddChild(treemapCard);

        auto* bulletCard = Card(280, 300);
        auto* bulletStack = new StackPanel();
        bulletStack->Spacing = 12;
        bulletStack->AddChild(Text("Quota", 2, "hero"));
        const char* labels[3] = {"CPU", "Memory", "Storage"};
        const double values[3] = {62.0, 78.0, 44.0};
        const double targets[3] = {85.0, 90.0, 70.0};
        for (Int32 index = 0; index < 3; ++index)
        {
            auto* label = Text(labels[index], 1, "muted");
            bulletStack->AddChild(label);
            auto* bullet = new BulletChart();
            bullet->Ranges = {50.0, 75.0, 100.0};
            bullet->BandColors = {
                theme.Palette.SurfaceAlt,
                theme.Palette.SurfaceHover,
                theme.Palette.Border};
            bullet->Value = values[index];
            bullet->Target = targets[index];
            bullet->ValueColor = theme.Palette.Accent;
            bullet->TargetColor = Drawing::Color::FromArgb(0xFFEF4444u);
            bullet->DesiredHeight = 34;
            bulletStack->AddChild(bullet);
        }
        bulletCard->AddChild(bulletStack);
        row->AddChild(bulletCard);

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
        std::ofstream html(directory + "/charts_extra.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Charts Extra</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Charts Extra</h1>"
             << "<p>Conversion funnel, traffic treemap and quota bullets.</p>"
             << "<img src=\"gui_charts_extra.png\">"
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
    UiSurface surface(900, 410, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_charts_extra.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_charts_extra.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
