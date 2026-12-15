// ============================================================================
//  Examples/GuiTable.cpp
//  数据表格与属性表示例
//
//  输出：
//    Examples/output/gui_table.png
//    Examples/output/table.html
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
        heading->AddChild(Text("Tables", 3, "hero"));
        heading->AddChild(Text("Data grid and property grid", 1, "muted"));
        column->AddChild(heading);

        auto* body = new StackPanel();
        body->Orientation = UiOrientation::Horizontal;
        body->Spacing = 12;
        body->DesiredHeight = 260;

        auto* gridCard = Card(460, 260);
        auto* gridStack = new StackPanel();
        gridStack->Spacing = 8;
        gridStack->AddChild(Text("Deployments", 2, "hero"));
        auto* grid = new DataGrid();
        grid->Columns = {String("Service"), String("Status"),
                         String("Owner"), String("Time")};
        grid->ColumnWidths = {160, 100, 90, 80};
        grid->Rows = {{String("gateway"), String("healthy"), String("ada"),
                       String("09:12")},
                      {String("billing"), String("deploying"), String("lin"),
                       String("09:20")},
                      {String("search"), String("healthy"), String("sam"),
                       String("09:26")},
                      {String("notify"), String("warning"), String("ada"),
                       String("09:31")},
                      {String("web"), String("healthy"), String("lin"),
                       String("09:44")}};
        grid->HeaderHeight = 24;
        grid->RowHeight = 24;
        grid->SelectedRow = 1;
        grid->HeaderBackground = theme.Palette.SurfaceAlt;
        grid->RowBackground = theme.Palette.Surface;
        grid->AlternateRowBackground = theme.Palette.SurfaceAlt;
        grid->SelectedBackground = theme.Palette.AccentPressed;
        grid->GridLineColor = theme.Palette.Border;
        grid->Foreground = theme.Palette.TextPrimary;
        grid->HeaderForeground = theme.Palette.TextSecondary;
        grid->DesiredWidth = 430;
        gridStack->AddChild(grid);
        gridStack->AddChild(Text("Click a row to select", 1, "muted"));
        gridCard->AddChild(gridStack);
        body->AddChild(gridCard);

        auto* propertyCard = Card(280, 260);
        auto* propertyStack = new StackPanel();
        propertyStack->Spacing = 8;
        propertyStack->AddChild(Text("Service details", 2, "hero"));
        auto* properties = new PropertyGrid();
        properties->NameWidth = 110;
        properties->RowHeight = 24;
        properties->RowBackground = theme.Palette.Surface;
        properties->AlternateRowBackground = theme.Palette.SurfaceAlt;
        properties->BorderColor = theme.Palette.Border;
        properties->NameColor = theme.Palette.TextSecondary;
        properties->ValueColor = theme.Palette.TextPrimary;
        properties->Add(String("version"), String("2.4.0"));
        properties->Add(String("channel"), String("stable"));
        properties->Add(String("replicas"), String("3"));
        properties->Add(String("region"), String("eu-west-1"));
        properties->Add(String("cpu"), String("38%"));
        properties->Add(String("memory"), String("512 MB"));
        propertyStack->AddChild(properties);
        propertyCard->AddChild(propertyStack);
        body->AddChild(propertyCard);

        column->AddChild(body);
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
        std::ofstream html(directory + "/table.html", std::ios::binary);
        html << "<!doctype html><html><head><meta charset=\"utf-8\">"
             << "<title>ASL Tables</title>"
             << "<style>body{background:#141414;color:#eee;font-family:Segoe UI,sans-serif;"
             << "margin:32px}img{max-width:100%;border-radius:14px;margin:16px 0;"
             << "box-shadow:0 18px 48px rgba(0,0,0,.55)}p{color:#aaa}</style></head><body>"
             << "<h1>ASL Tables</h1>"
             << "<p>Data grid with a selected row and a property grid.</p>"
             << "<img src=\"gui_table.png\">"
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
    UiSurface surface(788, 380, 2.0f);
    UiElement* root = BuildScene(theme);
    theme.Apply(*root);
    styles.Apply(*root);
    surface.SetRoot(root);
    // 逻辑字体负责布局度量，设备字体按 192 DPI 栅格化，避免放大小字形发糊。
    surface.SetFontFace(FontService::DefaultFace(),
                        FontService::DefaultFaceAtDpi(192.0f));
    surface.Render();
    SavePng(surface, outputDirectory + "/gui_table.png");
    WriteGallery(outputDirectory);
    std::cout << "gui_table.png " << surface.Frame().Width() << "x"
              << surface.Frame().Height() << "\n";
    std::cout << "output: " << outputDirectory << "\n";
    return 0;
}
