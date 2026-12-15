// ============================================================================
//  第 471 批：Fluent 化默认控件外观
//  oracle：ComboBox / ListBox / TabControl 由主题覆盖，DataGrid 由自身
//  ApplyThemeSurface 覆盖；亮暗两套底色不同、文字对比度足够。
// ============================================================================
#include "../ASL/Gui/GuiThemes.h"

static void TestRound471()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体471 / Fluent 亮色覆盖表单控件");
    {
        const GuiTheme theme = GuiTheme::FluentLight();
        const GuiPalette& palette = theme.Palette;

        // 控件由根元素接管所有权（栈对象会被析构两次）
        auto* combo = new ComboBox();
        auto* list = new ListBox();
        auto* tabs = new TabControl();
        auto* grid = new DataGrid();

        Border root;
        root.AddChild(combo);
        root.AddChild(list);
        root.AddChild(tabs);
        root.AddChild(grid);

        theme.Apply(root);

        CHECK(combo->Background == palette.SurfaceAlt);
        CHECK(combo->Foreground == palette.TextPrimary);
        CHECK(combo->DropDownBackground == palette.Surface);
        CHECK(combo->SelectedBackground == palette.Accent);
        CHECK(combo->CornerRadius == 6);
        CHECK(combo->BorderBrush == palette.Border);

        CHECK(list->Background == palette.Surface);
        CHECK(list->SelectionColor == palette.Accent);
        CHECK(list->HoverColor == palette.SurfaceHover);
        CHECK(list->CornerRadius == 6);

        CHECK(tabs->TabBackground == palette.SurfaceAlt);
        CHECK(tabs->SelectedTabBackground == palette.Surface);
        CHECK(tabs->TabAccent == palette.Accent);

        CHECK(grid->HeaderBackground == palette.SurfaceAlt);
        CHECK(grid->RowBackground == palette.Surface);
        // 主题末尾的 ApplyThemeSurface 统一把斑马纹设成 hover 色
        CHECK(grid->AlternateRowBackground == palette.SurfaceHover);
        CHECK(grid->SelectedBackground == palette.Accent);
        // ApplyThemeForeground 会把表头文字也同步成主文字色
        CHECK(grid->HeaderForeground == palette.TextPrimary);

        // 表单控件的文字与背景必须达到可读对比度
        CHECK(GuiColorContrast::Ratio(combo->Foreground, combo->Background) > 3.0f);
        CHECK(GuiColorContrast::Ratio(grid->Foreground, grid->RowBackground) > 3.0f);
    }

    CHECK_SECTION("本体471 / 暗色与亮色确实不同");
    {
        const GuiTheme light = GuiTheme::FluentLight();
        const GuiTheme dark = GuiTheme::FluentDark();
        auto* comboLight = new ComboBox();
        auto* comboDark = new ComboBox();
        Border rootLight;
        Border rootDark;
        rootLight.AddChild(comboLight);
        rootDark.AddChild(comboDark);
        light.Apply(rootLight);
        dark.Apply(rootDark);

        CHECK(comboLight->Background != comboDark->Background);
        CHECK(comboLight->Foreground != comboDark->Foreground);
        CHECK(comboLight->DropDownBackground != comboDark->DropDownBackground);
        CHECK(GuiColorContrast::Ratio(comboDark->Foreground, comboDark->Background) > 3.0f);
    }

    CHECK_SECTION("本体471 / 与 StyleSheet 叠加");
    {
        const GuiTheme theme = GuiTheme::FluentLight();
        StyleSheet sheet;
        StyleRule rule;
        rule.Selector.Type = String("ComboBox");
        rule.Setters.Background = Drawing::Color::FromArgb(0xFFFFF4E5u);
        rule.Setters.CornerRadius = 10;
        sheet.Add(rule);

        auto* combo = new ComboBox();
        Border root;
        root.AddChild(combo);
        theme.Apply(root);                 // 先主题
        sheet.Apply(root);                 // 再样式覆盖
        CHECK(combo->Background == Drawing::Color::FromArgb(0xFFFFF4E5u));
        CHECK(combo->CornerRadius == 10);
        // 样式没写的字段保持主题值
        CHECK(combo->SelectedBackground == theme.Palette.Accent);
    }
}
