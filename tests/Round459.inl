// ============================================================================
//  第 459 批：可扩展自定义样式属性
//  oracle：类型化值、内置属性注册与写入、用户自定义属性经样式表应用、
//  覆盖与注销、未知属性无副作用。
// ============================================================================
#include "../ASL/Gui/GuiThemes.h"

static void TestRound459()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体459 / 类型化样式值");
    {
        GuiStyleValue value;
        Border element;
        CHECK(value.IsEmpty());
        CHECK(!GuiStylePropertyRegistry::Apply(String("Opacity"), element, value));

        CHECK(GuiStyleValue::FromColor(Drawing::Color::White).IsColor());
        CHECK(GuiStyleValue::FromInt(3).IsInt());
        CHECK(GuiStyleValue::FromFloat(0.5f).IsFloat());
        CHECK(GuiStyleValue::FromBool(true).IsBool());
        CHECK(GuiStyleValue::FromText(String("abc")).IsText());
        CHECK(GuiStyleValue::FromThickness(UiThickness(1, 2, 3, 4)).IsThickness());
        CHECK(GuiStyleValue::FromInt(3).IntValue == 3);
        CHECK(GuiStyleValue::FromFloat(0.5f).FloatValue == 0.5f);
        CHECK(GuiStyleValue::FromText(String("abc")).TextValue == String("abc"));
    }

    CHECK_SECTION("本体459 / 内置属性");
    {
        CHECK(GuiStylePropertyRegistry::Count() >= 10);
        CHECK(GuiStylePropertyRegistry::IsRegistered(String("Opacity")));
        CHECK(GuiStylePropertyRegistry::IsRegistered(String("CornerRadius")));
        CHECK(!GuiStylePropertyRegistry::IsRegistered(String("NoSuchProperty")));

        Border element;
        StyleSetters setters;
        setters.SetProperty(String("Opacity"), GuiStyleValue::FromFloat(0.25f));
        setters.SetProperty(String("CornerRadius"), GuiStyleValue::FromInt(7));
        setters.SetProperty(String("ZIndex"), GuiStyleValue::FromInt(5));
        setters.SetProperty(String("FocusVisualInset"), GuiStyleValue::FromInt(4));
        setters.SetProperty(String("ShadowOffsetY"), GuiStyleValue::FromInt(9));
        setters.SetProperty(String("MinWidth"), GuiStyleValue::FromInt(80));
        setters.SetProperty(String("ShowFocusVisual"), GuiStyleValue::FromBool(false));
        setters.ApplyTo(element);

        CHECK(element.Opacity == 0.25f);
        CHECK(element.CornerRadius == 7);
        CHECK(element.ZIndex == 5);
        CHECK(element.FocusVisualInset == 4);
        CHECK(element.ShadowOffsetY == 9);
        CHECK(element.MinWidth == 80);
        CHECK(!element.ShowFocusVisual);

        // 类型不匹配时忽略，不崩溃
        GuiStylePropertyRegistry::Apply(String("CornerRadius"), element,
                                        GuiStyleValue::FromText(String("oops")));
        CHECK(element.CornerRadius == 7);
    }

    CHECK_SECTION("本体459 / 自定义属性经样式表应用");
    {
        const String name("MyCard.Highlight");
        Drawing::Color highlight = Drawing::Color::FromArgb(0xFF002244u);
        Int32 calls = 0;
        CHECK(GuiStylePropertyRegistry::Register(
            name, [&calls, &highlight](UiElement& element, const GuiStyleValue& value)
            {
                ++calls;
                if (value.IsColor()) { highlight = value.ColorValue; }
                element.Background = highlight;
            }));

        StyleSheet sheet;
        StyleRule rule;
        rule.Selector.Key = String("Card");
        rule.Setters.Background = Drawing::Color::FromArgb(0xFF101010u);
        CHECK(rule.Setters.SetProperty(name, GuiStyleValue::FromColor(
                                               Drawing::Color::FromArgb(0xFF3A6EA5u))));
        sheet.Add(rule);

        Border card;
        card.StyleKey = String("Card");
        sheet.Apply(card);

        CHECK(calls == 1);
        CHECK(card.Background == Drawing::Color::FromArgb(0xFF3A6EA5u));
        CHECK(highlight == card.Background);

        // 不匹配的元素不受影响
        Border other;
        calls = 0;
        sheet.Apply(other);
        CHECK(calls == 0);
        CHECK(GuiStylePropertyRegistry::Unregister(name));
        CHECK(!GuiStylePropertyRegistry::IsRegistered(name));
    }

    CHECK_SECTION("本体459 / 覆盖与注销");
    {
        const String name("Test.Level");
        Int32 last = 0;
        CHECK(GuiStylePropertyRegistry::Register(
            name, [&last](UiElement&, const GuiStyleValue& value)
            {
                if (value.IsInt()) { last = value.IntValue; }
            }));

        StyleSetters setters;
        CHECK(setters.SetProperty(name, GuiStyleValue::FromInt(1)));
        CHECK(!setters.SetProperty(name, GuiStyleValue::FromInt(9)));  // 覆盖，不新增
        GuiStyleValue value;
        CHECK(setters.GetProperty(name, value));
        CHECK(value.IsInt() && value.IntValue == 9);
        CHECK(setters.CustomProperties.size() == 1);

        Border element;
        setters.ApplyTo(element);
        CHECK(last == 9);
        CHECK(!setters.HasProperty(String("Unknown")));
        CHECK(!setters.GetProperty(String("Unknown"), value));

        // 空值 / 未注册属性都被安全忽略
        CHECK(!setters.SetProperty(String("Empty"), GuiStyleValue()));
        setters.SetProperty(String("NotRegistered"), GuiStyleValue::FromInt(42));
        last = 0;
        setters.ApplyTo(element);
        CHECK(last == 9);
        CHECK(GuiStylePropertyRegistry::Unregister(name));
    }

    CHECK_SECTION("本体459 / 自定义属性覆盖固定字段");
    {
        const String name("Test.OverrideBackground");
        CHECK(GuiStylePropertyRegistry::Register(
            name, [](UiElement& element, const GuiStyleValue& value)
            {
                if (value.IsColor()) { element.Background = value.ColorValue; }
            }));
        StyleSetters setters;
        setters.Background = Drawing::Color::FromArgb(0xFF111111u);
        setters.SetProperty(name, GuiStyleValue::FromColor(
                                      Drawing::Color::FromArgb(0xFF222222u)));
        Border element;
        setters.ApplyTo(element);
        CHECK(element.Background == Drawing::Color::FromArgb(0xFF222222u));
        CHECK(GuiStylePropertyRegistry::Unregister(name));
    }
}
