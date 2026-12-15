// ============================================================================
//  Examples/GuiOverlays.cpp
//  模态对话框与自动消失通知示例
//
//  输出：
//    Examples/output/gui_overlays.png
//    Examples/output/overlays.html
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
        return sheet;
    }

    UiElement* BuildPage(const GuiTheme& theme)
    {
        auto* page = new Border();
        page->Padding = UiThickness(18);
        auto* column = new StackPanel();
        column->Spacing = 12;
        auto* heading = new StackPanel();
        heading->Spacing = 2;
        heading->DesiredHeight = 54;
        heading->AddChild(Text("Release center", 3, "hero"));
        heading->AddChild(Text("Confirm before shipping to production",
                               1, "muted"));
        column->AddChild(heading);

        auto* card = new Border();
        card->DesiredHeight = 260;
        card->Padding = UiThickness(16);
        card->CornerRadius = 14;
        card->StyleKey = String("card");
        auto* lines = new StackPanel();
        lines->Spacing = 10;
        auto* info = new InfoBar();
        info->Severity = GuiSeverity::Success;
        info->Text = String("Build 4821 passed");
        info->Detail = String("1,284 tests, coverage 92 percent");
        info->BackgroundColor = theme.Palette.SurfaceAlt;
        info->Foreground = theme.Palette.TextPrimary;
        info->DetailColor = theme.Palette.TextSecondary;
        info->SuccessColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        info->ShowClose = false;
        info->DesiredHeight = 54;
        lines->AddChild(info);
        auto* divider = new Divider();
        divider->Label = String("TARGETS");
        divider->LineColor = theme.Palette.Border;
        divider->LabelColor = theme.Palette.TextSecondary;
        lines->AddChild(divider);
        for (Int32 index = 0; index < 3; ++index)
        {
            auto* row = new StackPanel();
            row->Orientation = UiOrientation::Horizontal;
            row->Spacing = 10;
            auto* name = Text(index == 0 ? "api" : (index == 1 ? "web" : "worker"),
                              1, "muted");
            name->DesiredWidth = 160;
            row->AddChild(name);
            row->AddChild(Text(index == 0 ? "healthy"
                                          : (index == 1 ? "healthy" : "ready"),
                              1, "muted"));
            lines->AddChild(row);
        }
        card->AddChild(lines);
        column->AddChild(card);
        page->AddChild(column);
        return page;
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
        std::ofstream html(directory + "/overlays.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Overlays</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Overlays</h1>"
             << "<p>Modal confirmation over a dimmed page, plus a success toast.</p>"
             << "<img src=\"gui_overlays.png\">"
             << "</body></html>";
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    const GuiTheme theme = GuiTheme::Dark();
    const StyleSheet styles = MakeStyles(theme);
    auto* overlay = new OverlayPanel();
    overlay->AddChild(BuildPage(theme));

    auto* dialog = new ModalDialog();
    dialog->Title = String("Deploy to production?");
    dialog->Message = String("Three healthy targets will receive build 4821.");
    dialog->ConfirmText = String("Deploy");
    dialog->CancelText = String("Cancel");
    dialog->ScrimColor = Drawing::Color::FromArgb(0x99000000u);
    dialog->BackgroundColor = theme.Palette.Surface;
    dialog->TitleColor = theme.Palette.TextPrimary;
    dialog->MessageColor = theme.Palette.TextSecondary;
    dialog->ConfirmColor = theme.Palette.Accent;
    dialog->CancelBorder = theme.Palette.Border;
    dialog->Open();
    overlay->AddChild(dialog);

    auto* toast = new Toast();
    toast->Severity = GuiSeverity::Success;
    toast->BackgroundColor = theme.Palette.Surface;
    toast->Foreground = theme.Palette.TextPrimary;
    toast->SuccessColor = Drawing::Color::FromArgb(0xFF22C55Eu);
    toast->Show(String("Build 4821 verified"), 4.0);
    toast->HorizontalAlignment = UiHorizontalAlignment::Right;
    toast->VerticalAlignment = UiVerticalAlignment::Top;
    overlay->AddChild(toast);

    // High DPI：逻辑布局不变，帧缓冲按 2x 物理像素出图，文字与线条更锐利。
    UiSurface surface(760, 420, 2.0f);
    theme.Apply(*overlay);
    styles.Apply(*overlay);
    surface.SetRoot(overlay);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_overlays.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_overlays.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
