// ============================================================================
//  第 476 批：控件级字体、内容对齐与可绑定函数
//  oracle：FontFamily/FontSize/FontWeight 解析为独立字体并同时影响测量和绘制；
//  Horizontal/VerticalContentAlignment 控制内容位置；Command 属性与
//  {Binding Command} 都把 C++ 函数挂到按钮上。
// ============================================================================
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Gui/GuiXaml.h"

static void TestRound476()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体476 / 控件级字号与字重");
    {
        XamlContext context;
        UiSurface surface(320, 160);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <TextBlock Text=\"字号\" FontSize=\"24\"/>"
            "  <TextBlock Text=\"字号\" FontSize=\"12\" FontWeight=\"Bold\"/>"
            "  <TextBlock Text=\"字号\" FontSize=\"12\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 3);
        if (root == nullptr) { return; }
        auto* big = dynamic_cast<TextBlock*>(root->GetChildAt(0));
        auto* bold = dynamic_cast<TextBlock*>(root->GetChildAt(1));
        auto* normal = dynamic_cast<TextBlock*>(root->GetChildAt(2));
        CHECK(big != nullptr && big->FontSize == 24.0f);
        CHECK(bold != nullptr && bold->FontStyle == Drawing::FontStyle::Bold);
        CHECK(normal != nullptr && normal->FontOverride != nullptr);
        CHECK(big != nullptr && big->FontOverride != nullptr);
        CHECK(bold != nullptr && bold->FontOverride != nullptr);
        if (big == nullptr || normal == nullptr) { return; }

        big->Measure(UiSize(300, 100));
        normal->Measure(UiSize(300, 100));
        CHECK(big->GetDesiredSize().Width > normal->GetDesiredSize().Width);
        CHECK(big->GetDesiredSize().Height > normal->GetDesiredSize().Height);
    }

    CHECK_SECTION("本体476 / 内容对齐");
    {
        XamlContext context;
        UiSurface surface(240, 120);
        CHECK(XamlLoader::Apply(String(
            "<StackPanel>"
            "  <Button Text=\"A\" HorizontalContentAlignment=\"Left\""
            "          VerticalContentAlignment=\"Top\" Width=\"120\" Height=\"40\""
            "          Background=\"#FF202020\" Foreground=\"#FFFFFFFF\"/>"
            "  <Button Text=\"B\" HorizontalContentAlignment=\"Right\""
            "          VerticalContentAlignment=\"Bottom\" Width=\"120\" Height=\"40\""
            "          Background=\"#FF202020\" Foreground=\"#FFFFFFFF\"/>"
            "</StackPanel>"), surface, context));
        CHECK(!context.HasErrors());
        auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
        CHECK(root != nullptr && root->ChildCount() == 2);
        if (root == nullptr) { return; }
        auto* leftTop = dynamic_cast<Button*>(root->GetChildAt(0));
        auto* rightBottom = dynamic_cast<Button*>(root->GetChildAt(1));
        CHECK(leftTop != nullptr);
        CHECK(rightBottom != nullptr);
        if (leftTop == nullptr || rightBottom == nullptr) { return; }
        CHECK(leftTop->HorizontalContentAlignment == UiHorizontalAlignment::Left);
        CHECK(leftTop->VerticalContentAlignment == UiVerticalAlignment::Top);
        CHECK(rightBottom->HorizontalContentAlignment == UiHorizontalAlignment::Right);
        CHECK(rightBottom->VerticalContentAlignment == UiVerticalAlignment::Bottom);
        leftTop->Arrange(UiRect(0, 0, 120, 40));
        rightBottom->Arrange(UiRect(0, 40, 120, 40));

        surface.SetFontFace(FontService::DefaultFace());
        surface.Render();
        // 左对齐按钮的墨迹应更靠左，右对齐按钮更靠右
        auto inkMinX = [&surface](Int32 y0, Int32 y1)
        {
            Int32 minimum = 1000;
            for (Int32 y = y0; y < y1; ++y)
            {
                const UInt32* row = surface.Frame().Row(static_cast<SizeType>(y));
                for (Int32 x = 0; x < 120; ++x)
                {
                    if ((row[static_cast<SizeType>(x)] & 0xFFu) > 200u && x < minimum)
                    {
                        minimum = x;
                    }
                }
            }
            return minimum;
        };
        CHECK(inkMinX(0, 40) < inkMinX(40, 80));
    }

    CHECK_SECTION("本体476 / Command 属性绑定函数");
    {
        Int32 calls = 0;
        XamlContext context;
        context.RegisterCommand(String("DoIt"), GuiCommand(
            String("DoIt"), [&calls] { ++calls; }));
        UiSurface surface(200, 80);
        CHECK(XamlLoader::Apply(String(
            "<Button Text=\"执行\" Command=\"DoIt\"/>"), surface, context));
        CHECK(!context.HasErrors());
        auto* button = dynamic_cast<Button*>(surface.GetRoot());
        CHECK(button != nullptr && button->Command.IsValid());
        CHECK(button != nullptr && button->PerformClick());
        CHECK(calls == 1);

        button->SetIsEnabled(false);
        CHECK(!button->PerformClick());
        CHECK(calls == 1);
    }

    CHECK_SECTION("本体476 / {Binding Command} 绑定视图模型函数");
    {
        Int32 calls = 0;
        PropertyBag model;
        model.SetCommand(String("Run"), GuiCommand(
            String("Run"), [&calls] { ++calls; }));
        XamlContext context;
        context.DataContext = &model;
        UiSurface surface(200, 80);
        CHECK(XamlLoader::Apply(String(
            "<Button Text=\"运行\" Command=\"{Binding Run}\"/>"), surface, context));
        CHECK(!context.HasErrors());
        CHECK(context.Bindings.size() == 1);
        auto* button = dynamic_cast<Button*>(surface.GetRoot());
        CHECK(button != nullptr && button->Command.IsValid());
        CHECK(button != nullptr && button->PerformClick());
        CHECK(calls == 1);

        // 替换命令后再点击，使用新的函数
        model.SetCommand(String("Run"), GuiCommand(
            String("Run"), [&calls] { calls += 10; }));
        CHECK(button != nullptr && button->PerformClick());
        CHECK(calls == 11);
    }
}
