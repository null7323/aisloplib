// ============================================================================
//  第 554 批：注册表覆盖缺陷修复、宿主函数容器互操作、RelativePanel 中心对齐
//  oracle：同名注册必须覆盖；BindFunction 支持 vector 参数/返回与字符串返回；
//  中心对齐落在兄弟元素中心。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/Scripting/HostBindings.h"

namespace
{
    std::vector<ASL::Float64> SumNumbers(const std::vector<ASL::Float64>& values)
    {
        ASL::Float64 total = 0.0;
        for (ASL::Float64 value : values) { total += value; }
        return {total};
    }

    ASL::String JoinTexts(const std::vector<ASL::String>& texts)
    {
        ASL::String joined;
        for (const auto& text : texts) { joined += text; }
        return joined;
    }

    std::vector<ASL::String> TwoTexts()
    {
        return {ASL::String("a"), ASL::String("b")};
    }
}

static void TestRound554()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体554 / 元素工厂同名覆盖");
    {
        CHECK(XamlElementFactory::Register(String("Round554Widget"), []
        {
            return static_cast<UiElement*>(new Label());
        }));
        CHECK(XamlElementFactory::Register(String("Round554Widget"), []
        {
            return static_cast<UiElement*>(new TextBlock());
        }));
        XamlContext context;
        UiSurface surface(120, 60);
        CHECK(XamlLoader::Apply(String("<Round554Widget/>"), surface, context));
        CHECK(!context.HasErrors());
        auto* element = surface.GetRoot();
        CHECK(element != nullptr && String(element->GetTypeName()) == String("TextBlock"));
    }

    CHECK_SECTION("本体554 / 属性 setter 同名覆盖");
    {
        CHECK(XamlPropertyBinder::Register(String("Round554Prop"),
            [](UiElement& e, const String&, XamlContext&)
        {
            e.Tag = String("first");
            return true;
        }));
        CHECK(XamlPropertyBinder::Register(String("Round554Prop"),
            [](UiElement& e, const String&, XamlContext&)
        {
            e.Tag = String("second");
            return true;
        }));
        XamlContext context;
        UiSurface surface(120, 60);
        CHECK(XamlLoader::Apply(String(
            "<Border Round554Prop=\"x\"/>"), surface, context));
        CHECK(!context.HasErrors());
        CHECK(surface.GetRoot() != nullptr &&
              surface.GetRoot()->Tag == String("second"));
    }

    CHECK_SECTION("本体554 / 样式属性 setter 同名覆盖");
    {
        CHECK(GuiStylePropertyRegistry::Register(String("Round554Style"),
            [](UiElement& e, const GuiStyleValue& value)
        {
            e.Tag = String("first:") + String(value.TextValue.View());
        }));
        CHECK(GuiStylePropertyRegistry::Register(String("Round554Style"),
            [](UiElement& e, const GuiStyleValue& value)
        {
            e.Tag = String("second:") + String(value.TextValue.View());
        }));
        Border element;
        CHECK(GuiStylePropertyRegistry::Apply(
            String("Round554Style"), element, GuiStyleValue::FromText(String("v"))));
        CHECK(element.Tag == String("second:v"));
    }

    CHECK_SECTION("本体554 / 宿主函数容器互操作");
    {
        using namespace ASL::Scripting;
        ScriptRuntime runtime;
        const auto sum = HostBindings::BindFunction(&SumNumbers);
        std::vector<ScriptValue> items;
        items.push_back(ScriptValue::Number(1.0));
        items.push_back(ScriptValue::Number(2.0));
        items.push_back(ScriptValue::Number(3.0));
        ScriptValue arrayArgument = runtime.CreateArray(items.data(), items.size());
        const ScriptValue result = sum(runtime, &arrayArgument, 1);
        CHECK(result.IsArray());
        const std::vector<ScriptValue>* resultItems =
            StdlibDetail::ArrayItems(runtime, result);
        CHECK(resultItems != nullptr && resultItems->size() == 1);
        if (resultItems != nullptr && resultItems->size() == 1)
        {
            CHECK((*resultItems)[0].AsNumber() == 6.0);
        }

        const auto join = HostBindings::BindFunction(&JoinTexts);
        std::vector<ScriptValue> texts;
        texts.push_back(ScriptValue::Text(String("x")));
        texts.push_back(ScriptValue::Text(String("y")));
        ScriptValue textArray = runtime.CreateArray(texts.data(), texts.size());
        const ScriptValue joined = join(runtime, &textArray, 1);
        CHECK(joined.IsString() && joined.AsString() == String("xy"));

        const auto two = HostBindings::BindFunction(&TwoTexts);
        const ScriptValue pair = two(runtime, nullptr, 0);
        CHECK(pair.IsArray());
        const auto* pairItems = StdlibDetail::ArrayItems(runtime, pair);
        CHECK(pairItems != nullptr && pairItems->size() == 2);
        if (pairItems != nullptr && pairItems->size() == 2)
        {
            CHECK((*pairItems)[0].AsString() == String("a"));
            CHECK((*pairItems)[1].AsString() == String("b"));
        }
    }

    CHECK_SECTION("本体554 / RelativePanel 中心对齐");
    {
        auto* relative = new RelativePanel();
        auto* a = new Border();
        a->Name = String("A");
        a->DesiredWidth = 40;
        a->DesiredHeight = 20;
        auto* b = new Border();
        b->DesiredWidth = 10;
        b->DesiredHeight = 10;
        relative->AddChild(a);
        relative->AddChild(b);
        relative->SetAlignWith(b, 4, String("A"));   // 水平中心
        relative->SetAlignWith(b, 5, String("A"));   // 垂直中心
        relative->Measure(UiSize(120, 80));
        relative->Arrange(UiRect(0, 0, 120, 80));
        CHECK(b->GetFinalRect().X == 15);            // (40 - 10) / 2
        CHECK(b->GetFinalRect().Y == 5);             // (20 - 10) / 2
    }

    CHECK_SECTION("本体554 / 中心对齐 XAML 属性");
    {
        XamlContext context;
        UiSurface surface(160, 80);
        CHECK(XamlLoader::Apply(String(
            "<RelativePanel>"
            "  <Border Name=\"A\" Width=\"40\" Height=\"20\"/>"
            "  <Border Width=\"10\" Height=\"10\""
            "          RelativePanel.AlignHorizontalCenterWith=\"A\""
            "          RelativePanel.AlignVerticalCenterWith=\"A\"/>"
            "</RelativePanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* relative = dynamic_cast<RelativePanel*>(surface.GetRoot());
        CHECK(relative != nullptr && relative->ChildCount() == 2);
        if (relative == nullptr) { return; }
        relative->Measure(UiSize(160, 80));
        relative->Arrange(UiRect(0, 0, 160, 80));
        CHECK(relative->GetChildAt(1)->GetFinalRect().X == 15);
        CHECK(relative->GetChildAt(1)->GetFinalRect().Y == 5);
    }
}
