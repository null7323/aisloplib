// ============================================================================
//  第 397 批：弹出菜单
//  oracle：像素检查背景/悬停/快捷键/勾选/禁用色/分隔线；
//  点击启用项触发回调并关闭，禁用项与分隔线不触发。
// ============================================================================
#include "../ASL/Gui/Gui.h"

#include <cstddef>
#include <string>

static void TestRound397()
{
    using ASL::SizeType;
    using namespace ASL::Gui;

    CHECK_SECTION("本体397 / 弹出菜单");
    {
        UiSurface surface(240, 180);
        auto* menu = new PopupMenu();
        menu->MinWidth = 180;
        menu->ItemHeight = 28;
        menu->SeparatorHeight = 9;
        menu->BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        menu->BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        menu->HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u);
        menu->Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        menu->DisabledColor = Drawing::Color::FromArgb(0xFF707070u);
        menu->ShortcutColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        menu->CheckColor = Drawing::Color::FromArgb(0xFF00FF00u);
        menu->SeparatorColor = Drawing::Color::FromArgb(0xFF101010u);
        menu->ShadowColor = Drawing::Color::Transparent;
        menu->CornerRadius = 8;

        PopupMenuItem open;
        open.Text = String("Open");
        open.Shortcut = String("Ctrl+O");
        menu->Items.push_back(open);
        PopupMenuItem separator;
        separator.Separator = true;
        menu->Items.push_back(separator);
        PopupMenuItem checkedItem;
        checkedItem.Text = String("Show grid");
        checkedItem.Shortcut = String("Ctrl+G");
        checkedItem.Checked = true;
        menu->Items.push_back(checkedItem);
        PopupMenuItem disabled;
        disabled.Text = String("Delete");
        disabled.Enabled = false;
        menu->Items.push_back(disabled);

        Int32 clicked = -1;
        (void)menu->AddClickHandler(
            [&clicked](PopupMenu&, Int32 index) { clicked = index; });
        menu->Open();
        surface.SetRoot(menu);
        surface.Render();

        CHECK(std::string(menu->GetTypeName()) == "PopupMenu");
        CHECK(menu->IsOpen);
        CHECK(menu->MeasureOverride(UiSize(240, 180)).Width == 180);
        CHECK(menu->MeasureOverride(UiSize(240, 180)).Height == 105);
        CHECK(surface.Frame().Row(5)[5] == 0xFF252526u);
        CHECK(surface.Frame().Row(38)[60] == 0xFF101010u);
        CHECK(surface.Frame().Row(15)[100] == 0xFF252526u);

        SizeType shortcutPixels = 0;
        for (SizeType y = 10; y < 28; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 130; x < 178; ++x)
            {
                if (row[x] == 0xFFB0B0B0u) { ++shortcutPixels; }
            }
        }
        CHECK(shortcutPixels > 0);

        SizeType checkPixels = 0;
        for (SizeType y = 48; y < 64; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 5; x < 22; ++x)
            {
                if (row[x] == 0xFF00FF00u) { ++checkPixels; }
            }
        }
        CHECK(checkPixels > 0);

        SizeType disabledPixels = 0;
        for (SizeType y = 75; y < 90; ++y)
        {
            const UInt32* row = surface.Frame().Row(y);
            for (SizeType x = 20; x < 90; ++x)
            {
                if (row[x] == 0xFF707070u) { ++disabledPixels; }
            }
        }
        CHECK(disabledPixels > 0);

        CHECK(surface.HandleMouseMove(100, 55));
        surface.Render();
        CHECK(surface.Frame().Row(55)[100] == 0xFF3E3E42u);

        CHECK(surface.HandleMousePressed(60, 80, UiMouseButton::Left) == false);
        CHECK(surface.HandleMouseReleased(60, 80, UiMouseButton::Left) == false);
        CHECK(menu->IsOpen);
        CHECK(clicked == -1);

        CHECK(surface.HandleMousePressed(60, 38, UiMouseButton::Left) == false);
        CHECK(surface.HandleMouseReleased(60, 38, UiMouseButton::Left) == false);
        CHECK(menu->IsOpen);
        CHECK(clicked == -1);

        CHECK(surface.HandleMousePressed(60, 15, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(60, 15, UiMouseButton::Left));
        CHECK(clicked == 0);
        CHECK(!menu->IsOpen);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFF202020u);

        menu->Open();
        surface.Render();
        CHECK(surface.HandleMousePressed(220, 150, UiMouseButton::Left) == false);
        CHECK(surface.HandleMouseReleased(220, 150, UiMouseButton::Left) == false);
        CHECK(menu->IsOpen);
        CHECK(clicked == 0);
        menu->Close();
        CHECK(!menu->IsOpen);
        CHECK(menu->MeasureOverride(UiSize(240, 180)).Width == 0);
        CHECK(menu->MeasureOverride(UiSize(240, 180)).Height == 0);
    }

    CHECK_SECTION("本体397 / 主题钩子");
    {
        const Drawing::Color accent = Drawing::Color::FromArgb(0xFF7C3AEDu);
        PopupMenu menu;
        menu.ApplyThemeAccent(accent);
        CHECK(menu.CheckColor == accent);
        menu.ApplyThemeSurface(accent, Drawing::Color::Black,
                               Drawing::Color::White);
        CHECK(menu.BackgroundColor == accent);
        CHECK(menu.BorderColor == Drawing::Color::Black);
        CHECK(menu.HoverBackground == Drawing::Color::White);
        menu.ApplyThemeForeground(Drawing::Color::White);
        CHECK(menu.Foreground == Drawing::Color::White);
    }
}
