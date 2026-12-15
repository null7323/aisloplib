// ============================================================================
//  Examples/GuiShapes.cpp
//  图形元素 / 虚拟化列表 / 窗口外壳 / 命令快捷键 的综合示例
//
//  输出：
//    Examples/output/gui_shapes.png
// ============================================================================

#include "../ASL/Gui/GuiShapes.h"
#include "../ASL/Gui/GuiItemsControl.h"
#include "../ASL/Gui/GuiWindowFrame.h"
#include "../ASL/Gui/GuiTextEditor.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiSystemFont.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace ASL;
using namespace ASL::Gui;

namespace
{
    constexpr Int32 Width = 560;
    constexpr Int32 Height = 470;

    Drawing::Color Argb(UInt32 value) { return Drawing::Color::FromArgb(value); }

    /// <summary>画一个带图表与列表的小窗口。</summary>
    UiElement* BuildContent()
    {
        auto* canvas = new Canvas();

        // 1) 圆角卡片（图表背景）
        auto* chartCard = new RectangleShape();
        chartCard->Fill = Argb(0xFF26262Bu);
        chartCard->CornerRadius = 10;
        canvas->AddChild(chartCard);
        canvas->SetChildRect(chartCard, UiRect(16, 16, 528, 120));

        // 2) 折线（局部坐标 0..528 × 0..120）
        auto* polyline = new PolylineShape();
        polyline->Stroke = Argb(0xFF4FC3F7u);
        polyline->StrokeThickness = 2;
        for (Int32 i = 0; i <= 11; ++i)
        {
            polyline->Points.PushBack(GuiPointF{static_cast<Float32>(20 + i * 45),
                                                static_cast<Float32>(95 - (i * 37) % 70)});
        }
        canvas->AddChild(polyline);
        canvas->SetChildRect(polyline, UiRect(16, 16, 528, 120));

        // 3) 圆点：标出折线各顶点
        for (Int32 i = 0; i <= 11; ++i)
        {
            auto* dot = new EllipseShape();
            dot->Fill = Argb(0xFFFFB74Du);
            const Int32 x = 16 + 20 + i * 45 - 4;
            const Int32 y = 16 + 95 - (i * 37) % 70 - 4;
            canvas->AddChild(dot);
            canvas->SetChildRect(dot, UiRect(x, y, 8, 8));
        }

        // 4) 路径：奖杯图标（M/L/C/Z）
        auto* path = new PathShape();
        path->Fill = Argb(0xFFFFD54Fu);
        path->Data = String("M10,0 L50,0 C50,30 40,40 30,42 L30,52 L50,56 L50,60 "
                            "L10,60 L10,56 L30,52 L30,42 C20,40 10,30 10,0 Z");
        canvas->AddChild(path);
        canvas->SetChildRect(path, UiRect(16, 152, 60, 60));

        // 5) 虚拟化列表
        auto* list = new ItemsControl();
        list->ItemHeight = 22;
        list->Background = Argb(0xFF1E1E22u);
        list->SelectionColor = Argb(0xFF3A6EA5u);
        list->Foreground = Argb(0xFFE0E0E0u);
        for (int i = 0; i < 200; ++i)
        {
            char buffer[48];
            std::snprintf(buffer, sizeof(buffer), "row %03d  ·  virtualized item", i);
            list->AddItem(String(buffer));
        }
        canvas->AddChild(list);
        canvas->SetChildRect(list, UiRect(16, 224, 528, 110));
        list->SetSelectedIndex(2);

        // 6) 多行编辑器（带选区，展示插入点/选区/换行）
        auto* editor = new TextEditor();
        editor->Text = String("第一行：多行编辑器\nsecond line: selection & caret\n第三行 end");
        // 编辑器用等宽字体（Cascadia Mono / Consolas），与正文互补
        editor->Font = FontService::DefaultMonoFace();
        editor->Foreground = Argb(0xFFE8E8E8u);
        editor->SelectionBackground = Argb(0xFF3A6EA5u);
        editor->CaretIndex = 12;      // 「第一行：」四个字，选区更明显
        editor->SelectionAnchor = 0;
        editor->DesiredWidth = 528;
        editor->DesiredHeight = 96;
        canvas->AddChild(editor);
        canvas->SetChildRect(editor, UiRect(16, 348, 528, 96));
        return canvas;
    }

    /// <summary>把帧写成 PNG。</summary>
    void SavePng(UiSurface& surface, const std::string& path)
    {
        auto& frame = surface.Frame();
        Collections::List<Byte> encoded;
        Drawing::Codecs::PngCodec::Encode(
            static_cast<Int32>(frame.Width()), static_cast<Int32>(frame.Height()),
            Collections::Span<const UInt32>(frame.Data(), frame.Width() * frame.Height()), encoded);
        std::ofstream file(path, std::ios::binary);
        for (SizeType index = 0; index < encoded.Count(); ++index)
        {
            file.put(static_cast<char>(encoded[index]));
        }
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    // High DPI：逻辑布局不变，帧缓冲按 2x 物理像素出图。
    UiSurface surface(Width, Height, 2.0f);
    auto* frame = new WindowFrame();
    frame->Title = String("Shapes / Items / Commands");
    frame->DesiredWidth = Width;
    frame->DesiredHeight = Height;
    frame->SetContent(BuildContent());
    surface.SetRoot(frame);

    // 默认界面字体：西文用 Segoe UI、中文回退到微软雅黑（不是黑体），
    // 字号 9 磅 = 12 像素，和 WPF 的默认界面一致；设备字体按 192 DPI 栅格化。
    const IGuiFontFace* face = FontService::DefaultFace();
    surface.SetFontFace(face, FontService::DefaultFaceAtDpi(192.0f));
    std::printf("[font] 家族=%s 回退=%s 磅值=%.0f\n", FontService::DefaultFamily().CStr(),
                SystemFontCatalog::DefaultCjkFamily().CStr(), FontService::DefaultPoints());

    surface.Render();
    SavePng(surface, outputDirectory + "/gui_shapes.png");
    std::printf("[examples] 完成：gui_shapes.png\n");
    return 0;
}
