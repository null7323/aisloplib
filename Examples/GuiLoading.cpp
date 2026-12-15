// ============================================================================
//  Examples/GuiLoading.cpp
//  骨架屏 / 旋转指示器 / 步骤条示例
//
//  输出：
//    Examples/output/gui_loading_0.png
//    Examples/output/gui_loading_1.png
//    Examples/output/loading.html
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
        heading->AddChild(Text("Loading states", 3, "hero"));
        heading->AddChild(Text("Skeleton, spinner and step indicator",
                               1, "muted"));
        column->AddChild(heading);

        auto* row = new StackPanel();
        row->Orientation = UiOrientation::Horizontal;
        row->Spacing = 12;
        row->DesiredHeight = 250;

        auto* skeletonCard = Card(330, 250);
        auto* skeletonStack = new StackPanel();
        skeletonStack->Spacing = 12;
        skeletonStack->AddChild(Text("Fetching dashboard", 2, "hero"));
        auto* skeleton = new Skeleton();
        skeleton->Name = String("skeleton");
        skeleton->Lines = 4;
        skeleton->LineHeight = 12;
        skeleton->Gap = 10;
        skeleton->BaseColor = theme.Palette.SurfaceAlt;
        skeleton->HighlightColor = theme.Palette.SurfaceHover;
        skeleton->DesiredHeight = 78;
        skeletonStack->AddChild(skeleton);

        auto* busyRow = new StackPanel();
        busyRow->Orientation = UiOrientation::Horizontal;
        busyRow->Spacing = 10;
        auto* spinner = new BusySpinner();
        spinner->Name = String("spinner");
        spinner->IndicatorColor = theme.Palette.Accent;
        spinner->TrackColor = theme.Palette.Border;
        spinner->DesiredWidth = 26;
        spinner->DesiredHeight = 26;
        busyRow->AddChild(spinner);
        busyRow->AddChild(Text("Contacting service...", 1, "muted"));
        skeletonStack->AddChild(busyRow);
        skeletonCard->AddChild(skeletonStack);
        row->AddChild(skeletonCard);

        auto* stepCard = Card(330, 250);
        auto* stepStack = new StackPanel();
        stepStack->Spacing = 14;
        stepStack->AddChild(Text("Checkout", 2, "hero"));
        auto* stepper = new StepIndicator();
        stepper->Name = String("steps");
        stepper->Steps = {String("Cart"), String("Address"), String("Pay"),
                          String("Done")};
        stepper->CurrentStep = 1;
        stepper->CompletedColor = theme.Palette.Accent;
        stepper->PendingColor = theme.Palette.Border;
        stepper->ConnectorColor = theme.Palette.Border;
        stepper->LabelColor = theme.Palette.TextSecondary;
        stepper->CurrentLabelColor = theme.Palette.TextPrimary;
        stepper->DesiredWidth = 296;
        stepStack->AddChild(stepper);

        auto* info = new InfoBar();
        info->Severity = GuiSeverity::Info;
        info->Text = String("Address confirmed");
        info->Detail = String("Next: payment method");
        info->BackgroundColor = theme.Palette.SurfaceAlt;
        info->Foreground = theme.Palette.TextPrimary;
        info->DetailColor = theme.Palette.TextSecondary;
        info->InfoColor = theme.Palette.Accent;
        info->ShowClose = false;
        info->DesiredHeight = 52;
        stepStack->AddChild(info);
        stepCard->AddChild(stepStack);
        row->AddChild(stepCard);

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
        std::ofstream html(directory + "/loading.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Loading</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Loading</h1>"
             << "<p>Skeleton shimmer, busy spinner and a four-step indicator.</p>"
             << "<img src=\"gui_loading_0.png\">"
             << "<h2>After advancing animation</h2>"
             << "<img src=\"gui_loading_1.png\">"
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
    UiSurface surface(710, 356, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_loading_0.png");

    UiElement* found = root->FindName(StringView("skeleton"));
    if (found != nullptr)
    {
        static_cast<Skeleton*>(found)->Advance(1.2);
    }
    found = root->FindName(StringView("spinner"));
    if (found != nullptr)
    {
        static_cast<BusySpinner*>(found)->Advance(0.6);
    }
    found = root->FindName(StringView("steps"));
    if (found != nullptr)
    {
        static_cast<StepIndicator*>(found)->SetCurrentStep(2);
    }
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_loading_1.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_loading_0/1.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
