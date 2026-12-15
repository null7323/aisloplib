// ============================================================================
//  第 472 批：XAML 内容模型与日期/时间控件主题
//  oracle：元素文本作为内容、显式属性优先、ComboBox/ListBox/TabControl 的
//  项简写、DatePicker/TimePicker 的主题钩子。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/Gui/GuiDatePicker.h"

static void TestRound472()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体472 / 元素文本作为内容");
    {
        XamlContext context;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Button>OK</Button>"
            "  <TextBlock>你好 XAML</TextBlock>"
            "  <Button Text=\"显式\">被忽略</Button>"
            "  <TextBlock>  </TextBlock>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 4);
        if (root == nullptr) { return; }
        auto* button = dynamic_cast<Button*>(root->GetChildAt(0));
        auto* text = dynamic_cast<TextBlock*>(root->GetChildAt(1));
        auto* explicitButton = dynamic_cast<Button*>(root->GetChildAt(2));
        auto* blank = dynamic_cast<TextBlock*>(root->GetChildAt(3));
        CHECK(button != nullptr && button->Text == String("OK"));
        CHECK(text != nullptr && text->Text == String("你好 XAML"));
        CHECK(explicitButton != nullptr && explicitButton->Text == String("显式"));
        CHECK(blank != nullptr && blank->Text.IsEmpty());
    }

    CHECK_SECTION("本体472 / 列表与标签项简写");
    {
        XamlContext context;
        UiSurface surface(320, 200);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <ComboBox>"
            "    <ComboBoxItem Content=\"甲\"/>"
            "    <ComboBoxItem>乙</ComboBoxItem>"
            "  </ComboBox>"
            "  <ListBox>"
            "    <ListBoxItem Content=\"行一\"/>"
            "  </ListBox>"
            "  <TabControl>"
            "    <TabItem Header=\"概览\">"
            "      <TextBlock Text=\"页面内容\"/>"
            "    </TabItem>"
            "    <TabItem Header=\"设置\"/>"
            "  </TabControl>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 3);
        if (root == nullptr) { return; }

        auto* combo = dynamic_cast<ComboBox*>(root->GetChildAt(0));
        auto* list = dynamic_cast<ListBox*>(root->GetChildAt(1));
        auto* tabs = dynamic_cast<TabControl*>(root->GetChildAt(2));
        CHECK(combo != nullptr && list != nullptr && tabs != nullptr);
        if (combo == nullptr || list == nullptr || tabs == nullptr) { return; }

        CHECK(combo->Items.Count() == 2);
        CHECK(combo->Items[0] == String("甲"));
        CHECK(combo->Items[1] == String("乙"));
        CHECK(list->Items.Count() == 1);
        CHECK(list->Items[0] == String("行一"));

        CHECK(tabs->TabCount() == 2);
        auto* first = tabs->GetTab(0);
        auto* second = tabs->GetTab(1);
        CHECK(first != nullptr && first->Header == String("概览"));
        CHECK(second != nullptr && second->Header == String("设置"));
        CHECK(first != nullptr && first->ChildCount() == 1);
        if (first != nullptr && first->ChildCount() == 1)
        {
            auto* body = dynamic_cast<TextBlock*>(first->GetChildAt(0));
            CHECK(body != nullptr && body->Text == String("页面内容"));
        }
    }

    CHECK_SECTION("本体472 / 日期时间控件主题钩子");
    {
        const GuiTheme light = GuiTheme::FluentLight();
        auto* datePicker = new DatePicker();
        auto* timePicker = new TimePicker();
        Border root;
        root.AddChild(datePicker);
        root.AddChild(timePicker);
        light.Apply(root);

        CHECK(datePicker->Background == light.Palette.SurfaceAlt);
        CHECK(datePicker->PopupBackground == light.Palette.Surface);
        CHECK(datePicker->FocusBorder == light.Palette.Accent);
        CHECK(datePicker->Foreground == light.Palette.TextPrimary);
        CHECK(timePicker->Background == light.Palette.SurfaceAlt);
        CHECK(timePicker->ActiveFieldBackground == light.Palette.SurfaceHover);
        CHECK(timePicker->FocusBorder == light.Palette.Accent);
        CHECK(GuiColorContrast::Ratio(datePicker->Foreground, datePicker->Background) > 3.0f);
    }
}
