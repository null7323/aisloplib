// ============================================================================
//  第 581 批：ParallaxView 视差容器
//  oracle：内容测量/排列、视差位移与上限、水平/垂直模式、滚动与键盘、
//          命中测试、渲染与 XAML。
// ============================================================================
#include "../ASL/Gui/GuiXaml.h"

static void TestRound581()
{
    using namespace ASL;
    using namespace ASL::Gui;

    auto makeView = [](Int32 width, Int32 height, Int32 contentWidth, Int32 contentHeight)
    {
        auto* view = new ParallaxView();
        auto* content = new Border();
        content->DesiredWidth = contentWidth;
        content->DesiredHeight = contentHeight;
        view->SetContent(content);
        view->Measure(UiSize(width, height));
        view->Arrange(UiRect(0, 0, width, height));
        return view;
    };

    CHECK_SECTION("本体581 / 布局与视差位移");
    {
        ParallaxView* view = makeView(200, 100, 500, 400);
        CHECK(view->ChildCount() == 1);
        CHECK(view->Content() != nullptr);
        CHECK(view->GetDesiredSize().Width == 500);
        CHECK(view->GetDesiredSize().Height == 400);
        CHECK(view->ParallaxFactor == 0.35f);
        CHECK(view->ParallaxOffset() == 0);
        // 偏移 100 × 0.35 = 35 → 内容上移 35 像素
        CHECK(view->SetScrollOffset(100));
        CHECK(view->ParallaxOffset() == -35);
        view->Arrange(UiRect(0, 0, 200, 100));
        CHECK(view->Content()->GetFinalRect().Y == -35);
        CHECK(view->Content()->GetFinalRect().Height == 400);
        // 位移超过上限时钳制到 MaxOffset
        CHECK(view->SetScrollOffset(10000));
        CHECK(view->ParallaxOffset() == -view->MaxOffset);
        view->Arrange(UiRect(0, 0, 200, 100));
        CHECK(view->Content()->GetFinalRect().Y == -view->MaxOffset);
        // 非整数比例四舍五入：10 × 0.35 = 3.5 → 4
        CHECK(view->SetScrollOffset(0));
        (void)view->SetParallaxFactor(0.35f);
        CHECK(view->SetScrollOffset(10));
        CHECK(view->ParallaxOffset() == -4);
        delete view;
    }

    CHECK_SECTION("本体581 / 水平模式与比例钳制");
    {
        ParallaxView* view = makeView(120, 80, 600, 80);
        view->IsHorizontal = true;
        CHECK(view->SetParallaxFactor(2.5f));
        CHECK(view->ParallaxFactor == 1.0f);
        CHECK(view->SetParallaxFactor(-1.0f));
        CHECK(view->ParallaxFactor == 0.0f);
        (void)view->SetParallaxFactor(0.5f);
        CHECK(view->SetScrollOffset(40));
        view->Arrange(UiRect(0, 0, 120, 80));
        CHECK(view->ParallaxOffset() == -20);
        CHECK(view->Content()->GetFinalRect().X == -20);
        CHECK(view->Content()->GetFinalRect().Y == 0);
        // 内容不宽于视口时不平移，避免露出空白
        ParallaxView* narrow = makeView(200, 100, 100, 100);
        narrow->IsHorizontal = true;
        (void)narrow->SetParallaxFactor(0.5f);
        CHECK(narrow->SetScrollOffset(40));
        narrow->Arrange(UiRect(0, 0, 200, 100));
        CHECK(narrow->Content()->GetFinalRect().X == 0);
        delete narrow;
        delete view;
    }

    CHECK_SECTION("本体581 / 滚动与键盘");
    {
        ParallaxView* view = makeView(200, 100, 500, 400);
        Int32 calls = 0;
        Int32 lastOffset = -1;
        view->OffsetChanged.Add([&](ParallaxView&, Int32 value)
        {
            ++calls;
            lastOffset = value;
        });
        CHECK(view->SetScrollOffset(60));
        CHECK(calls == 1 && lastOffset == 60);
        CHECK(!view->SetScrollOffset(60));
        CHECK(view->SetScrollOffset(-30));
        CHECK(view->ScrollOffset == 0);
        CHECK(calls == 2 && lastOffset == 0);
        MouseWheelEventArgs wheel;
        wheel.Delta = 120;
        CHECK(view->OnMouseWheel(wheel));
        CHECK(view->ScrollOffset == 0);
        wheel.Delta = -120;
        CHECK(view->OnMouseWheel(wheel));
        CHECK(view->ScrollOffset == view->WheelStep);
        KeyEventArgs key;
        key.Key = UiKey::Down;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->ScrollOffset == view->WheelStep * 2);
        key.Key = UiKey::Home;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->ScrollOffset == 0);
        key.Key = UiKey::PageDown;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->ScrollOffset == view->WheelStep * 4);
        key.Key = UiKey::Home;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->ScrollOffset == 0);
        key.Key = UiKey::End;
        CHECK(view->OnKeyPressed(key));
        CHECK(view->ScrollOffset == view->MaxOffset);
        // Escape 不改变偏移（落到基类默认处理）
        const Int32 beforeEscape = view->ScrollOffset;
        (void)view->OnKeyPressed(KeyEventArgs{UiKey::Escape, '\0', GuiModifierKeys::None});
        CHECK(view->ScrollOffset == beforeEscape);
        delete view;
    }

    CHECK_SECTION("本体581 / 命中测试、渲染与 XAML");
    {
        UiSurface surface(200, 100);
        auto* view = new ParallaxView();
        auto* content = new Border();
        content->DesiredWidth = 500;
        content->DesiredHeight = 400;
        content->Background = Drawing::Color::FromArgb(0xFFFF00FFu);
        view->SetContent(content);
        (void)view->SetParallaxFactor(0.5f);
        CHECK(view->SetScrollOffset(40));
        surface.SetRoot(view);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF00FFu);
        // 命中：坐标先反平移再交给内容
        CHECK(view->HitTest(UiPoint(10, 10)) == content);
        CHECK(view->HitTest(UiPoint(-5, 10)) == nullptr);
        CHECK(view->Content()->GetFinalRect().Y == -20);

        XamlContext context;
        UiSurface xamlSurface(300, 200);
        CHECK(XamlLoader::Apply(String(
            "<ParallaxView ScrollOffset=\"50\" ParallaxFactor=\"0.5\" "
            "MaxOffset=\"100\" IsHorizontal=\"False\"><Border Height=\"300\"/></ParallaxView>"),
            xamlSurface, context));
        CHECK(!context.HasErrors());
        auto* parallax = dynamic_cast<ParallaxView*>(xamlSurface.GetRoot());
        CHECK(parallax != nullptr);
        if (parallax != nullptr)
        {
            CHECK(parallax->ScrollOffset == 50);
            CHECK(parallax->ParallaxFactor == 0.5f);
            CHECK(parallax->MaxOffset == 100);
            CHECK(!parallax->IsHorizontal);
            CHECK(parallax->ChildCount() == 1);
        }
    }
}
