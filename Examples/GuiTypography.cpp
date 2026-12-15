// ============================================================================
//  Examples/GuiTypography.cpp
//  富文本、省略标签与跑马灯组合示例
//
//  输出：
//    Examples/output/gui_typography.png
//    Examples/output/gui_marquee.png
//    Examples/output/typography.html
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
        hero.Setters.FontScale = 3;
        sheet.Add(hero);

        StyleRule title;
        title.Selector.Key = String("title");
        title.Setters.Foreground = theme.Palette.TextPrimary;
        title.Setters.FontScale = 2;
        sheet.Add(title);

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
        heading->AddChild(Text("Typography", 3, "hero"));
        heading->AddChild(Text("Rich runs, ellipsis and marquee",
                               1, "muted"));
        column->AddChild(heading);

        auto* row = new StackPanel();
        row->Orientation = UiOrientation::Horizontal;
        row->Spacing = 12;
        row->DesiredHeight = 240;

        auto* richCard = Card(400, 240);
        auto* richStack = new StackPanel();
        richStack->Spacing = 8;
        richStack->AddChild(Text("Rich text", 2, "title"));
        auto* rich = new RichTextBlock();
        rich->LineSpacing = 3;
        rich->AddRun(String("Build "), theme.Palette.TextPrimary, 1);
        rich->AddRun(String("successful"), Drawing::Color::FromArgb(0xFF22C55Eu),
                     1, false, Drawing::Color::FromArgb(0xFF14361Fu));
        rich->AddRun(String(" in 1.4s\n"), theme.Palette.TextPrimary, 1);
        rich->AddRun(String("All 1,284 tests passed. "),
                     theme.Palette.TextSecondary, 1);
        rich->AddRun(String("Coverage 92 percent.\n"),
                     theme.Palette.TextSecondary, 1);
        rich->AddRun(String("View report"), theme.Palette.Accent, 1, true);
        rich->AddRun(String("  |  "), theme.Palette.TextSecondary, 1);
        rich->AddRun(String("Retry failed jobs"), theme.Palette.Accent, 1, true);
        richStack->AddChild(rich);
        auto* highlightNote = new RichTextBlock();
        highlightNote->AddRun(String("Highlighted run"),
                              Drawing::Color::White, 1, false,
                              Drawing::Color::FromArgb(0xFF7C3AEDu));
        highlightNote->AddRun(String(" shows inline emphasis."),
                              theme.Palette.TextSecondary, 1);
        richStack->AddChild(highlightNote);
        richCard->AddChild(richStack);
        row->AddChild(richCard);

        auto* ellipsisCard = Card(300, 240);
        auto* ellipsisStack = new StackPanel();
        ellipsisStack->Spacing = 10;
        ellipsisStack->AddChild(Text("Ellipsis", 2, "title"));
        const char* labels[4] = {
            "production-eu-west-1-cluster-health-check",
            "nightly-regression-suite",
            "backup",
            "customer-import-job-2026-12-09"};
        const Int32 widths[4] = {160, 140, 90, 200};
        for (Int32 index = 0; index < 4; ++index)
        {
            auto* label = new EllipsisLabel();
            label->Text = String(labels[index]);
            label->Foreground = index == 2 ? theme.Palette.TextSecondary
                                           : theme.Palette.TextPrimary;
            label->DesiredWidth = widths[index];
            label->DesiredHeight = 18;
            label->HorizontalAlignment = UiHorizontalAlignment::Left;
            ellipsisStack->AddChild(label);
        }
        ellipsisStack->AddChild(Text("Width-driven prefix + suffix",
                                     1, "muted"));
        ellipsisCard->AddChild(ellipsisStack);
        row->AddChild(ellipsisCard);
        column->AddChild(row);

        auto* tickerCard = Card(700, 90);
        auto* tickerStack = new StackPanel();
        tickerStack->Spacing = 6;
        tickerStack->AddChild(Text("Marquee", 2, "title"));
        auto* marquee = new MarqueeText();
        marquee->Name = String("ticker");
        marquee->Text = String(
            "Deployment 4821 finished: 1,284 tests passed, coverage 92 percent, "
            "staging healthy, production awaiting approval.");
        marquee->Foreground = theme.Palette.TextPrimary;
        marquee->Speed = 40.0;
        marquee->Gap = 32;
        marquee->DesiredHeight = 16;
        tickerStack->AddChild(marquee);
        tickerCard->AddChild(tickerStack);
        column->AddChild(tickerCard);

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
        std::ofstream html(directory + "/typography.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Typography</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Typography</h1>"
             << "<p>Rich text runs, ellipsis labels and a scrolling marquee.</p>"
             << "<img src=\"gui_typography.png\">"
             << "<h2>Marquee after advancing</h2>"
             << "<img src=\"gui_marquee.png\">"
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
    UiSurface surface(748, 452, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_typography.png");

    UiElement* found = root->FindName(StringView("ticker"));
    if (found != nullptr)
    {
        auto* marquee = static_cast<MarqueeText*>(found);
        marquee->Advance(1.6);
        surface.Render();
        SavePng(surface, outputDirectory + "/gui_marquee.png");
    }

    WriteGallery(outputDirectory);
    std::cout << "gui_typography.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
