// ============================================================================
//  第 473 批：XAML ↔ C++ 数据绑定互操作
//  oracle：ObservableObject 通知、PropertyBag 覆盖语义、{Binding} 初值与
//  变更刷新、Path= 写法、颜色属性绑定、无 DataContext 的错误处理。
// ============================================================================
#include "../ASL/Gui/GuiDataBinding.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound473()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体473 / 可观察对象与属性包");
    {
        PropertyBag bag;
        CHECK(bag.Count() == 0);
        Int32 calls = 0;
        String lastName;
        const auto token = bag.AddPropertyChangedHandler(
            [&calls, &lastName](const ObservableObject&, StringView name)
            {
                ++calls;
                lastName = String(name);
            });

        CHECK(bag.Set(String("Title"), String("A"), String("Title")));
        CHECK(calls == 1);
        CHECK(lastName == String("Title"));

        // Insert 不覆盖，InsertOrAssign 才覆盖（曾导致绑定值永远不更新）
        CHECK(bag.Set(String("Title"), String("B"), String("Title")));
        String value;
        CHECK(bag.TryGetProperty(StringView("Title"), value));
        CHECK(value == String("B"));

        bag.NotifyPropertyChanged(StringView());  // 空名 = 全部属性
        CHECK(calls == 3);
        CHECK(lastName.IsEmpty());

        CHECK(bag.RemovePropertyChangedHandler(token));
        bag.Set(String("Title"), String("C"), String("Title"));
        CHECK(calls == 3);
    }

    CHECK_SECTION("本体473 / Text 绑定与刷新");
    {
        PropertyBag bag;
        CHECK(bag.Set(String("Title"), String("初始"), String("Title")));
        XamlContext context;
        context.DataContext = &bag;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::Apply(String(
            "<TextBlock Text=\"{Binding Title}\"/>"), surface, context));
        CHECK(!context.HasErrors());
        CHECK(context.Bindings.size() == 1);
        auto* text = dynamic_cast<TextBlock*>(surface.GetRoot());
        CHECK(text != nullptr && text->Text == String("初始"));
        if (text == nullptr) { return; }

        bag.Set(String("Title"), String("更新"), String("Title"));
        CHECK(text->Text == String("更新"));

        // 无关属性变更不应触发重新读取（这里用一个不存在的绑定目标验证安全性）
        bag.Set(String("Other"), String("x"), String("Other"));
        CHECK(text->Text == String("更新"));
    }

    CHECK_SECTION("本体473 / Path 写法、元素文本与颜色绑定");
    {
        PropertyBag bag;
        bag.Set(String("Title"), String("标题"), String("Title"));
        bag.Set(String("Fill"), String("#FF0078D4"), String("Fill"));
        XamlContext context;
        context.DataContext = &bag;
        UiSurface surface(240, 160);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <TextBlock>{Binding Path=Title}</TextBlock>"
            "  <Border Background=\"{Binding Fill}\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        CHECK(context.Bindings.size() == 2);
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root == nullptr) { return; }
        auto* text = dynamic_cast<TextBlock*>(root->GetChildAt(0));
        auto* border = dynamic_cast<Border*>(root->GetChildAt(1));
        CHECK(text != nullptr && text->Text == String("标题"));
        CHECK(border != nullptr &&
              border->Background == Drawing::Color::FromArgb(0xFF0078D4u));

        bag.Set(String("Title"), String("新标题"), String("Title"));
        bag.Set(String("Fill"), String("#FFFF0000"), String("Fill"));
        if (text != nullptr) { CHECK(text->Text == String("新标题")); }
        if (border != nullptr)
        {
            CHECK(border->Background == Drawing::Color::FromArgb(0xFFFF0000u));
        }
    }

    CHECK_SECTION("本体473 / 缺失依赖的处理");
    {
        XamlContext noSource;
        UiSurface surface(120, 60);
        CHECK(!XamlLoader::Apply(String(
            "<TextBlock Text=\"{Binding Title}\"/>"), surface, noSource));
        CHECK(noSource.HasErrors());          // 缺 DataContext 要显式报错

        PropertyBag bag;
        XamlContext missingPath;
        missingPath.DataContext = &bag;
        UiSurface surface2(120, 60);
        CHECK(XamlLoader::Apply(String(
            "<TextBlock Text=\"{Binding Nope}\"/>"), surface2, missingPath));
        CHECK(!missingPath.HasErrors());      // 缺属性保持控件当前值，不中断构建
        auto* text = dynamic_cast<TextBlock*>(surface2.GetRoot());
        CHECK(text != nullptr && text->Text.IsEmpty());
    }
}
