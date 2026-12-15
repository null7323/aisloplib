// ============================================================================
//  Examples/GuiModern.cpp
//  本轮新能力总览：Opacity / 关键帧 / 视觉状态 / 富文本链接 /
//  雷达图 / 气泡图 / K 线图，全部按 2x + 设备字体输出。
//
//  输出：
//    Examples/output/gui_modern.png
//    Examples/output/modern.html
// ============================================================================

#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiAnimation.h"
#include "../ASL/Gui/GuiChartsExtra.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiTemplates.h"
#include "../ASL/Gui/GuiTextMore.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace ASL;
using namespace ASL::Gui;

namespace
{
    constexpr Int32 Width = 980;
    constexpr Int32 Height = 620;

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
        sheet.Add(muted);
        return sheet;
    }

    void SavePng(UiSurface& surface, const std::string& path)
    {
        auto& frame = surface.Frame();
        Collections::List<Byte> encoded;
        Drawing::Codecs::PngCodec::Encode(
            static_cast<Int32>(frame.Width()), static_cast<Int32>(frame.Height()),
            Collections::Span<const UInt32>(frame.Data(),
                                           frame.Width() * frame.Height()),
            encoded);
        std::ofstream file(path, std::ios::binary);
        for (SizeType index = 0; index < encoded.Count(); ++index)
        {
            file.put(static_cast<char>(encoded[index]));
        }
    }

    UiElement* OpacityCard(const GuiTheme& theme)
    {
        auto* card = Card(300, 150);
        auto* column = new StackPanel();
        column->Spacing = 8;
        column->AddChild(Text("Opacity", 2, "hero"));
        auto* row = new StackPanel();
        row->Orientation = UiOrientation::Horizontal;
        row->Spacing = 10;
        const Float32 steps[3] = {0.25f, 0.6f, 1.0f};
        const char* captions[3] = {"25%", "60%", "100%"};
        for (Int32 index = 0; index < 3; ++index)
        {
            auto* stack = new StackPanel();
            stack->Spacing = 4;
            auto* swatch = new Border();
            swatch->DesiredWidth = 72;
            swatch->DesiredHeight = 40;
            swatch->Background = theme.Palette.Accent;
            swatch->CornerRadius = 8;
            swatch->SetOpacity(steps[index]);
            stack->AddChild(swatch);
            stack->AddChild(Text(captions[index], 1, "muted"));
            row->AddChild(stack);
        }
        column->AddChild(row);
        card->AddChild(column);
        return card;
    }

    UiElement* KeyFrameCard(const GuiTheme& theme)
    {
        auto* card = Card(300, 150);
        auto* column = new StackPanel();
        column->Spacing = 8;
        column->AddChild(Text("Keyframes", 2, "hero"));

        FloatKeyFrameTrack track;
        track.AddFrame(0.0f, 0.0f);
        track.AddFrame(0.5f, 1.0f, EaseOutCubic);
        track.AddFrame(1.0f, 0.35f, EaseInOutCubic);

        auto* canvas = new Canvas();
        canvas->DesiredHeight = 80;
        const float samples[5] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
        for (Int32 index = 0; index < 5; ++index)
        {
            const float value = track.Sample(samples[index]);
            const Int32 barHeight = 6 + static_cast<Int32>(value * 50.0f);
            auto* bar = new Border();
            bar->Background = theme.Palette.Accent;
            bar->CornerRadius = 4;
            canvas->AddChild(bar);
            canvas->SetChildRect(bar, UiRect(10 + index * 54, 80 - barHeight, 40,
                                             barHeight));
        }
        column->AddChild(canvas);
        card->AddChild(column);
        return card;
    }

    UiElement* StateChip(const GuiTheme& theme, const char* label,
                         const char* state)
    {
        auto* chip = new Border();
        chip->DesiredWidth = 72;
        chip->DesiredHeight = 34;
        chip->CornerRadius = 8;
        chip->Background = theme.Palette.SurfaceAlt;
        auto* text = Text(label, 1, "muted");
        text->Foreground = theme.Palette.TextPrimary;
        text->HorizontalAlignment = UiHorizontalAlignment::Center;
        chip->AddChild(text);

        VisualStateGroup group;
        group.AddSetter(StringView("Normal"),
                        [theme](UiElement& element, bool active)
                        {
                            if (active)
                            {
                                element.Background = theme.Palette.SurfaceAlt;
                            }
                        });
        group.AddSetter(StringView("Hover"),
                        [theme](UiElement& element, bool active)
                        {
                            element.Background = active
                                ? theme.Palette.Accent
                                : theme.Palette.SurfaceAlt;
                        });
        group.AddSetter(StringView("Pressed"),
                        [theme](UiElement& element, bool active)
                        {
                            element.Background = active
                                ? Drawing::Color::FromArgb(0xFF22C55Eu)
                                : theme.Palette.Accent;
                        });
        // 组对象只用于一次性切换；状态结果已经写在元素上。
        group.SetState(*chip, StringView(state));
        return chip;
    }

    UiElement* VisualStateCard(const GuiTheme& theme)
    {
        auto* card = Card(300, 150);
        auto* column = new StackPanel();
        column->Spacing = 10;
        column->AddChild(Text("Visual states", 2, "hero"));
        auto* row = new StackPanel();
        row->Orientation = UiOrientation::Horizontal;
        row->Spacing = 10;
        row->AddChild(StateChip(theme, "Normal", "Normal"));
        row->AddChild(StateChip(theme, "Hover", "Hover"));
        row->AddChild(StateChip(theme, "Pressed", "Pressed"));
        column->AddChild(row);
        card->AddChild(column);
        return card;
    }

    UiElement* RadarCard(const GuiTheme& theme)
    {
        auto* card = Card(300, 220);
        auto* column = new StackPanel();
        column->Spacing = 6;
        column->AddChild(Text("Radar", 2, "hero"));
        auto* radar = new RadarChart();
        radar->Values = {82.0, 64.0, 91.0, 48.0, 73.0};
        radar->Labels = {String("UX"), String("Perf"), String("A11y"),
                         String("API"), String("Docs")};
        radar->GridColor = theme.Palette.Border;
        radar->FillColor = Drawing::Color::FromArgb(0x664F8CFFu);
        radar->StrokeColor = theme.Palette.Accent;
        radar->LabelColor = theme.Palette.TextSecondary;
        radar->Rings = 4;
        radar->DesiredHeight = 150;
        column->AddChild(radar);
        card->AddChild(column);
        return card;
    }

    UiElement* BubbleCard(const GuiTheme& theme)
    {
        auto* card = Card(300, 220);
        auto* column = new StackPanel();
        column->Spacing = 6;
        column->AddChild(Text("Bubbles", 2, "hero"));
        auto* bubble = new BubbleChart();
        bubble->Xs = {0.1, 0.3, 0.45, 0.62, 0.8, 0.92};
        bubble->Ys = {0.2, 0.7, 0.4, 0.85, 0.3, 0.65};
        bubble->Sizes = {4.0, 9.0, 6.0, 12.0, 5.0, 8.0};
        bubble->AutoScale = true;
        bubble->MinRadius = 4;
        bubble->MaxRadius = 20;
        bubble->FillColor = Drawing::Color::FromArgb(0x804F8CFFu);
        bubble->DesiredHeight = 150;
        column->AddChild(bubble);
        card->AddChild(column);
        return card;
    }

    UiElement* CandleCard(const GuiTheme& theme)
    {
        auto* card = Card(300, 220);
        auto* column = new StackPanel();
        column->Spacing = 6;
        column->AddChild(Text("Candles", 2, "hero"));
        auto* candles = new CandlestickChart();
        candles->Candles = {
            Candlestick{12.0, 20.0, 9.0, 18.0},
            Candlestick{18.0, 22.0, 15.0, 16.0},
            Candlestick{16.0, 24.0, 14.0, 23.0},
            Candlestick{23.0, 25.0, 18.0, 19.0},
            Candlestick{19.0, 27.0, 17.0, 26.0},
            Candlestick{26.0, 28.0, 21.0, 22.0}};
        candles->AutoScale = true;
        candles->UpColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        candles->DownColor = Drawing::Color::FromArgb(0xFFEF4444u);
        candles->WickColor = theme.Palette.TextSecondary;
        candles->Gap = 8;
        candles->DesiredHeight = 150;
        column->AddChild(candles);
        card->AddChild(column);
        return card;
    }

    UiElement* LinkCard(const GuiTheme& theme)
    {
        auto* card = Card(924, 86);
        auto* column = new StackPanel();
        column->Spacing = 6;
        column->AddChild(Text("Rich text", 2, "hero"));
        auto* rich = new RichTextBlock();
        rich->Foreground = theme.Palette.TextPrimary;
        rich->LinkColor = theme.Palette.Accent;
        rich->AddRun(String("Inline links: "), Drawing::Color::Empty);
        rich->AddLinkRun(String("documentation"), String("docs/index.html"));
        rich->AddRun(String(", "), Drawing::Color::Empty);
        rich->AddLinkRun(String("API reference"), String("api/index.html"));
        rich->AddRun(String(" and plain text."), Drawing::Color::Empty);
        rich->LinkClicked = [](const String& link)
        {
            std::cout << "[link] " << link.CStr() << "\n";
        };
        column->AddChild(rich);
        card->AddChild(column);
        return card;
    }

    UiElement* BuildScene(const GuiTheme& theme)
    {
        auto* root = new Border();
        root->Padding = UiThickness(20);
        auto* column = new StackPanel();
        column->Spacing = 12;

        auto* heading = new StackPanel();
        heading->Spacing = 2;
        heading->AddChild(Text("Modern controls", 3, "hero"));
        heading->AddChild(Text("Opacity, keyframes, states, links and new charts",
                               1, "muted"));
        column->AddChild(heading);

        auto* row1 = new StackPanel();
        row1->Orientation = UiOrientation::Horizontal;
        row1->Spacing = 12;
        row1->AddChild(OpacityCard(theme));
        row1->AddChild(KeyFrameCard(theme));
        row1->AddChild(VisualStateCard(theme));
        column->AddChild(row1);

        auto* row2 = new StackPanel();
        row2->Orientation = UiOrientation::Horizontal;
        row2->Spacing = 12;
        row2->AddChild(RadarCard(theme));
        row2->AddChild(BubbleCard(theme));
        row2->AddChild(CandleCard(theme));
        column->AddChild(row2);

        column->AddChild(LinkCard(theme));
        root->AddChild(column);
        return root;
    }

    void WriteGallery(const std::string& directory)
    {
        std::ofstream html(directory + "/modern.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Modern Controls</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:16px;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>Opacity / Keyframes / States / Links / Charts</h1>"
             << "<p>Rendered at 2x with device-resolution fonts.</p>"
             << "<img src=\"gui_modern.png\"></body></html>";
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    const GuiTheme theme = GuiTheme::Dark();
    const StyleSheet styles = MakeStyles(theme);
    UiSurface surface(Width, Height, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_modern.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_modern.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    return 0;
}
