// ============================================================================
//  第 479 批：Viewbox 缩放、Frame 导航与局部重绘（脏矩形）
//  oracle：Viewbox 整数倍放大且文字同步；Frame 只画/命中当前页；局部重绘只改
//  脏区像素，未标脏时不重画。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound479()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体479 / Viewbox 整数倍缩放");
    {
        auto* viewbox = new Viewbox();
        auto* content = new Border();
        content->DesiredWidth = 20;
        content->DesiredHeight = 10;
        content->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        viewbox->SetChild(content);
        viewbox->DesiredWidth = 80;
        viewbox->DesiredHeight = 40;

        UiSurface surface(120, 80);
        surface.SetRoot(viewbox);
        surface.Render();
        CHECK(viewbox->EffectiveZoom() == 6);   // 根元素铺满 120×80 → min(6, 8)
        CHECK(surface.Frame().Row(35)[75] == 0xFFFF0000u);   // 放大后铺满 120×60
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF0000u);
    }

    CHECK_SECTION("本体479 / Viewbox 内文字同步放大");
    {
        auto* viewbox = new Viewbox();
        auto* text = new TextBlock();
        text->Text = String("Hi");
        text->Foreground = Drawing::Color::White;
        text->DesiredWidth = 20;
        text->DesiredHeight = 10;
        viewbox->SetChild(text);
        viewbox->DesiredWidth = 80;
        viewbox->DesiredHeight = 40;

        UiSurface surface(120, 80);
        surface.SetFontFace(FontService::DefaultFace());
        surface.SetRoot(viewbox);
        surface.Render();
        // 放大 4 倍时每帧文本绘制次数不变（仍是一次 DrawText）
        CHECK(surface.LastTextDraws() == 1);
    }

    CHECK_SECTION("本体479 / Frame 导航");
    {
        auto* frame = new Frame();
        auto* first = new Border();
        first->Background = Drawing::Color::FromArgb(0xFFFF0000u);
        auto* second = new Border();
        second->Background = Drawing::Color::FromArgb(0xFF00FF00u);
        frame->Navigate(first);
        frame->Navigate(second);
        CHECK(frame->PageCount() == 2);
        CHECK(frame->CurrentPage() == second);
        CHECK(frame->CanGoBack());

        UiSurface surface(60, 40);
        surface.SetRoot(frame);
        surface.Render();
        CHECK(surface.Frame().Row(20)[30] == 0xFF00FF00u);

        CHECK(frame->HitTest(UiPoint(10, 10)) == second);
        CHECK(frame->GoBack());
        CHECK(frame->CurrentPage() == first);
        CHECK(!frame->GoBack());
        surface.InvalidateAll();
        surface.Render();
        CHECK(surface.Frame().Row(20)[30] == 0xFFFF0000u);
    }

    CHECK_SECTION("本体479 / 局部重绘只改脏区");
    {
        UiSurface surface(100, 60);
        auto* root = new StackPanel();
        root->Orientation = UiOrientation::Horizontal;
        root->Spacing = 10;
        auto* left = new Border();
        left->DesiredWidth = 20;
        left->DesiredHeight = 20;
        left->Background = Drawing::Color::FromArgb(0xFF0000FFu);
        auto* right = new Border();
        right->DesiredWidth = 20;
        right->DesiredHeight = 20;
        right->Background = Drawing::Color::FromArgb(0xFF00FF00u);
        root->AddChild(left);
        root->AddChild(right);
        surface.SetRoot(root);
        surface.SetPartialRendering(true);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFF0000FFu);

        // 人为在左块放一个哨兵像素；改右块颜色并只标脏右块
        surface.Frame().Row(5)[5] = 0xFF123456u;
        right->Background = Drawing::Color::FromArgb(0xFFFFFFFFu);
        surface.Invalidate(UiRect(30, 0, 20, 20));
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFF123456u);   // 脏区外不重画
        CHECK(surface.Frame().Row(5)[35] == 0xFFFFFFFFu);  // 脏区内已更新

        // 没有新脏区：整帧直接复用（再放哨兵验证不被覆盖）
        surface.Frame().Row(50)[50] = 0xFF654321u;
        surface.Render();
        CHECK(surface.Frame().Row(50)[50] == 0xFF654321u);
    }

    CHECK_SECTION("本体479 / XAML 工厂");
    {
        XamlContext context;
        UiSurface surface(160, 100);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Viewbox Width=\"80\" Height=\"40\">"
            "    <Border Width=\"20\" Height=\"10\" Background=\"#FFFF0000\"/>"
            "  </Viewbox>"
            "  <Frame>"
            "    <Border Background=\"#FF00FF00\"/>"
            "  </Frame>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root == nullptr) { return; }
        auto* viewbox = dynamic_cast<Viewbox*>(root->GetChildAt(0));
        auto* frame = dynamic_cast<Frame*>(root->GetChildAt(1));
        CHECK(viewbox != nullptr && viewbox->Child() != nullptr);
        CHECK(frame != nullptr && frame->PageCount() == 1);
    }

    CHECK_SECTION("本体479 / XAML 属性元素语法");
    {
        XamlContext context;
        UiSurface surface(220, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Button><Button.Content>确定</Button.Content></Button>"
            "  <TabControl>"
            "    <TabItem><TabItem.Header>页一</TabItem.Header></TabItem>"
            "  </TabControl>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root == nullptr) { return; }
        auto* button = dynamic_cast<Button*>(root->GetChildAt(0));
        auto* tabs = dynamic_cast<TabControl*>(root->GetChildAt(1));
        CHECK(button != nullptr && button->Text == String("确定"));
        CHECK(tabs != nullptr && tabs->TabCount() == 1);
        if (tabs != nullptr && tabs->TabCount() == 1)
        {
            CHECK(tabs->GetTab(0)->Header == String("页一"));
        }
    }
}
