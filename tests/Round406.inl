// ============================================================================
//  第 406 批：控件模板、触发器与资源字典
//  检查点：资源查找/合并/回退、模板实例化与重复应用、模板树的测量排列渲染、
//  触发器只在状态变化时调用 setter、悬停链维护 IsMouseOver。
// ============================================================================
#include "../ASL/Gui/GuiTemplates.h"

static void TestRound406()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体406 / 资源字典");
    {
        ResourceDictionary theme;
        theme.AddString(String("Title"), String("Hello"));
        theme.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFF00AAFFu));
        CHECK(theme.Count() == 2);

        String text;
        CHECK(theme.TryGetString(String("Title"), text));
        CHECK(text == String("Hello"));
        CHECK(!theme.TryGetString(String("Missing"), text));

        Drawing::Color color;
        CHECK(theme.TryGetColor(String("Accent"), color));
        CHECK(color.ToArgb() == 0xFF00AAFFu);

        CHECK(theme.LookupString(String("Missing"), String("fallback")) == String("fallback"));
        CHECK(theme.LookupColor(String("Missing"), Drawing::Color::FromArgb(0xFF000000u)).ToArgb() ==
              0xFF000000u);

        // 合并：默认不覆盖
        ResourceDictionary page;
        page.AddString(String("Title"), String("Page"));
        page.Merge(theme);
        CHECK(page.LookupString(String("Title"), String()) == String("Page"));
        CHECK(page.TryGetColor(String("Accent"), color));

        page.Merge(theme, true);
        CHECK(page.LookupString(String("Title"), String()) == String("Hello"));
        CHECK(page.Count() == 2);

        theme.Clear();
        CHECK(theme.Count() == 0);
    }

    CHECK_SECTION("本体406 / 模板实例化");
    {
        ControlTemplate empty;
        CHECK(!empty.IsValid());
        CHECK(empty.Instantiate(*new TemplatedControl()) == nullptr);

        ControlTemplate templateValue([](UiElement& owner) -> UiElement* {
            auto* border = new Border();
            border->Background = Drawing::Color::FromArgb(0xFF334455u);
            border->DesiredWidth = 80;
            border->DesiredHeight = 40;
            (void)owner;
            return border;
        });
        CHECK(templateValue.IsValid());

        UiSurface surface(120, 80);
        auto* control = new TemplatedControl();
        CHECK(control->TemplateRoot() == nullptr);
        control->SetTemplate(&templateValue);
        CHECK(control->Template() == &templateValue);
        CHECK(control->TemplateRoot() != nullptr);
        CHECK(control->ChildCount() == 1);

        surface.SetRoot(control);
        surface.Render();
        CHECK(surface.Frame().Row(10)[10] == 0xFF334455u);
        // 根元素会被排到整个表面，模板根铺满它
        CHECK(control->TemplateRoot()->GetFinalRect().Width == 120);

        // 再次应用：替换而不是叠加
        control->SetTemplate(&templateValue);
        CHECK(control->ChildCount() == 1);

        control->SetTemplate(nullptr);
        CHECK(control->TemplateRoot() == nullptr);
        CHECK(control->ChildCount() == 0);
    }

    CHECK_SECTION("本体406 / 触发器状态切换");
    {
        int activeCalls = 0;
        int trueCount = 0;
        bool condition = false;
        Trigger trigger;
        trigger = Trigger([&](const UiElement&) { return condition; },
                          [&](UiElement&, bool active) {
                              ++activeCalls;
                              if (active) { ++trueCount; }
                          });

        Border element;
        trigger.Update(element);            // false → false：首次也会调用一次
        CHECK(activeCalls == 1);
        CHECK(trueCount == 0);
        trigger.Update(element);            // 状态未变：不再调用
        CHECK(activeCalls == 1);

        condition = true;
        trigger.Update(element);
        CHECK(activeCalls == 2);
        CHECK(trueCount == 1);
        CHECK(trigger.IsActive());

        condition = false;
        trigger.Update(element);
        CHECK(activeCalls == 3);
        CHECK(!trigger.IsActive());

        trigger.ForceUpdate(element);
        CHECK(activeCalls == 4);

        TriggerCollection collection;
        collection.Add([&](const UiElement&) { return condition; },
                       [&](UiElement&, bool) { ++activeCalls; });
        collection.Add([&](const UiElement&) { return true; },
                       [&](UiElement&, bool) { ++activeCalls; });
        CHECK(collection.Count() == 2);
        const int before = activeCalls;
        collection.ForceUpdateAll(element);
        CHECK(activeCalls == before + 2);
        collection.Clear();
        CHECK(collection.Count() == 0);
    }

    CHECK_SECTION("本体406 / 悬停触发器");
    {
        UiSurface surface(120, 80);
        auto* host = new StackPanel();
        auto* target = new TriggeredElement();
        target->Background = Drawing::Color::FromArgb(0xFF102030u);
        target->DesiredWidth = 100;
        target->DesiredHeight = 60;
        target->HorizontalAlignment = UiHorizontalAlignment::Left;
        target->VerticalAlignment = UiVerticalAlignment::Top;
        target->Triggers.Add([](const UiElement& element) { return element.IsMouseOver; },
                             [](UiElement& element, bool active) {
                                 element.Background = active
                                                          ? Drawing::Color::FromArgb(0xFFAA0000u)
                                                          : Drawing::Color::FromArgb(0xFF102030u);
                             });
        host->AddChild(target);
        surface.SetRoot(host);
        surface.Render();
        CHECK(surface.Frame().Row(10)[10] == 0xFF102030u);
        CHECK(!target->IsMouseOver);

        surface.HandleMouseMove(20, 20);
        CHECK(target->IsMouseOver);
        surface.Render();
        CHECK(surface.Frame().Row(10)[10] == 0xFFAA0000u);

        // 祖先链也会被标记
        CHECK(host->IsMouseOver);

        surface.HandleMouseMove(500, 500);   // 移出所有元素
        CHECK(!target->IsMouseOver);
        CHECK(!host->IsMouseOver);
        surface.Render();
        CHECK(surface.Frame().Row(10)[10] == 0xFF102030u);
    }
}
