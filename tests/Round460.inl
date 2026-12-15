// ============================================================================
//  第 460 批：动态资源与主题联动
//  oracle：资源变化订阅、颜色/字符串绑定即时生效与自动刷新、
//  解绑后不再更新、主题标准资源键随暗亮切换更新。
// ============================================================================
#include "../ASL/Gui/GuiTemplates.h"

static void TestRound460()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体460 / 资源变化订阅");
    {
        ResourceDictionary dictionary;
        Int32 changes = 0;
        String lastKey;
        const auto token = dictionary.AddChangedHandler(
            [&changes, &lastKey](ResourceDictionary&, const String& key)
            {
                ++changes;
                lastKey = key;
            });

        dictionary.AddString(String("A"), String("one"));
        dictionary.AddColor(String("B"), Drawing::Color::White);
        CHECK(changes == 2);
        CHECK(lastKey == String("B"));

        dictionary.Clear();
        CHECK(changes == 3);
        CHECK(lastKey.IsEmpty());

        CHECK(dictionary.RemoveChangedHandler(token));
        dictionary.AddString(String("C"), String("three"));
        CHECK(changes == 3);
    }

    CHECK_SECTION("本体460 / 颜色绑定与解绑");
    {
        const String property("Test.Dyn.Accent");
        CHECK(GuiStylePropertyRegistry::Register(
            property, [](UiElement& element, const GuiStyleValue& value)
            {
                if (value.IsColor()) { element.Background = value.ColorValue; }
            }));

        ResourceDictionary dictionary;
        Border card;
        dictionary.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFF112233u));
        const Int32 id = dictionary.BindColor(card, String("Accent"), property);
        CHECK(id > 0);
        CHECK(dictionary.BindingCount() == 1);
        CHECK(card.Background == Drawing::Color::FromArgb(0xFF112233u));

        dictionary.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFF445566u));
        CHECK(card.Background == Drawing::Color::FromArgb(0xFF445566u));

        CHECK(dictionary.Unbind(id));
        CHECK(dictionary.BindingCount() == 0);
        dictionary.AddColor(String("Accent"), Drawing::Color::FromArgb(0xFF778899u));
        CHECK(card.Background == Drawing::Color::FromArgb(0xFF445566u));
        CHECK(!dictionary.Unbind(id));

        CHECK(GuiStylePropertyRegistry::Unregister(property));
    }

    CHECK_SECTION("本体460 / 字符串绑定与回退");
    {
        const String property("Test.Dyn.Label");
        String last;
        CHECK(GuiStylePropertyRegistry::Register(
            property, [&last](UiElement&, const GuiStyleValue& value)
            {
                if (value.IsText()) { last = value.TextValue; }
            }));

        ResourceDictionary dictionary;
        Border element;
        dictionary.BindString(element, String("Title"), property, String("fallback"));
        CHECK(last == String("fallback"));      // 资源缺失时用回退值

        dictionary.AddString(String("Title"), String("hello"));
        CHECK(last == String("hello"));

        // 手动刷新与按键刷新
        last = String();
        CHECK(dictionary.Refresh(String("Title")) == 1);
        CHECK(last == String("hello"));
        CHECK(dictionary.Refresh(String("Other")) == 0);

        dictionary.UnbindAll();
        CHECK(dictionary.BindingCount() == 0);
        dictionary.AddString(String("Title"), String("ignored"));
        CHECK(last == String("hello"));

        CHECK(GuiStylePropertyRegistry::Unregister(property));
    }

    CHECK_SECTION("本体460 / 多绑定与按键分发");
    {
        const String property("Test.Dyn.Multi");
        Drawing::Color first;
        Drawing::Color second;
        CHECK(GuiStylePropertyRegistry::Register(
            property, [&first, &second](UiElement& element, const GuiStyleValue& value)
            {
                if (!value.IsColor()) { return; }
                if (element.StyleKey == String("First")) { first = value.ColorValue; }
                else { second = value.ColorValue; }
            }));

        ResourceDictionary dictionary;
        Border a;
        a.StyleKey = String("First");
        Border b;
        dictionary.AddColor(String("X"), Drawing::Color::FromArgb(0xFF010101u));
        dictionary.AddColor(String("Y"), Drawing::Color::FromArgb(0xFF020202u));
        dictionary.BindColor(a, String("X"), property);
        dictionary.BindColor(b, String("X"), property);
        dictionary.BindColor(b, String("Y"), property);
        CHECK(dictionary.BindingCount() == 3);

        dictionary.AddColor(String("X"), Drawing::Color::FromArgb(0xFF030303u));
        CHECK(first == Drawing::Color::FromArgb(0xFF030303u));
        CHECK(second == Drawing::Color::FromArgb(0xFF030303u));

        dictionary.AddColor(String("Y"), Drawing::Color::FromArgb(0xFF040404u));
        CHECK(first == Drawing::Color::FromArgb(0xFF030303u));
        CHECK(second == Drawing::Color::FromArgb(0xFF040404u));
        dictionary.UnbindAll();
        CHECK(GuiStylePropertyRegistry::Unregister(property));
    }

    CHECK_SECTION("本体460 / 主题资源自动刷新");
    {
        ResourceDictionary dictionary;
        ThemeController controller;
        const auto token = dictionary.BindTheme(controller);
        CHECK(dictionary.Count() == 11);
        const Drawing::Color darkAccent =
            dictionary.LookupColor(String("Theme.Accent"), Drawing::Color());
        CHECK(!darkAccent.IsEmpty());
        CHECK(dictionary.LookupColor(String("Theme.Window"), Drawing::Color()) ==
              controller.Current().Palette.Window);

        controller.SetDark(false);
        CHECK(dictionary.LookupColor(String("Theme.Accent"), Drawing::Color()) !=
              darkAccent);
        CHECK(dictionary.LookupColor(String("Theme.TextPrimary"), Drawing::Color()) ==
              controller.Current().Palette.TextPrimary);

        controller.RemoveThemeChangedHandler(token);
        const Drawing::Color stable =
            dictionary.LookupColor(String("Theme.Accent"), Drawing::Color());
        controller.SetDark(true);
        CHECK(dictionary.LookupColor(String("Theme.Accent"), Drawing::Color()) == stable);
    }
}
