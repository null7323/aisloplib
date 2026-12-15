// ============================================================================
//  第 414 批：样式继承（BasedOn）、隐式样式与类选择器
//  oracle：Type/Class/Key 选择器按特异度叠加；BasedOn 先应用基础规则，
//  派生规则覆盖同名字段；成环的 BasedOn 链有深度保护、不会无限递归。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiThemes.h"

static void TestRound414()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体414 / 隐式类型样式");
    {
        StyleSheet sheet;
        StyleRule rule;
        rule.Selector.Type = String("Border");
        rule.Setters.Background = Drawing::Color::FromArgb(0xFFFF0000u);
        rule.Setters.BorderThickness = 2;
        sheet.Add(rule);

        auto* border = new Border();
        sheet.Apply(*border);
        CHECK(border->Background.ToArgb() == 0xFFFF0000u);
        CHECK(border->BorderThickness == 2);

        auto* text = new TextBlock();
        sheet.Apply(*text);
        CHECK(text->Background.ToArgb() != 0xFFFF0000u);
        delete text;
        delete border;
    }

    CHECK_SECTION("本体414 / 类选择器与类集合");
    {
        StyleSheet sheet;
        StyleRule rule;
        rule.Selector.Class = String("accent");
        rule.Setters.BorderBrush = Drawing::Color::FromArgb(0xFF00FF00u);
        rule.Setters.CornerRadius = 9;
        sheet.Add(rule);

        Border labeled;
        labeled.AddClass(String("accent"));
        labeled.AddClass(String("accent"));   // 重复添加忽略
        CHECK(labeled.Classes.Count() == 1);
        CHECK(labeled.HasClass(StringView("accent")));
        sheet.Apply(labeled);
        CHECK(labeled.BorderBrush.ToArgb() == 0xFF00FF00u);
        CHECK(labeled.CornerRadius == 9);

        Border plain;
        plain.AddClass(String("muted"));
        sheet.Apply(plain);
        CHECK(plain.BorderBrush.ToArgb() != 0xFF00FF00u);
        CHECK(plain.CornerRadius == 0);
        plain.RemoveClass(StringView("muted"));
        CHECK(!plain.HasClass(StringView("muted")));
    }

    CHECK_SECTION("本体414 / BasedOn 继承与覆盖");
    {
        StyleSheet sheet;
        StyleRule base;
        base.Name = String("cardBase");
        base.Selector.Key = String("cardBase");
        base.Setters.Background = Drawing::Color::FromArgb(0xFF112233u);
        base.Setters.BorderThickness = 3;
        base.Setters.CornerRadius = 5;
        sheet.Add(base);

        StyleRule derived;
        derived.Name = String("accentCard");
        derived.BasedOn = String("cardBase");
        derived.Selector.Key = String("accentCard");
        derived.Setters.Background = Drawing::Color::FromArgb(0xFF445566u);
        sheet.Add(derived);

        Border card;
        card.StyleKey = String("accentCard");
        sheet.Apply(card);
        CHECK(card.Background.ToArgb() == 0xFF445566u);   // 派生覆盖
        CHECK(card.BorderThickness == 3);                 // 基础继承
        CHECK(card.CornerRadius == 5);
    }

    CHECK_SECTION("本体414 / BasedOn 成环保护");
    {
        StyleSheet sheet;
        StyleRule first;
        first.Name = String("a");
        first.BasedOn = String("b");
        first.Selector.Key = String("cycle");
        first.Setters.Padding = UiThickness(7);
        first.Setters.HasPadding = true;
        sheet.Add(first);

        StyleRule second;
        second.Name = String("b");
        second.BasedOn = String("a");
        second.Selector.Key = String("never");
        second.Setters.CornerRadius = 4;
        sheet.Add(second);

        Border element;
        element.StyleKey = String("cycle");
        sheet.Apply(element);
        CHECK(element.Padding.Left == 7);
    }
}
