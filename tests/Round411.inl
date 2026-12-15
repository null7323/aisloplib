// ============================================================================
//  第 411 批：High DPI 帧缓冲、几何缩放与设备字体
//  oracle：2x 帧尺寸/边框像素、位图字形按 2 倍块栅格化、
//  系统字体设备链路墨迹高度接近 2 倍、逻辑度量与命中测试保持不变。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiTextEditor.h"

#include <cstddef>
#include <string>

namespace
{
    /// <summary>某个颜色的墨迹包围盒。</summary>
    struct InkBounds
    {
        /// <summary>最小 X（无像素时为 Int32 最大值）。</summary>
        ASL::Int32 MinX = 2147483647;
        /// <summary>最小 Y。</summary>
        ASL::Int32 MinY = 2147483647;
        /// <summary>最大 X（无像素时为 -1）。</summary>
        ASL::Int32 MaxX = -1;
        /// <summary>最大 Y。</summary>
        ASL::Int32 MaxY = -1;
        /// <summary>像素数。</summary>
        ASL::SizeType Count = 0;

        /// <summary>是否有墨迹。</summary>
        [[nodiscard]] bool Any() const noexcept { return Count > 0; }
        /// <summary>墨迹宽度。</summary>
        [[nodiscard]] ASL::Int32 Width() const noexcept { return MaxX - MinX + 1; }
        /// <summary>墨迹高度。</summary>
        [[nodiscard]] ASL::Int32 Height() const noexcept { return MaxY - MinY + 1; }
    };

    InkBounds ScanColor(ASL::Gui::UiSurface& surface, ASL::UInt32 color)
    {
        InkBounds bounds;
        for (ASL::SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const ASL::UInt32* row = surface.Frame().Row(y);
            for (ASL::SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] != color) { continue; }
                const ASL::Int32 ix = static_cast<ASL::Int32>(x);
                const ASL::Int32 iy = static_cast<ASL::Int32>(y);
                if (ix < bounds.MinX) { bounds.MinX = ix; }
                if (ix > bounds.MaxX) { bounds.MaxX = ix; }
                if (iy < bounds.MinY) { bounds.MinY = iy; }
                if (iy > bounds.MaxY) { bounds.MaxY = iy; }
                ++bounds.Count;
            }
        }
        return bounds;
    }

    /// <summary>扫描非默认背景像素（抗锯齿边缘也算），用于比较字形整体外框。</summary>
    InkBounds ScanInk(ASL::Gui::UiSurface& surface)
    {
        InkBounds bounds;
        for (ASL::SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const ASL::UInt32* row = surface.Frame().Row(y);
            for (ASL::SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] == 0xFF202020u) { continue; }
                const ASL::Int32 ix = static_cast<ASL::Int32>(x);
                const ASL::Int32 iy = static_cast<ASL::Int32>(y);
                if (ix < bounds.MinX) { bounds.MinX = ix; }
                if (ix > bounds.MaxX) { bounds.MaxX = ix; }
                if (iy < bounds.MinY) { bounds.MinY = iy; }
                if (iy > bounds.MaxY) { bounds.MaxY = iy; }
                ++bounds.Count;
            }
        }
        return bounds;
    }
}  // namespace

static void TestRound411()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体411 / 帧缓冲与几何缩放");
    {
        UiSurface surface(100, 50, 2.0f);
        CHECK(surface.DpiScale() == 2.0f);
        CHECK(surface.LogicalWidth() == 100);
        CHECK(surface.LogicalHeight() == 50);
        CHECK(surface.Frame().Width() == 200);
        CHECK(surface.Frame().Height() == 100);

        auto* root = new Border();
        root->Background = Drawing::Color::FromArgb(0xFF203040u);
        root->BorderBrush = Drawing::Color::FromArgb(0xFFFF0000u);
        root->BorderThickness = 2;
        root->CornerRadius = 0;
        surface.SetRoot(root);
        surface.Render();
        CHECK(surface.Frame().Row(2)[2] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(5)[5] == 0xFF203040u);
        CHECK(surface.Frame().Row(99)[199] == 0xFFFF0000u);

        surface.Resize(60, 30);
        CHECK(surface.Frame().Width() == 120);
        CHECK(surface.Frame().Height() == 60);
        CHECK(surface.LogicalWidth() == 60);
        surface.Render();
        CHECK(surface.Frame().Row(2)[2] == 0xFFFF0000u);

        surface.SetDpiScale(3.0f);
        CHECK(surface.Frame().Width() == 180);
        CHECK(surface.Frame().Height() == 90);
        surface.Render();
        CHECK(surface.Frame().Row(80)[175] == 0xFFFF0000u);
    }

    CHECK_SECTION("本体411 / 位图字形设备缩放");
    {
        UiSurface surface(80, 40, 2.0f);
        auto* text = new TextBlock();
        text->Text = String("A");
        text->FontScale = 1;
        text->Foreground = Drawing::Color::White;
        surface.SetRoot(text);
        surface.Render();
        const InkBounds ink = ScanColor(surface, 0xFFFFFFFFu);
        CHECK(ink.Any());
        CHECK(ink.Height() >= 10 && ink.Height() <= 14);
        CHECK(ink.Width() >= 4 && ink.Width() <= 10);
        CHECK(ink.MinX >= 0 && ink.MinY >= 0);
    }

    CHECK_SECTION("本体411 / 系统字体设备链路");
    {
        const IGuiFontFace* logical = FontService::DefaultFace();
        const IGuiFontFace* device = FontService::DefaultFaceAtDpi(192.0f);
        if (logical != nullptr && device != nullptr)
        {
            UiSurface surface(200, 80, 2.0f);
            auto* text = new TextBlock();
            text->Text = String("Hello");
            text->FontScale = 1;
            text->Foreground = Drawing::Color::White;
            surface.SetFontFace(logical, device);
            surface.SetRoot(text);
            const Int32 logicalWidth =
                GuiFontMetrics::MeasureWidth(StringView("Hello"), 1);
            surface.Render();
            const InkBounds ink = ScanColor(surface, 0xFFFFFFFFu);
            CHECK(ink.Any());
            CHECK(ink.Height() >= logical->LineHeight());
            CHECK(ink.Height() <= logical->LineHeight() * 3);
            CHECK(ink.Width() >= logicalWidth);
            CHECK(ink.Width() <= logicalWidth * 3 + 4);
            CHECK(device->LineHeight() >= logical->LineHeight() * 2 - 2);

            const IGuiFontFace* scaled = logical->AtDpi(192.0f);
            CHECK(scaled != nullptr);
            CHECK(scaled->LineHeight() >= logical->LineHeight() * 2 - 2);
        }
    }

    CHECK_SECTION("本体411 / 自定义字体设备变体");
    {
        const IGuiFontFace* mono = FontService::DefaultMonoFace();
        if (mono != nullptr)
        {
            InkBounds nativeInk;
            {
                UiSurface surface(200, 80);
                auto* editor = new TextEditor();
                editor->Text = String("Xyg");
                editor->Font = mono;
                editor->Foreground = Drawing::Color::White;
                surface.SetRoot(editor);
                surface.Render();
                nativeInk = ScanInk(surface);
            }
            CHECK(nativeInk.Any());

            UiSurface surface(200, 80, 2.0f);
            auto* editor = new TextEditor();
            editor->Text = String("Xyg");
            editor->Font = mono;
            editor->Foreground = Drawing::Color::White;
            surface.SetRoot(editor);
            surface.Render();
            const InkBounds ink = ScanInk(surface);
            CHECK(ink.Any());
            // 1x 字体直接画进 2x 帧只有一半高；AtDpi 变体应达到约两倍墨迹高度。
            CHECK(ink.Height() >= nativeInk.Height() * 2 - 2);
            CHECK(ink.Height() <= nativeInk.Height() * 2 + 2);
            CHECK(ink.Width() >= nativeInk.Width() * 2 - 2);
            CHECK(ink.Width() <= nativeInk.Width() * 2 + 4);
        }
    }

    CHECK_SECTION("本体411 / 逻辑布局与输入不变");
    {
        UiSurface surface(100, 50, 2.0f);
        auto* root = new Border();
        root->Background = Drawing::Color::FromArgb(0xFF404040u);
        surface.SetRoot(root);
        surface.Render();
        CHECK(root->GetFinalRect().Width == 100);
        CHECK(root->GetFinalRect().Height == 50);
        CHECK(root->HitTest(UiPoint(90, 45)) == root);
        CHECK(root->HitTest(UiPoint(120, 60)) == nullptr);
        CHECK(!surface.HandleMousePressed(120, 60, UiMouseButton::Left));
    }
}
