// ============================================================================
//  第 559 批：绑定桥接析构隐患审计与 Ui::Navigation
//  oracle：源/目标/按钮/命令先于绑定组销毁时不得 UAF；构造器可建导航树。
// ============================================================================
#include "../ASL/Gui/GuiBinding.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound559()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体559 / ObservableValue 先于 Binding 销毁");
    {
        BindingGroup group;
        auto* source = new ObservableValue<Int32>(1);
        auto* target = new ObservableValue<Int32>(2);
        group.Add(new Binding<Int32, Int32>(*source, *target, BindingMode::TwoWay));
        delete source;
        delete target;
        CHECK(true);   // group 析构时不得对已销毁对象退订
    }

    CHECK_SECTION("本体559 / 按钮与命令先于 CommandBinding 销毁");
    {
        BindingGroup group;
        {
            Button button;
            RelayCommand command([] {});
            group.BindCommand(button, command);
        }
        CHECK(true);
    }

    CHECK_SECTION("本体559 / 绑定组先于目标销毁");
    {
        ObservableValue<String> source(String("A"));
        TextBlock target;
        {
            BindingGroup group;
            group.BindText(source, target);
        }
        source.Set(String("B"));   // 绑定已退订，不得回调已销毁 group
        CHECK(target.Text == String("A"));
    }

    CHECK_SECTION("本体559 / Ui::Navigation 构造器");
    {
        auto* navigation = Ui::Navigation(
            {{String("首页"), Ui::Text(String("主页内容"))},
             {String("设置"), Ui::Text(String("设置内容"))}}, 96);
        CHECK(navigation->PaneLength == 96);
        CHECK(navigation->ItemCount() == 2);
        CHECK(navigation->CurrentPage() != nullptr);
        CHECK(navigation->ItemAt(0).Header == String("首页"));
        navigation->SetSelectedIndex(1);
        CHECK(navigation->ItemAt(1).Page == navigation->CurrentPage());
    }
}
