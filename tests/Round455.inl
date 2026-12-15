// ============================================================================
//  第 455 批：ColorPicker 调色板取色器
//  oracle：默认 24 色 8 列布局与网格定位、点击/键盘选择、预览与选中描边、
//  自定义颜色同步下标、禁用不响应、主题强调色替换描边。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiInteractiveMore.h"

static void TestRound455()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体455 / 默认布局");
    {
        UiSurface surface(200, 130);
        auto* picker = new ColorPicker();
        surface.SetRoot(picker);
        surface.Render();

        CHECK(picker->Palette.size() == 24);
        CHECK(picker->SelectedIndex == 0);
        CHECK(picker->SelectedColor.ToArgb() == picker->Palette[0].ToArgb());
        CHECK(picker->MeasureOverride(UiSize(0, 0)).Width == 172);   // 8 × 22 - 4
        CHECK(picker->MeasureOverride(UiSize(0, 0)).Height == 90);   // 24 + 4 + 3 × 22 - 4

        const UiRect first = picker->GetSwatchRect(0);
        CHECK(first.X == 0 && first.Y == 28);
        CHECK(first.Width == 18 && first.Height == 18);
        const UiRect ninth = picker->GetSwatchRect(9);
        CHECK(ninth.X == 22 && ninth.Y == 50);     // 第 2 行第 2 列
        CHECK(picker->GetSwatchRect(-1).Width == 0);
        CHECK(picker->GetSwatchRect(24).Width == 0);

        // 默认选中黑色色块：内部为黑色，外框为白色
        CHECK(surface.Frame().Row(35)[8] == 0xFF000000u);
        CHECK(surface.Frame().Row(28)[0] == 0xFFFFFFFFu);
    }

    CHECK_SECTION("本体455 / 点击与键盘选择");
    {
        UiSurface surface(200, 130);
        auto* picker = new ColorPicker();
        int changes = 0;
        picker->AddColorHandler([&](ColorPicker&, Drawing::Color) { ++changes; });
        surface.SetRoot(picker);
        surface.Render();

        const UiRect ninth = picker->GetSwatchRect(9);
        CHECK(surface.HandleMousePressed(ninth.X + 8, ninth.Y + 8, UiMouseButton::Left));
        CHECK(picker->SelectedIndex == 9);
        CHECK(picker->SelectedColor.ToArgb() == picker->Palette[9].ToArgb());
        CHECK(changes == 1);
        surface.Render();
        CHECK(surface.Frame().Row(59)[31] == 0xFFFF7F00u);  // 第 10 色填充
        CHECK(surface.Frame().Row(50)[22] == 0xFFFFFFFFu);  // 新选中描边

        surface.SetFocusedElement(picker);
        CHECK(surface.HandleKey(UiKey::Right, '\0'));
        CHECK(picker->SelectedIndex == 10);
        CHECK(surface.HandleKey(UiKey::Down, '\0'));
        CHECK(picker->SelectedIndex == 18);
        CHECK(surface.HandleKey(UiKey::End, '\0'));
        CHECK(picker->SelectedIndex == 23);
        CHECK(surface.HandleKey(UiKey::Home, '\0'));
        CHECK(picker->SelectedIndex == 0);
        CHECK(changes == 5);
    }

    CHECK_SECTION("本体455 / 自定义颜色与预览");
    {
        UiSurface surface(200, 130);
        auto* picker = new ColorPicker();
        int changes = 0;
        picker->AddColorHandler([&](ColorPicker&, Drawing::Color) { ++changes; });
        surface.SetRoot(picker);
        surface.Render();

        picker->SetSelectedColor(Drawing::Color::FromArgb(0xFF123456u));
        CHECK(picker->SelectedIndex == -1);
        CHECK(changes == 1);
        surface.Render();
        CHECK(surface.Frame().Row(12)[80] == 0xFF123456u);   // 预览条中心

        picker->SetSelectedColor(Drawing::Color::FromArgb(0xFF123456u));
        CHECK(changes == 1);                                  // 重复设置不通知
        CHECK(picker->PreviewHeight == 24 && picker->GetPreviewRect().Width == 172);
    }

    CHECK_SECTION("本体455 / 自定义调色板与禁用");
    {
        UiSurface surface(120, 60);
        auto* picker = new ColorPicker();
        picker->Palette.clear();
        picker->Palette.push_back(Drawing::Color::FromArgb(0xFFFF0000u));
        picker->Palette.push_back(Drawing::Color::FromArgb(0xFF00FF00u));
        picker->Columns = 2;
        picker->SwatchSize = 10;
        picker->Gap = 2;
        picker->PreviewHeight = 0;
        surface.SetRoot(picker);
        surface.Render();

        CHECK(picker->MeasureOverride(UiSize(0, 0)).Width == 22);
        CHECK(picker->MeasureOverride(UiSize(0, 0)).Height == 12);
        CHECK(picker->GetSwatchRect(1).X == 12);
        CHECK(picker->GetSwatchRect(1).Y == 2);

        picker->IsEnabled = false;
        CHECK(!surface.HandleMousePressed(16, 6, UiMouseButton::Left));
        CHECK(picker->SelectedIndex == 0);

        picker->IsEnabled = true;
        CHECK(surface.HandleMousePressed(16, 6, UiMouseButton::Left));
        CHECK(picker->SelectedIndex == 1);
        CHECK(picker->SelectedColor.ToArgb() == 0xFF00FF00u);
    }

    CHECK_SECTION("本体455 / 主题强调色");
    {
        UiSurface surface(200, 130);
        auto* picker = new ColorPicker();
        surface.SetRoot(picker);
        surface.Render();
        CHECK(surface.Frame().Row(28)[0] == 0xFFFFFFFFu);

        picker->ApplyThemeAccent(Drawing::Color::FromArgb(0xFF22C55Eu));
        surface.Render();
        CHECK(surface.Frame().Row(28)[0] == 0xFF22C55Eu);
    }
}
