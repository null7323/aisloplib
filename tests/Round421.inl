// ============================================================================
//  第 421 批：VisualStateGroup 视觉状态
//  oracle：同一时刻只有一个状态生效；切换时旧状态 active=false、新状态 true；
//  未知状态与重复切换不改变现状；Reset 退出当前状态；setter 按添加顺序执行。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiTemplates.h"

static void TestRound421()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体421 / 状态切换与退出顺序");
    {
        Border border;
        border.Background = Drawing::Color::FromArgb(0xFF000000u);
        VisualStateGroup group;
        group.Name = String("CommonStates");
        group.AddState(String("Normal"));
        group.AddState(String("Normal"));   // 重复添加忽略
        group.AddSetter(StringView("Normal"),
                        [](UiElement& element, bool active)
                        {
                            element.Background = active
                                ? Drawing::Color::FromArgb(0xFF0000FFu)
                                : Drawing::Color::FromArgb(0xFF000000u);
                        });
        group.AddSetter(StringView("Hover"),
                        [](UiElement& element, bool active)
                        {
                            element.Background = active
                                ? Drawing::Color::FromArgb(0xFFFF0000u)
                                : Drawing::Color::FromArgb(0xFF0000FFu);
                        });
        group.AddSetter(StringView("Pressed"),
                        [](UiElement& element, bool active)
                        {
                            element.Background = active
                                ? Drawing::Color::FromArgb(0xFF00FF00u)
                                : Drawing::Color::FromArgb(0xFFFF0000u);
                        });

        CHECK(group.StateCount() == 3);
        CHECK(group.CurrentState().IsEmpty());

        CHECK(group.SetState(border, StringView("Normal")));
        CHECK(border.Background.ToArgb() == 0xFF0000FFu);
        CHECK(group.CurrentState() == String("Normal"));

        CHECK(group.SetState(border, StringView("Hover")));
        CHECK(border.Background.ToArgb() == 0xFFFF0000u);

        CHECK(group.SetState(border, StringView("Pressed")));
        CHECK(border.Background.ToArgb() == 0xFF00FF00u);

        CHECK(!group.SetState(border, StringView("Unknown")));
        CHECK(group.CurrentState() == String("Pressed"));
        CHECK(border.Background.ToArgb() == 0xFF00FF00u);

        CHECK(!group.SetState(border, StringView("Pressed")));
        CHECK(border.Background.ToArgb() == 0xFF00FF00u);

        group.Reset(border);
        CHECK(border.Background.ToArgb() == 0xFFFF0000u);   // Pressed 退出 → 红
        CHECK(group.CurrentState().IsEmpty());
    }

    CHECK_SECTION("本体421 / setter 顺序与自动建状态");
    {
        Border border;
        border.BorderThickness = 1;
        VisualStateGroup group;
        group.AddSetter(StringView("Emphasis"),
                        [](UiElement& element, bool)
                        {
                            element.BorderThickness = 2;
                        });
        group.AddSetter(StringView("Emphasis"),
                        [](UiElement& element, bool active)
                        {
                            if (active) { element.BorderThickness = 6; }
                        });
        CHECK(group.StateCount() == 1);
        CHECK(group.SetState(border, StringView("Emphasis")));
        CHECK(border.BorderThickness == 6);   // 后添加者覆盖先添加者
    }
}
