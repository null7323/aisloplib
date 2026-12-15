// ============================================================================
//  第 535 批：矢量图标扩充
//  oracle：新增箭头/关闭/星/信息/警告/播放/暂停/刷新/下载/上传/主页/菜单/
//  减号共 14 种图标都能产生前景色像素；实心星比空心星覆盖更多像素；
//  原有图标与固定 16×16 测量不变。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiWidgets.h"

static void TestRound535()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto countColorIn = [](UiSurface& surface, const UiRect& rect, UInt32 color)
    {
        SizeType count = 0;
        const SizeType frameWidth = surface.Frame().Width();
        const SizeType frameHeight = surface.Frame().Height();
        for (Int32 y = rect.Y; y < rect.Y + rect.Height && y < static_cast<Int32>(frameHeight); ++y)
        {
            for (Int32 x = rect.X; x < rect.X + rect.Width && x < static_cast<Int32>(frameWidth); ++x)
            {
                if (x < 0 || y < 0) { continue; }
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] == color) { ++count; }
            }
        }
        return count;
    };

    CHECK_SECTION("本体535 / 新图标像素");
    {
        const GuiIconKind kinds[] = {
            GuiIconKind::ChevronDown, GuiIconKind::ChevronUp,
            GuiIconKind::ChevronLeft, GuiIconKind::Close, GuiIconKind::Star,
            GuiIconKind::Info, GuiIconKind::Warning, GuiIconKind::Play,
            GuiIconKind::Pause, GuiIconKind::Refresh, GuiIconKind::Download,
            GuiIconKind::Upload, GuiIconKind::Home, GuiIconKind::Menu,
            GuiIconKind::Minus};
        for (GuiIconKind kind : kinds)
        {
            UiSurface surface(40, 40);
            auto* icon = new Icon();
            icon->Kind = kind;
            icon->Foreground = Drawing::Color::FromArgb(0xFF00FF00u);
            icon->Thickness = 2;
            surface.SetRoot(icon);
            surface.Render();
            const SizeType pixels =
                countColorIn(surface, UiRect(0, 0, 40, 40), 0xFF00FF00u);
            CHECK(pixels > 0);
        }
    }

    CHECK_SECTION("本体535 / 实心星");
    {
        UiSurface outlineSurface(40, 40);
        auto* outline = new Icon();
        outline->Kind = GuiIconKind::Star;
        outline->Foreground = Drawing::Color::FromArgb(0xFFFF0000u);
        outlineSurface.SetRoot(outline);
        outlineSurface.Render();
        const SizeType outlinePixels =
            countColorIn(outlineSurface, UiRect(0, 0, 40, 40), 0xFFFF0000u);

        UiSurface filledSurface(40, 40);
        auto* filled = new Icon();
        filled->Kind = GuiIconKind::Star;
        filled->Filled = true;
        filled->Foreground = Drawing::Color::FromArgb(0xFFFF0000u);
        filledSurface.SetRoot(filled);
        filledSurface.Render();
        const SizeType filledPixels =
            countColorIn(filledSurface, UiRect(0, 0, 40, 40), 0xFFFF0000u);

        CHECK(outlinePixels > 0);
        CHECK(filledPixels > outlinePixels);
    }

    CHECK_SECTION("本体535 / 尺寸与旧图标");
    {
        Icon icon;
        icon.Kind = GuiIconKind::Check;
        icon.Foreground = Drawing::Color::FromArgb(0xFF00FF00u);
        const UiSize size = icon.MeasureOverride(UiSize(100, 100));
        CHECK(size.Width == 16 + icon.Padding.Horizontal());
        CHECK(size.Height == 16 + icon.Padding.Vertical());

        UiSurface surface(16, 16);
        auto* small = new Icon();
        small->Kind = GuiIconKind::Menu;
        small->Foreground = Drawing::Color::FromArgb(0xFF00FF00u);
        surface.SetRoot(small);
        surface.Render();
        CHECK(countColorIn(surface, UiRect(0, 0, 16, 16), 0xFF00FF00u) > 0);
    }
}
