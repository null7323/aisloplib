// ============================================================================
//  Examples/GuiShell.cpp
//  应用外壳：工具栏、面包屑、信息条、分隔线与内容卡片
//
//  输出：
//    Examples/output/gui_shell.png
//    Examples/output/shell.html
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

        StyleRule action;
        action.Selector.Key = String("action");
        action.Setters.NormalBackground = theme.Palette.SurfaceAlt;
        action.Setters.HoverBackground = theme.Palette.SurfaceHover;
        action.Setters.PressedBackground = theme.Palette.AccentPressed;
        action.Setters.ButtonBorder = theme.Palette.Border;
        action.Setters.Foreground = theme.Palette.TextPrimary;
        action.Setters.CornerRadius = 6;
        sheet.Add(action);
        return sheet;
    }

    UiElement* BuildScene(const GuiTheme& theme)
    {
        auto* root = new Border();
        root->Padding = UiThickness(16);
        auto* column = new StackPanel();
        column->Spacing = 10;

        auto* toolbar = new ToolBar();
        toolbar->Background = theme.Palette.Surface;
        toolbar->BorderBrush = theme.Palette.Border;
        toolbar->BorderThickness = 1;
        toolbar->DesiredHeight = 40;
        const char* actions[3] = {"New", "Open", "Save"};
        for (Int32 index = 0; index < 3; ++index)
        {
            auto* button = new Button();
            button->Text = String(actions[index]);
            button->StyleKey = String("action");
            button->DesiredWidth = 72;
            button->DesiredHeight = 26;
            toolbar->AddChild(button);
        }
        auto* divider = new Divider();
        divider->Orientation = UiOrientation::Vertical;
        divider->Thickness = 1;
        divider->DesiredWidth = 1;
        divider->DesiredHeight = 22;
        toolbar->AddChild(divider);
        auto* title = Text("Workspace", 1, "muted");
        title->DesiredWidth = 100;
        toolbar->AddChild(title);
        column->AddChild(toolbar);

        auto* breadcrumb = new BreadcrumbBar();
        breadcrumb->Foreground = theme.Palette.TextSecondary;
        breadcrumb->SelectedForeground = theme.Palette.Accent;
        breadcrumb->HoverForeground = theme.Palette.TextPrimary;
        breadcrumb->SeparatorColor = theme.Palette.Border;
        breadcrumb->AddItem(String("Home"));
        breadcrumb->AddItem(String("Projects"));
        breadcrumb->AddItem(String("Alpha"));
        breadcrumb->SetSelected(2);
        column->AddChild(breadcrumb);

        auto* info = new InfoBar();
        info->Severity = GuiSeverity::Warning;
        info->Text = String("Staging is read only");
        info->Detail = String("Production approval is still pending");
        info->BackgroundColor = theme.Palette.SurfaceAlt;
        info->WarningColor = Drawing::Color::FromArgb(0xFFF59E0Bu);
        info->Foreground = theme.Palette.TextPrimary;
        info->DetailColor = theme.Palette.TextSecondary;
        info->CloseColor = theme.Palette.TextSecondary;
        info->DesiredHeight = 54;
        column->AddChild(info);

        auto* separator = new Divider();
        separator->Label = String("RECENT");
        separator->LineColor = theme.Palette.Border;
        separator->LabelColor = theme.Palette.TextSecondary;
        column->AddChild(separator);

        auto* row = new StackPanel();
        row->Orientation = UiOrientation::Horizontal;
        row->Spacing = 10;
        row->DesiredHeight = 210;

        auto* timelineCard = Card(360, 210);
        auto* timelineStack = new StackPanel();
        timelineStack->Spacing = 6;
        timelineStack->AddChild(Text("Activity", 2, "hero"));
        auto* timeline = new Timeline();
        timeline->ItemHeight = 38;
        timeline->DotRadius = 4;
        timeline->TitleColor = theme.Palette.TextPrimary;
        timeline->DetailColor = theme.Palette.TextSecondary;
        timeline->TimeColor = theme.Palette.TextSecondary;
        timeline->ApplyThemeAccent(theme.Palette.Accent);
        timeline->AddItem(String("Build"), String("green"), String("09:12"),
                          Drawing::Color::FromArgb(0xFF22C55Eu));
        timeline->AddItem(String("Deploy"), String("staging"), String("09:26"));
        timeline->AddItem(String("Review"), String("2 approvals"),
                          String("09:41"),
                          Drawing::Color::FromArgb(0xFFF59E0Bu));
        timelineCard->AddChild(timelineStack);
        timelineStack->AddChild(timeline);
        row->AddChild(timelineCard);

        auto* chartCard = Card(368, 210);
        auto* chartStack = new StackPanel();
        chartStack->Spacing = 8;
        chartStack->AddChild(Text("Throughput", 2, "hero"));
        auto* bars = new BarChart();
        bars->Values = {8.0, 12.0, 10.0, 16.0, 13.0, 18.0, 15.0};
        bars->Gap = 8;
        bars->CornerRadius = 4;
        bars->DesiredHeight = 120;
        bars->ApplyThemeAccent(theme.Palette.Accent);
        chartStack->AddChild(bars);
        auto* legend = new Legend();
        legend->Spacing = 12;
        legend->LabelColor = theme.Palette.TextSecondary;
        legend->Add(String("succeeded"),
                    Drawing::Color::FromArgb(0xFF22C55Eu));
        legend->Add(String("retried"), theme.Palette.Accent);
        chartStack->AddChild(legend);
        chartCard->AddChild(chartStack);
        row->AddChild(chartCard);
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
        std::ofstream html(directory + "/shell.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Shell</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Shell</h1>"
             << "<p>Toolbar, breadcrumb, info bar, divider and content cards.</p>"
             << "<img src=\"gui_shell.png\">"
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
    UiSurface surface(770, 412, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_shell.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_shell.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
