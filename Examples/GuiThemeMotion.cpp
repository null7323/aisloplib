// ============================================================================
//  Examples/GuiThemeMotion.cpp
//  主题过渡动画示例：暗色到亮色三帧
//
//  输出：
//    Examples/output/gui_theme_0.png / 1 / 2
//    Examples/output/theme_motion.html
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

        StyleRule action;
        action.Selector.Key = String("action");
        action.Setters.NormalBackground = theme.Palette.Accent;
        action.Setters.HoverBackground = theme.Palette.AccentHover;
        action.Setters.PressedBackground = theme.Palette.AccentPressed;
        action.Setters.ButtonBorder = theme.Palette.Accent;
        action.Setters.Foreground = Drawing::Color::White;
        action.Setters.CornerRadius = 8;
        sheet.Add(action);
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
        heading->AddChild(Text("Theme transition", 3, "hero"));
        heading->AddChild(Text("AnimatedTheme samples the palette between themes",
                               1, "muted"));
        column->AddChild(heading);

        auto* card = new Border();
        card->DesiredHeight = 230;
        card->Padding = UiThickness(16);
        card->CornerRadius = 14;
        card->StyleKey = String("card");
        auto* stack = new StackPanel();
        stack->Spacing = 14;

        auto* segmented = new SegmentedControl();
        segmented->Segments = {String("Overview"), String("Details"),
                               String("History")};
        segmented->SelectedIndex = 0;
        segmented->SelectedBackground = theme.Palette.Accent;
        segmented->BackgroundColor = theme.Palette.SurfaceAlt;
        segmented->BorderColor = theme.Palette.Border;
        segmented->HoverBackground = theme.Palette.SurfaceHover;
        segmented->Foreground = theme.Palette.TextSecondary;
        segmented->DesiredHeight = 30;
        stack->AddChild(segmented);

        auto* switchRow = new StackPanel();
        switchRow->Orientation = UiOrientation::Horizontal;
        switchRow->Spacing = 12;
        auto* label = Text("Live updates", 1, "muted");
        label->DesiredWidth = 160;
        switchRow->AddChild(label);
        auto* toggle = new Switch();
        toggle->IsOn = true;
        toggle->OnColor = theme.Palette.Accent;
        toggle->OffColor = theme.Palette.Border;
        toggle->DesiredWidth = 44;
        toggle->DesiredHeight = 24;
        toggle->Advance(1.0);
        switchRow->AddChild(toggle);
        stack->AddChild(switchRow);

        auto* progress = new ProgressBar();
        progress->Value = 68.0;
        progress->DesiredHeight = 14;
        stack->AddChild(progress);

        auto* actions = new StackPanel();
        actions->Orientation = UiOrientation::Horizontal;
        actions->Spacing = 12;
        auto* save = new Button();
        save->Text = String("Save changes");
        save->StyleKey = String("action");
        save->DesiredWidth = 150;
        save->DesiredHeight = 34;
        actions->AddChild(save);
        auto* rating = new RatingControl();
        rating->Max = 5;
        rating->Value = 4;
        rating->StarColor = theme.Palette.Accent;
        rating->EmptyColor = theme.Palette.Border;
        rating->DesiredWidth = 150;
        rating->DesiredHeight = 28;
        actions->AddChild(rating);
        stack->AddChild(actions);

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
        std::ofstream html(directory + "/theme_motion.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Theme Motion</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Theme Motion</h1>"
             << "<p>Dark to light at progress 0, 0.5 and 1.</p>"
             << "<img src=\"gui_theme_0.png\">"
             << "<img src=\"gui_theme_1.png\">"
             << "<img src=\"gui_theme_2.png\">"
             << "</body></html>";
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    const GuiTheme dark = GuiTheme::Dark();
    // High DPI：逻辑布局不变，帧缓冲按 2x 物理像素出图，文字与线条更锐利。
    UiSurface surface(660, 356, 2.0f);
    UiElement* root = BuildScene(dark);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    AnimatedTheme animation;
    animation.Easing = EaseInOutCubic;
    animation.SetImmediate(dark);
    animation.TransitionTo(GuiTheme::Light(), 1.0);
    for (Int32 frame = 0; frame < 3; ++frame)
    {
        if (frame > 0)
        {
            animation.Advance(0.5);
        }
        const GuiTheme theme = animation.Sample();
        theme.Apply(*root);
        const StyleSheet styles = MakeStyles(theme);
        styles.Apply(*root);
        surface.Render();
        SavePng(surface, outputDirectory + "/gui_theme_"
                              + std::to_string(frame) + ".png");
    }
    WriteGallery(outputDirectory);
    std::cout << "gui_theme frames " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
