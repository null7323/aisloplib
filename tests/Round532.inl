// ============================================================================
//  第 532 批：XAML 注册新部件
//  oracle：Rating/Chip/SplitButton/DropdownButton/TagEditor/DescriptionList/
//  Icon/Badge/Avatar 的工厂注册、Text/Value/MaxValue/Items/Placeholder/
//  IsSelected/ShowCloseButton/IsReadOnly 属性绑定与错误计数。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/Gui/GuiWidgets.h"
#include "../ASL/Gui/GuiDataDisplay.h"

static void TestRound532()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体532 / 注册与构建");
    {
        XamlContext context;
        UiSurface surface(420, 320);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Rating Name=\"rating\" MaxValue=\"7\" Value=\"3\""
            "          ShowValueText=\"True\" IsReadOnly=\"True\"/>"
            "  <Chip Name=\"chip\" Text=\"hello\" IsSelected=\"True\""
            "        ShowCloseButton=\"False\"/>"
            "  <SplitButton Name=\"split\" Text=\"Run\" Items=\"One, Two,Three\"/>"
            "  <DropdownButton Name=\"drop\" Text=\"Pick\" Items=\"A,B\"/>"
            "  <TagEditor Name=\"editor\" Placeholder=\"type here\" Items=\"x,y\"/>"
            "  <DescriptionList Name=\"list\" LabelWidth=\"80\"/>"
            "  <Icon Name=\"icon\"/>"
            "  <Badge Name=\"badge\" Text=\"new\"/>"
            "  <Avatar Name=\"avatar\" Text=\"XL\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());

        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 9);
        if (root == nullptr || root->ChildCount() != 9) { return; }

        auto* rating = dynamic_cast<Rating*>(root->GetChildAt(0));
        auto* chip = dynamic_cast<Chip*>(root->GetChildAt(1));
        auto* split = dynamic_cast<SplitButton*>(root->GetChildAt(2));
        auto* drop = dynamic_cast<DropdownButton*>(root->GetChildAt(3));
        auto* editor = dynamic_cast<TagEditor*>(root->GetChildAt(4));
        auto* list = dynamic_cast<DescriptionList*>(root->GetChildAt(5));
        auto* icon = dynamic_cast<Icon*>(root->GetChildAt(6));
        auto* badge = dynamic_cast<Badge*>(root->GetChildAt(7));
        auto* avatar = dynamic_cast<Avatar*>(root->GetChildAt(8));
        CHECK(rating != nullptr && chip != nullptr && split != nullptr);
        CHECK(drop != nullptr && editor != nullptr && list != nullptr);
        CHECK(icon != nullptr && badge != nullptr && avatar != nullptr);
        if (rating == nullptr || chip == nullptr || split == nullptr || drop == nullptr ||
            editor == nullptr || list == nullptr || icon == nullptr || badge == nullptr ||
            avatar == nullptr)
        {
            return;
        }

        CHECK(rating->MaxValue == 7);
        CHECK(rating->Value == 3);
        CHECK(rating->ShowValueText);
        CHECK(rating->IsReadOnly);
        CHECK(!rating->IsFocusable());

        CHECK(chip->Text == String("hello"));
        CHECK(chip->IsSelected);
        CHECK(!chip->ShowCloseButton);

        CHECK(split->Text == String("Run"));
        CHECK(split->Items.Count() == 3);
        CHECK(split->Items[1] == String("Two"));
        CHECK(drop->Text == String("Pick"));
        CHECK(drop->Items.Count() == 2);
        CHECK(drop->DisplayText() == String("Pick"));

        CHECK(editor->Placeholder == String("type here"));
        CHECK(editor->Tags.Count() == 2);
        CHECK(editor->Tags[0] == String("x"));
        CHECK(list->LabelWidth == 80);
        CHECK(icon->Kind == GuiIconKind::Check);
        CHECK(badge->Text == String("new"));
        CHECK(avatar->Initials == String("XL"));
    }

    CHECK_SECTION("本体532 / 值钳制与属性覆盖");
    {
        XamlContext context;
        UiSurface surface(300, 200);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Rating Value=\"99\" MaxValue=\"5\"/>"
            "  <TagEditor Items=\" , alpha ,, alpha , beta \"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root == nullptr || root->ChildCount() != 2) { return; }
        auto* rating = dynamic_cast<Rating*>(root->GetChildAt(0));
        auto* editor = dynamic_cast<TagEditor*>(root->GetChildAt(1));
        CHECK(rating != nullptr && editor != nullptr);
        if (rating == nullptr || editor == nullptr) { return; }
        CHECK(rating->Value == 5);
        // 去空白、忽略空段与重复
        CHECK(editor->Tags.Count() == 2);
        CHECK(editor->Tags[0] == String("alpha"));
        CHECK(editor->Tags[1] == String("beta"));
    }
}
