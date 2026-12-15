// ============================================================================
//  第 443 批：ThemeController 主题切换
//  oracle：默认暗色；暗/亮切换与强调色派生；订阅通知与令牌移除；
//  ApplyTo 把当前调色板写入元素树（窗口背景/按钮表面）。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiThemes.h"

static void TestRound443()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体443 / 明暗切换与通知");
    {
        ThemeController manager;
        CHECK(manager.IsDarkTheme());
        CHECK(manager.Current().Palette.Window == GuiTheme::Dark().Palette.Window);

        Int32 changes = 0;
        auto firstToken = manager.AddThemeChangedHandler(
            [&changes](ThemeController&) { ++changes; });
        manager.ToggleDarkLight();
        CHECK(!manager.IsDarkTheme());
        CHECK(manager.Current().Palette.Window == GuiTheme::Light().Palette.Window);
        CHECK(changes == 1);

        manager.SetDark(false);          // 相同状态不通知
        CHECK(changes == 1);

        (void)manager.AddThemeChangedHandler(
            [&changes](ThemeController&) { ++changes; });
        CHECK(manager.RemoveThemeChangedHandler(firstToken));
        manager.SetDark(true);
        CHECK(changes == 2);             // 只剩第二个订阅者
        CHECK(manager.IsDarkTheme());
    }

    CHECK_SECTION("本体443 / 强调色派生");
    {
        ThemeController manager;
        Int32 changes = 0;
        (void)manager.AddThemeChangedHandler([&changes](ThemeController&) { ++changes; });

        const Drawing::Color accent = Drawing::Color::FromArgb(0xFFE11D48u);
        manager.SetAccentColor(accent);
        CHECK(manager.Current().Palette.Accent == accent);
        CHECK(manager.Current().Palette.AccentHover != accent);
        CHECK(manager.Current().Palette.AccentPressed != accent);
        CHECK(changes == 1);
    }

    CHECK_SECTION("本体443 / 应用主题到元素树");
    {
        Button button;
        ThemeController manager;
        manager.SetTheme(GuiTheme::Dark(), true);
        manager.ApplyTo(button);
        CHECK(button.Background == manager.Current().Palette.Window);
        CHECK(button.NormalBackground == manager.Current().Palette.SurfaceAlt);
        CHECK(button.Foreground == manager.Current().Palette.TextPrimary);
        CHECK(button.CornerRadius == 6);

        manager.SetDark(false);
        manager.ApplyTo(button);
        CHECK(button.Background == manager.Current().Palette.Window);
        CHECK(button.Background == GuiTheme::Light().Palette.Window);
        CHECK(button.NormalBackground == GuiTheme::Light().Palette.SurfaceAlt);
    }
}
