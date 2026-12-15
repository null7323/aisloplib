// ============================================================================
//  Examples/GuiWidgets.cpp
//  ASL GUI 部件与图表展示：图标、徽章、头像、折线/柱状/环图、动画帧
//
//  输出：
//    Examples/output/gui_widgets.png
//    Examples/output/gui_motion_0.png / 1 / 2
//    Examples/output/widgets.html
// ============================================================================

#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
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
        card->Padding = UiThickness(16);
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
        sheet.Add(muted);

        StyleRule rowStyle;
        rowStyle.Selector.Key = String("row");
        rowStyle.Setters.Foreground = theme.Palette.TextPrimary;
        rowStyle.Setters.FontScale = 1;
        sheet.Add(rowStyle);

        StyleRule cta;
        cta.Selector.Key = String("cta");
        cta.Setters.NormalBackground = theme.Palette.Accent;
        cta.Setters.HoverBackground = theme.Palette.AccentHover;
        cta.Setters.PressedBackground = theme.Palette.AccentPressed;
        cta.Setters.ButtonBorder = theme.Palette.Accent;
        cta.Setters.Foreground = Drawing::Color::White;
        cta.Setters.CornerRadius = 9;
        sheet.Add(cta);
        return sheet;
    }

    UiElement* BuildScene(const GuiTheme& theme, const StyleSheet& styles)
    {
        auto* root = new Border();
        root->Padding = UiThickness(20);

        auto* column = new StackPanel();
        column->Spacing = 14;

        auto* header = new StackPanel();
        header->Orientation = UiOrientation::Horizontal;
        header->Spacing = 12;
        header->DesiredHeight = 46;
        auto* heading = new StackPanel();
        heading->Spacing = 2;
        heading->DesiredWidth = 520;
        heading->AddChild(Text("Component gallery", 3, "hero"));
        heading->AddChild(Text("Icons, badges, avatars and charts", 1, "muted"));
        header->AddChild(heading);
        auto* tag = new Badge();
        tag->Text = String("NEW");
        tag->VerticalAlignment = UiVerticalAlignment::Center;
        header->AddChild(tag);
        auto* avatar = new Avatar();
        avatar->Initials = String("XL");
        avatar->VerticalAlignment = UiVerticalAlignment::Center;
        header->AddChild(avatar);
        column->AddChild(header);

        auto* charts = new StackPanel();
        charts->Orientation = UiOrientation::Horizontal;
        charts->Spacing = 14;

        auto* sparkCard = Card(240, 180);
        auto* sparkStack = new StackPanel();
        sparkStack->Spacing = 6;
        sparkStack->AddChild(Text("THROUGHPUT", 1, "muted"));
        sparkStack->AddChild(Text("12.8k", 2, "title"));
        auto* spark = new Sparkline();
        spark->Values = {12.0, 18.0, 15.0, 24.0, 20.0, 31.0, 28.0, 36.0};
        spark->DesiredHeight = 56;
        sparkStack->AddChild(spark);
        sparkCard->AddChild(sparkStack);
        charts->AddChild(sparkCard);

        auto* barCard = Card(240, 180);
        auto* barStack = new StackPanel();
        barStack->Spacing = 6;
        barStack->AddChild(Text("WEEKLY BUILDS", 1, "muted"));
        auto* bars = new BarChart();
        bars->Values = {34.0, 52.0, 41.0, 63.0, 55.0, 72.0, 61.0};
        bars->DesiredHeight = 96;
        barStack->AddChild(bars);
        barCard->AddChild(barStack);
        charts->AddChild(barCard);

        auto* donutCard = Card(240, 180);
        auto* donutStack = new StackPanel();
        donutStack->Spacing = 4;
        donutStack->AddChild(Text("COVERAGE", 1, "muted"));
        auto* donut = new DonutChart();
        donut->Name = String("donut");
        donut->Values = {62.0, 23.0, 15.0};
        donut->Thickness = 14;
        donut->CenterText = String("72%");
        donut->CenterTextScale = 2;
        donut->DesiredHeight = 116;
        donutStack->AddChild(donut);
        donutCard->AddChild(donutStack);
        charts->AddChild(donutCard);
        column->AddChild(charts);

        auto* bottom = new StackPanel();
        bottom->Orientation = UiOrientation::Horizontal;
        bottom->Spacing = 14;

        auto* listCard = Card(470, 194);
        auto* listStack = new StackPanel();
        listStack->Spacing = 8;
        listStack->AddChild(Text("ACTIVITY", 1, "muted"));
        struct Entry
        {
            GuiIconKind Kind;
            const char* Label;
            const char* BadgeText;
        };
        const Entry entries[] = {
            {GuiIconKind::Check, "Deploy completed", "DONE"},
            {GuiIconKind::Search, "Indexed 1,204 files", "12s"},
            {GuiIconKind::Bell, "Two warnings need review", "2"},
            {GuiIconKind::User, "Ada joined the workspace", "NEW"}};
        for (const Entry& entry : entries)
        {
            auto* row = new StackPanel();
            row->Orientation = UiOrientation::Horizontal;
            row->Spacing = 10;
            row->DesiredHeight = 28;
            auto* icon = new Icon();
            icon->Kind = entry.Kind;
            icon->Foreground = theme.Palette.Accent;
            icon->VerticalAlignment = UiVerticalAlignment::Center;
            row->AddChild(icon);
            auto* label = Text(entry.Label, 1, "row");
            label->VerticalAlignment = UiVerticalAlignment::Center;
            label->DesiredWidth = 340;
            row->AddChild(label);
            auto* badge = new Badge();
            badge->Text = String(entry.BadgeText);
            badge->FontScale = 1;
            badge->VerticalAlignment = UiVerticalAlignment::Center;
            row->AddChild(badge);
            listStack->AddChild(row);
        }
        listCard->AddChild(listStack);
        bottom->AddChild(listCard);

        auto* actionCard = Card(270, 194);
        auto* actionStack = new StackPanel();
        actionStack->Spacing = 10;
        actionStack->AddChild(Text("ACTIONS", 1, "muted"));
        auto* cta = new Button();
        cta->Text = String("Run pipeline");
        cta->StyleKey = String("cta");
        cta->Name = String("cta");
        cta->DesiredWidth = 150;
        cta->DesiredHeight = 34;
        actionStack->AddChild(cta);
        auto* toggle = new CheckBox();
        toggle->Text = String("Notify on finish");
        toggle->IsChecked = true;
        actionStack->AddChild(toggle);
        auto* slider = new Slider();
        slider->Value = 64.0;
        slider->DesiredHeight = 24;
        actionStack->AddChild(slider);
        actionStack->AddChild(Text("64% budget used", 1, "muted"));
        actionCard->AddChild(actionStack);
        bottom->AddChild(actionCard);
        column->AddChild(bottom);

        root->AddChild(column);
        styles.Apply(*root);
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
        std::ofstream html(directory + "/widgets.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL GUI Widgets</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL GUI Widgets</h1>"
             << "<p>Vector icons, badges, avatars, sparkline, bar chart, donut chart "
             << "and a tweened call-to-action.</p>"
             << "<img src=\"gui_widgets.png\">"
             << "<h2>Color/corner animation</h2>"
             << "<img src=\"gui_motion_0.png\">"
             << "<img src=\"gui_motion_1.png\">"
             << "<img src=\"gui_motion_2.png\">"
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
    UiSurface surface(820, 560, 2.0f);
    UiElement* root = BuildScene(theme, styles);
    theme.Apply(*root);
    styles.Apply(*root);
    if (auto* donut = root->FindName(StringView("donut")); donut != nullptr)
    {
        static_cast<DonutChart*>(donut)->Colors = {
            Drawing::Color::FromArgb(0xFF4F8CFFu),
            Drawing::Color::FromArgb(0xFF22C55Eu),
            Drawing::Color::FromArgb(0xFFF59E0Bu)};
    }
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_widgets.png");

    UiElement* cta = surface.GetRoot()->FindName(StringView("cta"));
    if (cta != nullptr)
    {
        ColorTween tween;
        tween.From = theme.Palette.Accent;
        tween.To = Drawing::Color::FromArgb(0xFF7C3AEDu);
        FloatTween corners;
        corners.From = 6.0f;
        corners.To = 16.0f;
        for (Int32 frame = 0; frame < 3; ++frame)
        {
            const float progress = static_cast<float>(frame) / 2.0f;
            const Drawing::Color color =
                tween.Sample(EaseInOutCubic(progress));
            cta->Background = color;
            cta->CornerRadius = static_cast<Int32>(
                corners.Sample(EaseInOutCubic(progress)));
            if (cta->AsButton() != nullptr)
            {
                static_cast<Button*>(cta)->NormalBackground = color;
            }
            surface.Render();
            SavePng(surface, outputDirectory + "/gui_motion_"
                                  + std::to_string(frame) + ".png");
        }
    }

    WriteGallery(outputDirectory);
    std::cout << "gui_widgets.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
