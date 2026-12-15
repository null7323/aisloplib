// ============================================================================
//  Examples/GuiInteractive.cpp
//  分段选择、开关与星级评分示例
//
//  输出：
//    Examples/output/gui_interactive.png
//    Examples/output/gui_interactive_state.png
//    Examples/output/interactive.html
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
        heading->AddChild(Text("Interactive controls", 3, "hero"));
        heading->AddChild(Text("Segmented control, switches and rating",
                               1, "muted"));
        column->AddChild(heading);

        auto* card = Card(700, 280);
        auto* stack = new StackPanel();
        stack->Spacing = 18;

        auto* rangeRow = new StackPanel();
        rangeRow->Orientation = UiOrientation::Horizontal;
        rangeRow->Spacing = 16;
        auto* rangeLabel = Text("Range", 1, "muted");
        rangeLabel->DesiredWidth = 180;
        rangeRow->AddChild(rangeLabel);
        auto* segmented = new SegmentedControl();
        segmented->Name = String("range");
        segmented->Segments = {String("Day"), String("Week"), String("Month")};
        segmented->SelectedIndex = 0;
        segmented->SelectedBackground = theme.Palette.Accent;
        segmented->BackgroundColor = theme.Palette.SurfaceAlt;
        segmented->BorderColor = theme.Palette.Border;
        segmented->HoverBackground = theme.Palette.SurfaceHover;
        segmented->Foreground = theme.Palette.TextSecondary;
        segmented->DesiredWidth = 300;
        segmented->DesiredHeight = 30;
        rangeRow->AddChild(segmented);
        stack->AddChild(rangeRow);

        auto* notifyRow = new StackPanel();
        notifyRow->Orientation = UiOrientation::Horizontal;
        notifyRow->Spacing = 16;
        auto* notifyLabel = Text("Notifications", 1, "muted");
        notifyLabel->DesiredWidth = 180;
        notifyRow->AddChild(notifyLabel);
        auto* notify = new Switch();
        notify->Name = String("notify");
        notify->IsOn = true;
        notify->OnColor = theme.Palette.Accent;
        notify->OffColor = theme.Palette.Border;
        notify->DesiredWidth = 44;
        notify->DesiredHeight = 24;
        notify->Advance(1.0);
        notifyRow->AddChild(notify);
        auto* notifyState = Text("enabled", 1, "muted");
        notifyState->Name = String("notifyState");
        notifyRow->AddChild(notifyState);
        stack->AddChild(notifyRow);

        auto* updateRow = new StackPanel();
        updateRow->Orientation = UiOrientation::Horizontal;
        updateRow->Spacing = 16;
        auto* updateLabel = Text("Auto update", 1, "muted");
        updateLabel->DesiredWidth = 180;
        updateRow->AddChild(updateLabel);
        auto* update = new Switch();
        update->Name = String("update");
        update->IsOn = false;
        update->OnColor = theme.Palette.Accent;
        update->OffColor = theme.Palette.Border;
        update->DesiredWidth = 44;
        update->DesiredHeight = 24;
        updateRow->AddChild(update);
        stack->AddChild(updateRow);

        auto* ratingRow = new StackPanel();
        ratingRow->Orientation = UiOrientation::Horizontal;
        ratingRow->Spacing = 16;
        auto* ratingLabel = Text("Rating", 1, "muted");
        ratingLabel->DesiredWidth = 180;
        ratingRow->AddChild(ratingLabel);
        auto* rating = new RatingControl();
        rating->Name = String("rating");
        rating->Max = 5;
        rating->Value = 4;
        rating->StarColor = Drawing::Color::FromArgb(0xFFF59E0Bu);
        rating->EmptyColor = theme.Palette.Border;
        rating->HoverColor = Drawing::Color::FromArgb(0xFFFBBF24u);
        rating->DesiredWidth = 180;
        rating->DesiredHeight = 26;
        ratingRow->AddChild(rating);
        stack->AddChild(ratingRow);

        card->AddChild(stack);
        column->AddChild(card);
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
        std::ofstream html(directory + "/interactive.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Interactive</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Interactive</h1>"
             << "<p>Segmented control, animated switches and a star rating.</p>"
             << "<img src=\"gui_interactive.png\">"
             << "<h2>After toggling and selecting</h2>"
             << "<img src=\"gui_interactive_state.png\">"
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
    UiSurface surface(736, 406, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_interactive.png");

    UiElement* found = root->FindName(StringView("range"));
    if (found != nullptr)
    {
        static_cast<SegmentedControl*>(found)->SetSelected(2);
    }
    found = root->FindName(StringView("update"));
    if (found != nullptr)
    {
        auto* update = static_cast<Switch*>(found);
        update->SetIsOn(true, false);
    }
    found = root->FindName(StringView("rating"));
    if (found != nullptr)
    {
        static_cast<RatingControl*>(found)->SetValue(5);
    }
    found = root->FindName(StringView("notifyState"));
    if (found != nullptr)
    {
        static_cast<TextBlock*>(found)->Text = String("enabled");
    }
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_interactive_state.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_interactive.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
