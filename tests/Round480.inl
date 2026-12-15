// ============================================================================
//  第 480 批：脏矩形合并与事件绑定回归
//  oracle：相交/相邻脏区合并、超限收敛为包围盒、脏区外像素不变；
//  Click 委托增删、Command.CanExecute、XAML Click 注册表、TextChanged。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound480()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体480 / 脏矩形合并规则");
    {
        UiSurface surface(200, 100);
        surface.SetPartialRendering(true);
        surface.MaxDirtyRegions = 4;

        surface.Invalidate(UiRect(0, 0, 10, 10));
        surface.Invalidate(UiRect(5, 5, 10, 10));       // 相交 → 合并
        CHECK(surface.DirtyRegionCount() == 1);

        surface.Invalidate(UiRect(18, 0, 10, 10));      // 间距 3 ≤ 4 → 合并
        CHECK(surface.DirtyRegionCount() == 1);

        surface.Invalidate(UiRect(150, 80, 10, 10));    // 远处 → 单独
        CHECK(surface.DirtyRegionCount() == 2);

        surface.Invalidate(UiRect(60, 10, 10, 10));
        surface.Invalidate(UiRect(100, 40, 10, 10));
        surface.Invalidate(UiRect(20, 70, 10, 10));
        surface.Invalidate(UiRect(20, 50, 10, 10));     // 超过 4 个 → 收敛
        CHECK(surface.DirtyRegionCount() == 1);
    }

    CHECK_SECTION("本体480 / 多脏区重绘不越界");
    {
        UiSurface surface(120, 80);
        auto* root = new StackPanel();
        root->Orientation = UiOrientation::Horizontal;
        root->Spacing = 10;
        auto* a = new Border();
        a->DesiredWidth = 20;
        a->DesiredHeight = 20;
        a->Background = Drawing::Color::FromArgb(0xFF0000FFu);
        auto* b = new Border();
        b->DesiredWidth = 20;
        b->DesiredHeight = 20;
        b->Background = Drawing::Color::FromArgb(0xFF00FF00u);
        auto* c = new Border();
        c->DesiredWidth = 20;
        c->DesiredHeight = 20;
        c->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        root->AddChild(a);
        root->AddChild(b);
        root->AddChild(c);
        surface.SetRoot(root);
        surface.SetPartialRendering(true);
        surface.Render();

        surface.Frame().Row(60)[5] = 0xFF112233u;       // 脏区外哨兵
        b->Background = Drawing::Color::FromArgb(0xFFFFFFFFu);
        c->Background = Drawing::Color::FromArgb(0xFF000000u);
        surface.Invalidate(UiRect(30, 0, 20, 20));
        surface.Invalidate(UiRect(60, 0, 20, 20));
        CHECK(surface.DirtyRegionCount() == 2);
        surface.Render();
        CHECK(surface.Frame().Row(5)[35] == 0xFFFFFFFFu);
        CHECK(surface.Frame().Row(5)[65] == 0xFF000000u);
        CHECK(surface.Frame().Row(60)[5] == 0xFF112233u);
    }

    CHECK_SECTION("本体480 / 按钮事件委托");
    {
        Button button;
        button.Text = String("Go");
        Int32 typed = 0;
        const auto token = button.AddClickHandler([&typed](Button&) { ++typed; });
        CHECK(button.PerformClick());
        CHECK(typed == 1);
        CHECK(button.RemoveClickHandler(token));
        CHECK(button.PerformClick());
        CHECK(typed == 1);

        button.AddClickHandler([&typed](Button&) { typed += 10; });
        CHECK(button.PerformClick());
        CHECK(typed == 11);

        button.SetIsEnabled(false);
        CHECK(!button.PerformClick());
        CHECK(typed == 11);
    }

    CHECK_SECTION("本体480 / Command 与 CanExecute");
    {
        Int32 executed = 0;
        bool allowed = false;
        Button button;
        button.Command = GuiCommand(String("Run"),
                                    [&executed] { ++executed; },
                                    [&allowed] { return allowed; });
        CHECK(button.PerformClick());      // Click 触发，但命令不可执行
        CHECK(executed == 0);
        allowed = true;
        CHECK(button.PerformClick());
        CHECK(executed == 1);
        CHECK(button.Command.CanExecute());
    }

    CHECK_SECTION("本体480 / XAML Click 事件注册表");
    {
        Int32 saved = 0;
        const String eventName("Round480Save");
        CHECK(XamlEventRegistry::Register(
            eventName, [&saved](UiElement&) { ++saved; }));
        XamlContext context;
        UiSurface surface(200, 80);
        CHECK(XamlLoader::Apply(String(
            "<Button Text=\"保存\" Click=\"Round480Save\"/>"), surface, context));
        CHECK(!context.HasErrors());
        auto* button = dynamic_cast<Button*>(surface.GetRoot());
        CHECK(button != nullptr);
        if (button == nullptr) { return; }
        CHECK(button->PerformClick());
        CHECK(saved == 1);
        // 同名覆盖：再注册一次替换旧处理器
        CHECK(XamlEventRegistry::Register(
            eventName, [&saved](UiElement&) { saved += 10; }));
        CHECK(button->PerformClick());
        CHECK(saved == 11);
    }

    CHECK_SECTION("本体480 / TextChanged 绑定回写");
    {
        TextBox box;
        Int32 changes = 0;
        const auto token = box.AddTextChangedHandler(
            [&changes](TextBox&) { ++changes; });
        box.SetText(String("A"));
        CHECK(changes == 1);
        box.SetText(String("A"));          // 相同文本不通知
        CHECK(changes == 1);
        CHECK(box.RemoveTextChangedHandler(token));
        box.SetText(String("B"));
        CHECK(changes == 1);
    }
}
