// ============================================================================
//  第 542 批：图标按钮
//  oracle：方形测量与最小边长、BoxSize/Padding 组合、图标前景色与禁用灰、
//  点击与键盘激活、主题前景色联动、Text 不参与测量、Icon::RenderGlyph 复用。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiWidgets.h"

static void TestRound542()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto anyColorIn = [](UiSurface& surface, const UiRect& rect, UInt32 color)
    {
        const SizeType frameWidth = surface.Frame().Width();
        const SizeType frameHeight = surface.Frame().Height();
        for (Int32 y = rect.Y; y < rect.Y + rect.Height &&
                                y < static_cast<Int32>(frameHeight); ++y)
        {
            for (Int32 x = rect.X; x < rect.X + rect.Width &&
                                    x < static_cast<Int32>(frameWidth); ++x)
            {
                if (x < 0 || y < 0) { continue; }
                if (surface.Frame().Row(y)[static_cast<SizeType>(x)] == color)
                {
                    return true;
                }
            }
        }
        return false;
    };

    CHECK_SECTION("本体542 / 测量");
    {
        IconButton button;
        CHECK(String(button.GetTypeName()) == String("IconButton"));
        const UiSize size = button.MeasureOverride(UiSize(200, 200));
        CHECK(size.Width == 32);
        CHECK(size.Height == 32);

        button.BoxSize = 48;
        button.Padding = UiThickness(3, 4, 5, 6);
        const UiSize padded = button.MeasureOverride(UiSize(200, 200));
        CHECK(padded.Width == 48 + 8);
        CHECK(padded.Height == 48 + 10);

        // 低于 16 的边长按 16 处理
        button.BoxSize = 4;
        button.Padding = UiThickness(0, 0, 0, 0);
        const UiSize clamped = button.MeasureOverride(UiSize(200, 200));
        CHECK(clamped.Width == 16);
        CHECK(clamped.Height == 16);

        // 文本不参与测量
        button.BoxSize = 40;
        button.Text = String("this text is ignored");
        const UiSize withText = button.MeasureOverride(UiSize(200, 200));
        CHECK(withText.Width == 40);
        CHECK(withText.Height == 40);
    }

    CHECK_SECTION("本体542 / 渲染着色");
    {
        UiSurface surface(200, 120);
        auto* panel = new StackPanel();
        auto* button = new IconButton();
        button->Kind = GuiIconKind::Check;
        button->IconForeground = Drawing::Color::FromArgb(0xFFFF0000u);
        button->IconThickness = 2;
        panel->AddChild(button);
        surface.SetRoot(panel);
        surface.Render();

        CHECK(button->GetFinalRect().Width == 32);
        CHECK(button->GetFinalRect().Height == 32);
        CHECK(anyColorIn(surface, button->GetFinalRect(), 0xFFFF0000u));
        // 按钮默认背景仍在（图标只覆盖线条像素）
        CHECK(anyColorIn(surface, button->GetFinalRect(), 0xFFE1E1E1u));

        // 禁用态图标变灰
        button->IsEnabled = false;
        surface.Render();
        CHECK(anyColorIn(surface, button->GetFinalRect(), 0xFF8A8A8Au));
        CHECK(!anyColorIn(surface, button->GetFinalRect(), 0xFFFF0000u));

        // 主题前景色同时作用于图标
        button->IsEnabled = true;
        button->ApplyThemeForeground(Drawing::Color::FromArgb(0xFF00FF00u));
        CHECK(button->Foreground.ToArgb() == 0xFF00FF00u);
        CHECK(button->IconForeground.ToArgb() == 0xFF00FF00u);
        surface.Render();
        CHECK(anyColorIn(surface, button->GetFinalRect(), 0xFF00FF00u));
    }

    CHECK_SECTION("本体542 / 点击与键盘");
    {
        UiSurface surface(200, 120);
        auto* button = new IconButton();
        button->Kind = GuiIconKind::Plus;
        surface.SetRoot(button);
        surface.Render();

        Int32 clicks = 0;
        button->AddClickHandler([&clicks](Button&) { ++clicks; });

        MouseButtonEventArgs args;
        args.Button = UiMouseButton::Left;
        args.Position = UiPoint(button->GetFinalRect().X + 10,
                                button->GetFinalRect().Y + 10);
        CHECK(button->OnMousePressed(args));
        CHECK(button->OnMouseReleased(args));
        CHECK(clicks == 1);

        // 点外释放不触发（根元素铺满表面，必须选表面外的坐标）
        MouseButtonEventArgs outside;
        outside.Button = UiMouseButton::Left;
        outside.Position = UiPoint(250, 160);
        CHECK(button->OnMousePressed(args));
        CHECK(button->OnMouseReleased(outside));
        CHECK(clicks == 1);

        // 键盘：拿焦点后空格激活
        CHECK(surface.HandleKey(UiKey::Tab, '\0'));
        CHECK(surface.GetFocusedElement() == button);
        CHECK(surface.HandleKey(UiKey::Space, '\0'));
        CHECK(clicks == 2);

        // 禁用时按键与点击都不触发
        button->IsEnabled = false;
        CHECK(!surface.HandleKey(UiKey::Enter, '\0'));
        CHECK(!button->OnMousePressed(args));
        CHECK(clicks == 2);
    }

    CHECK_SECTION("本体542 / 图标绘制复用");
    {
        // 重构后 Icon 自身渲染不变
        UiSurface surface(100, 100);
        auto* icon = new Icon();
        icon->Kind = GuiIconKind::Close;
        icon->Foreground = Drawing::Color::FromArgb(0xFF0000FFu);
        surface.SetRoot(icon);
        surface.Render();
        CHECK(anyColorIn(surface, icon->GetFinalRect(), 0xFF0000FFu));

        // RenderGlyph 可把任意图标画进外部矩形
        UiSurface canvas(64, 64);
        auto* host = new IconButton();
        host->Kind = GuiIconKind::Search;
        host->IconForeground = Drawing::Color::FromArgb(0xFFFF00FFu);
        host->BoxSize = 40;
        canvas.SetRoot(host);
        canvas.Render();
        CHECK(anyColorIn(canvas, host->GetFinalRect(), 0xFFFF00FFu));
    }
}
