// ============================================================================
//  第 381 轮：WPF 风格 MVVM 属性与命令绑定
// ============================================================================
#include "../ASL/Gui/Gui.h"

void TestRound381()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("GUI381 / TextBlock 与 Button 属性绑定");
    {
        ObservableValue<String> title(String("Start"));
        TextBlock label;
        Button button;
        BindingGroup bindings;
        bindings.Bind(title, label);
        bindings.Bind(title, button);
        CHECK(label.Text == String("Start"));
        CHECK(button.Text == String("Start"));

        title.Set(String("Ready"));
        CHECK(label.Text == String("Ready"));
        CHECK(button.Text == String("Ready"));
        CHECK(bindings.Count() == 2);
    }

    CHECK_SECTION("GUI381 / TextBox 默认双向与退订");
    {
        ObservableValue<String> name(String("Ada"));
        TextBox editor;
        BindingGroup bindings;
        bindings.BindText(name, editor);
        CHECK(editor.Text == String("Ada"));

        editor.SetText(String("Grace"));
        CHECK(name.Get() == String("Grace"));
        name.Set(String("Lin"));
        CHECK(editor.Text == String("Lin"));

        bindings.Stop();
        editor.SetText(String("local"));
        CHECK(name.Get() == String("Lin"));
        bindings.Clear();
        CHECK(bindings.Count() == 0);
    }

    CHECK_SECTION("GUI381 / BindingMode 单向与源端写入");
    {
        ObservableValue<String> source(String("source"));
        TextBox oneWay;
        BindingGroup oneWayBindings;
        oneWayBindings.BindText(source, oneWay, BindingMode::OneWay);
        oneWay.SetText(String("local"));
        CHECK(source.Get() == String("source"));
        source.Set(String("remote"));
        CHECK(oneWay.Text == String("remote"));

        ObservableValue<String> targetValue(String("old"));
        TextBox oneWayToSource;
        oneWayToSource.Text = String("target");
        BindingGroup sourceBindings;
        sourceBindings.BindText(targetValue, oneWayToSource, BindingMode::OneWayToSource);
        CHECK(targetValue.Get() == String("target"));
        targetValue.Set(String("model"));
        CHECK(oneWayToSource.Text == String("target"));
        oneWayToSource.SetText(String("updated"));
        CHECK(targetValue.Get() == String("updated"));
    }
    CHECK_SECTION("GUI381 / CheckBox 双向属性绑定");
    {
        ObservableValue<bool> accepted(false);
        CheckBox checkBox;
        BindingGroup bindings;
        bindings.BindIsChecked(accepted, checkBox);
        CHECK(!checkBox.IsChecked);

        checkBox.SetIsChecked(true);
        CHECK(accepted.Get());
        accepted.Set(false);
        CHECK(!checkBox.IsChecked);
        CHECK(bindings.Count() == 1);
    }

    CHECK_SECTION("GUI381 / RelayCommand 与 IsEnabled");
    {
        bool canRun = false;
        int runs = 0;
        RelayCommand command([&]() { ++runs; }, [&]() { return canRun; });
        Button* button = new Button();
        UiSurface surface(120, 60);
        surface.SetRoot(button);
        surface.Render();

        BindingGroup bindings;
        bindings.BindCommand(*button, command);
        CHECK(!button->IsEnabled);
        CHECK(!surface.HandleMousePressed(5, 5, UiMouseButton::Left));
        CHECK(runs == 0);

        canRun = true;
        command.RaiseCanExecuteChanged();
        CHECK(button->IsEnabled);
        CHECK(surface.HandleMousePressed(5, 5, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(5, 5, UiMouseButton::Left));
        CHECK(runs == 1);

        canRun = false;
        command.RaiseCanExecuteChanged();
        CHECK(!button->IsEnabled);
        bindings.Clear();
        CHECK(button->IsEnabled);
        CHECK(surface.HandleMousePressed(5, 5, UiMouseButton::Left));
        CHECK(surface.HandleMouseReleased(5, 5, UiMouseButton::Left));
        CHECK(runs == 1);
    }

    CHECK_SECTION("GUI381 / Name 查找与布局属性 setter");
    {
        StackPanel root;
        TextBlock& named = root.Add<TextBlock>();
        named.Name = String("title");
        CHECK(root.FindName(StringView("title")) == &named);
        CHECK(named.FindName(StringView("title")) == &named);

        TextBlock block;
        block.Measure(UiSize(100, 50));
        CHECK(!block.IsLayoutDirty());
        block.SetWidth(80);
        CHECK(block.IsLayoutDirty());
        block.Measure(UiSize(100, 50));
        block.SetMargin(UiThickness(2));
        CHECK(block.IsLayoutDirty());
    }

    CHECK_SECTION("GUI381 / 禁用元素不命中");
    {
        UiSurface surface(80, 40);
        Button* button = new Button();
        surface.SetRoot(button);
        surface.Render();
        button->IsEnabled = false;
        CHECK(!surface.HandleMousePressed(4, 4, UiMouseButton::Left));
    }
}
