// ============================================================================
//  第 593 批：Accordion 多段折叠面板
//  oracle：段布局/高度、单展开互斥、多展开、子元素可见性、点击/键盘、
//          渲染（标题/展开底色/内容）与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound593()
{
    using namespace ASL;
    using namespace ASL::Gui;

    const auto make = [](bool single)
    {
        auto* accordion = new Accordion();
        accordion->IsSingleExpand = single;
        for (Int32 index = 0; index < 3; ++index)
        {
            String header("Section ");
            header.PushBack(static_cast<char>('0' + index));
            auto* content = new Border();
            content->DesiredHeight = 40;
            content->Background = Drawing::Color::FromArgb(0xFF00FF00u);
            accordion->AddSection(StringView(header), content, index == 0);
        }
        accordion->Measure(UiSize(200, 400));
        accordion->Arrange(UiRect(0, 0, 200, 400));
        return accordion;
    };

    CHECK_SECTION("折叠面板593 / 段布局与可见性");
    {
        Accordion* accordion = make(true);
        CHECK(accordion->Sections.Count() == 3);
        CHECK(accordion->ChildCount() == 3);
        CHECK(accordion->Sections[0].Header == String("Section 0"));
        CHECK(accordion->IsExpanded(0));
        CHECK(!accordion->IsExpanded(1));
        CHECK(accordion->ExpandedIndex() == 0);
        CHECK(accordion->HeaderRect(0).X == 0);
        CHECK(accordion->HeaderRect(0).Y == 0);
        CHECK(accordion->HeaderRect(0).Width == 200);
        CHECK(accordion->HeaderRect(0).Height == 36);
        CHECK(accordion->ContentRect(0).Y == 36);
        CHECK(accordion->ContentRect(0).Height == 40);
        CHECK(accordion->ContentRect(1).Height == 0);
        CHECK(accordion->HeaderRect(1).Y == 80);
        CHECK(accordion->GetDesiredSize().Height == 156);
        CHECK(accordion->GetChildAt(0)->Visibility == UiVisibility::Visible);
        CHECK(accordion->GetChildAt(1)->Visibility == UiVisibility::Collapsed);
        CHECK(accordion->GetChildAt(2)->Visibility == UiVisibility::Collapsed);
        delete accordion;
    }

    CHECK_SECTION("折叠面板593 / 单展开与多展开");
    {
        const auto relayout = [](Accordion* value)
        {
            value->Measure(UiSize(200, 400));
            value->Arrange(UiRect(0, 0, 200, 400));
        };
        Accordion* accordion = make(true);
        Int32 expandedEvents = 0;
        Int32 collapsedEvents = 0;
        Int32 lastIndex = -1;
        accordion->ExpandedChanged.Add([&](Accordion&, Int32 index, bool value)
        {
            if (value) { ++expandedEvents; }
            else { ++collapsedEvents; }
            lastIndex = index;
        });
        CHECK(accordion->SetExpanded(1, true));
        CHECK(expandedEvents == 1);
        CHECK(collapsedEvents == 1);
        CHECK(lastIndex == 1);
        relayout(accordion);
        CHECK(!accordion->IsExpanded(0));
        CHECK(accordion->IsExpanded(1));
        CHECK(accordion->GetChildAt(0)->Visibility == UiVisibility::Collapsed);
        CHECK(accordion->GetChildAt(1)->Visibility == UiVisibility::Visible);
        CHECK(accordion->HeaderRect(1).Y == 40);
        CHECK(accordion->ContentRect(1).Y == 76);
        CHECK(accordion->ContentRect(1).Height == 40);
        CHECK(!accordion->SetExpanded(1, true));
        CHECK(accordion->Toggle(1));
        CHECK(accordion->ExpandedIndex() == -1);

        Accordion* multi = make(false);
        CHECK(multi->SetExpanded(1, true));
        CHECK(multi->SetExpanded(2, true));
        relayout(multi);
        CHECK(multi->IsExpanded(0) && multi->IsExpanded(1));
        CHECK(multi->IsExpanded(2));
        CHECK(multi->HeaderRect(2).Y == 160);
        CHECK(multi->ContentRect(2).Y == 196);
        CHECK(multi->Toggle(0));
        CHECK(multi->ExpandedIndex() == 1);
        delete multi;
        delete accordion;
    }

    CHECK_SECTION("折叠面板593 / 点击与键盘");
    {
        Accordion* accordion = make(true);
        MouseButtonEventArgs press;
        press.Button = UiMouseButton::Left;
        press.Position = UiPoint(50, 90);
        CHECK(accordion->OnMousePressed(press));
        CHECK(accordion->IsExpanded(1));
        CHECK(!accordion->IsExpanded(0));
        CHECK(accordion->FocusedIndex == 1);
        press.Position = UiPoint(50, 5);
        CHECK(accordion->OnMousePressed(press));
        CHECK(accordion->IsExpanded(0));
        CHECK(!accordion->IsExpanded(1));
        press.Position = UiPoint(500, 500);
        CHECK(!accordion->OnMousePressed(press));

        KeyEventArgs key;
        key.Key = UiKey::Down;
        CHECK(accordion->OnKeyPressed(key));
        CHECK(accordion->FocusedIndex == 1);
        key.Key = UiKey::End;
        CHECK(accordion->OnKeyPressed(key));
        CHECK(accordion->FocusedIndex == 2);
        key.Key = UiKey::Space;
        CHECK(accordion->OnKeyPressed(key));
        CHECK(accordion->IsExpanded(2));
        key.Key = UiKey::Enter;
        CHECK(accordion->OnKeyPressed(key));
        CHECK(!accordion->IsExpanded(2));
        key.Key = UiKey::Home;
        CHECK(accordion->OnKeyPressed(key));
        CHECK(accordion->FocusedIndex == 0);
        key.Key = UiKey::Up;
        (void)accordion->OnKeyPressed(key);
        CHECK(accordion->FocusedIndex == 0);
        delete accordion;
    }

    CHECK_SECTION("折叠面板593 / 渲染与 XAML");
    {
        UiSurface surface(200, 200);
        auto* accordion = new Accordion();
        for (Int32 index = 0; index < 2; ++index)
        {
            auto* content = new Border();
            content->DesiredHeight = 40;
            content->Background = Drawing::Color::FromArgb(0xFF00FF00u);
            accordion->AddSection(index == 0 ? StringView("General") : StringView("Advanced"),
                                  content, index == 0);
        }
        accordion->HeaderBackground = Drawing::Color::FromArgb(0xFFFF00FFu);
        accordion->ExpandedHeaderBackground = Drawing::Color::FromArgb(0xFFFFFF00u);
        accordion->ContentBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        accordion->BorderBrush = Drawing::Color::FromArgb(0xFF000000u);
        surface.SetRoot(accordion);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFFFF00u);
        CHECK(surface.Frame().Row(85)[5] == 0xFFFF00FFu);
        CHECK(surface.Frame().Row(50)[100] == 0xFF00FF00u);

        XamlContext context;
        UiSurface xamlSurface(240, 240);
        CHECK(XamlLoader::Apply(String(
            "<Accordion Items=\"常规,高级\" ExpandedIndex=\"1\" HeaderHeight=\"30\" "
            "IsSingleExpand=\"False\"><Border Height=\"20\"/><Border Height=\"40\"/></Accordion>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* xamlAccordion = dynamic_cast<Accordion*>(xamlSurface.GetRoot());
        CHECK(xamlAccordion != nullptr);
        if (xamlAccordion != nullptr)
        {
            CHECK(xamlAccordion->Sections.Count() == 2);
            CHECK(xamlAccordion->Sections[0].Header == String("常规"));
            CHECK(xamlAccordion->Sections[1].Header == String("高级"));
            CHECK(!xamlAccordion->IsExpanded(0));
            CHECK(xamlAccordion->IsExpanded(1));
            CHECK(xamlAccordion->HeaderHeight == 30);
            CHECK(!xamlAccordion->IsSingleExpand);
            CHECK(xamlAccordion->ChildCount() == 2);
            xamlSurface.Render();
            CHECK(xamlAccordion->GetChildAt(0)->Visibility == UiVisibility::Collapsed);
            CHECK(xamlAccordion->GetChildAt(1)->Visibility == UiVisibility::Visible);
        }
    }
}
