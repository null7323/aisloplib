// ============================================================================
//  第 412 批：抗锯齿几何（覆盖率光栅化）
//  oracle：椭圆/圆角矩形/直线的边缘出现介于背景与填充色之间的混合像素，
//  内部保持纯色；High DPI 下几何仍按设备像素范围落笔。
// ============================================================================
#include "../ASL/Gui/Gui.h"

namespace
{
    constexpr ASL::UInt32 kBackground = 0xFF202020u;

    /// <summary>统计既不是背景也不是纯色的混合像素（抗锯齿边缘）。</summary>
    ASL::Int32 CountBlended(ASL::Gui::UiSurface& surface, ASL::UInt32 background,
                            ASL::UInt32 foreground)
    {
        ASL::Int32 count = 0;
        for (ASL::SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const ASL::UInt32* row = surface.Frame().Row(y);
            for (ASL::SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] != background && row[x] != foreground) { ++count; }
            }
        }
        return count;
    }

    /// <summary>扫描某种纯色的像素包围盒；没有像素时返回空矩形。</summary>
    ASL::Gui::UiRect ScanSolidBounds(ASL::Gui::UiSurface& surface, ASL::UInt32 color)
    {
        ASL::Int32 minX = 2147483647;
        ASL::Int32 minY = 2147483647;
        ASL::Int32 maxX = -1;
        ASL::Int32 maxY = -1;
        for (ASL::SizeType y = 0; y < surface.Frame().Height(); ++y)
        {
            const ASL::UInt32* row = surface.Frame().Row(y);
            for (ASL::SizeType x = 0; x < surface.Frame().Width(); ++x)
            {
                if (row[x] != color) { continue; }
                const ASL::Int32 ix = static_cast<ASL::Int32>(x);
                const ASL::Int32 iy = static_cast<ASL::Int32>(y);
                if (ix < minX) { minX = ix; }
                if (ix > maxX) { maxX = ix; }
                if (iy < minY) { minY = iy; }
                if (iy > maxY) { maxY = iy; }
            }
        }
        if (maxX < minX || maxY < minY) { return ASL::Gui::UiRect(); }
        return ASL::Gui::UiRect(minX, minY, maxX - minX + 1, maxY - minY + 1);
    }
}  // namespace

static void TestRound412()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体412 / 椭圆覆盖率抗锯齿");
    {
        const UInt32 fill = 0xFF4F8CFFu;
        UiSurface surface(80, 60, 2.0f);
        surface.Render();
        RenderContext context(surface.Frame());
        context.SetDeviceScale(2.0f);
        context.FillEllipseAA(UiRect(10, 10, 40, 30),
                              Drawing::Color::FromArgb(fill));

        // 中心是纯色（设备坐标 60,60）。
        CHECK(surface.Frame().Row(60)[60] == fill);
        // 边缘存在半覆盖像素。
        CHECK(CountBlended(surface, kBackground, fill) > 40);
        // 设备空间包围盒应约为 (20,20)-(99,79)。
        const UiRect bounds = ScanSolidBounds(surface, fill);
        CHECK(bounds.Width > 0 && bounds.Height > 0);
        CHECK(bounds.X >= 18 && bounds.X <= 22);
        CHECK(bounds.Y >= 18 && bounds.Y <= 22);
        CHECK(bounds.X + bounds.Width >= 98 && bounds.X + bounds.Width <= 101);
        CHECK(bounds.Y + bounds.Height >= 78 && bounds.Y + bounds.Height <= 81);
    }

    CHECK_SECTION("本体412 / 圆角矩形抗锯齿");
    {
        const UInt32 fill = 0xFF22C55Eu;
        UiSurface surface(80, 60);
        surface.Render();
        RenderContext context(surface.Frame());
        context.FillRoundedRectangleAA(UiRect(5, 5, 50, 40),
                                       Drawing::Color::FromArgb(fill), 8);
        CHECK(surface.Frame().Row(25)[30] == fill);
        // 圆角区域外仍有混合像素，四角不应出现生硬的整块直角。
        CHECK(CountBlended(surface, kBackground, fill) > 20);
        CHECK(surface.Frame().Row(5)[5] != fill);
        CHECK(surface.Frame().Row(44)[54] != fill);
    }

    CHECK_SECTION("本体412 / 直线抗锯齿");
    {
        const UInt32 fill = 0xFFFFD166u;
        UiSurface surface(80, 60);
        surface.Render();
        RenderContext context(surface.Frame());
        context.DrawLineAA(6, 8, 70, 50, Drawing::Color::FromArgb(fill));
        CHECK(CountBlended(surface, kBackground, fill) > 10);
        // 两个端点附近应落笔（斜线没有整覆盖像素时也是混合像素）。
        bool startInk = false;
        bool endInk = false;
        for (ASL::Int32 y = 7; y <= 10; ++y)
        {
            for (ASL::Int32 x = 5; x <= 8; ++x)
            {
                if (surface.Frame().Row(static_cast<ASL::SizeType>(y))[x] != kBackground)
                {
                    startInk = true;
                }
            }
        }
        for (ASL::Int32 y = 48; y <= 52; ++y)
        {
            for (ASL::Int32 x = 68; x <= 71; ++x)
            {
                if (surface.Frame().Row(static_cast<ASL::SizeType>(y))[x] != kBackground)
                {
                    endInk = true;
                }
            }
        }
        CHECK(startInk);
        CHECK(endInk);
    }

    CHECK_SECTION("本体412 / High DPI 设备像素范围");
    {
        const UInt32 fill = 0xFF7C3AEDu;
        UiSurface surface(40, 30, 2.0f);
        surface.Render();
        RenderContext context(surface.Frame());
        context.SetDeviceScale(2.0f);
        context.FillEllipseAA(UiRect(5, 5, 20, 15), Drawing::Color::FromArgb(fill));
        const UiRect bounds = ScanSolidBounds(surface, fill);
        CHECK(bounds.X >= 8 && bounds.X <= 13);
        CHECK(bounds.Y >= 8 && bounds.Y <= 13);
        CHECK(bounds.X + bounds.Width >= 47 && bounds.X + bounds.Width <= 52);
        CHECK(bounds.Y + bounds.Height >= 37 && bounds.Y + bounds.Height <= 42);
    }
}
