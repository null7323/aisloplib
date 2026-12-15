// ============================================================================
//  第 461 批：MultiTrigger 与 DataTrigger
//  oracle：条件工厂、多条件 AND、类型化值比较、状态变化才调用 setter、
//  渲染前自动求值。
// ============================================================================
#include "../ASL/Gui/GuiTriggersMore.h"

static void TestRound461()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体461 / 条件工厂");
    {
        Border element;
        element.StyleKey = String("Primary");
        element.Name = String("SaveButton");
        element.AddClass(String("accent"));
        element.IsMouseOver = true;
        element.IsKeyboardFocused = true;
        element.Background = Drawing::Color::FromArgb(0xFF123456u);
        element.BorderThickness = 3;

        CHECK(GuiCondition::StyleKeyEquals(String("Primary")).Matches(element));
        CHECK(!GuiCondition::StyleKeyEquals(String("Secondary")).Matches(element));
        CHECK(GuiCondition::HasClass(String("accent")).Matches(element));
        CHECK(!GuiCondition::HasClass(String("other")).Matches(element));
        CHECK(GuiCondition::NameEquals(String("SaveButton")).Matches(element));
        CHECK(GuiCondition::TypeEquals(String("Border")).Matches(element));
        CHECK(GuiCondition::MouseOver().Matches(element));
        CHECK(GuiCondition::KeyboardFocused().Matches(element));

        CHECK(GuiCondition::Boolean(
                  [](const UiElement& e) { return e.IsMouseOver; }, true).Matches(element));
        CHECK(!GuiCondition::Boolean(
                  [](const UiElement& e) { return e.IsMouseOver; }, false).Matches(element));
        CHECK(GuiCondition::Color(
                  [](const UiElement& e) { return e.Background; },
                  Drawing::Color::FromArgb(0xFF123456u)).Matches(element));
        CHECK(GuiCondition::Integer(
                  [](const UiElement& e) { return e.BorderThickness; }, 3).Matches(element));
        CHECK(!GuiCondition().IsValid());
        CHECK(GuiCondition::StyleKeyEquals(String("Primary")).Description() ==
              String("StyleKey=Primary"));
    }

    CHECK_SECTION("本体461 / 多条件 AND 与状态缓存");
    {
        Border element;
        element.StyleKey = String("Primary");
        element.IsMouseOver = true;
        MultiTrigger trigger;
        trigger.Add(GuiCondition::StyleKeyEquals(String("Primary")));
        trigger.Add(GuiCondition::MouseOver());
        CHECK(trigger.ConditionCount() == 2);

        Int32 calls = 0;
        bool last = false;
        trigger.SetSetter([&calls, &last](UiElement& e, bool active)
        {
            ++calls;
            last = active;
            e.Background = active ? Drawing::Color::FromArgb(0xFFFF0000u)
                                  : Drawing::Color::FromArgb(0xFF000000u);
        });

        trigger.Update(element);
        CHECK(trigger.IsActive());
        CHECK(calls == 1);
        trigger.Update(element);
        CHECK(calls == 1);                          // 状态未变，不重复调用
        CHECK(element.Background == Drawing::Color::FromArgb(0xFFFF0000u));

        element.IsMouseOver = false;
        trigger.Update(element);
        CHECK(!trigger.IsActive());
        CHECK(calls == 2);
        CHECK(!last);
        CHECK(element.Background == Drawing::Color::FromArgb(0xFF000000u));

        trigger.ForceUpdate(element);
        CHECK(calls == 3);
        trigger.Clear();
        CHECK(trigger.ConditionCount() == 0);
        trigger.Update(element);
        CHECK(!trigger.IsActive());
    }

    CHECK_SECTION("本体461 / 类型化值比较");
    {
        CHECK(SameStyleValue(GuiStyleValue::FromInt(3), GuiStyleValue::FromInt(3)));
        CHECK(!SameStyleValue(GuiStyleValue::FromInt(3), GuiStyleValue::FromInt(4)));
        CHECK(!SameStyleValue(GuiStyleValue::FromInt(3), GuiStyleValue::FromFloat(3.0f)));
        CHECK(SameStyleValue(GuiStyleValue::FromText(String("a")),
                             GuiStyleValue::FromText(String("a"))));
        CHECK(SameStyleValue(GuiStyleValue::FromColor(Drawing::Color::Red),
                             GuiStyleValue::FromColor(Drawing::Color::Red)));
        CHECK(SameStyleValue(GuiStyleValue::FromBool(true), GuiStyleValue::FromBool(true)));
        CHECK(SameStyleValue(GuiStyleValue::FromThickness(UiThickness(1, 2, 3, 4)),
                             GuiStyleValue::FromThickness(UiThickness(1, 2, 3, 4))));
        CHECK(!SameStyleValue(GuiStyleValue::FromThickness(UiThickness(1, 2, 3, 4)),
                              GuiStyleValue::FromThickness(UiThickness(1, 2, 3, 5))));
    }

    CHECK_SECTION("本体461 / 数据触发器");
    {
        Border element;
        element.StyleKey = String("Primary");
        DataTrigger trigger(
            [](const UiElement& e) { return GuiStyleValue::FromText(e.StyleKey); },
            GuiStyleValue::FromText(String("Primary")));
        Int32 calls = 0;
        trigger.SetSetter([&calls](UiElement& e, bool active)
        {
            ++calls;
            e.CornerRadius = active ? 8 : 0;
        });

        trigger.Update(element);
        CHECK(trigger.IsActive());
        CHECK(calls == 1);
        CHECK(element.CornerRadius == 8);

        element.StyleKey = String("Secondary");
        trigger.Update(element);
        CHECK(!trigger.IsActive());
        CHECK(element.CornerRadius == 0);

        // 换期望值后强制求值
        trigger.SetExpected(GuiStyleValue::FromText(String("Secondary")));
        trigger.ForceUpdate(element);
        CHECK(trigger.IsActive());
        CHECK(element.CornerRadius == 8);

        // 空期望值不做任何事
        DataTrigger empty;
        empty.SetSetter([&calls](UiElement&, bool) { ++calls; });
        empty.Update(element);
        CHECK(calls == 3);
    }

    CHECK_SECTION("本体461 / 集合与渲染前自动求值");
    {
        UiSurface surface(80, 60);
        auto* element = new AdvancedTriggeredElement();
        surface.SetRoot(element);
        element->StyleKey = String("Card");
        element->IsMouseOver = true;

        auto& multi = element->MultiTriggers.Add();
        multi.Add(GuiCondition::StyleKeyEquals(String("Card")));
        multi.Add(GuiCondition::MouseOver());
        multi.SetSetter([](UiElement& e, bool active)
        {
            e.Background = active ? Drawing::Color::FromArgb(0xFF224466u)
                                  : Drawing::Color::FromArgb(0xFF102030u);
        });
        element->DataTriggers.Add(
            [](const UiElement& e) { return GuiStyleValue::FromText(e.StyleKey); },
            GuiStyleValue::FromText(String("Card")));
        element->DataTriggers.UpdateAll(*element);   // 集合里的 setter 尚未设置，仅验证计数
        CHECK(element->MultiTriggers.Count() == 1);
        CHECK(element->DataTriggers.Count() == 1);

        surface.Render();                            // 渲染前自动跑两类触发器
        CHECK(multi.IsActive());
        CHECK(element->Background == Drawing::Color::FromArgb(0xFF224466u));
        CHECK(surface.Frame().Row(10)[10] == 0xFF224466u);

        element->IsMouseOver = false;
        surface.Render();
        CHECK(!multi.IsActive());
        CHECK(surface.Frame().Row(10)[10] == 0xFF102030u);

        element->MultiTriggers.Clear();
        element->DataTriggers.Clear();
        CHECK(element->MultiTriggers.Count() == 0);
        CHECK(element->DataTriggers.Count() == 0);
    }
}
