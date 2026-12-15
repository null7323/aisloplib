// ============================================================================
//  Examples/GuiShowcase.cpp
//  ASL GUI 主题与样式展示（WPF 风格）
//
//  运行后生成：
//    Examples/output/gui_dark.png   暗色主题 + 自定义样式
//    Examples/output/gui_hover.png  按钮悬停态
//    Examples/output/gui_focus.png  文本框焦点态
//    Examples/output/gui_light.png  亮色主题（同一棵 UI 树，仅换主题）
//    Examples/output/index.html     可直接在浏览器查看的索引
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
    TextBlock* MakeText(const char* text, Int32 scale, const char* key)
    {
        auto* block = new TextBlock();
        block->Text = String(text);
        block->FontScale = scale;
        block->StyleKey = String(key);
        return block;
    }

    Button* MakeButton(const char* text, const char* key, Int32 width)
    {
        auto* button = new Button();
        button->Text = String(text);
        button->StyleKey = String(key);
        button->DesiredWidth = width;
        button->DesiredHeight = 34;
        return button;
    }

    Border* MakeCard(Int32 width, Int32 height)
    {
        auto* card = new Border();
        card->DesiredWidth = width;
        card->DesiredHeight = height;
        card->Padding = UiThickness(16);
        card->CornerRadius = 14;
        card->StyleKey = String("card");
        return card;
    }

    GuiTheme MakeTheme(bool dark)
    {
        return dark ? GuiTheme::Dark() : GuiTheme::Light();
    }

    StyleSheet MakeStyles(const GuiTheme& theme)
    {
        StyleSheet sheet;

        StyleRule nav;
        nav.Selector.Type = String("Button");
        nav.Selector.Key = String("nav");
        nav.Setters.HasWidth = true;
        nav.Setters.Width = 204;
        nav.Setters.HasHeight = true;
        nav.Setters.Height = 34;
        nav.Setters.NormalBackground = theme.Palette.SurfaceAlt;
        nav.Setters.HoverBackground = theme.Palette.SurfaceHover;
        nav.Setters.PressedBackground = theme.Palette.AccentPressed;
        nav.Setters.Foreground = theme.Palette.TextPrimary;
        nav.Setters.BorderThickness = 0;
        nav.Setters.CornerRadius = 8;
        nav.Setters.HasPadding = true;
        nav.Setters.Padding = UiThickness(10, 8, 10, 8);
        sheet.Add(nav);

        StyleRule cta;
        cta.Selector.Key = String("cta");
        cta.Setters.NormalBackground = theme.Palette.Accent;
        cta.Setters.HoverBackground = theme.Palette.AccentHover;
        cta.Setters.PressedBackground = theme.Palette.AccentPressed;
        cta.Setters.ButtonBorder = theme.Palette.Accent;
        cta.Setters.Foreground = Drawing::Color::White;
        cta.Setters.CornerRadius = 9;
        sheet.Add(cta);

        StyleRule secondary;
        secondary.Selector.Key = String("secondary");
        secondary.Setters.NormalBackground = theme.Palette.SurfaceAlt;
        secondary.Setters.HoverBackground = theme.Palette.SurfaceHover;
        secondary.Setters.PressedBackground = theme.Palette.AccentPressed;
        secondary.Setters.ButtonBorder = theme.Palette.Border;
        secondary.Setters.Foreground = theme.Palette.TextPrimary;
        secondary.Setters.CornerRadius = 9;
        sheet.Add(secondary);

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
        title.Setters.FontScale = 3;
        sheet.Add(title);

        StyleRule muted;
        muted.Selector.Key = String("muted");
        muted.Setters.Foreground = theme.Palette.TextSecondary;
        sheet.Add(muted);

        StyleRule value;
        value.Selector.Key = String("value");
        value.Setters.Foreground = theme.Palette.Accent;
        value.Setters.FontScale = 2;
        sheet.Add(value);

        StyleRule pill;
        pill.Selector.Key = String("pill");
        pill.Setters.Background = theme.Palette.Accent;
        pill.Setters.CornerRadius = 12;
        pill.Setters.HasPadding = true;
        pill.Setters.Padding = UiThickness(10, 6, 10, 6);
        sheet.Add(pill);

        StyleRule progress;
        progress.Selector.Type = String("ProgressBar");
        progress.Selector.Key = String("progress");
        progress.Setters.TrackColor = theme.Palette.SurfaceHover;
        progress.Setters.FillColor = theme.Palette.Accent;
        progress.Setters.CornerRadius = 5;
        sheet.Add(progress);

        StyleRule slider;
        slider.Selector.Type = String("Slider");
        slider.Setters.TrackColor = theme.Palette.Border;
        slider.Setters.ThumbColor = theme.Palette.Accent;
        sheet.Add(slider);

        StyleRule sidebar;
        sidebar.Selector.Key = String("sidebar");
        sidebar.Setters.CornerRadius = 18;
        sidebar.Setters.ShadowColor = theme.Palette.Shadow;
        sheet.Add(sidebar);

        return sheet;
    }

    UiElement* BuildSidebar(const GuiTheme& theme)
    {
        auto* sidebar = new Border();
        sidebar->StyleKey = String("sidebar");
        sidebar->DesiredWidth = 236;
        sidebar->Padding = UiThickness(18);
        if (theme.Palette.Window.R > 128)
        {
            sidebar->SetGradient(Drawing::Color::FromArgb(0xFFE8EEF9u),
                                 Drawing::Color::FromArgb(0xFFF9FBFFu));
        }
        else
        {
            sidebar->SetGradient(Drawing::Color::FromArgb(0xFF1B1B2Fu),
                                 Drawing::Color::FromArgb(0xFF141426u));
        }
        auto* stack = new StackPanel();
        stack->Spacing = 8;
        stack->AddChild(MakeText("AURORA", 2, "title"));
        stack->AddChild(MakeText("DESIGN SYSTEM", 1, "muted"));

        auto* spacerTop = new Border();
        spacerTop->DesiredHeight = 22;
        spacerTop->Background = Drawing::Color::Transparent;
        stack->AddChild(spacerTop);

        const char* navItems[] = {"Overview", "Components", "Tokens", "Projects"};
        for (const char* item : navItems)
        {
            stack->AddChild(MakeButton(item, "nav", 200));
        }

        auto* spacer = new Border();
        spacer->DesiredHeight = 250;
        spacer->Background = Drawing::Color::Transparent;
        stack->AddChild(spacer);

        auto* pill = new Border();
        pill->StyleKey = String("pill");
        auto* pillText = new TextBlock();
        pillText->Text = String("PRO PLAN");
        pillText->Foreground = Drawing::Color::White;
        pill->AddChild(pillText);
        stack->AddChild(pill);
        stack->AddChild(MakeText("18 days remaining", 1, "muted"));

        sidebar->AddChild(stack);
        return sidebar;
    }

    Border* MakeStatCard(const GuiTheme& theme, const char* label,
                         const char* valueText, const char* deltaText,
                         double progressValue)
    {
        auto* card = MakeCard(224, 142);
        auto* stack = new StackPanel();
        stack->Spacing = 6;
        stack->AddChild(MakeText(label, 1, "muted"));
        stack->AddChild(MakeText(valueText, 2, "value"));
        auto* bar = new ProgressBar();
        bar->StyleKey = String("progress");
        bar->DesiredHeight = 10;
        bar->Value = progressValue;
        stack->AddChild(bar);
        stack->AddChild(MakeText(deltaText, 1, "muted"));
        card->AddChild(stack);
        (void)theme;
        return card;
    }

    UiElement* BuildActivityCard(const GuiTheme& theme)
    {
        auto* card = MakeCard(728, 196);
        auto* stack = new StackPanel();
        stack->Spacing = 10;
        stack->AddChild(MakeText("Weekly activity", 2, "title"));
        stack->AddChild(MakeText("Rendered by the software rasterizer", 1, "muted"));

        auto* bars = new StackPanel();
        bars->Orientation = UiOrientation::Horizontal;
        bars->Spacing = 10;
        bars->DesiredHeight = 92;
        const Int32 heights[] = {34, 62, 48, 78, 56, 88, 70, 44, 66, 52, 82, 60};
        for (Int32 height : heights)
        {
            auto* bar = new Border();
            bar->DesiredWidth = 34;
            bar->DesiredHeight = height;
            bar->CornerRadius = 5;
            bar->Background = theme.Palette.Accent;
            bar->GradientTop = theme.Palette.AccentHover;
            bar->GradientBottom = theme.Palette.AccentPressed;
            bar->VerticalAlignment = UiVerticalAlignment::Bottom;
            bars->AddChild(bar);
        }
        stack->AddChild(bars);
        card->AddChild(stack);
        return card;
    }

    UiElement* BuildScene(const GuiTheme& theme, const StyleSheet& styles,
                          bool dark)
    {
        auto* root = new Border();
        root->Padding = UiThickness(22);

        auto* columns = new StackPanel();
        columns->Orientation = UiOrientation::Horizontal;
        columns->Spacing = 22;

        columns->AddChild(BuildSidebar(theme));

        auto* content = new StackPanel();
        content->Spacing = 16;
        content->DesiredWidth = 732;

        auto* header = new StackPanel();
        header->Orientation = UiOrientation::Horizontal;
        header->Spacing = 16;
        header->DesiredHeight = 62;
        auto* heading = new StackPanel();
        heading->Spacing = 2;
        heading->DesiredWidth = 420;
        heading->AddChild(MakeText("Aurora Studio", 3, "title"));
        heading->AddChild(MakeText("Themeable controls, gradients and soft shadows", 1, "muted"));
        header->AddChild(heading);

        auto* search = new TextBox();
        search->Name = String("search");
        search->DesiredWidth = 250;
        search->DesiredHeight = 32;
        search->SetText(String("Search components"));
        search->VerticalAlignment = UiVerticalAlignment::Center;
        header->AddChild(search);
        content->AddChild(header);

        auto* cards = new StackPanel();
        cards->Orientation = UiOrientation::Horizontal;
        cards->Spacing = 16;
        cards->AddChild(MakeStatCard(theme, "REVENUE", "$48,290", "+12.4%", 72.0));
        cards->AddChild(MakeStatCard(theme, "ACTIVE USERS", "8,412", "+4.1%", 58.0));
        cards->AddChild(MakeStatCard(theme, "CONVERSION", "3.82%", "+0.6%", 38.0));
        content->AddChild(cards);

        content->AddChild(BuildActivityCard(theme));

        auto* actions = new StackPanel();
        actions->Orientation = UiOrientation::Horizontal;
        actions->Spacing = 10;
        actions->DesiredHeight = 38;
        auto* cta = MakeButton("New project", "cta", 150);
        cta->Name = String("cta");
        actions->AddChild(cta);
        actions->AddChild(MakeButton("Import tokens", "secondary", 150));
        auto* autoSave = new CheckBox();
        autoSave->Text = String("Auto-save");
        autoSave->IsChecked = true;
        autoSave->VerticalAlignment = UiVerticalAlignment::Center;
        actions->AddChild(autoSave);
        content->AddChild(actions);

        content->AddChild(MakeText(dark ? "Dark theme  -  custom StyleSheet  -  rounded corners"
                                        : "Light theme  -  same UI tree  -  one accent swap",
                                   1, "muted"));

        columns->AddChild(content);
        root->AddChild(columns);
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
        file.close();
    }

    UInt32 HashFrame(UiSurface& surface)
    {
        auto& frame = surface.Frame();
        UInt32 hash = 2166136261u;
        for (SizeType y = 0; y < frame.Height(); ++y)
        {
            const UInt32* row = frame.Row(y);
            for (SizeType x = 0; x < frame.Width(); ++x)
            {
                hash = (hash ^ row[x]) * 16777619u;
            }
        }
        return hash;
    }

    void WriteGallery(const std::string& directory)
    {
        std::ofstream html(directory + "/index.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL GUI Showcase</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}h2{font-weight:600}img{max-width:100%;border-radius:14px;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55);margin:18px 0}"
             << "p{color:#aaa}</style></head><body>"
             << "<h1>ASL GUI Showcase</h1>"
             << "<p>Software-rendered WPF-style controls with themes, rounded corners, "
             << "gradients and soft shadows.</p>"
             << "<h2>Dark theme</h2><img src=\"gui_dark.png\">"
             << "<h2>Button hover</h2><img src=\"gui_hover.png\">"
             << "<h2>TextBox focus</h2><img src=\"gui_focus.png\">"
             << "<h2>Light theme</h2><img src=\"gui_light.png\">"
             << "</body></html>";
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    const GuiTheme dark = MakeTheme(true);
    const StyleSheet darkStyles = MakeStyles(dark);
    // High DPI：逻辑布局不变，帧缓冲按 2x 物理像素出图，文字与线条更锐利。
    UiSurface darkSurface(1040, 720, 2.0f);
    UiElement* darkRoot = BuildScene(dark, darkStyles, true);
    dark.Apply(*darkRoot);
    darkStyles.Apply(*darkRoot);
    darkSurface.SetRoot(darkRoot);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    darkSurface.SetFontFace(FontService::DefaultFace(),
                            FontService::DefaultFaceAtDpi(192.0f));
    darkSurface.Render();
    SavePng(darkSurface, outputDirectory + "/gui_dark.png");

    UiElement* cta = darkSurface.GetRoot()->FindName(StringView("cta"));
    if (cta != nullptr)
    {
        const UiRect rect = cta->GetFinalRect();
        darkSurface.HandleMouseMove(rect.X + rect.Width / 2,
                                    rect.Y + rect.Height / 2);
        darkSurface.Render();
        SavePng(darkSurface, outputDirectory + "/gui_hover.png");
    }

    UiElement* search = darkSurface.GetRoot()->FindName(StringView("search"));
    if (search != nullptr)
    {
        const UiRect rect = search->GetFinalRect();
        darkSurface.HandleMousePressed(rect.X + 12, rect.Y + 12,
                                       UiMouseButton::Left);
        darkSurface.HandleMouseReleased(rect.X + 12, rect.Y + 12,
                                        UiMouseButton::Left);
        if (search->AsTextBox() != nullptr)
        {
            static_cast<TextBox*>(search)->SetText(String("Design tokens"));
        }
        darkSurface.Render();
        SavePng(darkSurface, outputDirectory + "/gui_focus.png");
    }

    const GuiTheme light = MakeTheme(false);
    const StyleSheet lightStyles = MakeStyles(light);
    UiSurface lightSurface(1040, 720, 2.0f);
    UiElement* lightRoot = BuildScene(light, lightStyles, false);
    light.Apply(*lightRoot);
    lightStyles.Apply(*lightRoot);
    lightSurface.SetRoot(lightRoot);
    lightSurface.SetFontFace(FontService::DefaultFace(),
                             FontService::DefaultFaceAtDpi(192.0f));
    lightSurface.Render();
    SavePng(lightSurface, outputDirectory + "/gui_light.png");

    WriteGallery(outputDirectory);

    std::cout << "gui_dark.png  " << darkSurface.Frame().Width() << "x"
              << darkSurface.Frame().Height() << "  hash=0x" << std::hex
              << HashFrame(darkSurface) << std::dec << "\n";
    std::cout << "gui_light.png " << lightSurface.Frame().Width() << "x"
              << lightSurface.Frame().Height() << "  hash=0x" << std::hex
              << HashFrame(lightSurface) << std::dec << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
